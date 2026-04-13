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

class FuzzLoopbackDebugCallback : public AudioLoopbackDebugCallback {
public:
    int32_t GetLoopbackDebugInfo(AudioLoopbackDebugInfo &debugInfo) override
    {
        debugInfo.sessionId = 1;
        debugInfo.status = LOOPBACK_AVAILABLE_RUNNING;
        debugInfo.mode = LOOPBACK_HARDWARE;
        debugInfo.outputDeviceType = DEVICE_TYPE_SPEAKER;
        debugInfo.inputDeviceType = DEVICE_TYPE_MIC;
        return SUCCESS;
    }
};

void FuzzLoopbackRegisterNull(AudioDebugManager &manager, uintptr_t key)
{
    (void)manager.RegisterAudioLoopback(key, nullptr);
}

void FuzzLoopbackRegisterValid(AudioDebugManager &manager, uintptr_t key)
{
    auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
    (void)manager.RegisterAudioLoopback(key, callback);
}

void FuzzLoopbackRegisterPrint(AudioDebugManager &manager, uintptr_t key)
{
    auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
    (void)manager.RegisterAudioLoopback(key, callback);
    (void)manager.PrintAudioLoopbackDebugInfo(key, FUZZ_FD_INVALID);
    (void)manager.UnregisterAudioLoopback(key);
}

void FuzzLoopbackRegisterPrintAll(AudioDebugManager &manager, uintptr_t key)
{
    auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
    (void)manager.RegisterAudioLoopback(key, callback);
    (void)manager.PrintAllAudioLoopbacksDebugInfo(FUZZ_FD_INVALID);
    (void)manager.UnregisterAudioLoopback(key);
}

void FuzzLoopbackRegisterPrintSpecific(AudioDebugManager &manager, uintptr_t key, int32_t fuzzFd)
{
    auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
    (void)manager.RegisterAudioLoopback(key, callback);
    (void)manager.PrintAudioLoopbackDebugInfo(key, fuzzFd);
    (void)manager.PrintAudioLoopbackDebugInfo(key + 1, FUZZ_FD_INVALID);
    (void)manager.UnregisterAudioLoopback(key);
}

void FuzzAudioLoopbackDebugManager(const uint8_t *data, size_t size)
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
            FuzzLoopbackRegisterNull(manager, key);
            break;
        case FUZZ_MODE_REGISTER_VALID:
            FuzzLoopbackRegisterValid(manager, key);
            break;
        case FUZZ_MODE_UNREGISTER:
            (void)manager.UnregisterAudioLoopback(key);
            break;
        case FUZZ_MODE_REGISTER_PRINT:
            FuzzLoopbackRegisterPrint(manager, key);
            break;
        case FUZZ_MODE_PRINT_ALL_INVALID_FD:
            (void)manager.PrintAllAudioLoopbacksDebugInfo(FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_PRINT_ALL_FUZZ_FD:
            (void)manager.PrintAllAudioLoopbacksDebugInfo(static_cast<int32_t>(fuzzKey));
            break;
        case FUZZ_MODE_REGISTER_PRINT_ALL:
            FuzzLoopbackRegisterPrintAll(manager, key);
            break;
        case FUZZ_MODE_REGISTER_PRINT_SPECIFIC:
            FuzzLoopbackRegisterPrintSpecific(manager, key, static_cast<int32_t>(fuzzKey));
            break;
        default:
            break;
    }

    (void)manager.PrintAllAudioLoopbacksDebugInfo(FUZZ_FD_INVALID);
}

} // namespace
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::FuzzAudioLoopbackDebugManager(data, size);
    return 0;
}
