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
#include <mutex>
#include <set>
#include <string>

#include "audio_capturer.h"
#include "audio_info.h"
#include "audio_loopback.h"
#include "audio_renderer.h"

namespace OHOS {
namespace AudioStandard {

class AudioDebugManager {
public:
    static AudioDebugManager &GetInstance();

    bool ShowAppAudioDebugInfo(int32_t fd) const;

    bool ShowAllAudioRenderersDebugInfo(int32_t fd) const;
    bool ShowAllAudioCapturersDebugInfo(int32_t fd) const;
    bool ShowAllAudioLoopbacksDebugInfo(int32_t fd) const;

    bool RegisterAudioRenderer(const AudioRenderer *audioRenderer);
    bool UnregisterAudioRenderer(const AudioRenderer *audioRenderer);
    bool ShowAudioRendererDebugInfo(const AudioRenderer *audioRenderer, int32_t fd) const;

    bool RegisterAudioCapturer(const AudioCapturer *audioCapturer);
    bool UnregisterAudioCapturer(const AudioCapturer *audioCapturer);
    bool ShowAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, int32_t fd) const;

    bool RegisterAudioLoopback(const AudioLoopback *audioLoopback);
    bool UnregisterAudioLoopback(const AudioLoopback *audioLoopback);
    bool ShowAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, int32_t fd) const;

private:
    AudioDebugManager() = default;
    ~AudioDebugManager() = default;
    AudioDebugManager(const AudioDebugManager &) = delete;
    AudioDebugManager &operator=(const AudioDebugManager &) = delete;

    static uintptr_t BuildObjectKey(const void *ptr);
    static void LogAudioDebugInfo(const std::string &debugInfo);
    static bool WriteAudioDebugInfo(int32_t fd, const std::string &debugInfo);
    static bool PrintfAudioDebugInfo(int32_t fd, const std::string &debugInfo);

    static int32_t GetAudioRendererDebugInfo(const AudioRenderer *audioRenderer, AudioRendererDebugInfo &debugInfo);
    static std::string ParserAudiorendererDebugInfo(uintptr_t rendererKey, const AudioRendererDebugInfo &debugInfo);

    static int32_t GetAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, AudioCapturerDebugInfo &debugInfo);
    static std::string ParserAudioCapturerDebugInfo(uintptr_t capturerKey, const AudioCapturerDebugInfo &debugInfo);

    static int32_t GetAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, AudioLoopbackDebugInfo &debugInfo);
    static std::string ParserAudioLoopbackDebugInfo(uintptr_t loopbackKey, const AudioLoopbackDebugInfo &debugInfo);

private:
    mutable std::mutex mutex_;
    std::set<uintptr_t> audioRenderers_;
    std::set<uintptr_t> audioCapturers_;
    std::set<uintptr_t> audioLoopbacks_;
};
} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_DEBUG_MANAGER_H
