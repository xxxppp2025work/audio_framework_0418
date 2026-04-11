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

namespace OHOS {
namespace AudioStandard {
namespace {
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
    const uint8_t mode = data[0] % 10;
    switch (mode) {
        case 0:
            (void)manager.PrintAppAudioDebugInfo(-1);
            break;
        case 1:
            (void)manager.PrintAllAudioRenderersDebugInfo(-1);
            break;
        case 2:
            (void)manager.PrintAllAudioCapturersDebugInfo(-1);
            break;
        case 3:
            (void)manager.PrintAllAudioLoopbacksDebugInfo(-1);
            break;
        case 4:
            (void)manager.RegisterAudioRenderer(nullptr, nullptr);
            (void)manager.UnregisterAudioRenderer(nullptr);
            (void)manager.PrintAudioRendererDebugInfo(nullptr, -1);
            break;
        case 5:
            (void)manager.RegisterAudioCapturer(nullptr, nullptr);
            (void)manager.UnregisterAudioCapturer(nullptr);
            (void)manager.PrintAudioCapturerDebugInfo(nullptr, -1);
            break;
        case 6:
            (void)manager.RegisterAudioLoopback(nullptr, nullptr);
            (void)manager.UnregisterAudioLoopback(nullptr);
            (void)manager.PrintAudioLoopbackDebugInfo(nullptr, -1);
            break;
        default:
            (void)manager.PrintAppAudioDebugInfo(static_cast<int32_t>(data[0]));
            break;
    }

    if (size > 1) {
        (void)manager.PrintAppAudioDebugInfo(static_cast<int32_t>(data[1]) - 128);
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
