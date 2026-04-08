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

#ifndef AUDIO_DEBUG_MANAGER_PRIVATE_H
#define AUDIO_DEBUG_MANAGER_PRIVATE_H

#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "audio_debug_callback.h"
#include "audio_debug_info.h"
#include "audio_debug_manager.h"

namespace OHOS {
namespace AudioStandard {
class AudioDebugManagerPrivate final : public AudioDebugManager {
public:
    AudioDebugManagerPrivate() = default;
    ~AudioDebugManagerPrivate() override = default;

    bool ShowAppAudioDebugInfo(int32_t fd) const override;

    bool ShowAllAudioRenderersDebugInfo(int32_t fd) const override;
    bool ShowAllAudioCapturersDebugInfo(int32_t fd) const override;
    bool ShowAllAudioLoopbacksDebugInfo(int32_t fd) const override;

    bool RegisterAudioRenderer(const AudioRenderer *audioRenderer,
        const std::shared_ptr<AudioRendererDebugCallback> &debugCallback) override;
    bool UnregisterAudioRenderer(const AudioRenderer *audioRenderer) override;
    bool ShowAudioRendererDebugInfo(const AudioRenderer *audioRenderer, int32_t fd) const override;

    bool RegisterAudioCapturer(const AudioCapturer *audioCapturer,
        const std::shared_ptr<AudioCapturerDebugCallback> &debugCallback) override;
    bool UnregisterAudioCapturer(const AudioCapturer *audioCapturer) override;
    bool ShowAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, int32_t fd) const override;

    bool RegisterAudioLoopback(const AudioLoopback *audioLoopback,
        const std::shared_ptr<AudioLoopbackDebugCallback> &debugCallback) override;
    bool UnregisterAudioLoopback(const AudioLoopback *audioLoopback) override;
    bool ShowAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, int32_t fd) const override;

private:
    static uintptr_t BuildObjectKey(const void *ptr);
    static void LogAudioDebugInfo(const std::string &debugInfo);
    static bool WriteAudioDebugInfo(int32_t fd, const std::string &debugInfo);
    static bool PrintfAudioDebugInfo(int32_t fd, const std::string &debugInfo);

    int32_t GetAudioRendererDebugInfo(const AudioRenderer *audioRenderer, AudioRendererDebugInfo &debugInfo) const;
    static std::string ParserAudiorendererDebugInfo(uintptr_t rendererKey, const AudioRendererDebugInfo &debugInfo);

    int32_t GetAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, AudioCapturerDebugInfo &debugInfo) const;
    static std::string ParserAudioCapturerDebugInfo(uintptr_t capturerKey, const AudioCapturerDebugInfo &debugInfo);

    int32_t GetAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, AudioLoopbackDebugInfo &debugInfo) const;
    static std::string ParserAudioLoopbackDebugInfo(uintptr_t loopbackKey, const AudioLoopbackDebugInfo &debugInfo);

private:
    mutable std::mutex rendererMutex_;
    mutable std::mutex capturerMutex_;
    mutable std::mutex loopbackMutex_;
    std::map<uintptr_t, std::shared_ptr<AudioRendererDebugCallback>> audioRendererDebugCallbacks_;
    std::map<uintptr_t, std::shared_ptr<AudioCapturerDebugCallback>> audioCapturerDebugCallbacks_;
    std::map<uintptr_t, std::shared_ptr<AudioLoopbackDebugCallback>> audioLoopbackDebugCallbacks_;
};
} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_DEBUG_MANAGER_PRIVATE_H
