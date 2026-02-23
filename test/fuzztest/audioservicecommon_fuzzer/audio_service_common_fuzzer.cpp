/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioFuzzTest"
#endif

#include <iostream>
#include <cstddef>
#include <cstdint>
#include "audio_hdi_log.h"
#include "audio_common_converter.h"
#include "message_parcel.h"
#include "audio_info.h"
#include "audio_source_type.h"
#include "audio_ring_cache.h"
#include "audio_thread_task.h"
#include "audio_tool_calculate.h"
using namespace std;

namespace OHOS {
namespace AudioStandard {
const int32_t LIMITSIZE = 4;
static const std::string THREAD_NAME = "FuzzTestThreadName";

void AudioThreadTaskFuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr || size < LIMITSIZE) {
        return;
    }
    std::unique_ptr<AudioThreadTask> audioThreadTask;
    audioThreadTask = std::make_unique<AudioThreadTask>(THREAD_NAME);
    auto myJob = []() {
        AUDIO_INFO_LOG("Hello Fuzz Test!");
    };
    audioThreadTask->RegisterJob(std::move(myJob));
    audioThreadTask->Start();
    audioThreadTask->CheckThreadIsRunning();
    audioThreadTask->Pause();
    audioThreadTask->Start();
    audioThreadTask->PauseAsync();
    audioThreadTask->Start();
    audioThreadTask->StopAsync();
    audioThreadTask->Start();
    audioThreadTask->Stop();
}

void AudioToolCalculateFuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr || size < sizeof(int32_t)) {
        return;
    }
 
    uint32_t numSamples = (rawData[0] + 1) * 100;
    int32_t channels = (rawData[1] % 4) + 1;
    size_t split = (rawData[2] % 4) + 1;
 
    std::vector<int32_t> pcmS32(numSamples * channels);
    for (size_t i = 0; i < pcmS32.size() && i < size; i++) {
        pcmS32[i] = static_cast<int32_t>(rawData[i % size]) << 24;
    }
    AudioToolCalculate::SumAudioS32AbsPcm(pcmS32.data(), numSamples, channels, split);
    AudioToolCalculate::SumAudioS32AbsPcm(nullptr, numSamples, channels, split);
    AudioToolCalculate::SumAudioS32AbsPcm(pcmS32.data(), 0, channels, split);
    AudioToolCalculate::SumAudioS32AbsPcm(pcmS32.data(), numSamples, 0, split);
    AudioToolCalculate::SumAudioS32AbsPcm(pcmS32.data(), numSamples, channels, 0);
 
    std::vector<int16_t> pcmS16(numSamples * channels);
    for (size_t i = 0; i < pcmS16.size() && i < size; i++) {
        pcmS16[i] = static_cast<int16_t>(rawData[i % size]) << 8;
    }
    AudioToolCalculate::SumAudioS16AbsPcm(pcmS16.data(), numSamples, channels, split);
    AudioToolCalculate::SumAudioS16AbsPcm(nullptr, numSamples, channels, split);
    AudioToolCalculate::SumAudioS16AbsPcm(pcmS16.data(), 0, channels, split);
    AudioToolCalculate::SumAudioS16AbsPcm(pcmS16.data(), numSamples, 0, split);
    AudioToolCalculate::SumAudioS16AbsPcm(pcmS16.data(), numSamples, channels, 0);
 
    std::vector<uint8_t> pcmU8(numSamples * channels);
    for (size_t i = 0; i < pcmU8.size() && i < size; i++) {
        pcmU8[i] = rawData[i % size];
    }
    AudioToolCalculate::SumAudioU8AbsPcm(pcmU8.data(), numSamples, channels, split);
    AudioToolCalculate::SumAudioU8AbsPcm(nullptr, numSamples, channels, split);
    AudioToolCalculate::SumAudioU8AbsPcm(pcmU8.data(), 0, channels, split);
    AudioToolCalculate::SumAudioU8AbsPcm(pcmU8.data(), numSamples, 0, split);
    AudioToolCalculate::SumAudioU8AbsPcm(pcmU8.data(), numSamples, channels, 0);
 
    std::vector<float> pcmF32(numSamples * channels);
    for (size_t i = 0; i < pcmF32.size() && i < size; i++) {
        pcmF32[i] = (rawData[i % size] - 128) / 128.0f;
    }
    AudioToolCalculate::SumAudioF32AbsPcm(pcmF32.data(), numSamples, channels, split);
    AudioToolCalculate::SumAudioF32AbsPcm(nullptr, numSamples, channels, split);
    AudioToolCalculate::SumAudioF32AbsPcm(pcmF32.data(), 0, channels, split);
    AudioToolCalculate::SumAudioF32AbsPcm(pcmF32.data(), numSamples, 0, split);
    AudioToolCalculate::SumAudioF32AbsPcm(pcmF32.data(), numSamples, channels, 0);
}

} // namespace AudioStandard
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    /* Run your code on data */
    OHOS::AudioStandard::AudioThreadTaskFuzzTest(data, size);
    OHOS::AudioStandard::AudioToolCalculateFuzzTest(data, size);
    return 0;
}
