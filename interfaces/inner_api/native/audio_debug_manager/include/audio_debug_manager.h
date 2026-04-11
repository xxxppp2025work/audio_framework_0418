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

#ifndef AUDIO_DEBUG_MANAGER_H
#define AUDIO_DEBUG_MANAGER_H

#include <cstdint>
#include <memory>

namespace OHOS {
namespace AudioStandard {

class AudioCapturer;
class AudioLoopback;
class AudioRenderer;
class AudioRendererDebugCallback;
class AudioCapturerDebugCallback;
class AudioLoopbackDebugCallback;

class AudioDebugManager {
public:
    static AudioDebugManager &GetInstance();

    virtual bool PrintAppAudioDebugInfo(int32_t fd) const = 0;

    virtual bool PrintAllAudioRenderersDebugInfo(int32_t fd) const = 0;
    virtual bool PrintAllAudioCapturersDebugInfo(int32_t fd) const = 0;
    virtual bool PrintAllAudioLoopbacksDebugInfo(int32_t fd) const = 0;

    virtual bool RegisterAudioRenderer(const AudioRenderer *audioRenderer,
        const std::shared_ptr<AudioRendererDebugCallback> &debugCallback) = 0;
    virtual bool UnregisterAudioRenderer(const AudioRenderer *audioRenderer) = 0;
    virtual bool PrintAudioRendererDebugInfo(const AudioRenderer *audioRenderer, int32_t fd) const = 0;

    virtual bool RegisterAudioCapturer(const AudioCapturer *audioCapturer,
        const std::shared_ptr<AudioCapturerDebugCallback> &debugCallback) = 0;
    virtual bool UnregisterAudioCapturer(const AudioCapturer *audioCapturer) = 0;
    virtual bool PrintAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, int32_t fd) const = 0;

    virtual bool RegisterAudioLoopback(const AudioLoopback *audioLoopback,
        const std::shared_ptr<AudioLoopbackDebugCallback> &debugCallback) = 0;
    virtual bool UnregisterAudioLoopback(const AudioLoopback *audioLoopback) = 0;
    virtual bool PrintAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, int32_t fd) const = 0;

    virtual ~AudioDebugManager() = default;

protected:
    AudioDebugManager() = default;

private:
    AudioDebugManager(const AudioDebugManager &) = delete;
    AudioDebugManager &operator=(const AudioDebugManager &) = delete;
};
} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_DEBUG_MANAGER_H
