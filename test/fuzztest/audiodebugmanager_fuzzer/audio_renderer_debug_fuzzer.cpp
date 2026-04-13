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
#include <cinttypes>

#include "audio_debug_manager.h"
#include "audio_debug_info.h"
#include "audio_debug_callback.h"
#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {
namespace {

constexpr int32_t FUZZ_DEFAULT_SAMPLING_RATE = 48000;
constexpr int32_t FUZZ_DEFAULT_BUFFER_SIZE = 4096;
constexpr int32_t FUZZ_FD_INVALID = -1;
constexpr uint8_t FUZZ_MODE_REGISTER_NULL = 0;
constexpr uint8_t FUZZ_MODE_REGISTER_VALID = 1;
constexpr uint8_t FUZZ_MODE_UNREGISTER = 2;
constexpr uint8_t FUZZ_MODE_REGISTER_PRINT = 3;
constexpr uint8_t FUZZ_MODE_PRINT_ALL_INVALID_FD = 4;
constexpr uint8_t FUZZ_MODE_PRINT_ALL_FUZZ_FD = 5;
constexpr uint8_t FUZZ_MODE_REGISTER_PRINT_ALL = 6;
constexpr uint8_t FUZZ_MODE_REGISTER_PRINT_SPECIFIC = 7;
constexpr uint8_t FUZZ_MODE_COUNT = 8;
constexpr size_t FUZZ_MIN_DATA_SIZE = sizeof(uint32_t);

class FuzzRendererDebugCallback : public AudioRendererDebugCallback {
public:
    int32_t GetRendererDebugInfo(AudioRendererDebugInfo &debugInfo) override
    {
        debugInfo.sessionId = 1;
        debugInfo.samplingRate = FUZZ_DEFAULT_SAMPLING_RATE;
        debugInfo.channels = AudioChannel::STEREO;
        debugInfo.format = AudioSampleFormat::SAMPLE_S16LE;
        debugInfo.encoding = AudioEncodingType::ENCODING_PCM;
        debugInfo.streamUsage = STREAM_USAGE_MUSIC;
        debugInfo.speed = 1.0f;
        debugInfo.effectMode = EFFECT_NONE;
        debugInfo.pipeId = 1;
        debugInfo.volume = 0.5f;
        return SUCCESS;
    }
};

void FuzzRendererRegisterNull(AudioDebugManager &manager, uintptr_t key)
{
    (void)manager.RegisterAudioRenderer(key, nullptr);
}

void FuzzRendererRegisterValid(AudioDebugManager &manager, uintptr_t key)
{
    auto callback = std::make_shared<FuzzRendererDebugCallback>();
    (void)manager.RegisterAudioRenderer(key, callback);
}

void FuzzRendererRegisterPrint(AudioDebugManager &manager, uintptr_t key)
{
    auto callback = std::make_shared<FuzzRendererDebugCallback>();
    (void)manager.RegisterAudioRenderer(key, callback);
    (void)manager.PrintAudioRendererDebugInfo(key, FUZZ_FD_INVALID);
    (void)manager.UnregisterAudioRenderer(key);
}

void FuzzRendererRegisterPrintAll(AudioDebugManager &manager, uintptr_t key)
{
    auto callback = std::make_shared<FuzzRendererDebugCallback>();
    (void)manager.RegisterAudioRenderer(key, callback);
    (void)manager.PrintAllAudioRenderersDebugInfo(FUZZ_FD_INVALID);
    (void)manager.UnregisterAudioRenderer(key);
}

void FuzzRendererRegisterPrintSpecific(AudioDebugManager &manager, uintptr_t key, int32_t fuzzFd)
{
    auto callback = std::make_shared<FuzzRendererDebugCallback>();
    (void)manager.RegisterAudioRenderer(key, callback);
    (void)manager.PrintAudioRendererDebugInfo(key, fuzzFd);
    (void)manager.PrintAudioRendererDebugInfo(key + 1, FUZZ_FD_INVALID);
    (void)manager.UnregisterAudioRenderer(key);
}

void FuzzAudioRendererDebugManager(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < FUZZ_MIN_DATA_SIZE) {
        return;
    }

    auto &manager = AudioDebugManager::GetInstance();
    uint32_t fuzzKey = static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) |
                       (static_cast<uint32_t>(data[2]) << 16) |
                       (static_cast<uint32_t>(data[3]) << 24);
    uintptr_t key = static_cast<uintptr_t>(fuzzKey);

    const uint8_t mode = (size > 1) ? data[1] % FUZZ_MODE_COUNT : 0;
    switch (mode) {
        case FUZZ_MODE_REGISTER_NULL:
            FuzzRendererRegisterNull(manager, key);
            break;
        case FUZZ_MODE_REGISTER_VALID:
            FuzzRendererRegisterValid(manager, key);
            break;
        case FUZZ_MODE_UNREGISTER:
            (void)manager.UnregisterAudioRenderer(key);
            break;
        case FUZZ_MODE_REGISTER_PRINT:
            FuzzRendererRegisterPrint(manager, key);
            break;
        case FUZZ_MODE_PRINT_ALL_INVALID_FD:
            (void)manager.PrintAllAudioRenderersDebugInfo(FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_PRINT_ALL_FUZZ_FD:
            (void)manager.PrintAllAudioRenderersDebugInfo(static_cast<int32_t>(fuzzKey));
            break;
        case FUZZ_MODE_REGISTER_PRINT_ALL:
            FuzzRendererRegisterPrintAll(manager, key);
            break;
        case FUZZ_MODE_REGISTER_PRINT_SPECIFIC:
            FuzzRendererRegisterPrintSpecific(manager, key, static_cast<int32_t>(fuzzKey));
            break;
        default:
            break;
    }

    (void)manager.PrintAllAudioRenderersDebugInfo(FUZZ_FD_INVALID);
}

} // namespace
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::FuzzAudioRendererDebugManager(data, size);
    return 0;
}
