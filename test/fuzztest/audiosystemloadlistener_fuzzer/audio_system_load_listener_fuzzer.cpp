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
#include <memory>
#include <string>
#include <vector>

#include "audio_service.h"
#include "audio_system_load_listener.h"
#include "../fuzz_utils.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();

constexpr size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
constexpr int32_t MAX_RENDERER_STREAM_COUNT = 16;
constexpr int32_t MAX_DELAY_MS = 10;
constexpr int32_t MIN_NON_EMPTY_STREAM_COUNT = 1;

typedef void (*TestFuncs)();

void SetRendererStreamCount(int32_t streamCount)
{
    AudioService *audioService = AudioService::GetInstance();
    CHECK_AND_RETURN(audioService != nullptr);
    audioService->currentRendererStreamCnt_ = streamCount;
}

void AudioSystemloadListenerRegisterUnregisterFuzzTest()
{
    auto listener = make_shared<AudioSystemloadListener>();
    CHECK_AND_RETURN(listener != nullptr);

    SetRendererStreamCount(0);
    listener->RegisterResSchedSys();
    listener->UnregisterResSchedSys();

    int32_t streamCount = static_cast<int32_t>(g_fuzzUtils.GetData<uint32_t>() % MAX_RENDERER_STREAM_COUNT)
        + MIN_NON_EMPTY_STREAM_COUNT;
    SetRendererStreamCount(streamCount);
    listener->UnregisterResSchedSys();
    listener->RegisterResSchedSys();
}

void AudioSystemloadListenerOnSystemloadLevelFuzzTest()
{
    auto listener = make_shared<AudioSystemloadListener>();
    CHECK_AND_RETURN(listener != nullptr);

    SetRendererStreamCount(static_cast<int32_t>(g_fuzzUtils.GetData<uint32_t>() % MAX_RENDERER_STREAM_COUNT)
        + MIN_NON_EMPTY_STREAM_COUNT);
    listener->OnSystemloadLevel(g_fuzzUtils.GetData<int32_t>());
    listener->OnSystemloadLevel(7);
    listener->OnSystemloadLevel(6);
    listener->OnSystemloadLevel(5);
    listener->OnSystemloadLevel(4);
    listener->OnSystemloadLevel(0);
    listener->OnSystemloadLevel(10);

    SetRendererStreamCount(0);
    listener->OnSystemloadLevel(g_fuzzUtils.GetData<int32_t>());
}

void AudioSystemloadListenerPrivateApiFuzzTest()
{
    auto listener = make_shared<AudioSystemloadListener>();
    CHECK_AND_RETURN(listener != nullptr);

    SetRendererStreamCount(g_fuzzUtils.GetData<bool>() ? 0 : MIN_NON_EMPTY_STREAM_COUNT);
    (void)listener->IsAudioStreamEmpty();

    int32_t delayMs = static_cast<int32_t>(g_fuzzUtils.GetData<uint32_t>() % (MAX_DELAY_MS + 1));
    string disableSpatialAudio = g_fuzzUtils.GetData<bool>() ? "1" : "0";
    listener->PostControlSpatialAudioTask(delayMs, disableSpatialAudio);
}

void AudioSystemloadListenerHandlerFuzzTest()
{
    auto handler = make_shared<AudioSystemloadListenerHandler>();
    CHECK_AND_RETURN(handler != nullptr);

    auto task = []() {};
    int32_t delayMs = static_cast<int32_t>(g_fuzzUtils.GetData<uint32_t>() % (MAX_DELAY_MS + 1));
    (void)handler->PostTask(task, "AudioSystemLoadFuzzTask", delayMs);
    handler->RemoveTask("AudioSystemLoadFuzzTask");
}

vector<TestFuncs> g_testFuncs = {
    AudioSystemloadListenerRegisterUnregisterFuzzTest,
    AudioSystemloadListenerOnSystemloadLevelFuzzTest,
    AudioSystemloadListenerPrivateApiFuzzTest,
    AudioSystemloadListenerHandlerFuzzTest,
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
