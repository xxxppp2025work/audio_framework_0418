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

#include "audio_debug_manager.h"

#include <set>
#include <sstream>
#include <string>
#include <unistd.h>

#ifndef LOG_TAG
#define LOG_TAG "AudioDebugManager"
#endif

#include "audio_renderer_log.h"

namespace OHOS {
namespace AudioStandard {
AudioDebugManager &AudioDebugManager::GetInstance()
{
    static AudioDebugManager instance;
    return instance;
}

uintptr_t AudioDebugManager::BuildObjectKey(const void *ptr)
{
    return reinterpret_cast<uintptr_t>(ptr);
}

void AudioDebugManager::LogAudioDebugInfo(const std::string &debugInfo)
{
    AUDIO_INFO_LOG("%{public}s", debugInfo.c_str());
}

bool AudioDebugManager::WriteAudioDebugInfo(int32_t fd, const std::string &debugInfo)
{
    std::string output = debugInfo + "\n";
    const char *buffer = output.c_str();
    size_t remainSize = output.size();
    while (remainSize > 0) {
        ssize_t writeSize = write(fd, buffer, remainSize);
        if (writeSize <= 0) {
            AUDIO_ERR_LOG("Write debug info failed, fd:%{public}d, writeSize:%{public}zd", fd, writeSize);
            return false;
        }
        buffer += writeSize;
        remainSize -= static_cast<size_t>(writeSize);
    }
    return true;
}

bool AudioDebugManager::PrintfAudioDebugInfo(int32_t fd, const std::string &debugInfo)
{
    if (fd < 0) {
        AUDIO_INFO_LOG("fd is invalid, fallback to log output");
        LogAudioDebugInfo(debugInfo);
        return true;
    }
    return WriteAudioDebugInfo(fd, debugInfo);
}

bool AudioDebugManager::ShowAppAudioDebugInfo(int32_t fd) const
{
    AUDIO_INFO_LOG("Show app audio debug info start, fd:%{public}d", fd);
    bool ret = true;
    ret = ShowAllAudioRenderersDebugInfo(fd) && ret;
    ret = ShowAllAudioCapturersDebugInfo(fd) && ret;
    ret = ShowAllAudioLoopbacksDebugInfo(fd) && ret;
    if (!ret) {
        AUDIO_WARNING_LOG("Show app audio debug info finished with partial failure");
    }
    return ret;
}

int32_t AudioDebugManager::GetAudioRendererDebugInfo(const AudioRenderer *audioRenderer, AudioRendererDebugInfo &debugInfo)
{
    if (audioRenderer == nullptr) {
        AUDIO_ERR_LOG("Get renderer debug info failed: audioRenderer is nullptr");
        return ERR_INVALID_PARAM;
    }
    int32_t ret = audioRenderer->GetRendererDebugInfo(debugInfo);
    if (ret != SUCCESS) {
        AUDIO_WARNING_LOG("Get renderer debug info failed, ret:%{public}d", ret);
    }
    return ret;
}

std::string AudioDebugManager::ParserAudiorendererDebugInfo(uintptr_t rendererKey,
    const AudioRendererDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioRenderer[" << rendererKey << "]"
       << " sessionId: " << debugInfo.sessionId
       << ", samplingRate: " << debugInfo.samplingRate
       << ", channels: " << static_cast<int32_t>(debugInfo.channels)
       << ", bitWidth: " << debugInfo.bitWidth
       << ", encoding: " << static_cast<int32_t>(debugInfo.encoding)
       << ", streamUsage: " << static_cast<int32_t>(debugInfo.streamUsage)
       << ", rendererFlags: " << debugInfo.rendererFlags
       << ", speed: " << debugInfo.speed
       << ", systemAudioEffectState: " << debugInfo.systemAudioEffectState
       << ", pipeId: " << debugInfo.pipeId
       << ", paIndex: " << debugInfo.paIndex
       << ", pipeRole: " << static_cast<int32_t>(debugInfo.pipeRole)
       << ", pipeName: " << debugInfo.pipeName
       << ", routeFlag: " << debugInfo.routeFlag
       << ", adapterName: " << debugInfo.adapterName
       << ", moduleName: " << debugInfo.moduleName
       << ", pipeFormat: " << debugInfo.pipeFormat
       << ", pipeRate: " << debugInfo.pipeRate
       << ", pipeChannels: " << debugInfo.pipeChannels
       << ", pipeChannelLayout: " << debugInfo.pipeChannelLayout
       << ", pipeDeviceType: " << debugInfo.pipeDeviceType
       << ", mainDeviceType: " << static_cast<int32_t>(debugInfo.mainDeviceType)
       << ", networkId: " << debugInfo.networkId
       << ", macAddress: " << debugInfo.macAddress
       << ", volumeType: " << static_cast<int32_t>(debugInfo.volumeType)
       << ", streamVolumeDb: " << debugInfo.streamVolumeDb
       << ", combinedVolumeDb: " << debugInfo.combinedVolumeDb
       << ", currentFocusState: " << debugInfo.currentFocusState
       << ", historyFocusAction: " << debugInfo.historyFocusAction;
    return ss.str();
}

bool AudioDebugManager::RegisterAudioRenderer(const AudioRenderer *audioRenderer)
{
    if (audioRenderer == nullptr) {
        AUDIO_ERR_LOG("Register renderer failed: audioRenderer is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    audioRenderers_.insert(BuildObjectKey(audioRenderer));
    return true;
}

bool AudioDebugManager::UnregisterAudioRenderer(const AudioRenderer *audioRenderer)
{
    if (audioRenderer == nullptr) {
        AUDIO_ERR_LOG("Unregister renderer failed: audioRenderer is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    audioRenderers_.erase(BuildObjectKey(audioRenderer));
    return true;
}

bool AudioDebugManager::ShowAudioRendererDebugInfo(const AudioRenderer *audioRenderer, int32_t fd) const
{
    if (audioRenderer == nullptr) {
        AUDIO_ERR_LOG("Show renderer debug info failed: audioRenderer is nullptr");
        return false;
    }
    const uintptr_t rendererKey = BuildObjectKey(audioRenderer);
    AudioRendererDebugInfo debugInfo;
    if (GetAudioRendererDebugInfo(audioRenderer, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Show renderer debug info failed: get info failed, key:%{public}" PRIuPTR, rendererKey);
        return false;
    }
    const std::string parsedDebugInfo = ParserAudiorendererDebugInfo(rendererKey, debugInfo);
    if (!PrintfAudioDebugInfo(fd, parsedDebugInfo)) {
        AUDIO_WARNING_LOG("Show renderer debug info failed: output failed, key:%{public}" PRIuPTR, rendererKey);
        return false;
    }
    return true;
}

bool AudioDebugManager::ShowAllAudioRenderersDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> rendererKeys;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        rendererKeys = audioRenderers_;
    }
    AUDIO_INFO_LOG("Show all renderer debug info, count:%{public}zu, fd:%{public}d", rendererKeys.size(), fd);

    bool ret = true;
    for (const auto key : rendererKeys) {
        const auto *audioRenderer = reinterpret_cast<const AudioRenderer *>(key);
        if (!ShowAudioRendererDebugInfo(audioRenderer, fd)) {
            AUDIO_WARNING_LOG("Show renderer debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = false;
        }
    }
    return ret;
}

int32_t AudioDebugManager::GetAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, AudioCapturerDebugInfo &debugInfo)
{
    if (audioCapturer == nullptr) {
        AUDIO_ERR_LOG("Get capturer debug info failed: audioCapturer is nullptr");
        return ERR_INVALID_PARAM;
    }
    int32_t ret = audioCapturer->GetCapturerDebugInfo(debugInfo);
    if (ret != SUCCESS) {
        AUDIO_WARNING_LOG("Get capturer debug info failed, ret:%{public}d", ret);
    }
    return ret;
}

std::string AudioDebugManager::ParserAudioCapturerDebugInfo(uintptr_t capturerKey,
    const AudioCapturerDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioCapturer[" << capturerKey << "]"
       << " sessionId: " << debugInfo.sessionId
       << ", sampleRate: " << debugInfo.sampleRate
       << ", channels: " << static_cast<int32_t>(debugInfo.channels)
       << ", bitWidth: " << debugInfo.bitWidth
       << ", encoding: " << static_cast<int32_t>(debugInfo.encoding)
       << ", sourceType: " << static_cast<int32_t>(debugInfo.sourceType)
       << ", customFlag: " << debugInfo.customFlag;
    return ss.str();
}

bool AudioDebugManager::RegisterAudioCapturer(const AudioCapturer *audioCapturer)
{
    if (audioCapturer == nullptr) {
        AUDIO_ERR_LOG("Register capturer failed: audioCapturer is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    audioCapturers_.insert(BuildObjectKey(audioCapturer));
    return true;
}

bool AudioDebugManager::UnregisterAudioCapturer(const AudioCapturer *audioCapturer)
{
    if (audioCapturer == nullptr) {
        AUDIO_ERR_LOG("Unregister capturer failed: audioCapturer is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    audioCapturers_.erase(BuildObjectKey(audioCapturer));
    return true;
}

bool AudioDebugManager::ShowAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, int32_t fd) const
{
    if (audioCapturer == nullptr) {
        AUDIO_ERR_LOG("Show capturer debug info failed: audioCapturer is nullptr");
        return false;
    }
    const uintptr_t capturerKey = BuildObjectKey(audioCapturer);
    AudioCapturerDebugInfo debugInfo;
    if (GetAudioCapturerDebugInfo(audioCapturer, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Show capturer debug info failed: get info failed, key:%{public}" PRIuPTR, capturerKey);
        return false;
    }
    const std::string parsedDebugInfo = ParserAudioCapturerDebugInfo(capturerKey, debugInfo);
    if (!PrintfAudioDebugInfo(fd, parsedDebugInfo)) {
        AUDIO_WARNING_LOG("Show capturer debug info failed: output failed, key:%{public}" PRIuPTR, capturerKey);
        return false;
    }
    return true;
}

bool AudioDebugManager::ShowAllAudioCapturersDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> capturerKeys;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        capturerKeys = audioCapturers_;
    }
    AUDIO_INFO_LOG("Show all capturer debug info, count:%{public}zu, fd:%{public}d", capturerKeys.size(), fd);

    bool ret = true;
    for (const auto key : capturerKeys) {
        const auto *audioCapturer = reinterpret_cast<const AudioCapturer *>(key);
        if (!ShowAudioCapturerDebugInfo(audioCapturer, fd)) {
            AUDIO_WARNING_LOG("Show capturer debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = false;
        }
    }
    return ret;
}

int32_t AudioDebugManager::GetAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, AudioLoopbackDebugInfo &debugInfo)
{
    if (audioLoopback == nullptr) {
        AUDIO_ERR_LOG("Get loopback debug info failed: audioLoopback is nullptr");
        return ERR_INVALID_PARAM;
    }
    int32_t ret = audioLoopback->GetLoopbackDebugInfo(debugInfo);
    if (ret != SUCCESS) {
        AUDIO_WARNING_LOG("Get loopback debug info failed, ret:%{public}d", ret);
    }
    return ret;
}

std::string AudioDebugManager::ParserAudioLoopbackDebugInfo(uintptr_t loopbackKey,
    const AudioLoopbackDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioLoopback[" << loopbackKey << "]"
       << " sessionId: " << debugInfo.sessionId
       << ", status: " << debugInfo.status
       << ", mode: " << debugInfo.mode
       << ", outputDeviceType: " << static_cast<int32_t>(debugInfo.outputDeviceType)
       << ", inputDeviceType: " << static_cast<int32_t>(debugInfo.inputDeviceType);
    return ss.str();
}

bool AudioDebugManager::RegisterAudioLoopback(const AudioLoopback *audioLoopback)
{
    if (audioLoopback == nullptr) {
        AUDIO_ERR_LOG("Register loopback failed: audioLoopback is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    audioLoopbacks_.insert(BuildObjectKey(audioLoopback));
    return true;
}

bool AudioDebugManager::UnregisterAudioLoopback(const AudioLoopback *audioLoopback)
{
    if (audioLoopback == nullptr) {
        AUDIO_ERR_LOG("Unregister loopback failed: audioLoopback is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    audioLoopbacks_.erase(BuildObjectKey(audioLoopback));
    return true;
}

bool AudioDebugManager::ShowAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, int32_t fd) const
{
    if (audioLoopback == nullptr) {
        AUDIO_ERR_LOG("Show loopback debug info failed: audioLoopback is nullptr");
        return false;
    }
    const uintptr_t loopbackKey = BuildObjectKey(audioLoopback);
    AudioLoopbackDebugInfo debugInfo;
    if (GetAudioLoopbackDebugInfo(audioLoopback, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Show loopback debug info failed: get info failed, key:%{public}" PRIuPTR, loopbackKey);
        return false;
    }
    const std::string parsedDebugInfo = ParserAudioLoopbackDebugInfo(loopbackKey, debugInfo);
    if (!PrintfAudioDebugInfo(fd, parsedDebugInfo)) {
        AUDIO_WARNING_LOG("Show loopback debug info failed: output failed, key:%{public}" PRIuPTR, loopbackKey);
        return false;
    }
    return true;
}

bool AudioDebugManager::ShowAllAudioLoopbacksDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> loopbackKeys;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        loopbackKeys = audioLoopbacks_;
    }
    AUDIO_INFO_LOG("Show all loopback debug info, count:%{public}zu, fd:%{public}d", loopbackKeys.size(), fd);

    bool ret = true;
    for (const auto key : loopbackKeys) {
        auto *audioLoopback = const_cast<AudioLoopback *>(reinterpret_cast<const AudioLoopback *>(key));
        if (!ShowAudioLoopbackDebugInfo(audioLoopback, fd)) {
            AUDIO_WARNING_LOG("Show loopback debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = false;
        }
    }
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
