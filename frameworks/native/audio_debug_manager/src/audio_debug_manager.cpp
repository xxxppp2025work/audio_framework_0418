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
#include "audio_stream_enum.h"

namespace OHOS {
namespace AudioStandard {
namespace {

constexpr uint32_t DEBUG_KEY_BASE_VALUE = 999;

const std::map<DeviceType, std::string> DEVICE_TYPE_MAP = {
    {DEVICE_TYPE_NONE, "DEVICE_TYPE_NONE"},
    {DEVICE_TYPE_INVALID, "DEVICE_TYPE_INVALID"},
    {DEVICE_TYPE_EARPIECE, "DEVICE_TYPE_EARPIECE"},
    {DEVICE_TYPE_SPEAKER, "DEVICE_TYPE_SPEAKER"},
    {DEVICE_TYPE_WIRED_HEADSET, "DEVICE_TYPE_WIRED_HEADSET"},
    {DEVICE_TYPE_WIRED_HEADPHONES, "DEVICE_TYPE_WIRED_HEADPHONES"},
    {DEVICE_TYPE_BLUETOOTH_SCO, "DEVICE_TYPE_BLUETOOTH_SCO"},
    {DEVICE_TYPE_BLUETOOTH_A2DP, "DEVICE_TYPE_BLUETOOTH_A2DP"},
    {DEVICE_TYPE_BLUETOOTH_A2DP_IN, "DEVICE_TYPE_BLUETOOTH_A2DP_IN"},
    {DEVICE_TYPE_MIC, "DEVICE_TYPE_MIC"},
    {DEVICE_TYPE_WAKEUP, "DEVICE_TYPE_WAKEUP"},
    {DEVICE_TYPE_USB_HEADSET, "DEVICE_TYPE_USB_HEADSET"},
    {DEVICE_TYPE_DP, "DEVICE_TYPE_DP"},
    {DEVICE_TYPE_REMOTE_CAST, "DEVICE_TYPE_REMOTE_CAST"},
    {DEVICE_TYPE_USB_DEVICE, "DEVICE_TYPE_USB_DEVICE"},
    {DEVICE_TYPE_ACCESSORY, "DEVICE_TYPE_ACCESSORY"},
    {DEVICE_TYPE_REMOTE_DAUDIO, "DEVICE_TYPE_REMOTE_DAUDIO"},
    {DEVICE_TYPE_HEARING_AID, "DEVICE_TYPE_HEARING_AID"},
    {DEVICE_TYPE_HDMI, "DEVICE_TYPE_HDMI"},
    {DEVICE_TYPE_LINE_DIGITAL, "DEVICE_TYPE_LINE_DIGITAL"},
    {DEVICE_TYPE_NEARLINK, "DEVICE_TYPE_NEARLINK"},
    {DEVICE_TYPE_NEARLINK_IN, "DEVICE_TYPE_NEARLINK_IN"},
    {DEVICE_TYPE_BT_SPP, "DEVICE_TYPE_BT_SPP"},
    {DEVICE_TYPE_NEARLINK_PORT, "DEVICE_TYPE_NEARLINK_PORT"},
    {DEVICE_TYPE_FILE_SINK, "DEVICE_TYPE_FILE_SINK"},
    {DEVICE_TYPE_FILE_SOURCE, "DEVICE_TYPE_FILE_SOURCE"},
    {DEVICE_TYPE_DEFAULT, "DEVICE_TYPE_DEFAULT"},
};

const std::map<AudioSampleFormat, std::string> AUDIO_SAMPLE_FORMAT_MAP = {
    {SAMPLE_U8, "SAMPLE_U8"},
    {SAMPLE_S16LE, "SAMPLE_S16LE"},
    {SAMPLE_S24LE, "SAMPLE_S24LE"},
    {SAMPLE_S32LE, "SAMPLE_S32LE"},
    {SAMPLE_F32LE, "SAMPLE_F32LE"},
    {INVALID_WIDTH, "INVALID_WIDTH"},
};

const std::map<AudioEncodingType, std::string> AUDIO_ENCODING_TYPE_MAP = {
    {ENCODING_INVALID, "ENCODING_INVALID"},
    {ENCODING_PCM, "ENCODING_PCM"},
    {ENCODING_AUDIOVIVID, "ENCODING_AUDIOVIVID"},
    {ENCODING_EAC3, "ENCODING_EAC3"},
    {ENCODING_AC3, "ENCODING_AC3"},
    {ENCODING_TRUE_HD, "ENCODING_TRUE_HD"},
    {ENCODING_DTS_HD, "ENCODING_DTS_HD"},
    {ENCODING_DTS_X, "ENCODING_DTS_X"},
    {ENCODING_AUDIOVIVID_DIRECT, "ENCODING_AUDIOVIVID_DIRECT"},
    {ENCODING_AUDIOVIVID_3DA_DIRECT, "ENCODING_AUDIOVIVID_3DA_DIRECT"},
};

const std::map<StreamUsage, std::string> STREAM_USAGE_MAP = {
    {STREAM_USAGE_INVALID, "STREAM_USAGE_INVALID"},
    {STREAM_USAGE_UNKNOWN, "STREAM_USAGE_UNKNOWN"},
    {STREAM_USAGE_MEDIA, "STREAM_USAGE_MEDIA"},
    {STREAM_USAGE_MUSIC, "STREAM_USAGE_MUSIC"},
    {STREAM_USAGE_VOICE_COMMUNICATION, "STREAM_USAGE_VOICE_COMMUNICATION"},
    {STREAM_USAGE_VOICE_ASSISTANT, "STREAM_USAGE_VOICE_ASSISTANT"},
    {STREAM_USAGE_ALARM, "STREAM_USAGE_ALARM"},
    {STREAM_USAGE_VOICE_MESSAGE, "STREAM_USAGE_VOICE_MESSAGE"},
    {STREAM_USAGE_NOTIFICATION_RINGTONE, "STREAM_USAGE_NOTIFICATION_RINGTONE"},
    {STREAM_USAGE_RINGTONE, "STREAM_USAGE_RINGTONE"},
    {STREAM_USAGE_NOTIFICATION, "STREAM_USAGE_NOTIFICATION"},
    {STREAM_USAGE_SYSTEM, "STREAM_USAGE_SYSTEM"},
    {STREAM_USAGE_MOVIE, "STREAM_USAGE_MOVIE"},
    {STREAM_USAGE_GAME, "STREAM_USAGE_GAME"},
    {STREAM_USAGE_AUDIOBOOK, "STREAM_USAGE_AUDIOBOOK"},
    {STREAM_USAGE_NAVIGATION, "STREAM_USAGE_NAVIGATION"},
    {STREAM_USAGE_DTMF, "STREAM_USAGE_DTMF"},
    {STREAM_USAGE_ENFORCED_TONE, "STREAM_USAGE_ENFORCED_TONE"},
    {STREAM_USAGE_ULTRASONIC, "STREAM_USAGE_ULTRASONIC"},
    {STREAM_USAGE_VIDEO_COMMUNICATION, "STREAM_USAGE_VIDEO_COMMUNICATION"},
    {STREAM_USAGE_RANGING, "STREAM_USAGE_RANGING"},
    {STREAM_USAGE_VOICE_MODEM_COMMUNICATION, "STREAM_USAGE_VOICE_MODEM_COMMUNICATION"},
    {STREAM_USAGE_VOICE_RINGTONE, "STREAM_USAGE_VOICE_RINGTONE"},
    {STREAM_USAGE_VOICE_CALL_ASSISTANT, "STREAM_USAGE_VOICE_CALL_ASSISTANT"},
    {STREAM_USAGE_ANNOUNCEMENT, "STREAM_USAGE_ANNOUNCEMENT"},
    {STREAM_USAGE_EMERGENCY, "STREAM_USAGE_EMERGENCY"},
};

const std::map<SourceType, std::string> SOURCE_TYPE_MAP = {
    {SOURCE_TYPE_INVALID, "SOURCE_TYPE_INVALID"},
    {SOURCE_TYPE_MIC, "SOURCE_TYPE_MIC"},
    {SOURCE_TYPE_VOICE_RECOGNITION, "SOURCE_TYPE_VOICE_RECOGNITION"},
    {SOURCE_TYPE_PLAYBACK_CAPTURE, "SOURCE_TYPE_PLAYBACK_CAPTURE"},
    {SOURCE_TYPE_WAKEUP, "SOURCE_TYPE_WAKEUP"},
    {SOURCE_TYPE_VOICE_CALL, "SOURCE_TYPE_VOICE_CALL"},
    {SOURCE_TYPE_VOICE_COMMUNICATION, "SOURCE_TYPE_VOICE_COMMUNICATION"},
    {SOURCE_TYPE_ULTRASONIC, "SOURCE_TYPE_ULTRASONIC"},
    {SOURCE_TYPE_VIRTUAL_CAPTURE, "SOURCE_TYPE_VIRTUAL_CAPTURE"},
    {SOURCE_TYPE_VOICE_MESSAGE, "SOURCE_TYPE_VOICE_MESSAGE"},
    {SOURCE_TYPE_REMOTE_CAST, "SOURCE_TYPE_REMOTE_CAST"},
    {SOURCE_TYPE_VOICE_TRANSCRIPTION, "SOURCE_TYPE_VOICE_TRANSCRIPTION"},
    {SOURCE_TYPE_CAMCORDER, "SOURCE_TYPE_CAMCORDER"},
    {SOURCE_TYPE_UNPROCESSED, "SOURCE_TYPE_UNPROCESSED"},
    {SOURCE_TYPE_EC, "SOURCE_TYPE_EC"},
    {SOURCE_TYPE_MIC_REF, "SOURCE_TYPE_MIC_REF"},
    {SOURCE_TYPE_LIVE, "SOURCE_TYPE_LIVE"},
    {SOURCE_TYPE_OFFLOAD_CAPTURE, "SOURCE_TYPE_OFFLOAD_CAPTURE"},
    {SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT, "SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT"},
};

const std::map<AudioPipeRole, std::string> AUDIO_PIPE_ROLE_MAP = {
    {PIPE_ROLE_OUTPUT, "PIPE_ROLE_OUTPUT"},
    {PIPE_ROLE_INPUT, "PIPE_ROLE_INPUT"},
    {PIPE_ROLE_NONE, "PIPE_ROLE_NONE"},
};

const std::map<AudioStreamType, std::string> AUDIO_STREAM_TYPE_MAP = {
    {STREAM_DEFAULT, "STREAM_DEFAULT"},
    {STREAM_VOICE_CALL, "STREAM_VOICE_CALL"},
    {STREAM_MUSIC, "STREAM_MUSIC"},
    {STREAM_RING, "STREAM_RING"},
    {STREAM_MEDIA, "STREAM_MEDIA"},
    {STREAM_VOICE_ASSISTANT, "STREAM_VOICE_ASSISTANT"},
    {STREAM_SYSTEM, "STREAM_SYSTEM"},
    {STREAM_ALARM, "STREAM_ALARM"},
    {STREAM_NOTIFICATION, "STREAM_NOTIFICATION"},
    {STREAM_BLUETOOTH_SCO, "STREAM_BLUETOOTH_SCO"},
    {STREAM_ENFORCED_AUDIBLE, "STREAM_ENFORCED_AUDIBLE"},
    {STREAM_DTMF, "STREAM_DTMF"},
    {STREAM_TTS, "STREAM_TTS"},
    {STREAM_RECORDING, "STREAM_RECORDING"},
    {STREAM_MOVIE, "STREAM_MOVIE"},
    {STREAM_GAME, "STREAM_GAME"},
    {STREAM_SPEECH, "STREAM_SPEECH"},
    {STREAM_SYSTEM_ENFORCED, "STREAM_SYSTEM_ENFORCED"},
    {STREAM_ULTRASONIC, "STREAM_ULTRASONIC"},
};

const std::map<AudioEffectMode, std::string> AUDIO_EFFECT_MODE_MAP = {
    {EFFECT_NONE, "EFFECT_NONE"},
    {EFFECT_DEFAULT, "EFFECT_DEFAULT"},
};

const std::map<AudioLoopbackStatus, std::string> AUDIO_LOOPBACK_STATUS_MAP = {
    {LOOPBACK_UNAVAILABLE_DEVICE, "LOOPBACK_UNAVAILABLE_DEVICE"},
    {LOOPBACK_UNAVAILABLE_SCENE, "LOOPBACK_UNAVAILABLE_SCENE"},
    {LOOPBACK_AVAILABLE_IDLE, "LOOPBACK_AVAILABLE_IDLE"},
    {LOOPBACK_AVAILABLE_RUNNING, "LOOPBACK_AVAILABLE_RUNNING"},
};

const std::map<AudioLoopbackMode, std::string> AUDIO_LOOPBACK_MODE_MAP = {
    {LOOPBACK_HARDWARE, "LOOPBACK_HARDWARE"},
};

const std::map<AudioFlag, std::string> AUDIO_FLAG_MAP = {
    {AUDIO_FLAG_NONE, "AUDIO_FLAG_NONE"},
    {AUDIO_OUTPUT_FLAG_NORMAL, "AUDIO_OUTPUT_FLAG_NORMAL"},
    {AUDIO_OUTPUT_FLAG_DIRECT, "AUDIO_OUTPUT_FLAG_DIRECT"},
    {AUDIO_OUTPUT_FLAG_HD, "AUDIO_OUTPUT_FLAG_HD"},
    {AUDIO_OUTPUT_FLAG_MULTICHANNEL, "AUDIO_OUTPUT_FLAG_MULTICHANNEL"},
    {AUDIO_OUTPUT_FLAG_LOWPOWER, "AUDIO_OUTPUT_FLAG_LOWPOWER"},
    {AUDIO_OUTPUT_FLAG_FAST, "AUDIO_OUTPUT_FLAG_FAST"},
    {AUDIO_OUTPUT_FLAG_VOIP, "AUDIO_OUTPUT_FLAG_VOIP"},
    {AUDIO_OUTPUT_FLAG_VOIP_FAST, "AUDIO_OUTPUT_FLAG_VOIP_FAST"},
    {AUDIO_OUTPUT_FLAG_HWDECODING, "AUDIO_OUTPUT_FLAG_HWDECODING"},
    {AUDIO_OUTPUT_FLAG_COMPRESS_OFFLOAD, "AUDIO_OUTPUT_FLAG_COMPRESS_OFFLOAD"},
    {AUDIO_OUTPUT_FLAG_MODEM_COMMUNICATION, "AUDIO_OUTPUT_FLAG_MODEM_COMMUNICATION"},
    {AUDIO_OUTPUT_FLAG_3DA_DIRECT, "AUDIO_OUTPUT_FLAG_3DA_DIRECT"},
    {AUDIO_INPUT_FLAG_NORMAL, "AUDIO_INPUT_FLAG_NORMAL"},
    {AUDIO_INPUT_FLAG_FAST, "AUDIO_INPUT_FLAG_FAST"},
    {AUDIO_INPUT_FLAG_VOIP, "AUDIO_INPUT_FLAG_VOIP"},
    {AUDIO_INPUT_FLAG_VOIP_FAST, "AUDIO_INPUT_FLAG_VOIP_FAST"},
    {AUDIO_INPUT_FLAG_WAKEUP, "AUDIO_INPUT_FLAG_WAKEUP"},
    {AUDIO_INPUT_FLAG_AI, "AUDIO_INPUT_FLAG_AI"},
    {AUDIO_INPUT_FLAG_UNPROCESS, "AUDIO_INPUT_FLAG_UNPROCESS"},
    {AUDIO_INPUT_FLAG_ULTRASONIC, "AUDIO_INPUT_FLAG_ULTRASONIC"},
    {AUDIO_INPUT_FLAG_VOICE_RECOGNITION, "AUDIO_INPUT_FLAG_VOICE_RECOGNITION"},
    {AUDIO_INPUT_FLAG_RAW_AI, "AUDIO_INPUT_FLAG_RAW_AI"},
    {AUDIO_INPUT_FLAG_OFFLOAD, "AUDIO_INPUT_FLAG_OFFLOAD"},
};

template<typename T>
std::string EnumToString(const std::map<T, std::string> &enumMap, T key)
{
    auto it = enumMap.find(key);
    if (it != enumMap.end()) {
        return it->second;
    }
    return "UNKNOWN(" + std::to_string(static_cast<int32_t>(key)) + ")";
}

std::string DeviceTypeToString(DeviceType type)
{
    return EnumToString(DEVICE_TYPE_MAP, type);
}

std::string AudioChannelToString(AudioChannel channel)
{
    return std::to_string(static_cast<int32_t>(channel));
}

std::string AudioSampleFormatToString(AudioSampleFormat format)
{
    return EnumToString(AUDIO_SAMPLE_FORMAT_MAP, format);
}

std::string AudioEncodingTypeToString(AudioEncodingType encoding)
{
    return EnumToString(AUDIO_ENCODING_TYPE_MAP, encoding);
}

std::string StreamUsageToString(StreamUsage usage)
{
    return EnumToString(STREAM_USAGE_MAP, usage);
}

std::string SourceTypeToString(SourceType source)
{
    return EnumToString(SOURCE_TYPE_MAP, source);
}

std::string AudioPipeRoleToString(AudioPipeRole role)
{
    return EnumToString(AUDIO_PIPE_ROLE_MAP, role);
}

std::string AudioStreamTypeToString(AudioStreamType type)
{
    return EnumToString(AUDIO_STREAM_TYPE_MAP, type);
}

std::string AudioEffectModeToString(AudioEffectMode mode)
{
    return EnumToString(AUDIO_EFFECT_MODE_MAP, mode);
}

std::string AudioLoopbackStatusToString(AudioLoopbackStatus status)
{
    return EnumToString(AUDIO_LOOPBACK_STATUS_MAP, status);
}

std::string AudioLoopbackModeToString(AudioLoopbackMode mode)
{
    return EnumToString(AUDIO_LOOPBACK_MODE_MAP, mode);
}

std::string RouteFlagToString(uint32_t routeFlag)
{
    // routeFlag is a bitmask of AudioFlag values; try exact match first
    auto it = AUDIO_FLAG_MAP.find(static_cast<AudioFlag>(routeFlag));
    if (it != AUDIO_FLAG_MAP.end()) {
        return it->second;
    }
    // For combined flags, decompose into individual flag names
    std::string result;
    for (const auto &entry : AUDIO_FLAG_MAP) {
        if (entry.first == AUDIO_FLAG_NONE) {
            continue;
        }
        if ((routeFlag & static_cast<uint32_t>(entry.first)) != 0) {
            if (!result.empty()) {
                result += "|";
            }
            result += entry.second;
        }
    }
    if (!result.empty()) {
        return result;
    }
    std::ostringstream oss;
    oss << "UNKNOWN(0x" << std::hex << routeFlag << ")";
    return oss.str();
}
} // namespace

AudioDebugManager &AudioDebugManager::GetInstance()
{
    static AudioDebugManagerPrivate instance;
    return instance;
}

std::atomic<uint32_t> AudioDebugManagerPrivate::debugKeyCounter_{DEBUG_KEY_BASE_VALUE};

uint32_t AudioDebugManagerPrivate::GenerateDebugKey()
{
    uint32_t key = ++debugKeyCounter_;
    AUDIO_INFO_LOG("GenerateDebugKey: %{public}u", key);
    return key;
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

int32_t AudioDebugManagerPrivate::GetAudioRendererDebugInfo(uint32_t rendererKey,
    AudioRendererDebugInfo &debugInfo) const
{
    std::shared_ptr<AudioRendererDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(rendererMutex_);
        auto callbackIter = audioRendererDebugCallbacks_.find(rendererKey);
        if (callbackIter == audioRendererDebugCallbacks_.end() || callbackIter->second == nullptr) {
            AUDIO_WARNING_LOG("Get renderer debug info failed: callback not found, key:%{public}u", rendererKey);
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
       << "    routeFlag: " << RouteFlagToString(debugInfo.routeFlag) << ",\n"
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

int32_t AudioDebugManagerPrivate::RegisterAudioRenderer(uint32_t rendererKey,
    const std::shared_ptr<AudioRendererDebugCallback> &debugCallback)
{
    if (debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register renderer failed: debugCallback is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(rendererMutex_);
    audioRendererDebugCallbacks_[rendererKey] = debugCallback;
    AUDIO_INFO_LOG("Register renderer success, key:%{public}u", rendererKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::UnregisterAudioRenderer(uint32_t rendererKey)
{
    std::lock_guard<std::mutex> lock(rendererMutex_);
    audioRendererDebugCallbacks_.erase(rendererKey);
    AUDIO_INFO_LOG("Unregister renderer, key:%{public}u", rendererKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAudioRendererDebugInfo(uint32_t rendererKey, int32_t fd) const
{
    AudioRendererDebugInfo debugInfo;
    if (GetAudioRendererDebugInfo(rendererKey, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print renderer debug info failed: get info failed, key:%{public}u", rendererKey);
        return ERR_ILLEGAL_STATE;
    }
    const std::string parsedDebugInfo = ParserAudioRendererDebugInfo(debugInfo);
    if (PrintfAudioDebugInfo(fd, parsedDebugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print renderer debug info failed: output failed, key:%{public}u", rendererKey);
        return ERR_OPERATION_FAILED;
    }
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAllAudioRenderersDebugInfo(int32_t fd) const
{
    std::set<uint32_t> rendererKeys;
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
            AUDIO_WARNING_LOG("Print renderer debug info failed in batch, key:%{public}u", key);
            ret = ERR_OPERATION_FAILED;
        }
    }
    return ret;
}

int32_t AudioDebugManagerPrivate::GetAudioCapturerDebugInfo(uint32_t capturerKey,
    AudioCapturerDebugInfo &debugInfo) const
{
    std::shared_ptr<AudioCapturerDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(capturerMutex_);
        auto callbackIter = audioCapturerDebugCallbacks_.find(capturerKey);
        if (callbackIter == audioCapturerDebugCallbacks_.end() || callbackIter->second == nullptr) {
            AUDIO_WARNING_LOG("Get capturer debug info failed: callback not found, key:%{public}u", capturerKey);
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

int32_t AudioDebugManagerPrivate::RegisterAudioCapturer(uint32_t capturerKey,
    const std::shared_ptr<AudioCapturerDebugCallback> &debugCallback)
{
    if (debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register capturer failed: debugCallback is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(capturerMutex_);
    audioCapturerDebugCallbacks_[capturerKey] = debugCallback;
    AUDIO_INFO_LOG("Register capturer success, key:%{public}u", capturerKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::UnregisterAudioCapturer(uint32_t capturerKey)
{
    std::lock_guard<std::mutex> lock(capturerMutex_);
    audioCapturerDebugCallbacks_.erase(capturerKey);
    AUDIO_INFO_LOG("Unregister capturer, key:%{public}u", capturerKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAudioCapturerDebugInfo(uint32_t capturerKey, int32_t fd) const
{
    AudioCapturerDebugInfo debugInfo;
    if (GetAudioCapturerDebugInfo(capturerKey, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print capturer debug info failed: get info failed, key:%{public}u", capturerKey);
        return ERR_ILLEGAL_STATE;
    }
    const std::string parsedDebugInfo = ParserAudioCapturerDebugInfo(debugInfo);
    if (PrintfAudioDebugInfo(fd, parsedDebugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print capturer debug info failed: output failed, key:%{public}u", capturerKey);
        return ERR_OPERATION_FAILED;
    }
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAllAudioCapturersDebugInfo(int32_t fd) const
{
    std::set<uint32_t> capturerKeys;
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
            AUDIO_WARNING_LOG("Print capturer debug info failed in batch, key:%{public}u", key);
            ret = ERR_OPERATION_FAILED;
        }
    }
    return ret;
}

int32_t AudioDebugManagerPrivate::GetAudioLoopbackDebugInfo(uint32_t loopbackKey,
    AudioLoopbackDebugInfo &debugInfo) const
{
    std::shared_ptr<AudioLoopbackDebugCallback> debugCallback = nullptr;
    {
        std::lock_guard<std::mutex> lock(loopbackMutex_);
        auto callbackIter = audioLoopbackDebugCallbacks_.find(loopbackKey);
        if (callbackIter == audioLoopbackDebugCallbacks_.end() || callbackIter->second == nullptr) {
            AUDIO_WARNING_LOG("Get loopback debug info failed: callback not found, key:%{public}u", loopbackKey);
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

int32_t AudioDebugManagerPrivate::RegisterAudioLoopback(uint32_t loopbackKey,
    const std::shared_ptr<AudioLoopbackDebugCallback> &debugCallback)
{
    if (debugCallback == nullptr) {
        AUDIO_ERR_LOG("Register loopback failed: debugCallback is nullptr");
        return ERR_INVALID_PARAM;
    }

    std::lock_guard<std::mutex> lock(loopbackMutex_);
    audioLoopbackDebugCallbacks_[loopbackKey] = debugCallback;
    AUDIO_INFO_LOG("Register loopback success, key:%{public}u", loopbackKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::UnregisterAudioLoopback(uint32_t loopbackKey)
{
    std::lock_guard<std::mutex> lock(loopbackMutex_);
    audioLoopbackDebugCallbacks_.erase(loopbackKey);
    AUDIO_INFO_LOG("Unregister loopback, key:%{public}u", loopbackKey);
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAudioLoopbackDebugInfo(uint32_t loopbackKey, int32_t fd) const
{
    AudioLoopbackDebugInfo debugInfo;
    if (GetAudioLoopbackDebugInfo(loopbackKey, debugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print loopback debug info failed: get info failed, key:%{public}u", loopbackKey);
        return ERR_ILLEGAL_STATE;
    }
    const std::string parsedDebugInfo = ParserAudioLoopbackDebugInfo(debugInfo);
    if (PrintfAudioDebugInfo(fd, parsedDebugInfo) != SUCCESS) {
        AUDIO_WARNING_LOG("Print loopback debug info failed: output failed, key:%{public}u", loopbackKey);
        return ERR_OPERATION_FAILED;
    }
    return SUCCESS;
}

int32_t AudioDebugManagerPrivate::PrintAllAudioLoopbacksDebugInfo(int32_t fd) const
{
    std::set<uint32_t> loopbackKeys;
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
            AUDIO_WARNING_LOG("Print loopback debug info failed in batch, key:%{public}u", key);
            ret = ERR_OPERATION_FAILED;
        }
    }
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
