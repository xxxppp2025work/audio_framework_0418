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
#define LOG_TAG "AudioProResampler"
#endif
#include "audio_proresampler.h"
#include "audio_stream_info.h"
#include "securec.h"
#include "audio_engine_log.h"

namespace OHOS {
namespace AudioStandard {
namespace HPAE {
constexpr uint32_t BUFFER_EXPAND_SIZE_2 = 2;
constexpr uint32_t BUFFER_EXPAND_SIZE_5 = 5;
constexpr uint32_t SAMPLE_RATE_11025 = 11025;
constexpr uint32_t FRAME_LEN_20MS = 20;
constexpr uint32_t MS_PER_SECOND = 1000;
constexpr uint32_t ADD_SIZE = 100;
static constexpr uint32_t CUSTOM_SAMPLE_RATE_MULTIPLES = 50;
constexpr uint32_t MAX_FRAME_LEN = SAMPLE_RATE_384000 * 10;  // max frame size, max sample rate, 10s duration
// for now ProResampler accept input 20ms for other sample rates, 40ms input for 11025hz
// 100ms input for 10Hz resolution rates that are not multiples of 50, eg. 8010, 8020, 8030, 8040...
// however 8050, 8100, 8150... are for 20ms
// output 20ms for all sample rates
ProResampler::ProResampler(uint32_t inSampleRate, uint32_t outSampleRate, uint32_t channels, uint32_t quality)
    : inSampleRate_(0), outSampleRate_(0), channels_(0), quality_(0), expectedOutFrameLen_(0), expectedInFrameLen_(0)
{
    (void)Init(inSampleRate, outSampleRate, channels, quality);
}

int32_t ProResampler::Init(uint32_t inSampleRate, uint32_t outSampleRate, uint32_t channels, uint32_t quality)
{
    if (inSampleRate == outSampleRate) {
        AUDIO_INFO_LOG("Init failed, inSampleRate and outSampleRate should be different, clear proresampler",
            inSampleRate,
            outSampleRate,
            channels,
            quality);
        Clear();
        return RESAMPLER_ERR_INVALID_ARG;
    }

    if (state_ && quality != quality_) {
        Clear();
    }

    int32_t errRet = RESAMPLER_ERR_SUCCESS;
    if (!state_) {
        state_ = SingleStagePolyphaseResamplerInit(channels, inSampleRate, outSampleRate, quality, &errRet);
        CHECK_AND_RETURN_RET_LOG(state_,
            errRet,
            "Init failed! failed with error %{public}s. inSampleRate: %{public}d, outSampleRate: %{public}d, channels: "
            "%{public}d, "
            "quality: %{public}d.",
            ErrCodeToString(errRet).c_str(),
            inSampleRate,
            outSampleRate,
            channels,
            quality);
        SingleStagePolyphaseResamplerSkipHalfTaps(state_);

        AUDIO_INFO_LOG("Init success inSampleRate: %{public}d, outSampleRate: %{public}d, channels: %{public}d, "
                       "quality: %{public}d.",
            inSampleRate,
            outSampleRate,
            channels,
            quality);

        channels_ = channels;
        quality_ = quality;
        InnerUpdateRate(inSampleRate, outSampleRate);
        AssignOutputBuffer();
    } else {
        Reset();

        if (channels != channels_) {
            errRet = UpdateChannels(channels);
            if (errRet != RESAMPLER_ERR_SUCCESS) {
                Clear();
                AUDIO_ERR_LOG(
                    "init failed, clear proresampler, error code %{public}s", ErrCodeToString(errRet).c_str());
                return errRet;
            }
        }

        if (inSampleRate != inSampleRate_ || outSampleRate != outSampleRate_) {
            errRet = UpdateRates(inSampleRate, outSampleRate);
            if (errRet != RESAMPLER_ERR_SUCCESS) {
                Clear();
                AUDIO_ERR_LOG(
                    "init failed, clear proresampler, error code %{public}s", ErrCodeToString(errRet).c_str());
                return errRet;
            }
        }
    }

    return errRet;
}

int32_t ProResampler::Process(const float *inBuffer, uint32_t inFrameLen, float *outBuffer, uint32_t outputFrameLen)
{
    CHECK_AND_RETURN_RET_LOG(outBuffer != nullptr, RESAMPLER_ERR_ALLOC_FAILED, "out buffer is nullptr");

    CHECK_AND_RETURN_RET_LOG(state_ != nullptr,
        RESAMPLER_ERR_ALLOC_FAILED,
        "resampler not init, errcode: %{public}s",
        ErrCodeToString(RESAMPLER_ERR_ALLOC_FAILED).c_str());

    CHECK_AND_RETURN_RET_LOG(expectedInFrameLen_ <= MAX_FRAME_LEN,
        RESAMPLER_ERR_INVALID_ARG,
        "output frame size %{public}u is too large, MAX_FRAME_LEN is %{public}u",
        inFrameLen,
        MAX_FRAME_LEN);

    CHECK_AND_RETURN_RET_LOG(outputFrameLen >= expectedOutFrameLen_ && outputFrameLen <= MAX_FRAME_LEN,
        RESAMPLER_ERR_INVALID_ARG,
        "output frame size %{public}u is not valid, expect %{public}u ~  %{public}u",
        outputFrameLen,
        expectedOutFrameLen_,
        MAX_FRAME_LEN);

    if (inSampleRate_ == SAMPLE_RATE_11025) {
        return Process11025SampleRate(inBuffer, inFrameLen, outBuffer, outputFrameLen);
    } else if (inSampleRate_ % CUSTOM_SAMPLE_RATE_MULTIPLES != 0) {
        return Process10HzSampleRate(inBuffer, inFrameLen, outBuffer, outputFrameLen);
    } else {
        return ProcessOtherSampleRate(inBuffer, inFrameLen, outBuffer, outputFrameLen);
    }
}

int32_t ProResampler::ProcessOtherSampleRate(
    const float *inBuffer, uint32_t inFrameLen, float *outBuffer, uint32_t outputFrameLen)
{
    CHECK_AND_RETURN_RET_LOG(inBuffer != nullptr, RESAMPLER_ERR_ALLOC_FAILED, "in buffer is nullptr");
    CHECK_AND_RETURN_RET_LOG(inFrameLen >= expectedInFrameLen_,
        RESAMPLER_ERR_INVALID_ARG,
        "input frame size %{public}d is not valid",
        inFrameLen);

    uint32_t expectedOutFrameLen = outputFrameLen;
    std::vector<float> tmpOutBuf(expectedOutFrameLen * channels_, 0.0f);
    int32_t ret =
        SingleStagePolyphaseResamplerProcess(state_, inBuffer, &inFrameLen, tmpOutBuf.data(), &outputFrameLen);
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "process failed with error %{public}s", ErrCodeToString(ret).c_str());

    uint32_t fillSize = expectedOutFrameLen - outputFrameLen > 0 ? expectedOutFrameLen - outputFrameLen : 0;
    if (memset_s(outBuffer, fillSize * channels_ * sizeof(float), 0, fillSize * channels_ * sizeof(float)) != 0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memset_s failed with error %{public}d", ret);

    if (memcpy_s(outBuffer + fillSize * channels_,
            (expectedOutFrameLen - fillSize) * channels_ * sizeof(float),
            tmpOutBuf.data(),
            outputFrameLen * channels_ * sizeof(float)) != 0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memset_s failed with error %{public}d", ret);
    return ret;
}

int32_t ProResampler::Process11025SampleRate(
    const float *inBuffer, uint32_t inFrameLen, float *outBuffer, uint32_t outputFrameLen)
{
    CHECK_AND_RETURN_RET_LOG(((inFrameLen == 0) || (inFrameLen == expectedInFrameLen_)),
        RESAMPLER_ERR_INVALID_ARG,
        "input frame size %{public}d is not valid, expect %{public}u",
        inFrameLen,
        expectedInFrameLen_);

    if (inFrameLen == 0) {
        int32_t ret = RESAMPLER_ERR_SUCCESS;
        if (buf11025Index_ > 0) {  // output second half of 11025 buffer
            if (memcpy_s(outBuffer,
                    outputFrameLen * channels_ * sizeof(float),
                    buf11025_.data() + buf11025Index_,
                    expectedOutFrameLen_ * channels_ * sizeof(float)) != 0) {
                ret = RESAMPLER_ERR_MEMORY_FAILED;
            }
            CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memcpy_s failed with error %{public}d", ret);

            if (memset_s(
                    buf11025_.data(), buf11025_.capacity() * sizeof(float), 0, buf11025_.capacity() * sizeof(float)) !=
                0) {
                ret = RESAMPLER_ERR_MEMORY_FAILED;
            }
            buf11025Index_ = 0;
        } else {  // no data left in buffer, the only thing can be done is to return 0s
            if (memset_s(outBuffer,
                    outputFrameLen * channels_ * sizeof(float),
                    0,
                    outputFrameLen * channels_ * sizeof(float)) != 0) {
                ret = RESAMPLER_ERR_MEMORY_FAILED;
            }
        }
        return ret;
    }
    CHECK_AND_RETURN_RET_LOG(inBuffer != nullptr, RESAMPLER_ERR_ALLOC_FAILED, "in buffer is nullptr");

    std::vector<float> tmpOutBuf(expectedOutFrameLen_ * channels_ * BUFFER_EXPAND_SIZE_2, 0.0f);
    uint32_t tmpOutFrameLen = expectedOutFrameLen_ * BUFFER_EXPAND_SIZE_2;
    uint32_t reserveOutFrameLen = tmpOutFrameLen;
    int32_t ret =
        SingleStagePolyphaseResamplerProcess(state_, inBuffer, &inFrameLen, tmpOutBuf.data(), &tmpOutFrameLen);
    CHECK_AND_RETURN_RET_LOG(
        ret == RESAMPLER_ERR_SUCCESS, ret, "Process failed with error %{public}s", ErrCodeToString(ret).c_str());

    uint32_t fillSize = reserveOutFrameLen - tmpOutFrameLen > 0 ? reserveOutFrameLen - tmpOutFrameLen : 0;
    if (memset_s(buf11025_.data(), fillSize * channels_ * sizeof(float), 0, fillSize * channels_ * sizeof(float)) !=
        0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memset_s failed with error %{public}d", ret);

    if (memcpy_s(buf11025_.data() + fillSize * channels_,
            (reserveOutFrameLen - fillSize) * channels_ * sizeof(float),
            tmpOutBuf.data(),
            tmpOutFrameLen * channels_ * sizeof(float)) != 0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memcpy_s failed with error %{public}d", ret);

    // output first half of data
    if (memcpy_s(outBuffer,
            outputFrameLen * channels_ * sizeof(float),
            buf11025_.data(),
            expectedOutFrameLen_ * channels_ * sizeof(float)) != 0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    buf11025Index_ = expectedOutFrameLen_ * channels_;
    return ret;
}

// Process 10Hz resolution custom sample rate that is not multiples of 50, 100ms input
int32_t ProResampler::Process10HzSampleRate(
    const float *inBuffer, uint32_t inFrameLen, float *outBuffer, uint32_t outputFrameLen)
{
    CHECK_AND_RETURN_RET_LOG(((inFrameLen == 0) || (inFrameLen == expectedInFrameLen_)),
        RESAMPLER_ERR_INVALID_ARG,
        "input frame size %{public}d is not valid, expect %{public}u",
        inFrameLen,
        expectedInFrameLen_);

    if (inFrameLen == 0) {
        int32_t ret = RESAMPLER_ERR_SUCCESS;
        if (bufFor100msIndex_ > 0) {  // output 2nd, 3rd, 4th, 5th part of 100ms buffer
            if (memcpy_s(outBuffer,
                    outputFrameLen * channels_ * sizeof(float),
                    bufFor100ms_.data() + bufFor100msIndex_,
                    expectedOutFrameLen_ * channels_ * sizeof(float)) != 0) {
                ret = RESAMPLER_ERR_MEMORY_FAILED;
            }
            CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memcpy_s failed with error %{public}d", ret);
            bufFor100msIndex_ += expectedOutFrameLen_ * channels_;
            if (bufFor100msIndex_ >= BUFFER_EXPAND_SIZE_5 * expectedOutFrameLen_ * channels_) {
                bufFor100msIndex_ = 0;
                if (memset_s(bufFor100ms_.data(),
                        bufFor100ms_.capacity() * sizeof(float),
                        0,
                        bufFor100ms_.capacity() * sizeof(float)) != 0) {
                    ret = RESAMPLER_ERR_MEMORY_FAILED;
                }
            }
        } else {  // no data left in buffer, the only thing can be done is to return 0s
            if (memset_s(outBuffer,
                    outputFrameLen * channels_ * sizeof(float),
                    0,
                    outputFrameLen * channels_ * sizeof(float)) != 0) {
                ret = RESAMPLER_ERR_MEMORY_FAILED;
            }
        }
        return ret;
    }
    CHECK_AND_RETURN_RET_LOG(inBuffer != nullptr, RESAMPLER_ERR_ALLOC_FAILED, "in buffer is nullptr");

    std::vector<float> tmpOutBuf(expectedOutFrameLen_ * channels_ * BUFFER_EXPAND_SIZE_5, 0.0f);
    uint32_t tmpOutFrameLen = expectedOutFrameLen_ * BUFFER_EXPAND_SIZE_5;
    uint32_t reserveOutFrameLen = tmpOutFrameLen;
    int32_t ret =
        SingleStagePolyphaseResamplerProcess(state_, inBuffer, &inFrameLen, tmpOutBuf.data(), &tmpOutFrameLen);
    CHECK_AND_RETURN_RET_LOG(
        ret == RESAMPLER_ERR_SUCCESS, ret, "Process failed with error %{public}s", ErrCodeToString(ret).c_str());

    uint32_t fillSize = reserveOutFrameLen - tmpOutFrameLen > 0 ? reserveOutFrameLen - tmpOutFrameLen : 0;
    if (memset_s(bufFor100ms_.data(), fillSize * channels_ * sizeof(float), 0, fillSize * channels_ * sizeof(float)) !=
        0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memset_s failed with error %{public}d", ret);

    if (memcpy_s(bufFor100ms_.data() + fillSize * channels_,
            (reserveOutFrameLen - fillSize) * channels_ * sizeof(float),
            tmpOutBuf.data(),
            tmpOutFrameLen * channels_ * sizeof(float)) != 0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ret, "memcpy_s failed with error %{public}d", ret);

    // output 1st part of data
    if (memcpy_s(outBuffer,
            outputFrameLen * channels_ * sizeof(float),
            bufFor100ms_.data(),
            expectedOutFrameLen_ * channels_ * sizeof(float)) != 0) {
        ret = RESAMPLER_ERR_MEMORY_FAILED;
    }
    bufFor100msIndex_ = expectedOutFrameLen_ * channels_;
    return ret;
}

int32_t ProResampler::UpdateRates(uint32_t inSampleRate, uint32_t outSampleRate)
{
    CHECK_AND_RETURN_RET_LOG(state_ != nullptr, RESAMPLER_ERR_ALLOC_FAILED, "resampler not init");

    int32_t ret = SingleStagePolyphaseResamplerSetRate(state_, inSampleRate, outSampleRate);
    CHECK_AND_RETURN_RET_LOG(ret == RESAMPLER_ERR_SUCCESS,
        ret,
        "update failed, input in: %{public}u, out: %{public}u, input and output sample rate should be within [8000, "
        "384000]",
        inSampleRate,
        outSampleRate);

    InnerUpdateRate(inSampleRate, outSampleRate);
    AssignOutputBuffer();
    return ret;
}

int32_t ProResampler::UpdateChannels(uint32_t newChannels)
{
    CHECK_AND_RETURN_RET_LOG(state_ != nullptr, RESAMPLER_ERR_ALLOC_FAILED, "resampler not init");

    int32_t errRet = RESAMPLER_ERR_SUCCESS;
    auto state = SingleStagePolyphaseResamplerInit(newChannels, inSampleRate_, outSampleRate_, quality_, &errRet);

    if (errRet != RESAMPLER_ERR_SUCCESS && state) {
        SingleStagePolyphaseResamplerFree(state);
    }
    CHECK_AND_RETURN_RET_LOG(state && (errRet == RESAMPLER_ERR_SUCCESS),
        errRet,
        "update failed, input Channels: %{public}u, channel number should within [1, 16]",
        newChannels);

    SingleStagePolyphaseResamplerFree(state_);
    state_ = state;

    AUDIO_INFO_LOG("update success old: %{public}d, new: %{public}d", channels_, newChannels);
    channels_ = newChannels;
    AssignOutputBuffer();

    return SingleStagePolyphaseResamplerSkipHalfTaps(state_);
}

ProResampler::ProResampler(ProResampler &&other) noexcept
    : inSampleRate_(other.inSampleRate_), outSampleRate_(other.outSampleRate_), channels_(other.channels_),
      quality_(other.quality_), expectedOutFrameLen_(other.expectedOutFrameLen_),
      expectedInFrameLen_(other.expectedInFrameLen_), state_(other.state_)
{
    other.state_ = nullptr;
}

ProResampler &ProResampler::operator=(ProResampler &&other) noexcept
{
    if (this != &other) {
        if (state_ != nullptr) {
            SingleStagePolyphaseResamplerFree(state_);
        }
        inSampleRate_ = other.inSampleRate_;
        outSampleRate_ = other.outSampleRate_;
        channels_ = other.channels_;
        quality_ = other.quality_;
        state_ = other.state_;
        expectedOutFrameLen_ = other.expectedOutFrameLen_;
        expectedInFrameLen_ = other.expectedInFrameLen_;
        other.state_ = nullptr;
    }
    return *this;
}

void ProResampler::Reset()
{
    CHECK_AND_RETURN_LOG(state_ != nullptr, "resampler not init");
    SingleStagePolyphaseResamplerResetMem(state_);
    SingleStagePolyphaseResamplerSkipHalfTaps(state_);
}

uint32_t ProResampler::GetInRate() const
{
    return inSampleRate_;
}

uint32_t ProResampler::GetOutRate() const
{
    return outSampleRate_;
}

uint32_t ProResampler::GetChannels() const
{
    return channels_;
}

uint32_t ProResampler::GetQuality() const
{
    return quality_;
}

ProResampler::~ProResampler()
{
    Clear();
}

std::string ProResampler::ErrCodeToString(int32_t errCode)
{
    switch (errCode) {
        case RESAMPLER_ERR_SUCCESS: {
            return "RESAMPLER_ERR_SUCCESS";
            break;
        }
        case RESAMPLER_ERR_ALLOC_FAILED: {
            return "RESAMPLER_ERR_ALLOC_FAILED";
            break;
        }
        case RESAMPLER_ERR_INVALID_ARG: {
            return "RESAMPLER_ERR_INVALID_ARG";
            break;
        }
        case RESAMPLER_ERR_OVERFLOW: {
            return "RESAMPLER_ERR_OVERFLOW";
            break;
        }
        default: {
            return "Unknown Error Code";
        }
    }
}

void ProResampler::AssignOutputBuffer()
{
    if (inSampleRate_ == SAMPLE_RATE_11025) {  // for 11025, process input 40ms per time and output 20ms per time
        buf11025_.reserve(expectedOutFrameLen_ * channels_ * BUFFER_EXPAND_SIZE_2 + ADD_SIZE);
        AUDIO_INFO_LOG("input 11025hz, output resample rate %{public}u, buf11025_ size %{public}d",
            outSampleRate_,
            expectedOutFrameLen_ * channels_ * BUFFER_EXPAND_SIZE_2 + ADD_SIZE);
        expectedInFrameLen_ = inSampleRate_ * FRAME_LEN_20MS * BUFFER_EXPAND_SIZE_2 / MS_PER_SECOND;
    } else if (inSampleRate_ % CUSTOM_SAMPLE_RATE_MULTIPLES != 0) {  // not multiples of 50
        bufFor100ms_.reserve(expectedOutFrameLen_ * channels_ * BUFFER_EXPAND_SIZE_5 + ADD_SIZE);
        AUDIO_INFO_LOG("input %{public}u, output resample rate %{public}u, bufFor100ms_ size %{public}d",
            inSampleRate_,
            outSampleRate_,
            expectedOutFrameLen_ * channels_ * BUFFER_EXPAND_SIZE_5 + ADD_SIZE);
        expectedInFrameLen_ = inSampleRate_ * FRAME_LEN_20MS * BUFFER_EXPAND_SIZE_5 / MS_PER_SECOND;
    }
}

void ProResampler::InnerUpdateRate(uint32_t inSampleRate, uint32_t outSampleRate)
{
    inSampleRate_ = inSampleRate;
    outSampleRate_ = outSampleRate;
    expectedOutFrameLen_ = outSampleRate_ * FRAME_LEN_20MS / MS_PER_SECOND;
    if (inSampleRate_ == SAMPLE_RATE_11025) {
        expectedInFrameLen_ = inSampleRate_ * FRAME_LEN_20MS * BUFFER_EXPAND_SIZE_2 / MS_PER_SECOND;
    } else if (inSampleRate_ % CUSTOM_SAMPLE_RATE_MULTIPLES != 0) {
        expectedInFrameLen_ = inSampleRate_ * FRAME_LEN_20MS * BUFFER_EXPAND_SIZE_5 / MS_PER_SECOND;
    } else {
        expectedInFrameLen_ = inSampleRate_ * FRAME_LEN_20MS / MS_PER_SECOND;
    }
}

void ProResampler::Clear()
{
    if (state_) {
        SingleStagePolyphaseResamplerFree(state_);
        state_ = nullptr;
    }
    inSampleRate_ = 0;
    outSampleRate_ = 0;
    expectedOutFrameLen_ = 0;
    expectedInFrameLen_ = 0;
    channels_ = 0;
    quality_ = 0;
}

}  // namespace HPAE
}  // namespace AudioStandard
}  // namespace OHOS