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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include "audio_info.h"
#include "audio_injector_service.h"
#include "common/hdi_adapter_info.h"
#include "manager/hdi_adapter_manager.h"
#include "sink/i_audio_render_sink.h"
#include "audio_device_info.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
const char *SINK_ADAPTER_NAME = "primary";
const uint64_t COMMON_UINT64_NUM = 2;
const uint32_t CHANNEL = 2;
const uint32_t SAMPLE_RATE = 48000;
const uint32_t BUFFER_SIZE_UPPER_LIMIT = 4096;
const uint32_t AUDIO_SAMPLE_FORMAT_RANGE = SAMPLE_F32LE + 2;
const uint32_t AUDIO_CHANNEL_RANGE = CHANNEL_16 + 2;
const uint32_t AUDIO_SAMPLING_RATE_CASE_COUNT = 6;
const uint32_t MODULE_INFO_USE_INVALID_CASE = 1;
const uint32_t MODULE_INFO_CASE_COUNT = 2;
static const uint8_t *RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
const size_t THRESHOLD = 10;

/*
* describe: get data from outside untrusted data(RAW_DATA) which size is according to sizeof(T)
* tips: only support basic type
*/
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

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

AudioSamplingRate GetSamplingRateFromFuzz()
{
    const AudioSamplingRate samplingRates[AUDIO_SAMPLING_RATE_CASE_COUNT] = {
        SAMPLE_RATE_8000,
        SAMPLE_RATE_16000,
        SAMPLE_RATE_44100,
        SAMPLE_RATE_48000,
        SAMPLE_RATE_96000,
        SAMPLE_RATE_384000,
    };
    uint32_t index = GetData<uint32_t>() % AUDIO_SAMPLING_RATE_CASE_COUNT;
    return samplingRates[index];
}

void FillAudioStreamInfo(AudioStreamInfo &streamInfo, bool useInvalidValue)
{
    if (useInvalidValue) {
        streamInfo.samplingRate = static_cast<AudioSamplingRate>(GetData<uint32_t>());
        streamInfo.format = static_cast<AudioSampleFormat>(GetData<uint8_t>());
        streamInfo.channels = static_cast<AudioChannel>(GetData<uint8_t>());
        return;
    }

    streamInfo.samplingRate = GetSamplingRateFromFuzz();
    streamInfo.format = static_cast<AudioSampleFormat>(GetData<uint32_t>() % AUDIO_SAMPLE_FORMAT_RANGE);
    streamInfo.channels = static_cast<AudioChannel>(GetData<uint32_t>() % AUDIO_CHANNEL_RANGE);
}

void PeekAudioDataFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    uint32_t sinkPortIndex = GetData<uint32_t>();
    uint8_t buffer = GetData<uint8_t>();
    size_t bufferSize = GetData<size_t>() % BUFFER_SIZE_UPPER_LIMIT;
    AudioStreamInfo streamInfo;
    audioInjectorService->PeekAudioData(sinkPortIndex, &buffer, bufferSize, streamInfo);
}

void PeekAudioDataNullBufferFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    uint32_t sinkPortIndex = GetData<uint32_t>();
    size_t bufferSize = GetData<size_t>() % BUFFER_SIZE_UPPER_LIMIT;
    AudioStreamInfo streamInfo;
    audioInjectorService->PeekAudioData(sinkPortIndex, nullptr, bufferSize, streamInfo);
}

void SetSinkPortIdxFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    uint32_t sinkPortIdx = GetData<uint32_t>();
    audioInjectorService->SetSinkPortIdx(sinkPortIdx);
}

void SetAndGetSinkPortIdxFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    uint32_t sinkPortIdx = GetData<uint32_t>();
    audioInjectorService->SetSinkPortIdx(sinkPortIdx);
    audioInjectorService->GetSinkPortIdx();
}

void GetSinkPortIdxFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    audioInjectorService->GetSinkPortIdx();
}

void GetModuleInfoFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    audioInjectorService->GetModuleInfo();
}

void SetModuleInfoFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    AudioStreamInfo streamInfo;
    FillAudioStreamInfo(streamInfo, false);
    audioInjectorService->SetModuleInfo(streamInfo);
}

void SetModuleInfoBoundaryFuzzTest()
{
    auto audioInjectorService = std::make_shared<AudioInjectorService>();
    AudioStreamInfo streamInfo;
    bool useInvalidValue = (GetData<uint32_t>() % MODULE_INFO_CASE_COUNT) == MODULE_INFO_USE_INVALID_CASE;
    FillAudioStreamInfo(streamInfo, useInvalidValue);
    audioInjectorService->SetModuleInfo(streamInfo);
    audioInjectorService->GetModuleInfo();
}

void GetInstanceFuzzTest()
{
    AudioInjectorService &serviceA = AudioInjectorService::GetInstance();
    AudioInjectorService &serviceB = AudioInjectorService::GetInstance();
    uint32_t sinkPortIdx = GetData<uint32_t>();
    serviceA.SetSinkPortIdx(sinkPortIdx);
    serviceB.GetSinkPortIdx();
}

typedef void (*TestFuncs)();

TestFuncs g_testFuncs[] = {
    PeekAudioDataFuzzTest,
    PeekAudioDataNullBufferFuzzTest,
    SetSinkPortIdxFuzzTest,
    SetAndGetSinkPortIdxFuzzTest,
    GetSinkPortIdxFuzzTest,
    GetModuleInfoFuzzTest,
    SetModuleInfoFuzzTest,
    SetModuleInfoBoundaryFuzzTest,
    GetInstanceFuzzTest,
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
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
