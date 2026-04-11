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

namespace {
std::string DeviceTypeToString(DeviceType type)
{
    switch (type) {
        case DEVICE_TYPE_NONE: return "NONE";
        case DEVICE_TYPE_EARPIECE: return "EARPIECE";
        case DEVICE_TYPE_SPEAKER: return "SPEAKER";
        case DEVICE_TYPE_WIRED_HEADSET: return "WIRED_HEADSET";
        case DEVICE_TYPE_WIRED_HEADPHONES: return "WIRED_HEADPHONES";
        case DEVICE_TYPE_BLUETOOTH_SCO: return "BLUETOOTH_SCO";
        case DEVICE_TYPE_BLUETOOTH_A2DP: return "BLUETOOTH_A2DP";
        case DEVICE_TYPE_MIC: return "MIC";
        case DEVICE_TYPE_USB_HEADSET: return "USB_HEADSET";
        case DEVICE_TYPE_DISPLAY_PORT: return "DISPLAY_PORT";
        case DEVICE_TYPE_REMOTE_CAST: return "REMOTE_CAST";
        case DEVICE_TYPE_DEFAULT: return "DEFAULT";
        default: return "UNKNOWN(" + std::to_string(static_cast<int32_t>(type)) + ")";
    }
}

std::string AudioChannelToString(AudioChannel channel)
{
    return std::to_string(static_cast<int32_t>(channel));
}

std::string AudioSampleFormatToString(AudioSampleFormat format)
{
    switch (format) {
        case SAMPLE_U8: return "U8";
        case SAMPLE_S16LE: return "S16LE";
        case SAMPLE_S24LE: return "S24LE";
        case SAMPLE_S32LE: return "S32LE";
        case SAMPLE_F32LE: return "F32LE";
        default: return "UNKNOWN(" + std::to_string(static_cast<int32_t>(format)) + ")";
    }
}

std::string AudioEncodingTypeToString(AudioEncodingType encoding)
{
    switch (encoding) {
        case ENCODING_PCM: return "PCM";
        case ENCODING_AUDIO_VIVID: return "AUDIO_VIVID";
        default: return "UNKNOWN(" + std::to_string(static_cast<int32_t>(encoding)) + ")";
    }
}

std::string StreamUsageToString(StreamUsage usage)
{
    switch (usage) {
        case STREAM_USAGE_UNKNOWN: return "UNKNOWN";
        case STREAM_USAGE_MEDIA: return "MEDIA";
        case STREAM_USAGE_MUSIC: return "MUSIC";
        case STREAM_USAGE_VOICE_COMMUNICATION: return "VOICE_COMMUNICATION";
        case STREAM_USAGE_VOICE_ASSISTANT: return "VOICE_ASSISTANT";
        case STREAM_USAGE_ALARM: return "ALARM";
        case STREAM_USAGE_NOTIFICATION: return "NOTIFICATION";
        case STREAM_USAGE_RINGTONE: return "RINGTONE";
        case STREAM_USAGE_SYSTEM: return "SYSTEM";
        default: return "OTHER(" + std::to_string(static_cast<int32_t>(usage)) + ")";
    }
}

std::string SourceTypeToString(SourceType source)
{
    switch (source) {
        case SOURCE_TYPE_MIC: return "MIC";
        case SOURCE_TYPE_VOICE_COMMUNICATION: return "VOICE_COMMUNICATION";
        case SOURCE_TYPE_VOICE_RECOGNITION: return "VOICE_RECOGNITION";
        case SOURCE_TYPE_CAMCORDER: return "CAMCORDER";
        case SOURCE_TYPE_PLAYBACK_CAPTURE: return "PLAYBACK_CAPTURE";
        default: return "OTHER(" + std::to_string(static_cast<int32_t>(source)) + ")";
    }
}

std::string AudioPipeRoleToString(AudioPipeRole role)
{
    switch (role) {
        case PIPE_ROLE_OUTPUT: return "OUTPUT";
        case PIPE_ROLE_INPUT: return "INPUT";
        case PIPE_ROLE_DUPLEX: return "DUPLEX";
        default: return "UNKNOWN(" + std::to_string(static_cast<int32_t>(role)) + ")";
    }
}

std::string AudioStreamTypeToString(AudioStreamType type)
{
    switch (type) {
        case STREAM_DEFAULT: return "DEFAULT";
        case STREAM_VOICE_CALL: return "VOICE_CALL";
        case STREAM_MUSIC: return "MUSIC";
        case STREAM_RING: return "RING";
        case STREAM_MEDIA: return "MEDIA";
        case STREAM_ALARM: return "ALARM";
        case STREAM_NOTIFICATION: return "NOTIFICATION";
        case STREAM_SYSTEM: return "SYSTEM";
        default: return "OTHER(" + std::to_string(static_cast<int32_t>(type)) + ")";
    }
}

std::string AudioEffectModeToString(AudioEffectMode mode)
{
    switch (mode) {
        case EFFECT_NONE: return "NONE";
        case EFFECT_DEFAULT: return "DEFAULT";
        default: return "OTHER(" + std::to_string(static_cast<int32_t>(mode)) + ")";
    }
}
} // namespace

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

bool AudioDebugManagerPrivate::PrintAppAudioDebugInfo(int32_t fd) const
{
    AUDIO_INFO_LOG("Show app audio debug info start, fd:%{public}d", fd);
    bool ret = true;
    ret = PrintAllAudioRenderersDebugInfo(fd) && ret;
    ret = PrintAllAudioCapturersDebugInfo(fd) && ret;
    ret = PrintAllAudioLoopbacksDebugInfo(fd) && ret;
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

std::string AudioDebugManagerPrivate::ParserAudioRendererDebugInfo(
    const AudioRendererDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioRenderer {\n"
       << "  streamInfo: {\n"
       << "    streamId: " << debugInfo.sessionId << ",\n"
       << "    samplingRate: " << debugInfo.samplingRate << ",\n"
       << "    channels: " << AudioChannelToString(debugInfo.channels) << ",\n"
       << "    format: " << AudioSampleFormatToString(debugInfo.format) << ",\n"
       << "    encoding: " << AudioEncodingTypeToString(debugInfo.encoding) << ",\n"
       << "    streamUsage: " << StreamUsageToString(debugInfo.streamUsage) << ",\n"
       << "    rendererFlags: " << debugInfo.rendererFlags << "\n"
       << "  },\n"
       << "  pipeInfo: {\n"
       << "    pipeId: " << debugInfo.pipeId << ",\n"
       << "    pipeRole: " << AudioPipeRoleToString(debugInfo.pipeRole) << ",\n"
       << "    pipeName: " << debugInfo.pipeName << ",\n"
       << "    routeFlag: " << debugInfo.routeFlag << ",\n"
       << "    adapterName: " << debugInfo.adapterName << ",\n"
       << "    pipeFormat: " << debugInfo.pipeFormat << ",\n"
       << "    pipeRate: " << debugInfo.pipeRate << ",\n"
       << "    pipeChannels: " << debugInfo.pipeChannels << ",\n"
       << "    pipeChannelLayout: " << debugInfo.pipeChannelLayout << ",\n"
       << "    pipeDeviceType: " << debugInfo.pipeDeviceType << "\n"
       << "  },\n"
       << "  deviceInfo: {\n"
       << "    mainDeviceType: " << DeviceTypeToString(debugInfo.mainDeviceType) << "\n"
       << "  },\n"
       << "  volumeInfo: {\n"
       << "    volumeType: " << AudioStreamTypeToString(debugInfo.volumeType) << ",\n"
       << "    streamVolume: " << debugInfo.streamVolume << ",\n"
       << "    systemVolume: " << debugInfo.systemVolume << ",\n"
       << "    volume: " << debugInfo.volume << "\n"
       << "  },\n"
       << "  effectInfo: {\n"
       << "    speed: " << debugInfo.speed << ",\n"
       << "    pitch: " << debugInfo.pitch << ",\n"
       << "    effectMode: " << AudioEffectModeToString(debugInfo.effectMode) << "\n"
       << "  },\n"
       << "  interruptInfo: {\n"
       << "    hintType: " << debugInfo.hintType << ",\n"
       << "    historyHintType: " << debugInfo.historyHintType << "\n"
       << "  }\n"
       << "}";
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

bool AudioDebugManagerPrivate::PrintAudioRendererDebugInfo(const AudioRenderer *audioRenderer, int32_t fd) const
{
    if (audioRenderer == nullptr) {
        AUDIO_ERR_LOG("Print renderer debug info failed: audioRenderer is nullptr");
        return false;
    }
    AudioRendererDebugInfo debugInfo;
    if (GetAudioRendererDebugInfo(audioRenderer, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print renderer debug info failed: get info failed");
        return false;
    }
    const std::string parsedDebugInfo = ParserAudioRendererDebugInfo(debugInfo);
    if (!PrintfAudioDebugInfo(fd, parsedDebugInfo)) {
        AUDIO_WARNING_LOG("Print renderer debug info failed: output failed");
        return false;
    }
    return true;
}

bool AudioDebugManagerPrivate::PrintAllAudioRenderersDebugInfo(int32_t fd) const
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
        if (!PrintAudioRendererDebugInfo(reinterpret_cast<const AudioRenderer *>(key), fd)) {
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

std::string AudioDebugManagerPrivate::ParserAudioCapturerDebugInfo(
    const AudioCapturerDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioCapturer {\n"
       << "  streamInfo: {\n"
       << "    streamId: " << debugInfo.sessionId << ",\n"
       << "    samplingRate: " << debugInfo.samplingRate << ",\n"
       << "    channels: " << AudioChannelToString(debugInfo.channels) << ",\n"
       << "    format: " << AudioSampleFormatToString(debugInfo.format) << ",\n"
       << "    encoding: " << AudioEncodingTypeToString(debugInfo.encoding) << ",\n"
       << "    sourceType: " << SourceTypeToString(debugInfo.sourceType) << ",\n"
       << "    capturerFlag: " << debugInfo.capturerFlag << "\n"
       << "  }\n"
       << "}";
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

bool AudioDebugManagerPrivate::PrintAudioCapturerDebugInfo(const AudioCapturer *audioCapturer, int32_t fd) const
{
    if (audioCapturer == nullptr) {
        AUDIO_ERR_LOG("Print capturer debug info failed: audioCapturer is nullptr");
        return false;
    }
    AudioCapturerDebugInfo debugInfo;
    if (GetAudioCapturerDebugInfo(audioCapturer, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print capturer debug info failed: get info failed");
        return false;
    }
    const std::string parsedDebugInfo = ParserAudioCapturerDebugInfo(debugInfo);
    if (!PrintfAudioDebugInfo(fd, parsedDebugInfo)) {
        AUDIO_WARNING_LOG("Print capturer debug info failed: output failed");
        return false;
    }
    return true;
}

bool AudioDebugManagerPrivate::PrintAllAudioCapturersDebugInfo(int32_t fd) const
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
        if (!PrintAudioCapturerDebugInfo(audioCapturer, fd)) {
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

std::string AudioDebugManagerPrivate::ParserAudioLoopbackDebugInfo(
    const AudioLoopbackDebugInfo &debugInfo)
{
    std::stringstream ss;
    ss << "audioLoopback {\n"
       << "  streamInfo: {\n"
       << "    streamId: " << debugInfo.sessionId << "\n"
       << "  },\n"
       << "  statusInfo: {\n"
       << "    status: " << debugInfo.status << ",\n"
       << "    mode: " << debugInfo.mode << "\n"
       << "  },\n"
       << "  deviceInfo: {\n"
       << "    outputDeviceType: " << DeviceTypeToString(debugInfo.outputDeviceType) << ",\n"
       << "    inputDeviceType: " << DeviceTypeToString(debugInfo.inputDeviceType) << "\n"
       << "  }\n"
       << "}";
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

bool AudioDebugManagerPrivate::PrintAudioLoopbackDebugInfo(AudioLoopback *audioLoopback, int32_t fd) const
{
    if (audioLoopback == nullptr) {
        AUDIO_ERR_LOG("Print loopback debug info failed: audioLoopback is nullptr");
        return false;
    }
    AudioLoopbackDebugInfo debugInfo;
    if (GetAudioLoopbackDebugInfo(audioLoopback, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print loopback debug info failed: get info failed");
        return false;
    }
    const std::string parsedDebugInfo = ParserAudioLoopbackDebugInfo(debugInfo);
    if (!PrintfAudioDebugInfo(fd, parsedDebugInfo)) {
        AUDIO_WARNING_LOG("Show loopback debug info failed: output failed, key:%{public}" PRIuPTR, loopbackKey);
        return false;
    }
    return true;
}

bool AudioDebugManagerPrivate::PrintAllAudioLoopbacksDebugInfo(int32_t fd) const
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
        if (!PrintAudioLoopbackDebugInfo(audioLoopback, fd)) {
            AUDIO_WARNING_LOG("Show loopback debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = false;
        }
    }
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
