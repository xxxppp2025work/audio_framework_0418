/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef LOG_TAG
#define LOG_TAG "AudioFormatConverter"
#endif

#include "OHAudioSuiteFormatConverter.h"
#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_suite_format_conversion.h"
#include <memory>
#include <mutex>
#include <cstring>
#include <vector>

namespace OHOS {
namespace AudioStandard {

#define LOG_TAG "AudioFormatConverter"

class OH_AudioFormatConverterImpl {
public:
    OH_AudioFormatConverterImpl() = default;
    ~OH_AudioFormatConverterImpl();

    OH_AudioSuite_Result Create(const OH_AudioFormatConvertConfig* config);
    OH_AudioSuite_Result Destroy();

    OH_AudioSuite_Result SetRequestDataCallback(
        OH_AudioFormatConvertRequestDataCallback callback, void* userData);

    OH_AudioSuite_Result Process(
        void* audioData, int32_t requestFrameSize,
        int32_t* responseFrameSize, bool* finished);

    OH_AudioSuite_Result Reset();

private:
    int32_t WrapInputData(void* audioData, int32_t audioDataSize, bool finished,
                       AudioSuite::AudioSuitePcmBuffer* &buffer);
    AudioSuite::AudioSuitePcmBuffer* DoConvert(AudioSuite::AudioSuitePcmBuffer* inputBuffer);
    void CopyOutputData(AudioSuite::AudioSuitePcmBuffer* buffer, void* outputBuffer,
                       int32_t maxFrameSize, int32_t* actualFrameSize);

    std::unique_ptr<AudioSuite::AudioSuiteFormatConversion> formatConversion_;

    OH_AudioFormatConvertRequestDataCallback requestCallback_ = nullptr;
    void* callbackUserData_ = nullptr;

    OH_AudioFormatConver inputFormat_;
    OH_AudioFormatConver outputFormat_;

    std::mutex mutex_;
};

OH_AudioFormatConverterImpl::~OH_AudioFormatConverterImpl()
{
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
}

OH_AudioSuite_Result OH_AudioFormatConverterImpl::Create(
    const OH_AudioFormatConvertConfig* config)
{
    if (config == nullptr) {
        AUDIO_ERR_LOG("Create failed: config is nullptr");
        return AUDIOSUITE_ERROR_INVALID_PARAM;
    }

    if (config->mode != 0 && config->mode != 1) {
        AUDIO_ERR_LOG("Create failed: invalid mode %{public}u", config->mode);
        return AUDIOSUITE_ERROR_INVALID_PARAM;
    }

    AudioSuite::PcmBufferFormat inFormatInfo;
    inFormatInfo.sampleRate = config->inputFormat.samplingRate;
    inFormatInfo.channelCount = config->inputFormat.channelCount;
    inFormatInfo.channelLayout = config->inputFormat.channelLayout;
    inFormatInfo.sampleFormat = SAMPLE_F32LE; 

    AudioSuite::PcmBufferFormat outFormatInfo;
    outFormatInfo.sampleRate = config->outputFormat.samplingRate;
    outFormatInfo.channelCount = config->outputFormat.channelCount;
    outFormatInfo.channelLayout = config->outputFormat.channelLayout;
    outFormatInfo.sampleFormat = SAMPLE_F32LE; 

    inputFormat_ = config->inputFormat;
    outputFormat_ = config->outputFormat;

    AUDIO_INFO_LOG("Create: src=[%uHz %uch], dst=[%uHz %uch]",
                 config->inputFormat.samplingRate,
                 config->inputFormat.channelCount,
                 config->outputFormat.samplingRate,
                 config->outputFormat.channelCount);

    formatConversion_ = std::make_unique<AudioSuite::AudioSuiteFormatConversion>();

    return AUDIOSUITE_SUCCESS;
}

OH_AudioSuite_Result OH_AudioFormatConverterImpl::Destroy()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
    
    requestCallback_ = nullptr;
    callbackUserData_ = nullptr;

    AUDIO_INFO_LOG("Destroy: success");
    return AUDIOSUITE_SUCCESS;
}

OH_AudioSuite_Result OH_AudioFormatConverterImpl::SetRequestDataCallback(
    OH_AudioFormatConvertRequestDataCallback callback,
    void* userData)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    requestCallback_ = callback;
    callbackUserData_ = userData;
    
    AUDIO_INFO_LOG("SetRequestDataCallback: success");
    return AUDIOSUITE_SUCCESS;
}

OH_AudioSuite_Result OH_AudioFormatConverterImpl::Process(
    void* audioData,
    int32_t requestFrameSize,
    int32_t* responseFrameSize,
    bool* finished)
{
    if (audioData == nullptr || responseFrameSize == nullptr || finished == nullptr) {
        AUDIO_ERR_LOG("Process failed: null parameter");
        return AUDIOSUITE_ERROR_INVALID_PARAM;
    }

    if (requestCallback_ == nullptr) {
        AUDIO_ERR_LOG("Process failed: callback not set");
        return AUDIOSUITE_ERROR_INVALID_STATE;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    
    int32_t outputSampleSize = GetSampleFormatSize(outputFormat_.sampleFormat);
    int32_t outputBytesPerFrame = outputSampleSize * outputFormat_.channelCount;
    int32_t maxOutputBytes = requestFrameSize * outputBytesPerFrame;

    *responseFrameSize = 0;

    bool inputFinished = false;
    bool outputFilled = false;
    
    while (!outputFilled && *responseFrameSize < requestFrameSize) {
        int32_t requestInputSize = 0;
        bool callbackFinished = false;
        int32_t actualInputSize = 0;

        void* inputBufferPtr = nullptr;

        if (!inputFinished) {
            int32_t bytesPerFrame = GetSampleFormatSize(inputFormat_.sampleFormat);;
            int32_t samplesPerFrame = 1024;
            requestInputSize = samplesPerFrame * inputFormat_.channelCount * bytesPerFrame;
            
            inputBufferPtr = static_cast<void*>(malloc(requestInputSize));
            if (inputBufferPtr == nullptr) {
                AUDIO_ERR_LOG("Process failed: memory alloc failed");
                return AUDIOSUITE_ERROR_MEMORY_ALLOC_FAILED;
            }
            
            int32_t callbackResult = requestCallback_(reinterpret_cast<OH_AudioFormatConverter_Handle*>(this), callbackUserData_, inputBufferPtr,
                                                     requestInputSize, &callbackFinished);
            
            if (callbackResult < 0) {
                AUDIO_WARNING_LOG("Callback returned negative size: %{public}d", callbackResult);
                actualInputSize = 0;
            } else {
                actualInputSize = callbackResult;
            }
        }
        
        if (callbackFinished) {
            inputFinished = true;
        }
        
        if (inputFinished && actualInputSize == 0) {
            *finished = true;
            outputFilled = true;
            break;
        }
        
        if (actualInputSize == 0) {
            *finished = true;
            outputFilled = true;
            break;
        }
        
        AudioSuite::AudioSuitePcmBuffer* wrappedInput = nullptr;
        int32_t wrapResult = WrapInputData(inputBufferPtr, actualInputSize, inputFinished, wrappedInput);
        if (wrapResult != 0 || wrappedInput == nullptr) {
            AUDIO_ERR_LOG("WrapInputData failed: %{public}d", wrapResult);
            return AUDIOSUITE_ERROR_SYSTEM;
        }

        free(inputBufferPtr);
        
        AudioSuite::AudioSuitePcmBuffer* convertedBuffer = DoConvert(wrappedInput);
        if (convertedBuffer == nullptr) {
            AUDIO_ERR_LOG("DoConvert failed: null output");
            return AUDIOSUITE_ERROR_SYSTEM;
        }
        
        int32_t availableFrames = convertedBuffer->GetFrameLen();
        int32_t outputFrameSize = (availableFrames < (requestFrameSize - *responseFrameSize)) ?
                                     availableFrames : (requestFrameSize - *responseFrameSize);
        
        int32_t outputBytes = outputFrameSize * outputBytesPerFrame;
        
        int32_t outputOffset = *responseFrameSize * outputBytesPerFrame;
        void* outputPtr = static_cast<uint8_t*>(audioData) + outputOffset;
        
        CopyOutputData(convertedBuffer, outputPtr, outputFrameSize, &outputFrameSize);
        
        *responseFrameSize += outputFrameSize;
        
        if (*responseFrameSize >= requestFrameSize) {
            outputFilled = true;
        }
        
        AUDIO_DEBUG_LOG("Process: request=%d, total=%d, finished=%d",
                    requestFrameSize, *responseFrameSize, *finished);
    }
    
    return AUDIOSUITE_SUCCESS;
}

OH_AudioSuite_Result OH_AudioFormatConverterImpl::Reset()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
    
    AUDIO_INFO_LOG("Reset: success");
    return AUDIOSUITE_SUCCESS;
}

int32_t OH_AudioFormatConverterImpl::WrapInputData(
    void* audioData, int32_t audioDataSize, bool finished,
    AudioSuite::AudioSuitePcmBuffer& buffer)
{
    if (finished || audioDataSize == 0) {
        return 0;
    }

    AudioSuite::PcmBufferFormat formatInfo;
    formatInfo.sampleRate = inputFormat_.samplingRate;
    formatInfo.channelCount = inputFormat_.channelCount;
    formatInfo.channelLayout = inputFormat_.channelLayout;
    formatInfo.sampleFormat = 4; 

    buffer.Initialize(formatInfo, audioDataSize / 
                      (4 * inputFormat_.channelCount));
    memcpy_s(buffer.GetPcmData(),buffer.GetDataSize, audioData, audioDataSize);
    
    return audioDataSize;
}

AudioSuite::AudioSuitePcmBuffer* OH_AudioFormatConverterImpl::DoConvert(
    AudioSuite::AudioSuitePcmBuffer* inputBuffer)
{
    if (formatConversion_ == nullptr) {
        AUDIO_ERR_LOG("DoConvert failed: formatConversion is null");
        return nullptr;
    }
    
    AudioSuite::PcmBufferFormat outFormatInfo;
    outFormatInfo.sampleRate = outputFormat_.samplingRate;
    outFormatInfo.channelCount = outputFormat_.channelCount;
    outFormatInfo.channelLayout = outputFormat_.channelLayout;
    outFormatInfo.sampleFormat = 4; 

    AudioSuite::AudioSuitePcmBuffer* outputBuffer = formatConversion_->Process(inputBuffer, outFormatInfo);
    
    return outputBuffer;
}

void OH_AudioFormatConverterImpl::CopyOutputData(
    AudioSuite::AudioSuitePcmBuffer* buffer, void* outputBuffer,
    int32_t maxFrameSize, int32_t* actualFrameSize)
{
    int32_t availableFrames = buffer->GetFrameLen();
    int32_t outputFrameSize = (availableFrames < maxFrameSize) ? availableFrames : maxFrameSize;
    
    int32_t outputSampleSize = GetSampleFormatSize(outputFormat_.sampleFormat);
    int32_t outputBytes = outputFrameSize * outputFormat_.channelCount * outputSampleSize;
    
    int32_t srcSampleSize = 4; 
    int32_t srcBytes = outputFrameSize * outputFormat_.channelCount * srcSampleSize;
    
    memcpy_s(outputBuffer, outputBuffer.GetDataSize(), buffer->GetPcmData(), srcBytes);
    
    *actualFrameSize = outputFrameSize;
}

int32_t OH_AudioFormatConverterImpl::GetSampleFormatSize(uint32_t sampleFormat)
{
    switch (sampleFormat) {
        case 0:
            return 1;
        case 1:
            return 2;
        case 2:
            return 3;
        case 3:
        case 4:
            return 4;
        default:
            return 4;
    }
}

} 
}

extern "C" {

OH_AudioSuite_Result OH_AudioFormatConverter_Create(
    const OH_AudioFormatConvertConfig* config,
    OH_AudioFormatConverter_Handle** converter)
{
    if (converter == nullptr) {
        return AUDIOSUITE_ERROR_INVALID_PARAM;
    }
    
    auto impl = std::make_unique<OH_AudioFormatConverterImpl>();
    OH_AudioSuite_Result ret = impl->Create(config);
    
    if (ret != AUDIOSUITE_SUCCESS) {
        return ret;
    }
    
    *converter = static_cast<OH_AudioFormatConverter_Handle*>(impl.release());
    
    return AUDIOSUITE_SUCCESS;
}

OH_AudioSuite_Result OH_AudioFormatConverter_SetRequestDataCallback(
    OH_AudioFormatConverter_Handle* converter,
    OH_AudioFormatConvertRequestDataCallback callback,
    void* userData)
{
    if (converter == nullptr) {
        return AUDIOSUITE_ERROR_INVALID_PARAM;
    }
    
    OH_AudioFormatConverterImpl* impl = static_cast<OH_AudioFormatConverterImpl*>(converter);
    return impl->SetRequestDataCallback(callback, userData);
}

OH_AudioSuite_Result OH_AudioFormatConverter_Process(
    OH_AudioFormatConverter_Handle* converter,
    void* audioData,
    int32_t requestFrameSize,
    int32_t* responseFrameSize,
    bool* finished)
{
    if (converter == nullptr) {
        return AUDIOSUITE_ERROR_INVALID_PARAM;
    }
    
    OH_AudioFormatConverterImpl* impl = static_cast<OH_AudioFormatConverterImpl*>(converter);
    return impl->Process(audioData, requestFrameSize, responseFrameSize, finished);
}

OH_AudioSuite_Result OH_AudioFormatConverter_Reset(
    OH_AudioFormatConverter_Handle* converter)
{
    if (converter == nullptr) {
        return AUDIOSUITE_ERROR_INVALID_PARAM;
    }
    
    OH_AudioFormatConverterImpl* impl = static_cast<OH_AudioFormatConverterImpl*>(converter);
    return impl->Reset();
}

}
