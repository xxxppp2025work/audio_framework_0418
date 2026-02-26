/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
#include "audio_suite_pcm_buffer.h"
#include "audio_suite_common.h"
#include <memory>
#include <mutex>
#include <cstring>
#include <cstdlib>
#include <cmath>

namespace OHOS {
namespace AudioStandard {

class OH_AudioFormatConverterImpl {
public:
    OH_AudioFormatConverterImpl() = default;
    ~OH_AudioFormatConverterImpl();

    OH_AudioConverter_Result Create(const OH_AudioConverter_Format* inputFormat,
                                        const OH_AudioConverter_Format* outputFormat);
    OH_AudioConverter_Result Destroy();

    OH_AudioConverter_Result SetRequestDataCallback(
        OH_AudioConverter_RequestDataCallback callback, void* userData);

    OH_AudioConverter_Result Process(
        void* audioData, int32_t outputCapacity,
        int32_t* outputSize);

private:
    void Reset();

    OH_AudioConverter_Result WrapInputData(void* audioData, int32_t audioDataSize, bool finished,
                                        AudioSuite::AudioSuitePcmBuffer& buffer);
    AudioSuite::AudioSuitePcmBuffer* DoConvert(AudioSuite::AudioSuitePcmBuffer* inputBuffer);
    void CopyOutputData(AudioSuite::AudioSuitePcmBuffer* buffer, void* outputBuffer,
                        int32_t maxFrameSize, int32_t* actualFrameSize);

    std::unique_ptr<AudioSuite::AudioSuiteFormatConversion> formatConversion_;

    OH_AudioConverter_RequestDataCallback requestCallback_ = nullptr;
    void* callbackUserData_ = nullptr;

    OH_AudioConverter_Format inputFormat_;
    OH_AudioConverter_Format outputFormat_;

    bool inputFinished_ = false;

    std::mutex mutex_;
};

OH_AudioFormatConverterImpl::~OH_AudioFormatConverterImpl()
{
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::Create(
    const OH_AudioConverter_Format* inputFormat,
    const OH_AudioConverter_Format* outputFormat)
{
    if (inputFormat == nullptr || outputFormat == nullptr) {
        AUDIO_ERR_LOG("Create failed: format is nullptr");
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    inputFormat_ = *inputFormat;
    outputFormat_ = *outputFormat;

    AUDIO_INFO_LOG("Create: src=[%uHz %uch], dst=[%uHz %uch]",
                 inputFormat->samplingRate,
                 inputFormat->channelCount,
                 outputFormat->samplingRate,
                 outputFormat->channelCount);

    formatConversion_ = std::make_unique<AudioSuite::AudioSuiteFormatConversion>();
    if (formatConversion_ == nullptr) {
        AUDIO_ERR_LOG("Create failed: memory alloc failed");
        return AUDIOCONVERTER_ERROR_MEMORY_ALLOC_FAILED;
    }

    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::Destroy()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
    
    requestCallback_ = nullptr;
    callbackUserData_ = nullptr;
    inputFinished_ = false;

    AUDIO_INFO_LOG("Destroy: success");
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::SetRequestDataCallback(
    OH_AudioConverter_RequestDataCallback callback,
    void* userData)
{
    if (callback == nullptr) {
        return AUDIOCONVERTER_ERROR_CALLBACK_INVALID;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    requestCallback_ = callback;
    callbackUserData_ = userData;
    
    AUDIO_INFO_LOG("SetRequestDataCallback: success");
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::Process(
    void* audioData,
    int32_t outputCapacity,
    int32_t* outputSize)
{
    if (audioData == nullptr || outputSize == nullptr) {
        AUDIO_ERR_LOG("Process failed: null parameter");
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    if (requestCallback_ == nullptr) {
        AUDIO_ERR_LOG("Process failed: callback not set");
        return AUDIOCONVERTER_ERROR_CALLBACK_NOT_SET;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    *outputSize = 0;
    
    int32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    int32_t outputBytesPerFrame = outputSampleSize * outputFormat_.channelCount;
    int32_t maxOutputFrames = outputCapacity / outputBytesPerFrame;
    
    if (maxOutputFrames == 0) {
        AUDIO_ERR_LOG("Process failed: outputCapacity too small");
        return AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL;
    }
    
    bool outputFilled = false;
    
    while (!outputFilled && *outputSize < maxOutputFrames && !inputFinished_) {
        const void* inputDataPtr = nullptr;
        OH_AudioConverter_InputStatus inputStatus;
        
        int32_t inputSize = requestCallback_(
            callbackUserData_, 
            &inputDataPtr, 
            &inputStatus);
        
        if (inputStatus == AUDIOCONVERTER_INPUT_DATA_FINISHED) {
            inputFinished_ = true;
            if (inputSize == 0) {
                break;
            }
        } else if (inputStatus == AUDIOCONVERTER_INPUT_NO_AVAILABLE_DATA) {
            break;
        }
        
        if (inputSize == 0 && inputStatus != AUDIOCONVERTER_INPUT_DATA_FINISHED) {
            break;
        }
        
        AudioSuite::AudioSuitePcmBuffer wrappedInput;
        OH_AudioConverter_Result wrapResult = WrapInputData(
            const_cast<void*>(inputDataPtr), 
            inputSize, 
            inputFinished_, 
            wrappedInput);
        
        if (wrapResult != AUDIOCONVERTER_SUCCESS) {
            AUDIO_ERR_LOG("WrapInputData failed: %{public}d", wrapResult);
            return AUDIOCONVERTER_ERROR_SYSTEM;
        }
        
        AudioSuite::AudioSuitePcmBuffer* convertedBuffer = DoConvert(&wrappedInput);
        if (convertedBuffer == nullptr) {
            AUDIO_ERR_LOG("DoConvert failed: null output");
            return AUDIOCONVERTER_ERROR_SYSTEM;
        }
        
        int32_t availableFrames = convertedBuffer->GetFrameLen();
        int32_t remainingCapacity = maxOutputFrames - *outputSize;
        int32_t framesToCopy = (availableFrames < remainingCapacity) 
                                      ? availableFrames : remainingCapacity;
        
        int32_t outputOffset = *outputSize * outputBytesPerFrame;
        void* outputPtr = static_cast<uint8_t*>(audioData) + outputOffset;
        
        CopyOutputData(convertedBuffer, outputPtr, framesToCopy, &framesToCopy);
        
        *outputSize += framesToCopy;
        
        if (*outputSize >= maxOutputFrames) {
            outputFilled = true;
        }
        
        AUDIO_DEBUG_LOG("Process: capacity=%d, total=%d, inputFinished=%d",
                    outputCapacity, *outputSize, inputFinished_);
    }
    
    return AUDIOCONVERTER_SUCCESS;
}

void OH_AudioFormatConverterImpl::Reset()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
    
    inputFinished_ = false;
    
    AUDIO_INFO_LOG("Reset: success");
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::WrapInputData(
    void* audioData, 
    int32_t audioDataSize, 
    bool finished,
    AudioSuite::AudioSuitePcmBuffer& buffer)
{
    if (finished || audioDataSize == 0) {
        return AUDIOCONVERTER_SUCCESS;
    }
    
    AudioSuite::PcmBufferFormat formatInfo;
    formatInfo.sampleRate = inputFormat_.samplingRate;
    formatInfo.channelCount = inputFormat_.channelCount;
    formatInfo.channelLayout = inputFormat_.channelLayout;
    formatInfo.sampleFormat = AudioSampleFormat::SAMPLE_F32LE;
    
    int32_t inputSampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    int32_t frameCount = audioDataSize / (inputSampleSize * inputFormat_.channelCount);
    
    buffer.ResizePcmBuffer(formatInfo, frameCount);
    
    if (buffer.GetPcmData() != nullptr && audioData != nullptr) {
        AudioSuite::PcmBufferFormat inputFormatInfo;
        inputFormatInfo.sampleRate = inputFormat_.samplingRate;
        inputFormatInfo.channelCount = inputFormat_.channelCount;
        inputFormatInfo.channelLayout = inputFormat_.channelLayout;
        inputFormatInfo.sampleFormat = inputFormat_.sampleFormat;
        
        AudioSuite::AudioSuitePcmBuffer inputBuffer;
        inputBuffer.WrapPcmBuffer(audioData, inputFormatInfo, frameCount);
        
        AudioSuite::AudioSuitePcmBuffer* outputBuffer = formatConversion_->Process(&inputBuffer, formatInfo);
        
        if (outputBuffer != nullptr && outputBuffer->GetFrameLen() > 0) {
            int32_t srcSampleSize = sizeof(float);
            int32_t srcBytes = outputBuffer->GetFrameLen() * outputFormat_.channelCount * srcSampleSize;
            memcpy_s(buffer.GetPcmData(), srcBytes, outputBuffer->GetPcmData(), srcBytes);
        }
    }
    
    return AUDIOCONVERTER_SUCCESS;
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
    outFormatInfo.sampleFormat = AudioSampleFormat::SAMPLE_F32LE;
    
    AudioSuite::AudioSuitePcmBuffer* outputBuffer = formatConversion_->Process(inputBuffer, outFormatInfo);
    
    return outputBuffer;
}

void OH_AudioFormatConverterImpl::CopyOutputData(
    AudioSuite::AudioSuitePcmBuffer* buffer, 
    void* outputBuffer,
    int32_t maxFrameSize, 
    int32_t* actualFrameSize)
{
    int32_t availableFrames = buffer->GetFrameLen();
    *actualFrameSize = (availableFrames < maxFrameSize) 
                      ? availableFrames : maxFrameSize;
    
    int32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    int32_t outputBytes = *actualFrameSize * outputFormat_.channelCount * outputSampleSize;
    
    int32_t srcSampleSize = sizeof(float);
    int32_t srcBytes = *actualFrameSize * outputFormat_.channelCount * srcSampleSize;
    
    if (outputBuffer != nullptr && buffer->GetPcmData() != nullptr) {
        if (outputFormat_.sampleFormat == OH_Audio_SampleFormat::AUDIO_SAMPLE_F32LE) {
            memcpy_s(outputBuffer, outputBytes, 
                    buffer->GetPcmData(), 
                    srcBytes);
        } else {
            AudioSuite::PcmBufferFormat outputFormatInfo;
            outputFormatInfo.sampleRate = outputFormat_.samplingRate;
            outputFormatInfo.channelCount = outputFormat_.channelCount;
            outputFormatInfo.channelLayout = outputFormat_.channelLayout;
            outputFormatInfo.sampleFormat = outputFormat_.sampleFormat;
            
            AudioSuite::AudioSuitePcmBuffer outputBuffer;
            outputBuffer.WrapPcmBuffer(buffer->GetPcmData(), outputFormatInfo, *actualFrameSize);
            
            AudioSuite::AudioSuitePcmBuffer* convertedBuffer = formatConversion_->Process(&outputBuffer, outputFormatInfo);
            
            if (convertedBuffer != nullptr && convertedBuffer->GetFrameLen() > 0) {
                int32_t dstBytes = *actualFrameSize * outputFormat_.channelCount * outputSampleSize;
                memcpy_s(outputBuffer, dstBytes, convertedBuffer->GetPcmData(), dstBytes);
            }
        }
    }
}

} 

extern "C" {

OH_AudioConverter_Result OH_AudioConverter_Create(
    const OH_AudioConverter_Format* inputFormat,
    const OH_AudioConverter_Format* outputFormat,
    OH_AudioConverter** converter)
{
    if (converter == nullptr) {
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }
    
    auto impl = std::make_unique<OH_AudioFormatConverterImpl>();
    OH_AudioConverter_Result ret = impl->Create(inputFormat, outputFormat);
    
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }
    
    *converter = static_cast<OH_AudioConverter*>(impl.release());
    
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OH_AudioConverter_SetInputCallback(
    OH_AudioConverter* converter,
    OH_AudioConverter_RequestDataCallback callback,
    void* userData)
{
    if (converter == nullptr) {
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }
    
    OH_AudioFormatConverterImpl* impl = 
        static_cast<OH_AudioFormatConverterImpl*>(converter);
    return impl->SetRequestDataCallback(callback, userData);
}

OH_AudioConverter_Result OH_AudioConverter_Process(
    OH_AudioConverter* converter,
    void* audioData,
    int32_t outputCapacity,
    int32_t* outputSize)
{
    if (converter == nullptr) {
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }
    
    OH_AudioFormatConverterImpl* impl = 
        static_cast<OH_AudioFormatConverterImpl*>(converter);
    return impl->Process(audioData, outputCapacity, outputSize);
}

void OH_AudioConverter_Destroy(OH_AudioConverter* converter)
{
    if (converter == nullptr) {
        return;
    }
    
    OH_AudioFormatConverterImpl* impl = 
        static_cast<OH_AudioFormatConverterImpl*>(converter);
    impl->Destroy();
    delete impl;
}

}



void OH_AudioFormatConverterImpl::CopyOutputData(
    AudioSuite::AudioSuitePcmBuffer* buffer, 
    void* outputBuffer,
    int32_t maxFrameSize, 
    int32_t* actualFrameSize)
{
    int32_t availableFrames = buffer->GetFrameLen();
    *actualFrameSize = (availableFrames < maxFrameSize) 
                      ? availableFrames : maxFrameSize;
    
    int32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    int32_t outputBytes = *actualFrameSize * outputFormat_.channelCount * outputSampleSize;
    
    int32_t srcSampleSize = sizeof(float);
    int32_t srcBytes = *actualFrameSize * outputFormat_.channelCount * srcSampleSize;
    
    if (outputBuffer != nullptr && buffer->GetPcmData() != nullptr) {
        memcpy_s(outputBuffer, outputBytes, 
                buffer->GetPcmData(), 
                srcBytes);
    }
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::WrapInputData(
    void* audioData, 
    int32_t audioDataSize, 
    bool finished,
    AudioSuite::AudioSuitePcmBuffer& buffer)
{
    if (finished || audioDataSize == 0) {
        return AUDIOCONVERTER_SUCCESS;
    }
    
    AudioSuite::PcmBufferFormat formatInfo;
    formatInfo.sampleRate = inputFormat_.samplingRate;
    formatInfo.channelCount = inputFormat_.channelCount;
    formatInfo.channelLayout = inputFormat_.channelLayout;
    formatInfo.sampleFormat = inputFormat_.sampleFormat;
    
    int32_t inputSampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    int32_t frameCount = audioDataSize / (inputSampleSize * inputFormat_.channelCount);
    
    buffer.ResizePcmBuffer(formatInfo, frameCount);
    
    if (buffer.GetPcmData() != nullptr && audioData != nullptr) {
        memcpy_s(buffer.GetPcmData(), audioDataSize, audioData, audioDataSize);
    }
    
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::WrapInputData(
    void* audioData, 
    int32_t audioDataSize, 
    bool finished,
    AudioSuite::AudioSuitePcmBuffer& buffer)
{
    if (finished || audioDataSize == 0) {
        return AUDIOCONVERTER_SUCCESS;
    }
    
    AudioSuite::PcmBufferFormat formatInfo;
    formatInfo.sampleRate = inputFormat_.samplingRate;
    formatInfo.channelCount = inputFormat_.channelCount;
    formatInfo.channelLayout = inputFormat_.channelLayout;
    formatInfo.sampleFormat = inputFormat_.sampleFormat;
    
    int32_t inputSampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    int32_t frameCount = audioDataSize / (inputSampleSize * inputFormat_.channelCount);
    
    constexpr uint32_t PCM_DATA_DEFAULT_DURATION_20_MS = 20;
    constexpr uint32_t PCM_DATA_DURATION_40_MS = 40;
    constexpr uint32_t SECONDS_TO_MS = 1000;
    
    inline uint32_t GetDurationForRate(AudioSamplingRate rate)
    {
        return (rate == AudioSamplingRate::SAMPLE_RATE_11025) ?
                PCM_DATA_DURATION_40_MS : PCM_DATA_DEFAULT_DURATION_20_MS;
    }
    
    int32_t duration_ms = GetDurationForRate(inputFormat_.samplingRate);
    buffer.ResizePcmBuffer(formatInfo, duration_ms);
    
    if (buffer.GetPcmData() != nullptr && audioData != nullptr) {
        memcpy_s(buffer.GetPcmData(), audioDataSize, audioData, audioDataSize);
    }
    
    return AUDIOCONVERTER_SUCCESS;
}

WrapInputData 函数
OH_AudioConverter_Result OH_AudioFormatConverterImpl::WrapInputData(
    void* audioData, 
    int32_t audioDataSize, 
    bool finished,
    AudioSuite::AudioSuitePcmBuffer& buffer)
{
    if (finished || audioDataSize == 0) {
        return AUDIOCONVERTER_SUCCESS;
    }
    
    AudioSuite::PcmBufferFormat formatInfo;
    formatInfo.sampleRate = inputFormat_.samplingRate;
    formatInfo.channelCount = inputFormat_.channelCount;
    formatInfo.channelLayout = inputFormat_.channelLayout;
    formatInfo.sampleFormat = inputFormat_.sampleFormat;
    
    int32_t inputSampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    int32_t frameCount = audioDataSize / (inputSampleSize * inputFormat_.channelCount);
    
    constexpr uint32_t PCM_DATA_DEFAULT_DURATION_20_MS = 20;
    constexpr uint32_t PCM_DATA_DURATION_40_MS = 40;
    constexpr uint32_t SECONDS_TO_MS = 1000;
    
    inline uint32_t GetDurationForRate(AudioSamplingRate rate)
    {
        return (rate == AudioSamplingRate::SAMPLE_RATE_11025) ?
                PCM_DATA_DURATION_40_MS : PCM_DATA_DEFAULT_DURATION_20_MS;
    }
    
    int32_t duration_ms = GetDurationForRate(inputFormat_.samplingRate);
    buffer.ResizePcmBuffer(formatInfo, duration_ms);
    
    if (buffer.GetPcmData() != nullptr && audioData != nullptr) {
        memcpy_s(buffer.GetPcmData(), audioDataSize, audioData, audioDataSize);
    }
    
    return AUDIOCONVERTER_SUCCESS;
}
DoConvert 函数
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
    outFormatInfo.sampleFormat = outputFormat_.sampleFormat;
    
    AudioSuite::AudioSuitePcmBuffer* outputBuffer = formatConversion_->Process(inputBuffer, outFormatInfo);
    
    return outputBuffer;
}
CopyOutputData 函数
void OH_AudioFormatConverterImpl::CopyOutputData(
    AudioSuite::AudioSuitePcmBuffer* buffer, 
    void* outputBuffer,
    int32_t maxFrameSize, 
    int32_t* actualFrameSize)
{
    int32_t availableFrames = buffer->GetFrameLen();
    *actualFrameSize = (availableFrames < maxFrameSize) 
                      ? availableFrames : maxFrameSize;
    
    int32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    int32_t outputBytes = *actualFrameSize * outputFormat_.channelCount * outputSampleSize;
    
    if (outputBuffer != nullptr && buffer->GetPcmData() != nullptr) {
        memcpy_s(outputBuffer, outputBytes, 
                buffer->GetPcmData(), 
                outputBytes);
    }
}

//-------------------------------------------------------------------------0226
OH_AudioConverter_Result OH_AudioFormatConverterImpl::Process(
    void* audioData,
    int32_t outputCapacity,
    int32_t* outputSize)
{
    if (audioData == nullptr || outputSize == nullptr) {
        AUDIO_ERR_LOG("Process failed: null parameter");
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    if (requestCallback_ == nullptr) {
        AUDIO_ERR_LOG("Process failed: callback not set");
        return AUDIOCONVERTER_ERROR_CALLBACK_NOT_SET;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    *outputSize = 0;
    
    int32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    int32_t outputBytesPerFrame = outputSampleSize * outputFormat_.channelCount;
    int32_t maxOutputFrames = outputCapacity / outputBytesPerFrame;
    
    if (maxOutputFrames == 0) {
        AUDIO_ERR_LOG("Process failed: outputCapacity too small");
        return AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL;
    }
    
    int32_t inputSampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    int32_t inputBytesPerFrame = inputSampleSize * inputFormat_.channelCount;
    
    const void* inputDataPtr = nullptr;
    OH_AudioConverter_InputStatus inputStatus;
    
    int32_t inputSize = requestCallback_(
        callbackUserData_, 
        &inputDataPtr, 
        &inputStatus);
    
    if (inputStatus == AUDIOCONVERTER_INPUT_DATA_FINISHED) {
        inputFinished_ = true;
    }
    
    if (inputStatus == AUDIOCONVERTER_INPUT_NO_AVAILABLE_DATA) {
        *outputSize = 0;
        return AUDIOCONVERTER_SUCCESS;
    }
    
    if (inputSize == 0 && inputStatus != AUDIOCONVERTER_INPUT_DATA_FINISHED) {
        *outputSize = 0;
        return AUDIOCONVERTER_SUCCESS;
    }
    
    if (inputSize > 0 && inputDataPtr != nullptr) {
        cachedInputData_.insert(cachedInputData_.end(),
            static_cast<const uint8_t*>(inputDataPtr),
            static_cast<const uint8_t*>(inputDataPtr) + inputSize);
    }
    
    int32_t cachedSize = static_cast<int32_t>(cachedInputData_.size());
    
    if (cachedSize % inputBytesPerFrame != 0) {
        AUDIO_DEBUG_LOG("Process: cached data not aligned, cachedSize=%d, frameSize=%d",
                      cachedSize, inputBytesPerFrame);
        return AUDIOCONVERTER_SUCCESS;
    }
    
    AudioSuite::AudioSuitePcmBuffer wrappedInput;
    OH_AudioConverter_Result wrapResult = WrapInputData(
        cachedInputData_.data(), 
        cachedSize, 
        inputFinished_, 
        wrappedInput);
    
    if (wrapResult != AUDIOCONVERTER_SUCCESS) {
        AUDIO_ERR_LOG("WrapInputData failed: %{public}d", wrapResult);
        return AUDIOCONVERTER_ERROR_SYSTEM;
    }
    
    AudioSuite::AudioSuitePcmBuffer* convertedBuffer = DoConvert(&wrappedInput);
    if (convertedBuffer == nullptr) {
        AUDIO_ERR_LOG("DoConvert failed: null output");
        return AUDIOCONVERTER_ERROR_SYSTEM;
    }
    
    int32_t outputDataSize = convertedBuffer->GetDataSize();
    
    if (outputDataSize > outputCapacity) {
        AUDIO_ERR_LOG("Process failed: output buffer too small, required=%d, capacity=%d",
                    outputDataSize, outputCapacity);
        return AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL;
    }
    
    int32_t outputFrames = convertedBuffer->GetFrameLen();
    CopyOutputData(convertedBuffer, audioData, outputFrames, &outputFrames);
    
    *outputSize = convertedBuffer->GetDataSize();
    
    cachedInputData_.clear();
    
    AUDIO_DEBUG_LOG("Process: success, outputBytes=%d, outputFrames=%d, inputFinished=%d",
                  *outputSize, outputFrames, inputFinished_);
    
    return AUDIOCONVERTER_SUCCESS;
}

void OH_AudioFormatConverterImpl::Reset()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
    
    inputFinished_ = false;
    cachedInputData_.clear();
    
    AUDIO_INFO_LOG("Reset: success");
}

OH_AudioConverter_Result OH_AudioFormatConverterImpl::Destroy()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
    
    requestCallback_ = nullptr;
    callbackUserData_ = nullptr;
    inputFinished_ = false;
    cachedInputData_.clear();

    AUDIO_INFO_LOG("Destroy: success");
    return AUDIOCONVERTER_SUCCESS;
}