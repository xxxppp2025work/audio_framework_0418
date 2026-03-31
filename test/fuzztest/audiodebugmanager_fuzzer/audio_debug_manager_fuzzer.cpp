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

#include "audio_debug_manager.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr size_t LIMIT_SIZE = 1;

void RunAudioDebugManagerFuzz(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < LIMIT_SIZE) {
        return;
    }

    auto &manager = AudioDebugManager::GetInstance();
    const int32_t fd = static_cast<int32_t>(data[0]) - 64;

    (void)manager.ShowAppAudioDebugInfo(fd);
    (void)manager.ShowAllAudioRenderersDebugInfo(fd);
    (void)manager.ShowAllAudioCapturersDebugInfo(fd);
    (void)manager.ShowAllAudioLoopbacksDebugInfo(fd);

    (void)manager.RegisterAudioRenderer(nullptr);
    (void)manager.UnregisterAudioRenderer(nullptr);
    (void)manager.ShowAudioRendererDebugInfo(nullptr, fd);

    (void)manager.RegisterAudioCapturer(nullptr);
    (void)manager.UnregisterAudioCapturer(nullptr);
    (void)manager.ShowAudioCapturerDebugInfo(nullptr, fd);

    (void)manager.RegisterAudioLoopback(nullptr);
    (void)manager.UnregisterAudioLoopback(nullptr);
    (void)manager.ShowAudioLoopbackDebugInfo(nullptr, fd);
}
} // namespace
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::RunAudioDebugManagerFuzz(data, size);
    return 0;
}
