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
#define LOG_TAG "OHAudioSuiteFormatConverter"
#endif

#include "OHAudioSuiteFormatConverter.h"
#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_suite_common.h"
#include <memory>
#include <mutex>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>
#include <thread>
#include "audio_utils.h"
#include "audio_errors.h"
#include "audio_common_log.h"
#include "OHAudioSuiteEngine.h"
#include "audio_suite_capabilities.h"

using OHOS::AudioStandard::OHAudioSuiteEngine;
using OHOS::AudioStandard::OHAudioSuitePipeline;
using OHOS::AudioStandard::OHAudioNode;
using OHOS::AudioStandard::OHAudioSuiteNodeBuilder;
using namespace OHOS::AudioStandard;

static std::atomic<int32_t> g_globalCreateCount(0);
static std::atomic<int32_t> g_globalDestroyCount(0);

constexpr int32_t MAX_SINGLE_CALLBACK_DATA_SIZE = 1024 * 1024;
constexpr int32_t MAX_OUTPUT_DATA_SIZE = 100 * 1024 * 1024;
constexpr int32_t PROCESS_TIMEOUT_MS = 30000;
constexpr int32_t MAX_CONSECUTIVE_EMPTY_DATA = 10;

static std::unordered_map<OH_AudioChannelLayout, AudioChannel> MAP_LAYOUT_TO_CHANNEL = {
    {OH_AudioChannelLayout::CH_LAYOUT_MONO, AudioChannel::MONO},
    {OH_AudioChannelLayout::CH_LAYOUT_STEREO, AudioChannel::STEREO},
    {OH_AudioChannelLayout::CH_LAYOUT_STEREO_DOWNMIX, AudioChannel::STEREO},
    {OH_AudioChannelLayout::CH_LAYOUT_2POINT1, AudioChannel::CHANNEL_3},
    {OH_AudioChannelLayout::CH_LAYOUT_3POINT0, AudioChannel::CHANNEL_3},
    {OH_AudioChannelLayout::CH_LAYOUT_SURROUND, AudioChannel::CHANNEL_3},
    {OH_AudioChannelLayout::CH_LAYOUT_3POINT1, AudioChannel::CHANNEL_4},
    {OH_AudioChannelLayout::CH_LAYOUT_4POINT0, AudioChannel::CHANNEL_4},
    {OH_AudioChannelLayout::CH_LAYOUT_QUAD_SIDE, AudioChannel::CHANNEL_4},
    {OH_AudioChannelLayout::CH_LAYOUT_QUAD, AudioChannel::CHANNEL_4},
    {OH_AudioChannelLayout::CH_LAYOUT_2POINT0POINT2, AudioChannel::CHANNEL_4},
    {OH_AudioChannelLayout::CH_LAYOUT_4POINT1, AudioChannel::CHANNEL_5},
    {OH_AudioChannelLayout::CH_LAYOUT_5POINT0, AudioChannel::CHANNEL_5},
    {OH_AudioChannelLayout::CH_LAYOUT_5POINT0_BACK, AudioChannel::CHANNEL_5},
    {OH_AudioChannelLayout::CH_LAYOUT_2POINT1POINT2, AudioChannel::CHANNEL_5},
    {OH_AudioChannelLayout::CH_LAYOUT_3POINT0POINT2, AudioChannel::CHANNEL_5},
    {OH_AudioChannelLayout::CH_LAYOUT_5POINT1, AudioChannel::CHANNEL_6},
    {OH_AudioChannelLayout::CH_LAYOUT_5POINT1_BACK, AudioChannel::CHANNEL_6},
    {OH_AudioChannelLayout::CH_LAYOUT_6POINT0, AudioChannel::CHANNEL_6},
    {OH_AudioChannelLayout::CH_LAYOUT_HEXAGONAL, AudioChannel::CHANNEL_6},
    {OH_AudioChannelLayout::CH_LAYOUT_3POINT1POINT2, AudioChannel::CHANNEL_6},
    {OH_AudioChannelLayout::CH_LAYOUT_6POINT0_FRONT, AudioChannel::CHANNEL_6},
    {OH_AudioChannelLayout::CH_LAYOUT_6POINT1, AudioChannel::CHANNEL_7},
    {OH_AudioChannelLayout::CH_LAYOUT_6POINT1_BACK, AudioChannel::CHANNEL_7},
    {OH_AudioChannelLayout::CH_LAYOUT_6POINT1_FRONT, AudioChannel::CHANNEL_7},
    {OH_AudioChannelLayout::CH_LAYOUT_7POINT0, AudioChannel::CHANNEL_7},
    {OH_AudioChannelLayout::CH_LAYOUT_7POINT0_FRONT, AudioChannel::CHANNEL_7},
    {OH_AudioChannelLayout::CH_LAYOUT_7POINT1, AudioChannel::CHANNEL_8},
    {OH_AudioChannelLayout::CH_LAYOUT_OCTAGONAL, AudioChannel::CHANNEL_8},
    {OH_AudioChannelLayout::CH_LAYOUT_5POINT1POINT2, AudioChannel::CHANNEL_8},
    {OH_AudioChannelLayout::CH_LAYOUT_7POINT1_WIDE, AudioChannel::CHANNEL_8},
    {OH_AudioChannelLayout::CH_LAYOUT_7POINT1_WIDE_BACK, AudioChannel::CHANNEL_8},
};

static OHAudioConverter *ConvertAudioSuiteConverter(OH_AudioConverter *audioSuiteConverter)
{
    return (OHAudioConverter *)audioSuiteConverter;
}

OHAudioConverter *OHAudioConverter::GetInstance()
{
    static OHAudioConverter converter;
    return &converter;
}

OH_AudioConverter_Result OH_AudioConverter_Create(
    const OH_AudioConverter_Format* inputFormat,
    const OH_AudioConverter_Format* outputFormat,
    OH_AudioConverter** converter)
{
    if (converter == nullptr) {
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    OHAudioConverter *suiteConverter = OHAudioConverter::GetInstance();
    CHECK_AND_RETURN_RET_LOG(suiteConverter != nullptr,
        AUDIOCONVERTER_ERROR_INVALID_PARAM, "Get suiteConverter suiteConverter is nullptr");

    OH_AudioConverter_Result ret = suiteConverter->Create(inputFormat, outputFormat);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }
    *converter = (OH_AudioConverter*)suiteConverter;

    AUDIO_INFO_LOG("OH_AudioConverter_Result OH_AudioConverter_Process110 222222 %{public}p", suiteConverter);

    g_globalCreateCount++;
    AUDIO_DEBUG_LOG("OH_AudioConverter_Create:global create count=%{public}d, instance create count=%{public}d",
        g_globalCreateCount.load(),
        suiteConverter->GetCreateCount());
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
    
    OHAudioConverter *suiteConverter = ConvertAudioSuiteConverter(converter);

    CHECK_AND_RETURN_RET_LOG(suiteConverter != nullptr,
        AUDIOCONVERTER_ERROR_INVALID_PARAM, "SetInputCallback suiteConverter is nullptr");
    if (suiteConverter != OHAudioConverter::GetInstance()) {
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }
    return suiteConverter->SetRequestDataCallback(callback, userData);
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

    AUDIO_INFO_LOG("OH_AudioConverter_Result OH_AudioConverter_Process150");

    OHAudioConverter *suiteConverter = ConvertAudioSuiteConverter(converter);

    CHECK_AND_RETURN_RET_LOG(suiteConverter != nullptr,
        AUDIOCONVERTER_ERROR_INVALID_PARAM, "Process suiteConverter is nullptr");
    if (suiteConverter != OHAudioConverter::GetInstance()) {
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    AUDIO_INFO_LOG("OH_AudioConverter_Result OH_AudioConverter_Process159 111111 %{public}p", suiteConverter);

    return suiteConverter->Process(audioData, outputCapacity, outputSize);
}

void OH_AudioConverter_Destroy(OH_AudioConverter* converter) //定义有修改,返回值从void改为OH_AudioConverter_Result
{
    if (converter == nullptr) {
        return;
    }
    AUDIO_INFO_LOG("void OH_AudioConverter_Destroy123");

    OHAudioConverter *suiteConverter = ConvertAudioSuiteConverter(converter);

    AUDIO_INFO_LOG("void OH_AudioConverter_Destroy127");

    if (suiteConverter != OHAudioConverter::GetInstance() || suiteConverter == nullptr) {
        return;
    }

    AUDIO_INFO_LOG("void OH_AudioConverter_Destroy133");
    
    suiteConverter->Destroy();

    AUDIO_INFO_LOG("void OH_AudioConverter_Destroy137");

    // delete suiteConverter;

    AUDIO_INFO_LOG("void OH_AudioConverter_Destroy141");

    g_globalDestroyCount++;
    AUDIO_DEBUG_LOG("OH_AudioConverter_Destroy:global destroy count=%{public}d, instance destroy count=%{public}d",
        g_globalDestroyCount.load(),
        suiteConverter->GetDestroyCount());
    return;
}

namespace OHOS {
namespace AudioStandard {
using namespace OHOS::AudioStandard::AudioSuite;
using namespace OHOS::AudioStandard;

OHAudioConverter::~OHAudioConverter()
{
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
}

OH_AudioConverter_Result OHAudioConverter::ConvertToPcmFormat(
    const OH_AudioConverter_Format *inputFormat, const OH_AudioConverter_Format *outputFormat)
{
    inputFormat_ = PcmBufferFormat(static_cast<AudioSamplingRate>(inputFormat->samplingRate),
        MAP_LAYOUT_TO_CHANNEL[inputFormat->channelLayout],
        static_cast<AudioChannelLayout>(inputFormat->channelLayout),
        static_cast<AudioSampleFormat>(inputFormat->sampleFormat));

    outputFormat_ = PcmBufferFormat(static_cast<AudioSamplingRate>(outputFormat->samplingRate),
        MAP_LAYOUT_TO_CHANNEL[outputFormat->channelLayout],
        static_cast<AudioChannelLayout>(outputFormat->channelLayout),
        static_cast<AudioSampleFormat>(outputFormat->sampleFormat));

    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::Create(
    const OH_AudioConverter_Format* inputFormat,
    const OH_AudioConverter_Format* outputFormat)
{
    if (inputFormat == nullptr || outputFormat == nullptr) {
        AUDIO_ERR_LOG("Create failed: format is nullptr");
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    ConvertToPcmFormat(inputFormat, outputFormat);

    AUDIO_INFO_LOG("Create: src=[%u %u], dst=[%u %u]",
        inputFormat->samplingRate,
        MAP_LAYOUT_TO_CHANNEL[inputFormat->channelLayout],
        outputFormat->samplingRate,
        MAP_LAYOUT_TO_CHANNEL[outputFormat->channelLayout]);

    formatConversion_ = std::make_unique<AudioSuite::AudioSuiteFormatConversion>();
    if (formatConversion_ == nullptr) {
        AUDIO_ERR_LOG("Create failed: memory alloc failed");
        return AUDIOCONVERTER_ERROR_MEMORY_ALLOC_FAILED;
    }

    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::Destroy()
{
    std::lock_guard<std::mutex> lock(mutex_);

    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::Destroy()219");

    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }

    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::Destroy()226");
    
    requestCallback_ = nullptr;
    callbackUserData_ = nullptr;
    inputFinished_ = false;
    cachedInputData_.clear();

    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::Destroy()233");

    AUDIO_INFO_LOG("Destroy: success");
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::SetRequestDataCallback(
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

OH_AudioConverter_Result OHAudioConverter::ValidateProcessParams(
    void* audioData, int32_t* outputSize)
{
    if (audioData == nullptr || outputSize == nullptr) {
        AUDIO_ERR_LOG("Process failed: null parameter");
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    if (requestCallback_ == nullptr) {
        AUDIO_ERR_LOG("Process failed: callback not set");
        return AUDIOCONVERTER_ERROR_CALLBACK_NOT_SET;
    }

    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::CalculateOutputFormatParams(
    int32_t outputCapacity, int32_t* outputBytesPerFrame, int32_t* maxOutputFrames)
{
    uint32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    *outputBytesPerFrame = outputSampleSize * outputFormat_.channelCount;

    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::CalculateOutputFormatParams310:outputCapacity:%{public}d, *outputBytesPerFrame:%{public}d, outputSampleSize:%{public}d", outputCapacity, *outputBytesPerFrame, outputSampleSize);

    *maxOutputFrames = outputCapacity / *outputBytesPerFrame;

    if (*maxOutputFrames == 0) {
        AUDIO_ERR_LOG("Process failed: outputCapacity too small");
        return AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL;
    }

    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::ValidateFormats(
    int32_t inputBytesPerFrame, int32_t outputBytesPerFrame)
{
    if (inputBytesPerFrame == 0 || inputFormat_.sampleRate == 0) {
        AUDIO_ERR_LOG("Process failed: invalid input format, bytesPerFrame=%{public}d, sampleRate=%{public}d",
                      inputBytesPerFrame, inputFormat_.sampleRate);
        return AUDIOCONVERTER_ERROR_UNSUPPORTED_FORMAT;
    }

    if (outputBytesPerFrame == 0 || outputFormat_.sampleRate == 0) {
        AUDIO_ERR_LOG("Process failed: invalid output format, bytesPerFrame=%{public}d, sampleRate=%{public}d",
                      outputBytesPerFrame, outputFormat_.sampleRate);
        return AUDIOCONVERTER_ERROR_UNSUPPORTED_FORMAT;
    }

    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::ReadAndCacheInputData(bool* shouldStopProcessing)
{
    const void* inputDataPtr = nullptr;
    OH_AudioConverter_InputStatus inputStatus;

    int32_t inputSize = requestCallback_(//回调函数数据大小加限制
        callbackUserData_,
        &inputDataPtr,
        &inputStatus);

    if (inputSize > MAX_SINGLE_CALLBACK_DATA_SIZE) {
        AUDIO_ERR_LOG("Callback data size %{public}d exceeds max %{public}d",
                      inputSize, MAX_SINGLE_CALLBACK_DATA_SIZE);
        *shouldStopProcessing = true;
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    if (inputStatus == AUDIOCONVERTER_INPUT_DATA_FINISHED) {
        inputFinished_ = true;
    }

    if (inputStatus == AUDIOCONVERTER_INPUT_NO_AVAILABLE_DATA) {
        *shouldStopProcessing = true;
        return AUDIOCONVERTER_SUCCESS;
    }

    if (inputSize == 0 && inputStatus != AUDIOCONVERTER_INPUT_DATA_FINISHED) {
        *shouldStopProcessing = true;
        return AUDIOCONVERTER_SUCCESS;
    }

    if (inputSize > 0 && inputDataPtr != nullptr) {
        if (cachedInputData_.size() + inputSize > MAX_SINGLE_CALLBACK_DATA_SIZE) {
            AUDIO_ERR_LOG("Cached data size would exceed max %{public}d",
                          MAX_SINGLE_CALLBACK_DATA_SIZE);
            *shouldStopProcessing = true;
            return AUDIOCONVERTER_ERROR_INVALID_PARAM;
        }
        cachedInputData_.insert(cachedInputData_.end(),
            static_cast<const uint8_t*>(inputDataPtr),
            static_cast<const uint8_t*>(inputDataPtr) + inputSize);
    }

    *shouldStopProcessing = false;
    return AUDIOCONVERTER_SUCCESS;
}

bool OHAudioConverter::CheckProcessTimeout()
{
    auto currentTime = std::chrono::steady_clock::now();
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        currentTime - processStartTime_).count();

    if (elapsedMs > PROCESS_TIMEOUT_MS) {
        AUDIO_ERR_LOG("Process timeout after %{public}lld ms", elapsedMs);
        return true;
    }
    return false;
}

OH_AudioConverter_Result OHAudioConverter::CalculateMinBytesForIntMsInternal(uint32_t inputBytesPerFrame,
    int32_t *minBytesForIntMs, int32_t *alignedCachedSize, bool *shouldStopProcessing, uint32_t outputCapacity)
{
    int32_t cachedSize = static_cast<int32_t>(cachedInputData_.size());

    uint64_t inputBytesPerSec = static_cast<uint64_t>(inputFormat_.sampleRate) * inputBytesPerFrame;

    int64_t gcd =
        std::gcd(static_cast<int64_t>(inputFormat_.sampleRate), static_cast<int64_t>(outputFormat_.sampleRate));
    uint64_t gcdSecond = static_cast<uint64_t>(std::gcd(gcd, SECONDS_TO_MS));
    uint32_t minTimeMs = static_cast<uint32_t>(SECONDS_TO_MS / gcdSecond);
    *minBytesForIntMs = static_cast<int32_t>(inputBytesPerSec * minTimeMs / SECONDS_TO_MS);

    AUDIO_ERR_LOG("OHAudioConverter::Process532 %{public}d, %{public}d", minTimeMs, *minBytesForIntMs);

    *alignedCachedSize = (cachedSize / *minBytesForIntMs) * *minBytesForIntMs;

    AUDIO_ERR_LOG("OHAudioConverter::Process536 %{public}d %{public}d", *alignedCachedSize, cachedSize);

    if (*alignedCachedSize == 0) {
        AUDIO_ERR_LOG("OHAudioConverter::Process540 %{public}d, %{public}d", inputFinished_, cachedSize);

        if (inputFinished_ && cachedSize > 0) {
            AUDIO_ERR_LOG("OHAudioConverter::Process544 %{public}d, %{public}d", inputFinished_, cachedSize);

            int32_t paddingSize = *minBytesForIntMs - cachedSize;
            cachedInputData_.insert(cachedInputData_.end(), paddingSize, 0);
            *alignedCachedSize = *minBytesForIntMs;
            AUDIO_DEBUG_LOG("Process: padding %{public}d bytes for final data to meet int ms", paddingSize);
            *shouldStopProcessing = false;
        } else {
            AUDIO_ERR_LOG("OHAudioConverter::Process552");
            AUDIO_DEBUG_LOG("Process: waiting for more data, cachedSize=%{public}d, minBytesForIntMs=%{public}d",
                cachedSize,
                *minBytesForIntMs);
            *shouldStopProcessing = true;
            return AUDIOCONVERTER_SUCCESS;
        }
    }

    AUDIO_ERR_LOG("OHAudioConverter::Process550");

    uint32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    uint32_t outputBytesPerFrame = outputSampleSize * outputFormat_.channelCount;
    if (minTimeMs * (outputFormat_.sampleRate / SECONDS_TO_MS) * outputBytesPerFrame > outputCapacity) {
        AUDIO_ERR_LOG("Process failed: output capacity too small, required=%{public}d bytes, capacity=%{public}d bytes",
                      minTimeMs * (outputFormat_.sampleRate / SECONDS_TO_MS) * outputBytesPerFrame, outputCapacity);
        // return AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL;
    }

    *shouldStopProcessing = false;
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::CalculateProcessableBytesInternal(
    const ProcessableBytesCalculationParams& params, uint32_t* alignedProcessableBytes, bool* shouldStopProcessing)
{
    double sampleRateRatio = static_cast<double>(inputFormat_.sampleRate) /
                            static_cast<double>(outputFormat_.sampleRate);
    int32_t estimatedInputFrames = static_cast<int32_t>(params.maxOutputFrames * sampleRateRatio);

    AUDIO_ERR_LOG("OHAudioConverter::Process557%{public}d", estimatedInputFrames);

    int32_t maxProcessableBytes = std::min(params.alignedCachedSize,
        static_cast<int32_t>(estimatedInputFrames * params.inputBytesPerFrame));
    
    bool is11025SampleRate = (inputFormat_.sampleRate == SAMPLE_RATE_11025 ||
                               outputFormat_.sampleRate == SAMPLE_RATE_11025);
    
    if (!is11025SampleRate) {
        int32_t maxFramesFor20ms = (inputFormat_.sampleRate * 20) / 1000;
        int32_t maxBytesFor20ms = maxFramesFor20ms * params.inputBytesPerFrame;
        maxProcessableBytes = std::min(maxProcessableBytes, maxBytesFor20ms);
    }

    AUDIO_ERR_LOG("OHAudioConverter::Process562%{public}d", maxProcessableBytes);

    if (is11025SampleRate) {
        if (maxProcessableBytes >= params.minBytesForIntMs) {
            *alignedProcessableBytes = params.minBytesForIntMs;
        } else {
            *alignedProcessableBytes = 0;
        }
    } else {
        *alignedProcessableBytes = (maxProcessableBytes / params.minBytesForIntMs) *
                                    params.minBytesForIntMs;
    }

    if (*alignedProcessableBytes == 0) {
        AUDIO_DEBUG_LOG(
            "Process: output capacity too small, maxProcessableBytes=%{public}d, minBytesForIntMs=%{public}d",
            maxProcessableBytes,
            params.minBytesForIntMs);
        *shouldStopProcessing = true;
        return AUDIOCONVERTER_SUCCESS;
    }

    AUDIO_ERR_LOG("OHAudioConverter::Process574%{public}d", *alignedProcessableBytes);
    *shouldStopProcessing = false;
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::WrapAndConvertInputData(
    int32_t processableSize, AudioSuite::AudioSuitePcmBuffer* outConvertedBuffer)
{
    AudioSuite::AudioSuitePcmBuffer wrappedInput;
    OH_AudioConverter_Result wrapResult = WrapInputData(
        cachedInputData_.data(),
        processableSize,
        inputFinished_,
        wrappedInput);
    if (wrapResult != AUDIOCONVERTER_SUCCESS) {
        AUDIO_ERR_LOG("WrapInputData failed: %{public}d", wrapResult);
        return AUDIOCONVERTER_ERROR_SYSTEM;
    }

    AUDIO_ERR_LOG("OHAudioConverter::Process604");

    AudioSuite::AudioSuitePcmBuffer* tempBuffer = DoConvert(&wrappedInput);
    if (tempBuffer == nullptr) {
        AUDIO_ERR_LOG("DoConvert failed: null output");
        return AUDIOCONVERTER_ERROR_SYSTEM;
    }
    *outConvertedBuffer = *tempBuffer;

    AUDIO_ERR_LOG("OHAudioConverter::Process612");
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::ValidateAndCopyOutputData(
    const OutputCopyParams& params, AudioSuite::AudioSuitePcmBuffer* convertedBuffer)
{
    uint32_t outputDataSize = convertedBuffer->GetDataSize();
    if (outputDataSize > params.outputCapacity) {
        AUDIO_ERR_LOG("Process failed: output buffer too small, required=%{public}d, capacity=%{public}d",
            outputDataSize,
            params.outputCapacity);
        return AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL;
    }

    AUDIO_ERR_LOG("OHAudioConverter::Process622");

    uint32_t outputFrames = convertedBuffer->GetFrameLen();
    CopyOutputData(convertedBuffer, params.audioData, outputFrames, &outputFrames);

    *params.outputSize = convertedBuffer->GetDataSize();

    AUDIO_ERR_LOG("OHAudioConverter::Process629");

    cachedInputData_.erase(cachedInputData_.begin(),
                           cachedInputData_.begin() + params.processableSize);

    AUDIO_ERR_LOG("OHAudioConverter::Process634");

    AUDIO_ERR_LOG("Process: success, processed=%{public}d frames, outputBytes=%{public}d, remaining=%{public}zu bytes",
                  params.framesToProcess, *params.outputSize, cachedInputData_.size());

    AUDIO_ERR_LOG("OHAudioConverter::Process639");
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::CheckAndProcessInputData(
    const InputProcessParams& params, int32_t* minBytesForIntMs, int32_t* alignedCachedSize,
    uint32_t* alignedProcessableBytes, bool* shouldStopProcessing)
{
    OH_AudioConverter_Result ret = ReadAndCacheInputData(shouldStopProcessing);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }
    if (*shouldStopProcessing) {
        return AUDIOCONVERTER_SUCCESS;
    }

    ret = CalculateMinBytesForIntMsInternal(
        params.inputBytesPerFrame, minBytesForIntMs, alignedCachedSize, shouldStopProcessing, params.outputCapacity);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }
    if (*shouldStopProcessing) {
        return AUDIOCONVERTER_SUCCESS;
    }

    ProcessableBytesCalculationParams processableParams = {
        params.inputBytesPerFrame, params.maxOutputFrames,
        params.outputBytesPerFrame, *minBytesForIntMs, *alignedCachedSize
    };
    ret = CalculateProcessableBytesInternal(processableParams, alignedProcessableBytes, shouldStopProcessing);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }
    if (*shouldStopProcessing) {
        return AUDIOCONVERTER_SUCCESS;
    }

    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::ProcessSingleIteration(
    void* audioData, int32_t outputCapacity, int32_t* totalOutputSize,
    int32_t inputBytesPerFrame, int32_t outputBytesPerFrame, int32_t maxOutputFrames)
{
    bool shouldStopProcessing = false;
    int32_t minBytesForIntMs = 0;
    int32_t alignedCachedSize = 0;
    uint32_t alignedProcessableBytes = 0;

    InputProcessParams inputParams = {
        inputBytesPerFrame, maxOutputFrames, outputBytesPerFrame, outputCapacity};

    OH_AudioConverter_Result ret = CheckAndProcessInputData(
        inputParams, &minBytesForIntMs, &alignedCachedSize,
        &alignedProcessableBytes, &shouldStopProcessing);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }

    if (shouldStopProcessing) {
        if (inputFinished_ && cachedInputData_.empty()) {
            return AUDIOCONVERTER_SUCCESS;
        }
        consecutiveEmptyDataCount_++;
        if (consecutiveEmptyDataCount_ > MAX_CONSECUTIVE_EMPTY_DATA) {
            AUDIO_ERR_LOG("Too many consecutive empty data: %{public}d", consecutiveEmptyDataCount_);
            return AUDIOCONVERTER_ERROR_INVALID_PARAM;
        }
        return AUDIOCONVERTER_SUCCESS;
    }

    consecutiveEmptyDataCount_ = 0;

    return ProcessAndCopyOutputData(alignedProcessableBytes, inputBytesPerFrame,
                                     audioData, outputCapacity, totalOutputSize);
}

OH_AudioConverter_Result OHAudioConverter::ProcessAndCopyOutputData(
    int32_t alignedProcessableBytes, int32_t inputBytesPerFrame,
    void* audioData, int32_t outputCapacity, int32_t* totalOutputSize)
{
    uint32_t processableSize = alignedProcessableBytes;
    uint32_t framesToProcess = processableSize / inputBytesPerFrame;

    AudioSuite::AudioSuitePcmBuffer convertedBuffer;
    OH_AudioConverter_Result ret = WrapAndConvertInputData(processableSize, &convertedBuffer);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }

    int32_t outputDataSize = convertedBuffer.GetDataSize();
    if (*totalOutputSize + outputDataSize > outputCapacity) {
        AUDIO_ERR_LOG("Output buffer overflow, required=%{public}d, capacity=%{public}d",
                      *totalOutputSize + outputDataSize, outputCapacity);
        return AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL;
    }

    if (*totalOutputSize + outputDataSize > MAX_OUTPUT_DATA_SIZE) {
        AUDIO_ERR_LOG("Output data size exceeds max %{public}d", MAX_OUTPUT_DATA_SIZE);
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    uint32_t outputFrames = convertedBuffer.GetFrameLen();
    CopyOutputData(&convertedBuffer,
                  static_cast<uint8_t*>(audioData) + *totalOutputSize,
                  outputFrames, &outputFrames);

    *totalOutputSize += outputDataSize;
    cachedInputData_.erase(cachedInputData_.begin(),
                           cachedInputData_.begin() + processableSize);

    AUDIO_ERR_LOG("OHAudioConverter::Process634");

    AUDIO_ERR_LOG("Process: success, processed=%{public}d frames, outputBytes=%{public}d, remaining=%{public}zu bytes",
                  framesToProcess, *totalOutputSize, cachedInputData_.size());
    return AUDIOCONVERTER_SUCCESS;
}

OH_AudioConverter_Result OHAudioConverter::ProcessConversion(
    void* audioData, int32_t outputCapacity, int32_t* outputSize,
    int32_t outputBytesPerFrame, int32_t maxOutputFrames)
{
    uint32_t inputSampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    uint32_t inputBytesPerFrame = inputSampleSize * inputFormat_.channelCount;

    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::ProcessConversion575");
    OH_AudioConverter_Result ret = ValidateFormats(inputBytesPerFrame, outputBytesPerFrame);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }

    bool shouldStopProcessing = false;
    int32_t minBytesForIntMs = 0;
    int32_t alignedCachedSize = 0;
    uint32_t alignedProcessableBytes = 0;
    InputProcessParams inputParams = {inputBytesPerFrame, maxOutputFrames, outputBytesPerFrame, outputCapacity};
    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::ProcessConversion586");
    ret = CheckAndProcessInputData(
        inputParams, &minBytesForIntMs, &alignedCachedSize, &alignedProcessableBytes, &shouldStopProcessing);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }
    if (shouldStopProcessing) {
        *outputSize = 0;
        return AUDIOCONVERTER_SUCCESS;
    }

    uint32_t framesToProcess = alignedProcessableBytes / inputBytesPerFrame;
    uint32_t processableSize = alignedProcessableBytes;

    AUDIO_ERR_LOG("OHAudioConverter::Process580%{public}d", processableSize);

    AudioSuite::AudioSuitePcmBuffer convertedBuffer;
    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::ProcessConversion603");
    ret = WrapAndConvertInputData(processableSize, &convertedBuffer);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }

    OutputCopyParams outputParams = {
        audioData, outputCapacity, outputSize, processableSize, framesToProcess};
    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::ProcessConversion611");
    ret = ValidateAndCopyOutputData(outputParams, &convertedBuffer);

    return ret;
}

OH_AudioConverter_Result OHAudioConverter::Process(
    void* audioData,
    int32_t outputCapacity,
    int32_t* outputSize)
{
    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::Process618");

    OH_AudioConverter_Result ret = ValidateProcessParams(audioData, outputSize);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    *outputSize = 0;

    int32_t outputBytesPerFrame = 0;
    int32_t maxOutputFrames = 0;
    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::Process630");
    ret = CalculateOutputFormatParams(outputCapacity, &outputBytesPerFrame, &maxOutputFrames);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }

    AUDIO_INFO_LOG("OH_AudioConverter_Result OHAudioConverter::Process636");
    int32_t inputSampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    int32_t inputBytesPerFrame = inputSampleSize * inputFormat_.channelCount;

    ret = ValidateFormats(inputBytesPerFrame, outputBytesPerFrame);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return ret;
    }

    processStartTime_ = std::chrono::steady_clock::now();
    int32_t totalOutputSize = 0;
    consecutiveEmptyDataCount_ = 0;

    while (true) {
        if (CheckProcessTimeout()) {
            return AUDIOCONVERTER_ERROR_SYSTEM;
        }

        ret = ProcessSingleIteration(audioData, outputCapacity, &totalOutputSize,
                                     inputBytesPerFrame, outputBytesPerFrame, maxOutputFrames);
        if (ret != AUDIOCONVERTER_SUCCESS) {
            return ret;
        }

        if (inputFinished_ && cachedInputData_.empty()) {
            break;
        }
    }

    *outputSize = totalOutputSize;
    return AUDIOCONVERTER_SUCCESS;
}

void OHAudioConverter::Reset()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (formatConversion_ != nullptr) {
        formatConversion_->Reset();
    }
    
    inputFinished_ = false;
    cachedInputData_.clear();
    consecutiveEmptyDataCount_ = 0;
    
    AUDIO_INFO_LOG("Reset: success");
}

OH_AudioConverter_Result OHAudioConverter::WrapInputData(
    void* audioData,
    uint32_t audioDataSize,
    bool finished,
    AudioSuite::AudioSuitePcmBuffer& buffer)
{
    if (finished && audioDataSize == 0) {
        return AUDIOCONVERTER_SUCCESS;
    }
    
    AudioSuite::PcmBufferFormat formatInfo;
    formatInfo.sampleRate = inputFormat_.sampleRate;
    formatInfo.channelCount = inputFormat_.channelCount;
    formatInfo.channelLayout = inputFormat_.channelLayout;
    formatInfo.sampleFormat = inputFormat_.sampleFormat;
    
    uint32_t sampleSize = AudioSuiteUtil::GetSampleSize(inputFormat_.sampleFormat);
    uint32_t bytesPerFrame = inputFormat_.channelCount * sampleSize;
    
    if (bytesPerFrame == 0 || inputFormat_.sampleRate == 0) {
        AUDIO_ERR_LOG("WrapInputData failed: invalid format, bytesPerFrame=%{public}d, sampleRate=%{public}d",
                      bytesPerFrame, inputFormat_.sampleRate);
        return AUDIOCONVERTER_ERROR_INVALID_PARAM;
    }

    int32_t dataDurationMs = static_cast<int32_t>(std::round(
        static_cast<double>(audioDataSize) * 1000.0 / (static_cast<double>(inputFormat_.sampleRate) * bytesPerFrame)));
    int32_t result = buffer.ResizePcmBuffer(formatInfo, dataDurationMs);
    CHECK_AND_RETURN_RET_LOG(result == 0, AUDIOCONVERTER_ERROR_MEMORY_ALLOC_FAILED, "Memory allocation failed.");

    AUDIO_ERR_LOG("OHAudioConverter::WrapInputData651 %{public}d, %{public}d", dataDurationMs, audioDataSize);
    
    if (buffer.GetPcmData() != nullptr && audioData != nullptr) {
        uint32_t bufferSize = buffer.GetDataSize();
        CHECK_AND_RETURN_RET_LOG(
            bufferSize >= audioDataSize, AUDIOCONVERTER_ERROR_SYSTEM, "memcpy_s Insufficient target buffer size");
        errno_t ret = memcpy_s(buffer.GetPcmData(), bufferSize, audioData, audioDataSize);
        CHECK_AND_RETURN_RET_LOG(ret == 0, AUDIOCONVERTER_ERROR_SYSTEM, "memcpy_s Execution failed");
    }
    
    return AUDIOCONVERTER_SUCCESS;
}

AudioSuite::AudioSuitePcmBuffer* OHAudioConverter::DoConvert(
    AudioSuite::AudioSuitePcmBuffer* inputBuffer)
{
    CHECK_AND_RETURN_RET_LOG(formatConversion_ != nullptr, nullptr, "DoConvert failed: formatConversion is null");
    
    AudioSuite::PcmBufferFormat outFormatInfo;
    outFormatInfo.sampleRate = outputFormat_.sampleRate;
    outFormatInfo.channelCount = outputFormat_.channelCount;
    outFormatInfo.channelLayout = outputFormat_.channelLayout;
    outFormatInfo.sampleFormat = outputFormat_.sampleFormat;
    
    AudioSuite::AudioSuitePcmBuffer* outputBuffer = formatConversion_->Process(inputBuffer, outFormatInfo);
    
    return outputBuffer;
}

void OHAudioConverter::CopyOutputData(
    AudioSuite::AudioSuitePcmBuffer* buffer,
    void* outputBuffer,
    uint32_t maxFrameSize,
    uint32_t* actualFrameSize)
{
    uint32_t availableFrames = buffer->GetFrameLen();
    *actualFrameSize = (availableFrames < maxFrameSize)
                      ? availableFrames : maxFrameSize;
    
    uint32_t outputSampleSize = AudioSuiteUtil::GetSampleSize(outputFormat_.sampleFormat);
    uint32_t outputBytes = *actualFrameSize * outputFormat_.channelCount * outputSampleSize;

    if (outputBuffer != nullptr && buffer->GetPcmData() != nullptr) {
        int32_t ret = memcpy_s(outputBuffer, outputBytes, buffer->GetPcmData(), outputBytes);
        if (ret != 0) {
            return;
        }
    }
}
}
}