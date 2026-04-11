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

#include "audio_debug_manager_private.h"

#include <cinttypes>
#include <set>
#include <sstream>
#include <string>
#include <unistd.h>

#ifndef LOG_TAG
#define LOG_TAG "AudioDebugManager"
#endif

#include "audio_errors.h"
#include "audio_renderer_log.h"

namespace OHOS {
namespace AudioStandard {
AudioDebugManager &AudioDebugManager::GetInstance()
{
    static AudioDebugManagerPrivate instance;
    return instance;
}

uintptr_t AudioDebugManagerPrivate::BuildObjectKey(const void *ptr)
{
    return reinterpret_cast<uintptr_t>(ptr);
}

void AudioDebugManagerPrivate::LogAudioDebugInfo(const std::string &debugInfo)
{
    AUDIO_INFO_LOG("%{public}s", debugInfo.c_str());
}

bool AudioDebugManagerPrivate::WriteAudioDebugInfo(int32_t fd, const std::string &debugInfo)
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

bool AudioDebugManagerPrivate::PrintfAudioDebugInfo(int32_t fd, const std::string &debugInfo)
{
    if (fd < 0) {
        AUDIO_INFO_LOG("fd is invalid, fallback to log output");
        LogAudioDebugInfo(debugInfo);
        return true;
    }
    return WriteAudioDebugInfo(fd, debugInfo);
}

bool AudioDebugManagerPrivate::ShowAppAudioDebugInfo(int32_t fd) const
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

int32_t AudioDebugManagerPrivate::GetAudioRendererDebugInfo(const AudioRenderer *audioRenderer,
    AudioRendererDebugInfo &debugInfo) const
{
    if (audioRenderer == nullptr) {
        AUDIO_ERR_LOG("Get renderer debug info failed: audioRenderer is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::shared_ptr<AudioRendererDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(rendererMutex_);
        const uintptr_t rendererKey = BuildObjectKey(audioRenderer);
        auto callbackIter = audioRendererDebugCallbacks_.find(rendererKey);
        if (callbackIter == audioRendererDebugCallbacks_.end() || callbackIter->second == nullptr) {
            AUDIO_WARNING_LOG("Get renderer debug info failed: callback not found, key:%{public}" PRIuPTR, rendererKey);
            return ERR_ILLEGAL_STATE;
        }
        debugCallback = callbackIter->second;
    }

    int32_t ret = debugCallback->GetRendererDebugInfo(debugInfo);
    if (ret != SUCCESS) {
        AUDIO_WARNING_LOG("Get renderer debug info failed, ret:%{public}d", ret);
    }
    return ret;
}

std::string AudioDebugManagerPrivate::ParserAudiorendererDebugInfo(uintptr_t rendererKey,
    const AudioRendererDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioRenderer[" << rendererKey << "]\n"
       << "  sessionId: " << debugInfo.sessionId << "\n"
       << "  samplingRate: " << debugInfo.samplingRate << "\n"
       << "  channels: " << static_cast<int32_t>(debugInfo.channels) << "\n"
       << "  format: " << static_cast<int32_t>(debugInfo.format) << "\n"
       << "  encoding: " << static_cast<int32_t>(debugInfo.encoding) << "\n"
       << "  streamUsage: " << static_cast<int32_t>(debugInfo.streamUsage) << "\n"
       << "  rendererFlags: " << debugInfo.rendererFlags << "\n"
       << "  speed: " << debugInfo.speed << "\n"
       << "  pitch: " << debugInfo.pitch << "\n"
       << "  effectMode: " << static_cast<int32_t>(debugInfo.effectMode) << "\n"
       << "  pipeId: " << debugInfo.pipeId << "\n"
       << "  paIndex: " << debugInfo.paIndex << "\n"
       << "  pipeRole: " << static_cast<int32_t>(debugInfo.pipeRole) << "\n"
       << "  pipeName: " << debugInfo.pipeName << "\n"
       << "  routeFlag: " << debugInfo.routeFlag << "\n"
       << "  adapterName: " << debugInfo.adapterName << "\n"
       << "  moduleName: " << debugInfo.moduleName << "\n"
       << "  pipeFormat: " << debugInfo.pipeFormat << "\n"
       << "  pipeRate: " << debugInfo.pipeRate << "\n"
       << "  pipeChannels: " << debugInfo.pipeChannels << "\n"
       << "  pipeChannelLayout: " << debugInfo.pipeChannelLayout << "\n"
       << "  pipeDeviceType: " << debugInfo.pipeDeviceType << "\n"
       << "  mainDeviceType: " << static_cast<int32_t>(debugInfo.mainDeviceType) << "\n"
       << "  networkId: " << debugInfo.networkId << "\n"
       << "  macAddress: " << debugInfo.macAddress << "\n"
       << "  volumeType: " << static_cast<int32_t>(debugInfo.volumeType) << "\n"
       << "  streamVolume: " << debugInfo.streamVolume << "\n"
       << "  systemVolume: " << debugInfo.systemVolume << "\n"
       << "  volume: " << debugInfo.volume << "\n"
       << "  hintType: " << debugInfo.hintType << "\n"
       << "  historyHintType: " << debugInfo.historyHintType;
    return ss.str();
}

bool AudioDebugManagerPrivate::RegisterAudioRenderer(const AudioRenderer *audioRenderer,
    const std::shared_ptr<AudioRendererDebugCallback> &debugCallback)
{
    if (audioRenderer == nullptr || debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register renderer failed: invalid input");
        return false;
    }

    std::lock_guard<std::mutex> lock(rendererMutex_);
    audioRendererDebugCallbacks_[BuildObjectKey(audioRenderer)] = debugCallback;
    return true;
}

bool AudioDebugManagerPrivate::UnregisterAudioRenderer(const AudioRenderer *audioRenderer)
{
    if (audioRenderer == nullptr) {
        AUDIO_ERR_LOG("Unregister renderer failed: audioRenderer is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(rendererMutex_);
    audioRendererDebugCallbacks_.erase(BuildObjectKey(audioRenderer));
    return true;
}

bool AudioDebugManagerPrivate::ShowAudioRendererDebugInfo(const AudioRenderer *audioRenderer, int32_t fd) const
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

bool AudioDebugManagerPrivate::ShowAllAudioRenderersDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> rendererKeys;
    {
        std::lock_guard<std::mutex> lock(rendererMutex_);
        for (const auto &item : audioRendererDebugCallbacks_) {
            rendererKeys.insert(item.first);
        }
    }
    AUDIO_INFO_LOG("Show all renderer debug info, count:%{public}zu, fd:%{public}d", rendererKeys.size(), fd);

    bool ret = true;
    for (const auto key : rendererKeys) {
        if (!ShowAudioRendererDebugInfo(reinterpret_cast<const AudioRenderer *>(key), fd)) {
            AUDIO_WARNING_LOG("Show renderer debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = false;
        }
    }
    return ret;
}

int32_t AudioDebugManagerPrivate::GetAudioCapturerDebugInfo(const AudioCapturer *audioCapturer,
    AudioCapturerDebugInfo &debugInfo) const
{
    if (audioCapturer == nullptr) {
        AUDIO_ERR_LOG("Get capturer debug info failed: audioCapturer is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::shared_ptr<AudioCapturerDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(capturerMutex_);
        const uintptr_t capturerKey = BuildObjectKey(audioCapturer);
        auto callbackIter = audioCapturerDebugCallbacks_.find(capturerKey);
        if (callbackIter == audioCapturerDebugCallbacks_.end() || callbackIter->second == nullptr) {
            AUDIO_WARNING_LOG("Get capturer debug info failed: callback not found, key:%{public}" PRIuPTR, capturerKey);
            return ERR_ILLEGAL_STATE;
        }
        debugCallback = callbackIter->second;
    }

    int32_t ret = debugCallback->GetCapturerDebugInfo(debugInfo);
    if (ret != SUCCESS) {
        AUDIO_WARNING_LOG("Get capturer debug info failed, ret:%{public}d", ret);
    }
    return ret;
}

std::string AudioDebugManagerPrivate::ParserAudioCapturerDebugInfo(uintptr_t capturerKey,
    const AudioCapturerDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioCapturer[" << capturerKey << "]\n"
       << "  sessionId: " << debugInfo.sessionId << "\n"
       << "  samplingRate: " << debugInfo.samplingRate << "\n"
       << "  channels: " << static_cast<int32_t>(debugInfo.channels) << "\n"
       << "  format: " << static_cast<int32_t>(debugInfo.format) << "\n"
       << "  encoding: " << static_cast<int32_t>(debugInfo.encoding) << "\n"
       << "  channelLayout: " << static_cast<uint64_t>(debugInfo.channelLayout) << "\n"
       << "  sourceType: " << static_cast<int32_t>(debugInfo.sourceType) << "\n"
       << "  capturerFlag: " << debugInfo.capturerFlag << "\n"
       << "  timestamp(frame: " << debugInfo.captureTimestamp.framePosition
       << ", sec: " << debugInfo.captureTimestamp.time.tv_sec
       << ", nsec: " << debugInfo.captureTimestamp.time.tv_nsec << " )\n"
       << "  bufferSize: " << debugInfo.bufferSize << "\n"
       << "  overflowCount: " << debugInfo.overflowCount << "\n"
       << "  muteWhenInterrupted: " << (debugInfo.muteWhenInterrupted ? "true" : "false") << "\n"
       << "  inputDeviceType: " << static_cast<int32_t>(debugInfo.inputDeviceInfo.getType()) << "\n"
       << "  pipeRole: " << static_cast<int32_t>(debugInfo.pipeRole) << "\n"
       << "  pipeStream.sampleRate: " << static_cast<int32_t>(debugInfo.pipeStreamInfo.samplingRate) << "\n"
       << "  pipeStream.channels: " << static_cast<int32_t>(debugInfo.pipeStreamInfo.channels) << "\n"
       << "  pipeStream.format: " << static_cast<int32_t>(debugInfo.pipeStreamInfo.format) << "\n"
       << "  pipeStream.encoding: " << static_cast<int32_t>(debugInfo.pipeStreamInfo.encoding) << "\n"
       << "  pipeStream.channelLayout: " << static_cast<uint64_t>(debugInfo.pipeStreamInfo.channelLayout);
    return ss.str();
}


bool AudioDebugManagerPrivate::RegisterAudioCapturer(const AudioCapturer *audioCapturer,
    const std::shared_ptr<AudioCapturerDebugCallback> &debugCallback)
{
    if (audioCapturer == nullptr || debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register capturer failed: invalid input");
        return false;
    }

    std::lock_guard<std::mutex> lock(capturerMutex_);
    audioCapturerDebugCallbacks_[BuildObjectKey(audioCapturer)] = debugCallback;
    return true;
}

bool AudioDebugManagerPrivate::UnregisterAudioCapturer(const AudioCapturer *audioCapturer)
{
    if (audioCapturer == nullptr) {
        AUDIO_ERR_LOG("Unregister capturer failed: audioCapturer is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(capturerMutex_);
    audioCapturerDebugCallbacks_.erase(BuildObjectKey(audioCapturer));
    return true;
}

bool AudioDebugManagerPrivate::ShowAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, int32_t fd) const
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

bool AudioDebugManagerPrivate::ShowAllAudioCapturersDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> capturerKeys;
    {
        std::lock_guard<std::mutex> lock(capturerMutex_);
        for (const auto &item : audioCapturerDebugCallbacks_) {
            capturerKeys.insert(item.first);
        }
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

int32_t AudioDebugManagerPrivate::GetAudioLoopbackDebugInfo(AudioLoopback *audioLoopback,
    AudioLoopbackDebugInfo &debugInfo) const
{
    if (audioLoopback == nullptr) {
        AUDIO_ERR_LOG("Get loopback debug info failed: audioLoopback is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::shared_ptr<AudioLoopbackDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(loopbackMutex_);
        const uintptr_t loopbackKey = BuildObjectKey(audioLoopback);
        auto callbackIter = audioLoopbackDebugCallbacks_.find(loopbackKey);
        if (callbackIter == audioLoopbackDebugCallbacks_.end() || callbackIter->second == nullptr) {
            AUDIO_WARNING_LOG("Get loopback debug info failed: callback not found, key:%{public}" PRIuPTR, loopbackKey);
            return ERR_ILLEGAL_STATE;
        }
        debugCallback = callbackIter->second;
    }

    int32_t ret = debugCallback->GetLoopbackDebugInfo(debugInfo);
    if (ret != SUCCESS) {
        AUDIO_WARNING_LOG("Get loopback debug info failed, ret:%{public}d", ret);
    }
    return ret;
}

std::string AudioDebugManagerPrivate::ParserAudioLoopbackDebugInfo(uintptr_t loopbackKey,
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

bool AudioDebugManagerPrivate::RegisterAudioLoopback(const AudioLoopback *audioLoopback,
    const std::shared_ptr<AudioLoopbackDebugCallback> &debugCallback)
{
    if (audioLoopback == nullptr || debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register loopback failed: invalid input");
        return false;
    }

    std::lock_guard<std::mutex> lock(loopbackMutex_);
    audioLoopbackDebugCallbacks_[BuildObjectKey(audioLoopback)] = debugCallback;
    return true;
}

bool AudioDebugManagerPrivate::UnregisterAudioLoopback(const AudioLoopback *audioLoopback)
{
    if (audioLoopback == nullptr) {
        AUDIO_ERR_LOG("Unregister loopback failed: audioLoopback is nullptr");
        return false;
    }

    std::lock_guard<std::mutex> lock(loopbackMutex_);
    audioLoopbackDebugCallbacks_.erase(BuildObjectKey(audioLoopback));
    return true;
}

bool AudioDebugManagerPrivate::ShowAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, int32_t fd) const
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

bool AudioDebugManagerPrivate::ShowAllAudioLoopbacksDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> loopbackKeys;
    {
        std::lock_guard<std::mutex> lock(loopbackMutex_);
        for (const auto &item : audioLoopbackDebugCallbacks_) {
            loopbackKeys.insert(item.first);
        }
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
