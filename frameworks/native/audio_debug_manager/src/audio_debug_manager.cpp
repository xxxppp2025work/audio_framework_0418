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

std::string AudioLoopbackStatusToString(AudioLoopbackStatus status)
{
    switch (status) {
        case LOOPBACK_UNAVAILABLE_DEVICE: return "UNAVAILABLE_DEVICE";
        case LOOPBACK_AVAILABLE: return "AVAILABLE";
        default: return "OTHER(" + std::to_string(static_cast<int32_t>(status)) + ")";
    }
}

std::string AudioLoopbackModeToString(AudioLoopbackMode mode)
{
    switch (mode) {
        case LOOPBACK_HARDWARE: return "HARDWARE";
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

void AudioDebugManagerPrivate::LogAudioDebugInfo(const std::string &debugInfo)
{
    AUDIO_INFO_LOG("%{public}s", debugInfo.c_str());
}

int32_t AudioDebugManagerPrivate::WriteAudioDebugInfo(int32_t fd, const std::string &debugInfo)
{
    std::string output = debugInfo + "\n";
    const char *buffer = output.c_str();
    size_t remainSize = output.size();
    while (remainSize > 0) {
        ssize_t writeSize = write(fd, buffer, remainSize);
        if (writeSize <= 0) {
            AUDIO_ERR_LOG("Write debug info failed, fd:%{public}d, writeSize:%{public}zd", fd, writeSize);
            return ERR_OPERATION_FAILED;
        }
        buffer += writeSize;
        remainSize -= static_cast<size_t>(writeSize);
    }
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintfAudioDebugInfo(int32_t fd, const std::string &debugInfo)
{
    if (fd < 0) {
        AUDIO_INFO_LOG("fd is invalid, fallback to log output");
        LogAudioDebugInfo(debugInfo);
        return SUCCESS;
    }
    return WriteAudioDebugInfo(fd, debugInfo);
}

int32_t AudioDebugManagerPrivate::PrintAppAudioDebugInfo(int32_t fd) const
{
    AUDIO_INFO_LOG("Print app audio debug info start, fd:%{public}d", fd);
    int32_t ret = SUCCESS;
    ret = PrintAllAudioRenderersDebugInfo(fd) != SUCCESS ? ERR_OPERATION_FAILED : ret;
    ret = PrintAllAudioCapturersDebugInfo(fd) != SUCCESS ? ERR_OPERATION_FAILED : ret;
    ret = PrintAllAudioLoopbacksDebugInfo(fd) != SUCCESS ? ERR_OPERATION_FAILED : ret;
    if (ret != SUCCESS) {
        AUDIO_WARNING_LOG("Print app audio debug info finished with partial failure");
    }
    return ret;
}

int32_t AudioDebugManagerPrivate::GetAudioRendererDebugInfo(uintptr_t rendererKey,
    AudioRendererDebugInfo &debugInfo) const
{
    std::shared_ptr<AudioRendererDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(rendererMutex_);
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

int32_t AudioDebugManagerPrivate::RegisterAudioRenderer(uintptr_t rendererKey,
    const std::shared_ptr<AudioRendererDebugCallback> &debugCallback)
{
    if (debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register renderer failed: debugCallback is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(rendererMutex_);
    audioRendererDebugCallbacks_[rendererKey] = debugCallback;
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::UnregisterAudioRenderer(uintptr_t rendererKey)
{
    std::lock_guard<std::mutex> lock(rendererMutex_);
    audioRendererDebugCallbacks_.erase(rendererKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAudioRendererDebugInfo(uintptr_t rendererKey, int32_t fd) const
{
    AudioRendererDebugInfo debugInfo;
    if (GetAudioRendererDebugInfo(rendererKey, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print renderer debug info failed: get info failed, key:%{public}" PRIuPTR, rendererKey);
        return ERR_ILLEGAL_STATE;
    }
    const std::string parsedDebugInfo = ParserAudioRendererDebugInfo(debugInfo);
    if (PrintfAudioDebugInfo(fd, parsedDebugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print renderer debug info failed: output failed, key:%{public}" PRIuPTR, rendererKey);
        return ERR_OPERATION_FAILED;
    }
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAllAudioRenderersDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> rendererKeys;
    {
        std::lock_guard<std::mutex> lock(rendererMutex_);
        for (const auto &item : audioRendererDebugCallbacks_) {
            rendererKeys.insert(item.first);
        }
    }
    AUDIO_INFO_LOG("Print all renderer debug info, count:%{public}zu, fd:%{public}d", rendererKeys.size(), fd);

    int32_t ret = SUCCESS;
    for (const auto key : rendererKeys) {
        if (PrintAudioRendererDebugInfo(key, fd) != SUCCESS) {
            AUDIO_WARNING_LOG("Print renderer debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = ERR_OPERATION_FAILED;
        }
    }
    return ret;
}

int32_t AudioDebugManagerPrivate::GetAudioCapturerDebugInfo(uintptr_t capturerKey,
    AudioCapturerDebugInfo &debugInfo) const
{
    std::shared_ptr<AudioCapturerDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(capturerMutex_);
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
    const auto &pipeStream = debugInfo.pipeStreamInfo;
    const auto &timestamp = debugInfo.captureTimestamp;
    const auto deviceType = debugInfo.inputDeviceInfo.getType();
    ss << "audioCapturer {\n"
       << "  streamInfo: {\n"
       << "    streamId: " << debugInfo.sessionId << ",\n"
       << "    samplingRate: " << debugInfo.samplingRate << ",\n"
       << "    channels: " << AudioChannelToString(debugInfo.channels) << ",\n"
       << "    format: " << AudioSampleFormatToString(debugInfo.format) << ",\n"
       << "    encoding: " << AudioEncodingTypeToString(debugInfo.encoding) << ",\n"
       << "    channelLayout: " << static_cast<uint64_t>(debugInfo.channelLayout) << ",\n"
       << "    sourceType: " << SourceTypeToString(debugInfo.sourceType) << ",\n"
       << "    capturerFlag: " << debugInfo.capturerFlag << "\n"
       << "  },\n"
       << "  captureInfo: {\n"
       << "    timestamp(frame: " << timestamp.framePosition
       << ", sec: " << timestamp.time.tv_sec
       << ", nsec: " << timestamp.time.tv_nsec << "),\n"
       << "    bufferSize: " << debugInfo.bufferSize << ",\n"
       << "    overflowCount: " << debugInfo.overflowCount << ",\n"
       << "    muteWhenInterrupted: " << (debugInfo.muteWhenInterrupted ? "true" : "false") << ",\n"
       << "    inputDeviceType: " << static_cast<int32_t>(deviceType) << "\n"
       << "  },\n"
       << "  pipeInfo: {\n"
       << "    pipeRole: " << static_cast<int32_t>(debugInfo.pipeRole) << ",\n"
       << "    pipeStream.samplingRate: " << static_cast<int32_t>(pipeStream.samplingRate) << ",\n"
       << "    pipeStream.channels: " << static_cast<int32_t>(pipeStream.channels) << ",\n"
       << "    pipeStream.format: " << static_cast<int32_t>(pipeStream.format) << ",\n"
       << "    pipeStream.encoding: " << static_cast<int32_t>(pipeStream.encoding) << ",\n"
       << "    pipeStream.channelLayout: " << static_cast<uint64_t>(pipeStream.channelLayout) << "\n"
       << "  }\n"
       << "}";
    return ss.str();
}

int32_t AudioDebugManagerPrivate::RegisterAudioCapturer(uintptr_t capturerKey,
    const std::shared_ptr<AudioCapturerDebugCallback> &debugCallback)
{
    if (debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register capturer failed: debugCallback is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(capturerMutex_);
    audioCapturerDebugCallbacks_[capturerKey] = debugCallback;
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::UnregisterAudioCapturer(uintptr_t capturerKey)
{
    std::lock_guard<std::mutex> lock(capturerMutex_);
    audioCapturerDebugCallbacks_.erase(capturerKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAudioCapturerDebugInfo(uintptr_t capturerKey, int32_t fd) const
{
    AudioCapturerDebugInfo debugInfo;
    if (GetAudioCapturerDebugInfo(capturerKey, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print capturer debug info failed: get info failed, key:%{public}" PRIuPTR, capturerKey);
        return ERR_ILLEGAL_STATE;
    }
    const std::string parsedDebugInfo = ParserAudioCapturerDebugInfo(debugInfo);
    if (PrintfAudioDebugInfo(fd, parsedDebugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print capturer debug info failed: output failed, key:%{public}" PRIuPTR, capturerKey);
        return ERR_OPERATION_FAILED;
    }
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAllAudioCapturersDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> capturerKeys;
    {
        std::lock_guard<std::mutex> lock(capturerMutex_);
        for (const auto &item : audioCapturerDebugCallbacks_) {
            capturerKeys.insert(item.first);
        }
    }
    AUDIO_INFO_LOG("Print all capturer debug info, count:%{public}zu, fd:%{public}d", capturerKeys.size(), fd);

    int32_t ret = SUCCESS;
    for (const auto key : capturerKeys) {
        if (PrintAudioCapturerDebugInfo(key, fd) != SUCCESS) {
            AUDIO_WARNING_LOG("Print capturer debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = ERR_OPERATION_FAILED;
        }
    }
    return ret;
}

int32_t AudioDebugManagerPrivate::GetAudioLoopbackDebugInfo(uintptr_t loopbackKey,
    AudioLoopbackDebugInfo &debugInfo) const
{
    std::shared_ptr<AudioLoopbackDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(loopbackMutex_);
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
       << "    status: " << AudioLoopbackStatusToString(debugInfo.status) << ",\n"
       << "    mode: " << AudioLoopbackModeToString(debugInfo.mode) << "\n"
       << "  },\n"
       << "  deviceInfo: {\n"
       << "    outputDeviceType: " << DeviceTypeToString(debugInfo.outputDeviceType) << ",\n"
       << "    inputDeviceType: " << DeviceTypeToString(debugInfo.inputDeviceType) << "\n"
       << "  }\n"
       << "}";
    return ss.str();
}

int32_t AudioDebugManagerPrivate::RegisterAudioLoopback(uintptr_t loopbackKey,
    const std::shared_ptr<AudioLoopbackDebugCallback> &debugCallback)
{
    if (debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register loopback failed: debugCallback is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(loopbackMutex_);
    audioLoopbackDebugCallbacks_[loopbackKey] = debugCallback;
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::UnregisterAudioLoopback(uintptr_t loopbackKey)
{
    std::lock_guard<std::mutex> lock(loopbackMutex_);
    audioLoopbackDebugCallbacks_.erase(loopbackKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAudioLoopbackDebugInfo(uintptr_t loopbackKey, int32_t fd) const
{
    AudioLoopbackDebugInfo debugInfo;
    if (GetAudioLoopbackDebugInfo(loopbackKey, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print loopback debug info failed: get info failed, key:%{public}" PRIuPTR, loopbackKey);
        return ERR_ILLEGAL_STATE;
    }
    const std::string parsedDebugInfo = ParserAudioLoopbackDebugInfo(debugInfo);
    if (PrintfAudioDebugInfo(fd, parsedDebugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print loopback debug info failed: output failed, key:%{public}" PRIuPTR, loopbackKey);
        return ERR_OPERATION_FAILED;
    }
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAllAudioLoopbacksDebugInfo(int32_t fd) const
{
    std::set<uintptr_t> loopbackKeys;
    {
        std::lock_guard<std::mutex> lock(loopbackMutex_);
        for (const auto &item : audioLoopbackDebugCallbacks_) {
            loopbackKeys.insert(item.first);
        }
    }
    AUDIO_INFO_LOG("Print all loopback debug info, count:%{public}zu, fd:%{public}d", loopbackKeys.size(), fd);

    int32_t ret = SUCCESS;
    for (const auto key : loopbackKeys) {
        if (PrintAudioLoopbackDebugInfo(key, fd) != SUCCESS) {
            AUDIO_WARNING_LOG("Print loopback debug info failed in batch, key:%{public}" PRIuPTR, key);
            ret = ERR_OPERATION_FAILED;
        }
    }
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
