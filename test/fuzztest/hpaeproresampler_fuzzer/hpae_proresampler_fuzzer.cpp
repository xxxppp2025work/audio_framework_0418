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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "audio_utils.h"
#include <algorithm>
#include <cinttypes>
#include "audio_proresampler_process.h"
#include "audio_engine_log.h"
#include "audio_proresampler.h"
#include "audio_stream_info.h"
namespace OHOS {
namespace AudioStandard {
using namespace std;
using namespace HPAE;
static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
const size_t THRESHOLD = 10;
const static std::vector<uint32_t>  TEST_CHANNELS = {MONO, STEREO, CHANNEL_6};

constexpr uint32_t QUALITY_ONE = 1;
constexpr uint32_t FRAME_LEN_100MS = 100;
constexpr uint32_t FRAME_LEN_40MS = 40;
constexpr uint32_t FRAME_LEN_20MS = 20;
constexpr uint32_t MS_PER_SECOND = 1000;
constexpr uint32_t PROCESS_LOOP_COUNT = 10;
constexpr uint32_t CUSTOM_RATE_MULTIPLE = 50;
template<class T>
T GetData()
{
    T object {};
    size_t objectSize = sizeof(object);
    if (RAW_DATA == nullptr || objectSize > g_dataSize - g_pos) {
        return object;
    }
    errno_t ret = memcpy_s(&object, objectSize, RAW_DATA + g_pos, objectSize);
    if (ret != EOK) {
        return {};
    }
    g_pos += objectSize;
    return object;
}

template<class T, size_t N>
constexpr size_t GetArrLength(T (&)[N])
{
    return N;
}

// test initialize resampler, update resampler
void ResampleBaseTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();
    uint32_t quality = GetData<uint32_t>();
    uint32_t channels = GetData<uint32_t>();

    ProResampler resampler(inRate, outRate, channels, quality);

    inRate = GetData<uint32_t>();
    outRate = GetData<uint32_t>();
    resampler.UpdateRates(inRate, outRate);
    
    channels = GetData<uint32_t>();
    resampler.UpdateChannels(channels);
}

void ResampleProcessTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();

    CHECK_AND_RETURN_LOG(inRate != 0, "divisor cannot be 0");

    uint32_t inFrameLen = 0;
    if (inRate % CUSTOM_RATE_MULTIPLE == 0) {
        inFrameLen = FRAME_LEN_20MS * inRate / MS_PER_SECOND;
    } else if (inRate == SAMPLE_RATE_11025) {
        inFrameLen = FRAME_LEN_40MS * inRate / MS_PER_SECOND;
    } else {
        inFrameLen = FRAME_LEN_100MS * inRate / MS_PER_SECOND;
    }
    uint32_t outFrameLen = inFrameLen / inRate * outRate;
    
    for (uint32_t channels: TEST_CHANNELS) {
        ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
        vector<float> in(inFrameLen, 0.0f);
        vector<float> out(outFrameLen, 0.0f);
        for (uint32_t i = 0; i < inFrameLen; i++) {
            in[i] = GetData<float>();
        }
        for (uint32_t i = 0; i < PROCESS_LOOP_COUNT; i++) {
            resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
        }
    }
}

// special testcase for ensuring 11025 coverage
void ResampleProcessTest11025()
{
    uint32_t inRate = SAMPLE_RATE_11025;
    uint32_t outRate = GetData<uint32_t>();

    uint32_t inFrameLen = FRAME_LEN_40MS * inRate / MS_PER_SECOND;
    uint32_t outFrameLen = inFrameLen / inRate * outRate;
    
    for (uint32_t channels: TEST_CHANNELS) {
        ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
        vector<float> in(inFrameLen, 0.0f);
        vector<float> out(outFrameLen, 0.0f);
        for (uint32_t i = 0; i < inFrameLen; i++) {
            in[i] = GetData<float>();
        }
        for (uint32_t i = 0; i < PROCESS_LOOP_COUNT; i++) {
            resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
        }
    }
}

// test Reset() method
void ResampleResetTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();
    uint32_t channels = GetData<uint32_t>();
    uint32_t quality = GetData<uint32_t>();

    ProResampler resampler(inRate, outRate, channels, quality);
    resampler.Reset();
}

// test getter methods
void ResampleGetterTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();
    uint32_t channels = GetData<uint32_t>();
    uint32_t quality = GetData<uint32_t>();

    ProResampler resampler(inRate, outRate, channels, quality);
    (void)resampler.GetInRate();
    (void)resampler.GetOutRate();
    (void)resampler.GetChannels();
    (void)resampler.GetQuality();
}

// 1. Quality levels coverage test (0-10)
void ResampleQualityLevelsFuzzTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();
    uint32_t channels = GetData<uint32_t>();
    uint32_t quality = GetData<uint32_t>() % 11;  // 0-10

    CHECK_AND_RETURN_LOG(inRate != 0 && outRate != 0, "invalid rate");

    ProResampler resampler(inRate, outRate, channels, quality);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 2. Halfband downsample test (2:1)
void ResampleHalfbandDownsampleFuzzTest()
{
    uint32_t baseRate = GetData<uint32_t>();
    CHECK_AND_RETURN_LOG(baseRate != 0, "baseRate cannot be 0");

    uint32_t inRate = baseRate * 2;  // e.g., 48000
    uint32_t outRate = baseRate;     // e.g., 24000
    uint32_t channels = GetData<uint32_t>() % 3 + 1;  // 1-3 channels

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 3. Thirdband downsample test (3:1)
void ResampleThirdbandDownsampleFuzzTest()
{
    uint32_t baseRate = GetData<uint32_t>();
    CHECK_AND_RETURN_LOG(baseRate != 0, "baseRate cannot be 0");

    uint32_t inRate = baseRate * 3;  // e.g., 48000
    uint32_t outRate = baseRate;     // e.g., 16000
    uint32_t channels = GetData<uint32_t>() % 3 + 1;

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 4. Multi-channel test (CHANNEL_6, CHANNEL_8)
void ResampleMultiChannelFuzzTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();
    CHECK_AND_RETURN_LOG(inRate != 0 && outRate != 0, "invalid rate");

    uint32_t channels = 6 + (GetData<uint32_t>() % 3);  // 6, 7, 8

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 5. Integral upsample test
void ResampleIntegralUpsampleFuzzTest()
{
    uint32_t baseRate = GetData<uint32_t>();
    CHECK_AND_RETURN_LOG(baseRate != 0, "baseRate cannot be 0");

    uint32_t inRate = baseRate;
    uint32_t outRate = baseRate * (2 + GetData<uint32_t>() % 2);  // 2x or 3x
    uint32_t channels = GetData<uint32_t>() % 3 + 1;

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 6. Non-integral ratio test
void ResampleNonIntegralRatioFuzzTest()
{
    uint32_t inRate = SAMPLE_RATE_44100 + GetData<uint32_t>() % 1000;
    uint32_t outRate = SAMPLE_RATE_48000 + GetData<uint32_t>() % 1000;
    CHECK_AND_RETURN_LOG(inRate != outRate, "rates should be different");

    uint32_t channels = GetData<uint32_t>() % 3 + 1;

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 7. Boundary params test
void ResampleBoundaryParamsFuzzTest()
{
    uint32_t inRate = SAMPLE_RATE_8000 + GetData<uint32_t>() % (SAMPLE_RATE_384000 - SAMPLE_RATE_8000);
    uint32_t outRate = SAMPLE_RATE_8000 + GetData<uint32_t>() % (SAMPLE_RATE_384000 - SAMPLE_RATE_8000);
    CHECK_AND_RETURN_LOG(inRate != outRate, "rates should be different");

    uint32_t channels = 1 + GetData<uint32_t>() % CHANNEL_8;  // 1-8
    uint32_t quality = GetData<uint32_t>() % 11;  // 0-10

    ProResampler resampler(inRate, outRate, channels, quality);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 8. Consistency test with Reset
void ResampleConsistencyFuzzTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();
    CHECK_AND_RETURN_LOG(inRate != 0 && outRate != 0 && inRate != outRate, "invalid parameters");

    uint32_t channels = GetData<uint32_t>() % 3 + 1;

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 1.0f);
    vector<float> out(outFrameLen * channels, 0.0f);

    // Multiple continuous Process calls
    for (uint32_t i = 0; i < 5; i++) {
        (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
    }

    // Test Reset
    resampler.Reset();
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 9. Error path test: quality > 10 (invalid quality level)
void ResampleQualityInvalidFuzzTest()
{
    uint32_t inRate = SAMPLE_RATE_48000;
    uint32_t outRate = SAMPLE_RATE_24000;
    uint32_t channels = GetData<uint32_t>() % 3 + 1;
    uint32_t quality = 11 + GetData<uint32_t>();  // Invalid: > 10

    ProResampler resampler(inRate, outRate, channels, quality);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 10. Error path test: maximum channel count (boundary test)
void ResampleMaxChannelFuzzTest()
{
    uint32_t inRate = GetData<uint32_t>();
    uint32_t outRate = GetData<uint32_t>();
    CHECK_AND_RETURN_LOG(inRate != 0 && outRate != 0, "invalid rate");

    uint32_t channels = CHANNEL_8;  // Maximum supported channel

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 1.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

// 11. Error path test: extreme rate ratio (memory pressure)
void ResampleExtremeRatioFuzzTest()
{
    uint32_t inRate = SAMPLE_RATE_8000;
    uint32_t outRate = SAMPLE_RATE_384000;  // Maximum ratio 1:48
    uint32_t channels = GetData<uint32_t>() % 3 + 1;

    ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
    uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
    uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;

    vector<float> in(inFrameLen * channels, 0.0f);
    vector<float> out(outFrameLen * channels, 0.0f);
    (void)resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
}

typedef void (*TestFuncs)();
TestFuncs g_testFuncs[] = {
    ResampleBaseTest,
    ResampleProcessTest,
    ResampleProcessTest11025,
    ResampleResetTest,
    ResampleGetterTest,
    ResampleQualityLevelsFuzzTest,
    ResampleHalfbandDownsampleFuzzTest,
    ResampleThirdbandDownsampleFuzzTest,
    ResampleMultiChannelFuzzTest,
    ResampleIntegralUpsampleFuzzTest,
    ResampleNonIntegralRatioFuzzTest,
    ResampleBoundaryParamsFuzzTest,
    ResampleConsistencyFuzzTest,
    ResampleQualityInvalidFuzzTest,
    ResampleMaxChannelFuzzTest,
    ResampleExtremeRatioFuzzTest,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }

    // initialize data
    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    uint32_t code = GetData<uint32_t>();
    uint32_t len = GetArrLength(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return true;
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
