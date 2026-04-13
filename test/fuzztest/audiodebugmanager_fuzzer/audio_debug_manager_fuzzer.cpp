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
constexpr uint8_t FUZZ_MODE_PRINT_APP = 0;
constexpr uint8_t FUZZ_MODE_PRINT_ALL_RENDERER = 1;
constexpr uint8_t FUZZ_MODE_PRINT_ALL_CAPTURER = 2;
constexpr uint8_t FUZZ_MODE_PRINT_ALL_LOOPBACK = 3;
constexpr uint8_t FUZZ_MODE_REGISTER_RENDERER = 4;
constexpr uint8_t FUZZ_MODE_REGISTER_CAPTURER = 5;
constexpr uint8_t FUZZ_MODE_REGISTER_LOOPBACK = 6;
constexpr uint8_t FUZZ_MODE_COUNT = 7;
constexpr int32_t FUZZ_SIGNED_BYTE_OFFSET = 128;

class AudioCapturerDebugCallbackMock : public AudioCapturerDebugCallback {
public:
    int32_t GetCapturerDebugInfo(AudioCapturerDebugInfo &debugInfo) override
    {
        (void)debugInfo;
        return SUCCESS;
    }
};

class AudioLoopbackDebugCallbackMock : public AudioLoopbackDebugCallback {
public:
    int32_t GetLoopbackDebugInfo(AudioLoopbackDebugInfo &debugInfo) override
    {
        (void)debugInfo;
        return SUCCESS;
    }
};

void FuzzAudioDebugManager(const uint8_t *data, size_t size)
{
    if (data == nullptr || size == 0) {
        return;
    }

    auto &manager = AudioDebugManager::GetInstance();
    const uint8_t mode = data[0] % FUZZ_MODE_COUNT;
    switch (mode) {
        case FUZZ_MODE_PRINT_APP:
            (void)manager.PrintAppAudioDebugInfo(FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_PRINT_ALL_RENDERER:
            (void)manager.PrintAllAudioRenderersDebugInfo(FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_PRINT_ALL_CAPTURER:
            (void)manager.PrintAllAudioCapturersDebugInfo(FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_PRINT_ALL_LOOPBACK:
            (void)manager.PrintAllAudioLoopbacksDebugInfo(FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_REGISTER_RENDERER:
            (void)manager.RegisterAudioRenderer(manager.GenerateDebugKey(), nullptr);
            (void)manager.UnregisterAudioRenderer(0);
            (void)manager.PrintAudioRendererDebugInfo(0, FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_REGISTER_CAPTURER:
            (void)manager.RegisterAudioCapturer(manager.GenerateDebugKey(), nullptr);
            (void)manager.UnregisterAudioCapturer(0);
            (void)manager.PrintAudioCapturerDebugInfo(0, FUZZ_FD_INVALID);
            break;
        case FUZZ_MODE_REGISTER_LOOPBACK:
            (void)manager.RegisterAudioLoopback(manager.GenerateDebugKey(), nullptr);
            (void)manager.UnregisterAudioLoopback(0);
            (void)manager.PrintAudioLoopbackDebugInfo(0, FUZZ_FD_INVALID);
            break;
        default:
            (void)manager.PrintAppAudioDebugInfo(static_cast<int32_t>(data[0]));
            break;
    }

    if (size > 1) {
        (void)manager.PrintAppAudioDebugInfo(static_cast<int32_t>(data[1]) - FUZZ_SIGNED_BYTE_OFFSET);
    }
}

} // namespace
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::FuzzAudioDebugManager(data, size);
    return 0;
}
