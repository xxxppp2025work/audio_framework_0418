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

#include <cstddef>
#include <cstdint>
#include <vector>

#include "audio_tool_calculate.h"
#include "../fuzz_utils.h"

namespace OHOS {
namespace AudioStandard {

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();

constexpr size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
constexpr uint32_t MIN_FRAME_COUNT = 1;
constexpr uint32_t MAX_FRAME_COUNT = 256;
constexpr uint32_t MIN_SIMD_FRAME_COUNT = 16;
constexpr uint32_t MAX_SMALL_FRAME_COUNT = MIN_SIMD_FRAME_COUNT - 1;
constexpr uint32_t SIGN_TOGGLE_INTERVAL = 2;
constexpr int32_t MONO_CHANNEL_COUNT = 1;
constexpr int32_t STEREO_CHANNEL_COUNT = 2;
constexpr int32_t MULTI_CHANNEL_COUNT = 3;
constexpr size_t SPLIT_SINGLE_FRAME = 1;
constexpr size_t SPLIT_DOUBLE_FRAME = 2;
constexpr int32_t FLOAT_NUMERATOR_RANGE = 200000;
constexpr float FLOAT_DENOMINATOR = 1000.0f;
constexpr float FLOAT_RESULT_SCALE = 1000.0f;

typedef void (*TestFuncs)();

uint64_t g_resultDigest = 0;

uint32_t GetBoundedFrameCount(uint32_t minFrameCount, uint32_t maxFrameCount)
{
    if (maxFrameCount < minFrameCount) {
        return minFrameCount;
    }

    uint32_t range = maxFrameCount - minFrameCount + 1;
    return minFrameCount + (g_fuzzUtils.GetData<uint32_t>() % range);
}

size_t GetSampleCount(uint32_t frameCount, int32_t channels)
{
    return static_cast<size_t>(frameCount) * static_cast<size_t>(channels);
}

void FillS32Pcm(std::vector<int32_t> &pcm)
{
    for (size_t index = 0; index < pcm.size(); index++) {
        int32_t sample = g_fuzzUtils.GetData<int32_t>();
        if ((index % SIGN_TOGGLE_INTERVAL) == 0) {
            sample = -sample;
        }
        pcm[index] = sample;
    }
}

void FillS16Pcm(std::vector<int16_t> &pcm)
{
    for (size_t index = 0; index < pcm.size(); index++) {
        int16_t sample = static_cast<int16_t>(g_fuzzUtils.GetData<int32_t>());
        if ((index % SIGN_TOGGLE_INTERVAL) == 0) {
            sample = static_cast<int16_t>(-sample);
        }
        pcm[index] = sample;
    }
}

void FillU8Pcm(std::vector<uint8_t> &pcm)
{
    for (size_t index = 0; index < pcm.size(); index++) {
        pcm[index] = g_fuzzUtils.GetData<uint8_t>();
    }
}

void FillF32Pcm(std::vector<float> &pcm)
{
    for (size_t index = 0; index < pcm.size(); index++) {
        int32_t rawValue = g_fuzzUtils.GetData<int32_t>() % FLOAT_NUMERATOR_RANGE;
        pcm[index] = static_cast<float>(rawValue) / FLOAT_DENOMINATOR;
    }
}

void ConsumeResult(const std::vector<int64_t> &result)
{
    g_resultDigest ^= static_cast<uint64_t>(result.size());
    if (!result.empty()) {
        g_resultDigest ^= static_cast<uint64_t>(result[0]);
    }
}

void ConsumeResult(const std::vector<int32_t> &result)
{
    g_resultDigest ^= static_cast<uint64_t>(result.size());
    if (!result.empty()) {
        g_resultDigest ^= static_cast<uint64_t>(result[0]);
    }
}

void ConsumeResult(const std::vector<float> &result)
{
    g_resultDigest ^= static_cast<uint64_t>(result.size());
    if (!result.empty()) {
        int64_t scaledResult = static_cast<int64_t>(result[0] * FLOAT_RESULT_SCALE);
        g_resultDigest ^= static_cast<uint64_t>(scaledResult);
    }
}

void RunS32Case(uint32_t frameCount, int32_t channels, size_t split)
{
    std::vector<int32_t> pcm(GetSampleCount(frameCount, channels), 0);
    FillS32Pcm(pcm);
    std::vector<int64_t> result = AudioToolCalculate::SumAudioS32AbsPcm(pcm.data(), frameCount, channels, split);
    ConsumeResult(result);
}

void RunS16Case(uint32_t frameCount, int32_t channels, size_t split)
{
    std::vector<int16_t> pcm(GetSampleCount(frameCount, channels), 0);
    FillS16Pcm(pcm);
    std::vector<int32_t> result = AudioToolCalculate::SumAudioS16AbsPcm(pcm.data(), frameCount, channels, split);
    ConsumeResult(result);
}

void RunU8Case(uint32_t frameCount, int32_t channels, size_t split)
{
    std::vector<uint8_t> pcm(GetSampleCount(frameCount, channels), 0);
    FillU8Pcm(pcm);
    std::vector<int32_t> result = AudioToolCalculate::SumAudioU8AbsPcm(pcm.data(), frameCount, channels, split);
    ConsumeResult(result);
}

void RunF32Case(uint32_t frameCount, int32_t channels, size_t split)
{
    std::vector<float> pcm(GetSampleCount(frameCount, channels), 0.0f);
    FillF32Pcm(pcm);
    std::vector<float> result = AudioToolCalculate::SumAudioF32AbsPcm(pcm.data(), frameCount, channels, split);
    ConsumeResult(result);
}

void SumAudioS32AbsPcmFuzzTest()
{
    uint32_t largeFrameCount = GetBoundedFrameCount(MIN_SIMD_FRAME_COUNT, MAX_FRAME_COUNT);
    uint32_t smallFrameCount = GetBoundedFrameCount(MIN_FRAME_COUNT, MAX_SMALL_FRAME_COUNT);

    RunS32Case(largeFrameCount, MONO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunS32Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunS32Case(largeFrameCount, MULTI_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunS32Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_DOUBLE_FRAME);
    RunS32Case(smallFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
}

void SumAudioS16AbsPcmFuzzTest()
{
    uint32_t largeFrameCount = GetBoundedFrameCount(MIN_SIMD_FRAME_COUNT, MAX_FRAME_COUNT);
    uint32_t smallFrameCount = GetBoundedFrameCount(MIN_FRAME_COUNT, MAX_SMALL_FRAME_COUNT);

    RunS16Case(largeFrameCount, MONO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunS16Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunS16Case(largeFrameCount, MULTI_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunS16Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_DOUBLE_FRAME);
    RunS16Case(smallFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
}

void SumAudioU8AbsPcmFuzzTest()
{
    uint32_t largeFrameCount = GetBoundedFrameCount(MIN_SIMD_FRAME_COUNT, MAX_FRAME_COUNT);
    uint32_t smallFrameCount = GetBoundedFrameCount(MIN_FRAME_COUNT, MAX_SMALL_FRAME_COUNT);

    RunU8Case(largeFrameCount, MONO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunU8Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunU8Case(largeFrameCount, MULTI_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunU8Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_DOUBLE_FRAME);
    RunU8Case(smallFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
}

void SumAudioF32AbsPcmFuzzTest()
{
    uint32_t largeFrameCount = GetBoundedFrameCount(MIN_SIMD_FRAME_COUNT, MAX_FRAME_COUNT);
    uint32_t smallFrameCount = GetBoundedFrameCount(MIN_FRAME_COUNT, MAX_SMALL_FRAME_COUNT);

    RunF32Case(largeFrameCount, MONO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunF32Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunF32Case(largeFrameCount, MULTI_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
    RunF32Case(largeFrameCount, STEREO_CHANNEL_COUNT, SPLIT_DOUBLE_FRAME);
    RunF32Case(smallFrameCount, STEREO_CHANNEL_COUNT, SPLIT_SINGLE_FRAME);
}

std::vector<TestFuncs> g_testFuncs = {
    SumAudioS32AbsPcmFuzzTest,
    SumAudioS16AbsPcmFuzzTest,
    SumAudioU8AbsPcmFuzzTest,
    SumAudioF32AbsPcmFuzzTest,
};

} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::g_fuzzUtils.fuzzTest(data, size, OHOS::AudioStandard::g_testFuncs);
    return 0;
}
