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

namespace OHOS {
namespace AudioStandard {
namespace {

class FuzzLoopbackDebugCallback : public AudioLoopbackDebugCallback {
public:
    int32_t GetLoopbackDebugInfo(AudioLoopbackDebugInfo &debugInfo) override
    {
        debugInfo.sessionId = 1;
        debugInfo.status = LOOPBACK_STATE_RUNNING;
        debugInfo.mode = LOOPBACK_HARDWARE;
        debugInfo.outputDeviceType = DEVICE_TYPE_SPEAKER;
        debugInfo.inputDeviceType = DEVICE_TYPE_MIC;
        return SUCCESS;
    }
};

void FuzzAudioLoopbackDebugManager(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < sizeof(uint32_t)) {
        return;
    }

    auto &manager = AudioDebugManager::GetInstance();
    uint32_t fuzzKey = static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) |
                       (static_cast<uint32_t>(data[2]) << 16) | (static_cast<uint32_t>(data[3 % size]) << 24);
    uintptr_t key = static_cast<uintptr_t>(fuzzKey);

    const uint8_t mode = (size > 1) ? data[1] % 8 : 0;
    switch (mode) {
        case 0:
            (void)manager.RegisterAudioLoopback(key, nullptr);
            break;
        case 1: {
            auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
            (void)manager.RegisterAudioLoopback(key, callback);
            break;
        }
        case 2:
            (void)manager.UnregisterAudioLoopback(key);
            break;
        case 3: {
            auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
            (void)manager.RegisterAudioLoopback(key, callback);
            (void)manager.PrintAudioLoopbackDebugInfo(key, -1);
            (void)manager.UnregisterAudioLoopback(key);
            break;
        }
        case 4:
            (void)manager.PrintAllAudioLoopbacksDebugInfo(-1);
            break;
        case 5:
            (void)manager.PrintAllAudioLoopbacksDebugInfo(static_cast<int32_t>(fuzzKey));
            break;
        case 6: {
            auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
            (void)manager.RegisterAudioLoopback(key, callback);
            (void)manager.PrintAllAudioLoopbacksDebugInfo(-1);
            (void)manager.UnregisterAudioLoopback(key);
            break;
        }
        case 7: {
            auto callback = std::make_shared<FuzzLoopbackDebugCallback>();
            (void)manager.RegisterAudioLoopback(key, callback);
            (void)manager.PrintAudioLoopbackDebugInfo(key, static_cast<int32_t>(fuzzKey));
            (void)manager.PrintAudioLoopbackDebugInfo(key + 1, -1);
            (void)manager.UnregisterAudioLoopback(key);
            break;
        }
        default:
            break;
    }

    (void)manager.PrintAllAudioLoopbacksDebugInfo(-1);
}

} // namespace
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::FuzzAudioLoopbackDebugManager(data, size);
    return 0;
}
