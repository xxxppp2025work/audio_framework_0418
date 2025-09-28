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
#define LOG_TAG "AudioSuiteOutputNode"
#endif

constexpr int REASAMPLE_QUAILTY = 5;
constexpr int FRAME_TIME = 20;
constexpr int CONVERSION = 1000;

#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_suite_input_node.h"
#include "audio_suite_output_node.h"
#include "audio_suite_info.h"
#include "audio_suite_node.h"
#include "audio_suite_pcm_buffer.h"
#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

AudioOutputNode::AudioOutputNode(AudioFormat format) : 
//  format_(format), 
    AudioNode(AudioNodeType::NODE_TYPE_OUTPUT, format),
    rate_(SAMPLE_RATE_192000),
    channelOutput_(rate_, STEREO, CH_LAYOUT_STEREO),
    rateOutput_(rate_, STEREO, CH_LAYOUT_STEREO),
{
    AUDIO_INFO_LOG("AudioOutputNode nodeId is %{public}u, nodeType is %{public}d",
        GetAudioNodeInfo().nodeId, GetAudioNodeInfo().nodeType);
    format_ = {{CH_LAYOUT_STEREO, 2}, SAMPLE_S16LE, SAMPLE_RATE_44100, ENCODING_TYPE_RAM};
}

AudioOutputNode::~AudioOutputNode()
{
    AUDIO_INFO_LOG("AudioOutputNode NodeId: %{public}u.", GetAudioNodeId());
}

int32_t AudioOutputNode::Connect(const std::shared_ptr<AudioNode> &preNode,
    AudioNodePortType type)
{
    if (preNode == nullptr) {
        AUDIO_ERR_LOG("AudioNode is nullptr.");
        return ERROR;
    }
    inputStream_.Connect(preNode->GetSharedInstance(), preNode->GetOutputPort(type).get());
    return SUCCESS;
}

int32_t AudioOutputNode::DisConnect(const std::shared_ptr<AudioNode> &preNode)
{
    inputStream_.DisConnect(preNode);
    return SUCCESS;
}

int32_t AudioOutputNode::InstallTap(AudioNodePortType portType, std::shared_ptr<SuiteNodeReadTapDataCallback> callback)
{
    AUDIO_INFO_LOG("AudioOutputNode NodeId: %{public}u not support InstallTap opt.", GetAudioNodeId());
    return ERROR;
}

int32_t AudioOutputNode::RemoveTap(AudioNodePortType portType)
{
    AUDIO_INFO_LOG("AudioOutputNode NodeId: %{public}u not support RemoveTap opt.", GetAudioNodeId());
    return ERROR;
}


int32_t AudioOutputNode::DeInit()
{
    inputStream_.deInit();
    return SUCCESS;
}

int32_t AudioOutputNode::Flush()
{
    /* Not implemented yet */
    cacheBuffer_.clear();
    SetAudioNodeDataFinishedFlag(false);
    return SUCCESS;
}

int32_t AudioOutputNode::DoProcess()
{
    AUDIO_INFO_LOG("AudioOutputNode Get data from pre");
    std::vector<AudioSuitePcmBuffer *> &outputVec = inputStream_.ReadPreOutputData();
    if (!outputVec.empty() && outputVec[0] != nullptr) {
        AUDIO_INFO_LOG("AudioOutputNode Get data from pre frameLen:%{public}u,finished:%{public}d",
            outputVec[0]->GetFrameLen(), outputVec[0]->GetIsFinished());
        return SUCCESS;
    };
    AUDIO_INFO_LOG("AudioOutputNode Get data from pre error empty");
    return ERROR;
}

int32_t AudioOutputNode::SetCacheBuffer(std::vector<uint8_t> cacheBuffer)
{
    cacheBuffer_ = cacheBuffer;
    return 0;
}

std::vector<uint8_t> AudioOutputNode::GetCacheBuffer()
{
    return cacheBuffer_;
}

uint8_t* AudioOutputNode::GetProcessedAudioData(size_t &bytes)
{
    const std::vector<AudioSuitePcmBuffer*>& vec = inputStream_.getInputData();

    if (vec.empty()) {
        SetAudioNodeDataFinishedFlag(false);
        AUDIO_ERR_LOG("inputStream is empty");
        return nullptr;
    }

    AudioSuitePcmBuffer *buffer = vec[0];
    if (buffer == nullptr) {
        AUDIO_ERR_LOG("buffer is nullptr.");
        return nullptr;
    }

    float *floatData = buffer->GetPcmDataBuffer();
    size_t frameLen = buffer->GetFrameLen();
    bytes = frameLen * sizeof(float);
    SetAudioNodeDataFinishedFlag(buffer->GetIsFinished());
    AUDIO_INFO_LOG("PCM data frameLen=%{public}zu, bytes=%{public}zu, FinishedFlag: %{public}d",
        frameLen, bytes, GetAudioNodeDataFinishedFlag());

    if (floatData == nullptr || frameLen == 0 || bytes == 0) {
        SetAudioNodeDataFinishedFlag(false);
        return nullptr;
    }

    return reinterpret_cast<uint8_t*>(floatData);
}

uint8_t* AudioOutputNode::PreProcessedAudioData(AudioSuitePcmBuffer *buffer)
{
    bool needRateFlag = (buffer->GetSampleRate() != format_.rate) ? true : false;
    bool needChannelFlag = (buffer->GetChannelCount() != format_.audioChannelInfo.numChannels) ? true : false;
    bool needFormatFlag = (SAMPLE_F32LE != format_.format) ? true : false;

    CHECK_AND_RETURN_RET_LOG(outputFormatConvert(buffer),
            nullptr, "outputFormatConvert failed.");

    uint32_t dataBufferByteSize = frameLen_ * GetBitPerSampleFromAudioFormat(static_cast<AudioSampleFormat>(format_.format)) / 8;
    std::vector<uint8_t>formatDataBuffer(dataBufferByteSize);

    float *outputData = nullptr;

    if (needFormatFlag) {
        if (needChannelFlag) {
            ConvertFromFloat(format_.format, frameLen_, channelOutput_.GetPcmDataBuffer(),
                    static_cast<void *>(formatDataBuffer.data()));
        }else if (needRateFlag) {
            ConvertFromFloat(format_.format, frameLen_, rateOutput_.GetPcmDataBuffer(),
                    static_cast<void *>(formatDataBuffer.data()));
        } else {
            ConvertFromFloat(format_.format, frameLen_, buffer.GetPcmDataBuffer(),
                    static_cast<void *>(formatDataBuffer.data()));
        }
        outputData = reinterpret_cast<float*>(formatDataBuffer.data());
    } else {
        if (needChannelFlag) {
            outputData = channelOutput_.GetPcmDataBuffer();
        } else if (needRateFlag) {
            outputData = rateOutput_.GetPcmDataBuffer();
        } else {
            outputData = buffer.GetPcmDataBuffer();
        }
    }

    return reinterpret_cast<uint8_t*>(outputData);
    
}

int32_t AudioOutputNode::CopyDataFromCache(uint8_t *audioData,
    int32_t frameSize, int32_t &audioDataOffset, bool *finished)
{
    if (cacheBuffer_.size() > static_cast<size_t>(frameSize)) {
        memcpy_s(audioData, frameSize, cacheBuffer_.data(), frameSize);
        cacheBuffer_.erase(cacheBuffer_.begin(), cacheBuffer_.begin() + frameSize);
        audioDataOffset = frameSize;
        *finished = false;
        AUDIO_INFO_LOG("Copying %{public}d bytes from cache, remaining: %{public}zu", frameSize, cacheBuffer_.size());
        return SUCCESS;
    } else if (cacheBuffer_.size() == static_cast<size_t>(frameSize)) {
        memcpy_s(audioData, frameSize, cacheBuffer_.data(), frameSize);
        cacheBuffer_.clear();
        audioDataOffset = frameSize;
        *finished = GetAudioNodeDataFinishedFlag();
        AUDIO_INFO_LOG("Copied exact %{public}d bytes from cache,finished is %{public}d, cache cleared",
            frameSize, *finished);
        return SUCCESS;
    } else {
        size_t cachedSize = cacheBuffer_.size();
        memcpy_s(audioData, frameSize, cacheBuffer_.data(), cachedSize);
        AUDIO_INFO_LOG("Partially copied %{public}zu bytes from cache.", cacheBuffer_.size());
        audioDataOffset = static_cast<int32_t>(cachedSize);
        cacheBuffer_.clear();
        return SUCCESS;
    }
    AUDIO_ERR_LOG("cache data error.");
    return ERROR;
}

int32_t AudioOutputNode::FillRemainingAudioData(
    uint8_t *audioData, int32_t remainingBytes, int32_t *writeDataSize, bool *finished, int32_t frameSize)
{
    if (GetAudioNodeDataFinishedFlag() == true) {
        *finished = true;
        AUDIO_INFO_LOG("All cacheBuffer copy %{public}d bytes to audioData.", *writeDataSize);
        return SUCCESS;
    }
    size_t totalWritten = 0;
    size_t bytesSize = 0;
    while (totalWritten < static_cast<size_t>(remainingBytes)) {
        if (DoProcess() == ERROR) {
            AUDIO_ERR_LOG("Failed to process audio data");
            return ERROR;
        }
        size_t bytes = 0;
        uint8_t* byteData = GetProcessedAudioData(bytes);
        if (bytes == 0 || byteData == nullptr) {
            AUDIO_ERR_LOG("Null or empty processedData");
            return ERROR;
        }

        size_t copySize = std::min(static_cast<size_t>(remainingBytes - totalWritten), bytes);
        memcpy_s(audioData + totalWritten, remainingBytes - totalWritten, byteData, copySize);
        *writeDataSize += copySize;
        totalWritten += copySize;
        bytesSize += bytes;

        if (totalWritten == static_cast<size_t>(remainingBytes)) {
            cacheBuffer_.clear();
            if (bytesSize > static_cast<size_t>(remainingBytes)) {
                cacheBuffer_.assign(byteData + copySize, byteData + bytes);
                *finished = false;
                AUDIO_INFO_LOG("Copying %{public}d bytes to audioData success,"
                    " remain cacheBuffer size: %{public}zu DDDDDD", frameSize, cacheBuffer_.size());
                return SUCCESS;
            }
            if (bytesSize <= static_cast<size_t>(remainingBytes)) {
                *finished = GetAudioNodeDataFinishedFlag();
                AUDIO_INFO_LOG("Copying %{public}d remainingBytes to audioData success, cacheBuffer clear,"
                    " finished: %{public}d EEEEEEE", frameSize, *finished);
                return SUCCESS;
            }
        }

        if (GetAudioNodeDataFinishedFlag()) {
            break;
        }
    }
    *finished = GetAudioNodeDataFinishedFlag();
    AUDIO_INFO_LOG("Copydata finished is %{public}d with %{public}d bytes written FFFFFFFF", *writeDataSize, *finished);
    return SUCCESS;
}

int32_t AudioOutputNode::DoProcess(uint8_t *audioData, int32_t frameSize, int32_t *writeDataSize, bool *finished)
{
    if (finished == nullptr || audioData == nullptr || writeDataSize == nullptr) {
        AUDIO_ERR_LOG("Parameter is nullptr.");
        return ERROR;
    }
    *writeDataSize = 0;
    *finished = false;
    if (GetAudioNodeDataFinishedFlag() && cacheBuffer_.empty()) {
        AUDIO_INFO_LOG("AudioOutputNode finished completed.");
        *finished = true;
        return ERROR;
    }

    int32_t audioDataOffset = 0;
    if (!cacheBuffer_.empty()) {
        if (CopyDataFromCache(audioData, frameSize, audioDataOffset, finished) != SUCCESS) {
            return ERROR;
        }
        *writeDataSize = audioDataOffset;
        if (audioDataOffset == frameSize) {
            AUDIO_INFO_LOG("Copying finished.");
            return SUCCESS;
        }
    }

    int32_t remainingBytes = frameSize - audioDataOffset;
    audioData = audioData + audioDataOffset;
    if (remainingBytes > 0) {
        AUDIO_INFO_LOG("RemainFrameSize: %{public}d, audioDataOffset: %{public}d", remainingBytes, audioDataOffset);
        return FillRemainingAudioData(
            audioData,
            remainingBytes,
            writeDataSize,
            finished,
            frameSize);
    }
    AUDIO_ERR_LOG("write error");
    return ERROR;
}

AudioSuitePcmBuffer *outputFormatConvert(AudioSuitePcmBuffer *input)
{
    AUDIO_INFO_LOG("Channel: %{public}d, SampleRate: %{public}d",
        input->GetChannelCount(), input->GetSampleRate());

    if (input->GetSampleRate() != format_.rate) {
        CHECK_AND_RETURN_RET_LOG(preRateProcess(input, format_.rate, input->GetChannelCount()),
            nullptr, "preRateProcess failed.");

        if (input->GetChannelCount() != format_.audioChannelInfo.numChannels) {
            CHECK_AND_RETURN_RET_LOG(preChannelProcess(&rateOutput_, rateOutput_.GetSampleRate(),
                format_.audioChannelInfo.numChannels), nullptr, "preRateProcess failed.");
            return &channelOutput_;
        }
        return &rateOutput_;
    }

    if (input->GetChannelCount() != format_.audioChannelInfo.numChannels) {
        CHECK_AND_RETURN_RET_LOG(preChannelProcess(input, input->GetSampleRate(),
            format_.audioChannelInfo.numChannels), nullptr, "preRateProcess failed.");
        return &channelOutput_;
    }

    return input;

}

AudioSuitePcmBuffer *AudioSuiteOutputNode::preRateProcess(AudioSuitePcmBuffer *input,
    uint32_t sampleRate, uint32_t channelCount)
{
    int ret;
    if (sampleRate != rate_sampleRate_ || channelCount != rate_channelCount_) {
        AUDIO_INFO_LOG("rate Rate: %{public}d Rate_: %{public}d channel: %{public}d channel_: %{public}d",
            sampleRate, rate_sampleRate_, channelCount, rate_channelCount_);
        rate_sampleRate_ = sampleRate;
        rate_channelCount_ = channelCount;
        rateOutput_.ResizePcmBuffer(sampleRate, channelCount);
    }

    ret = SetUpResample(input->GetSampleRate(), sampleRate, input->GetChannelCount(), REASAMPLE_QUAILTY);
        CHECK_AND_RETURN_RET_LOG(ret == RESAMPLER_ERR_SUCCESS, nullptr,
            "setup resample failed with error code %{public}d", ret);

    uint32_t inFrameSize = input->GetFrameLen() / input->GetChannelCount();
    uint32_t outFrameSize = SINGLE_FRAME_DURATION * sampleRate / SECONDS_TO_MS;
    ret = DoResampleProcess(input->GetPcmDataBuffer(), inFrameSize, rateOutput_.GetPcmDataBuffer(), outFrameSize);
    CHECK_AND_RETURN_RET_LOG(ret == RESAMPLER_ERR_SUCCESS, nullptr,
        "Do resample process failed with error code %{public}d", ret);

    return &rateOutput_;
}

AudioSuitePcmBuffer *AudioSuiteOutputNode::preChannelProcess(AudioSuitePcmBuffer *input,
    uint32_t sampleRate, uint32_t channelCount)
{
    if (sampleRate != channel_sampleRate_ || channelCount != channel_channelCount_) {
        AUDIO_INFO_LOG("channel Rate: %{public}d Rate_: %{public}d channel: %{public}d channel_: %{public}d",
            sampleRate, rate_sampleRate_, channelCount, rate_channelCount_);
        channel_sampleRate_ = sampleRate;
        channel_channelCount_ = channelCount;
        channelOutput_.ResizePcmBuffer(sampleRate, channelCount);
    }

    AudioChannelInfo inChannelInfo = {input->GetChannelLayout(), input->GetChannelCount()};
    AudioChannelInfo outChannelInfo = {(format_.audioChannelInfo.channelLayout == CH_LAYOUT_UNKNOW) ?
            GetDefaultChannelLayout(static_cast<AudioChannel>(format_.audioChannelInfo.numChannels)) :
            format_.audioChannelInfo.channelLayout,
            format_.audioChannelInfo.numChannels};

    int ret = SetChannelConvertProcessParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, true);
    CHECK_AND_RETURN_RET_LOG(ret == HPAE::MIX_ERR_SUCCESS, nullptr,
        "Set channel convert processParam failed with error code %{public}d", ret);

    uint32_t formatChannelSrcBufSize = input->GetFrameLen() * SAMPLE_F32LE;
    uint32_t channelConvertOutputBytes = formatChannelSrcBufSize / input->GetChannelCount() * format_.audioChannelInfo.numChannels;
    ret = ChannelConvertProcess(input->GetFrameLen() / input->GetChannelCount(),
        input->GetPcmDataBuffer(), formatChannelSrcBufSize, channelOutput_.GetPcmDataBuffer(),
        channelConvertOutputBytes);
    CHECK_AND_RETURN_RET_LOG(ret == HPAE::MIX_ERR_SUCCESS, nullptr,
        "Channel convert process failed with error code %{public}d", ret);

    return &channelOutput_;
}

AudioChannelLayout AudioOutputNode::GetDefaultChannelLayout(AudioChannel channels)
{
    CHECK_AND_RETURN_RET_LOG(
        (channels >= MONO) && (channels <= CHANNEL_16), CH_LAYOUT_UNKNOW, "invalid channel count");
    switch (channels) {
        case MONO:
            return CH_LAYOUT_MONO;
        case STEREO:
            return CH_LAYOUT_STEREO;
        case CHANNEL_3:
            return CH_LAYOUT_SURROUND;
        case CHANNEL_4:
            return CH_LAYOUT_3POINT1;
        case CHANNEL_5:
            return CH_LAYOUT_4POINT1;
        case CHANNEL_6:
            return CH_LAYOUT_5POINT1;
        case CHANNEL_7:
            return CH_LAYOUT_6POINT1;
        case CHANNEL_8:
            return CH_LAYOUT_5POINT1POINT2;
        case CHANNEL_9:
            return CH_LAYOUT_HOA_ORDER2_ACN_N3D;
        case CHANNEL_10:
            return CH_LAYOUT_7POINT1POINT2;
        case CHANNEL_12:
            return CH_LAYOUT_7POINT1POINT4;
        case CHANNEL_14:
            return CH_LAYOUT_9POINT1POINT4;
        case CHANNEL_16:
            return CH_LAYOUT_9POINT1POINT6;
        default:
            return CH_LAYOUT_UNKNOW;
    }
}

uint32_t AudioOutputNode::GetBitPerSampleFromAudioFormat(AudioSampleFormat format)
{
    switch (format) {
        case SAMPLE_U8:
            return 8;
        case SAMPLE_S16LE:
            return 16;
        case SAMPLE_S24LE:
            return 24;
        case SAMPLE_S32LE:
            return 32;
            [[fallthrough]]
        case SAMPLE_F32LE:
            return 32;
        default:
            return 0;
    }
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS