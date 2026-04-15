/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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
#ifndef LOG_TAG
#define LOG_TAG "AudioStreamManager"
#endif

#include "audio_stream_manager.h"

#include "audio_errors.h"
#include "audio_common_log.h"
#include "audio_manager_util.h"
#include "audio_policy_manager.h"
#include "audio_utils.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
static const std::map<std::string, AudioEffectMode> effectModeMap = {
    {"EFFECT_NONE", EFFECT_NONE},
    {"EFFECT_DEFAULT", EFFECT_DEFAULT}
};
AudioStreamManager *AudioStreamManager::GetInstance()
{
    static AudioStreamManager audioStreamManager;
    return &audioStreamManager;
}

int32_t AudioStreamManager::RegisterAudioRendererEventListener(const int32_t clientPid,
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    AUDIO_INFO_LOG("client id: %{public}d", clientPid);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));

    std::lock_guard<std::mutex> lock(rendererStateChangeCallbacksMutex_);
    int32_t ret = AudioPolicyManager::GetInstance().RegisterAudioRendererEventListener(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterAudioRendererEventListener failed"));

    rendererStateChangeCallbacks_.push_back(callback);
    return ret;
}

int32_t AudioStreamManager::UnregisterAudioRendererEventListener(const int32_t clientPid)
{
    AUDIO_INFO_LOG("client id: %{public}d", clientPid);

    std::lock_guard<std::mutex> lock(rendererStateChangeCallbacksMutex_);
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterAudioRendererEventListener(
        rendererStateChangeCallbacks_);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterAudioRendererEventListener failed"));

    rendererStateChangeCallbacks_.clear();
    return ret;
}

int32_t AudioStreamManager::RegisterAudioRendererEventListener(
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));

    int32_t ret = AudioPolicyManager::GetInstance().RegisterAudioRendererEventListener(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterAudioRendererEventListener failed"));

    return ret;
}

int32_t AudioStreamManager::UnregisterAudioRendererEventListener(
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    AUDIO_INFO_LOG("in");

    int32_t ret = AudioPolicyManager::GetInstance().UnregisterAudioRendererEventListener(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterAudioRendererEventListener failed"));

    return ret;
}

int32_t AudioStreamManager::RegisterAudioCapturerEventListener(const int32_t clientPid,
    const std::shared_ptr<AudioCapturerStateChangeCallback> &callback)
{
    AUDIO_INFO_LOG("client id: %{public}d", clientPid);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterAudioCapturerEventListener(clientPid, callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterAudioCapturerEventListener failed"));
    return ret;
}

int32_t AudioStreamManager::UnregisterAudioCapturerEventListener(const int32_t clientPid)
{
    AUDIO_INFO_LOG("client id: %{public}d", clientPid);
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterAudioCapturerEventListener(clientPid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterAudioCapturerEventListener failed"));
    return ret;
}

int32_t AudioStreamManager::GetCurrentRendererChangeInfos(
    vector<shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos)
{
    AUDIO_DEBUG_LOG("GetCurrentRendererChangeInfos");
    int32_t ret = AudioPolicyManager::GetInstance().GetCurrentRendererChangeInfos(audioRendererChangeInfos);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetCurrentRendererChangeInfos failed"));
    return ret;
}

int32_t AudioStreamManager::GetCurrentCapturerChangeInfos(
    vector<shared_ptr<AudioCapturerChangeInfo>> &audioCapturerChangeInfos)
{
    AUDIO_DEBUG_LOG("GetCurrentCapturerChangeInfos");
    int32_t ret = AudioPolicyManager::GetInstance().GetCurrentCapturerChangeInfos(audioCapturerChangeInfos);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetCurrentCapturerChangeInfos failed"));
    return ret;
}

static void UpdateEffectInfoArray(SupportedEffectConfig &supportedEffectConfig,
    int32_t i, AudioSceneEffectInfo &audioSceneEffectInfo)
{
    uint32_t j;
    AudioEffectMode audioEffectMode;
    for (j = 0; j < supportedEffectConfig.postProcessNew.stream[i].streamEffectMode.size(); j++) {
        audioEffectMode = effectModeMap.at(supportedEffectConfig.postProcessNew.stream[i].streamEffectMode[j].mode);
        audioSceneEffectInfo.mode.push_back(audioEffectMode);
    }
    auto index = std::find(audioSceneEffectInfo.mode.begin(), audioSceneEffectInfo.mode.end(), 0);
    if (index == audioSceneEffectInfo.mode.end()) {
        audioEffectMode = effectModeMap.at("EFFECT_NONE");
        audioSceneEffectInfo.mode.push_back(audioEffectMode);
    }
    index = std::find(audioSceneEffectInfo.mode.begin(), audioSceneEffectInfo.mode.end(), 1);
    if (index == audioSceneEffectInfo.mode.end()) {
        audioEffectMode = effectModeMap.at("EFFECT_DEFAULT");
        audioSceneEffectInfo.mode.push_back(audioEffectMode);
    }
    std::sort(audioSceneEffectInfo.mode.begin(), audioSceneEffectInfo.mode.end());
}

int32_t AudioStreamManager::GetEffectInfoArray(AudioSceneEffectInfo &audioSceneEffectInfo, StreamUsage streamUsage)
{
    std::string effectScene = AudioManagerUtil::GetEffectSceneName(streamUsage);
    SupportedEffectConfig supportedEffectConfig;
    int32_t ret = AudioPolicyManager::GetInstance().QueryEffectSceneMode(supportedEffectConfig);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "QueryEffectSceneMode failed"));
    uint32_t streamNum = supportedEffectConfig.postProcessNew.stream.size();
    if (streamNum >= 0) {
        int32_t sceneFlag = 0;
        for (uint32_t i = 0; i < streamNum; i++) {
            if (effectScene == supportedEffectConfig.postProcessNew.stream[i].scene) {
                UpdateEffectInfoArray(supportedEffectConfig, i, audioSceneEffectInfo);
                sceneFlag = 1;
                break;
            }
        }
        if (sceneFlag == 0) {
            AudioEffectMode audioEffectMode = effectModeMap.at("EFFECT_NONE");
            audioSceneEffectInfo.mode.push_back(audioEffectMode);
            audioEffectMode = effectModeMap.at("EFFECT_DEFAULT");
            audioSceneEffectInfo.mode.push_back(audioEffectMode);
        }
    }
    return ret;
}

bool AudioStreamManager::IsStreamActive(AudioVolumeType volumeType) const
{
    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_NOTIFICATION:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_RING:
        case STREAM_CAMCORDER:
        case STREAM_NAVIGATION:
            break;
        case STREAM_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
            {
                bool ret = PermissionUtil::VerifySelfPermission();
                CHECK_AND_RETURN_RET_LOG(ret, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
                    ERR_PERMISSION_DENIED, __FUNCTION__, "No system permission for special stream query"),
                    "volumeType=%{public}d. No system permission", volumeType);
                break;
            }
        case STREAM_ALL:
        default:
            AUDIO_ERR_LOG("IsStreamActive: volumeType=%{public}d not supported", volumeType);
            return ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_NOT_SUPPORTED,
                __FUNCTION__, "volumeType not supported");
    }

    return AudioPolicyManager::GetInstance().IsStreamActive(volumeType);
}

bool AudioStreamManager::IsStreamActiveByStreamUsage(StreamUsage streamUsage) const
{
    switch (streamUsage) {
        case STREAM_USAGE_MEDIA:
        case STREAM_USAGE_VOICE_COMMUNICATION:
        case STREAM_USAGE_VOICE_ASSISTANT:
        case STREAM_USAGE_ALARM:
        case STREAM_USAGE_VOICE_MESSAGE:
        case STREAM_USAGE_RINGTONE:
        case STREAM_USAGE_NOTIFICATION:
        case STREAM_USAGE_ACCESSIBILITY:
        case STREAM_USAGE_MOVIE:
        case STREAM_USAGE_GAME:
        case STREAM_USAGE_AUDIOBOOK:
        case STREAM_USAGE_NAVIGATION:
        case STREAM_USAGE_VIDEO_COMMUNICATION:
        case STREAM_USAGE_RANGING:
        case STREAM_USAGE_VOICE_MODEM_COMMUNICATION:
        case STREAM_USAGE_VOICE_RINGTONE:
            break;
        case STREAM_USAGE_SYSTEM:
        case STREAM_USAGE_DTMF:
        case STREAM_USAGE_ENFORCED_TONE:
        case STREAM_USAGE_VOICE_CALL_ASSISTANT:
        case STREAM_USAGE_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_USAGE_ANNOUNCEMENT:
        case STREAM_USAGE_EMERGENCY:
#endif
            {
                bool ret = PermissionUtil::VerifySelfPermission();
                CHECK_AND_RETURN_RET_LOG(ret, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
                    ERR_PERMISSION_DENIED, __FUNCTION__, "No system permission for special usage query"),
                    "streamUsage=%{public}d. No system permission", streamUsage);
                break;
            }
        default:
            AUDIO_ERR_LOG("IsStreamActiveByStreamUsage: streamUsage=%{public}d not supported", streamUsage);
            return ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_NOT_SUPPORTED,
                __FUNCTION__, "streamUsage not supported");
    }
    return AudioPolicyManager::GetInstance().IsStreamActiveByStreamUsage(streamUsage);
}

bool AudioStreamManager::IsFastPlaybackSupported(AudioStreamInfo &streamInfo, StreamUsage usage)
{
    return AudioPolicyManager::GetInstance().IsFastPlaybackSupported(streamInfo, usage);
}

bool AudioStreamManager::IsFastRecordingSupported(AudioStreamInfo &streamInfo, SourceType source)
{
    return AudioPolicyManager::GetInstance().IsFastRecordingSupported(streamInfo, source);
}

bool AudioStreamManager::IsMultichannelPlaybackSupported(AudioStreamInfo &streamInfo, StreamUsage streamUsage)
{
    return AudioPolicyManager::GetInstance().IsMultichannelPlaybackSupported(streamInfo, streamUsage);
}

bool AudioStreamManager::IsDirectPlaybackSupported(AudioStreamInfo &streamInfo, StreamUsage streamUsage)
{
    return AudioPolicyManager::GetInstance().IsDirectPlaybackSupported(streamInfo, streamUsage);
}

bool AudioStreamManager::IsOffloadPlaybackSupported(AudioStreamInfo &streamInfo, StreamUsage streamUsage)
{
    return AudioPolicyManager::GetInstance().IsOffloadPlaybackSupported(streamInfo, streamUsage);
}

int32_t AudioStreamManager::SetOffloadAllowedForUid(uint32_t uid, bool allowed)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetOffloadAllowedForUid(uid, allowed);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetOffloadAllowedForUid failed"));
    return ret;
}

int32_t AudioStreamManager::GetHardwareOutputSamplingRate(std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    int32_t result = 0;

    if (desc == nullptr) {
        desc = std::make_shared<AudioDeviceDescriptor>();
        CHECK_AND_RETURN_RET(desc != nullptr, ReturnClientFault(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
            ERR_INVALID_PARAM, __FUNCTION__, "GetHardwareOutputSamplingRate fail"));
        desc->deviceType_ = DEVICE_TYPE_SPEAKER;
        desc->deviceRole_ = OUTPUT_DEVICE;
    }

    result = AudioPolicyManager::GetInstance().GetHardwareOutputSamplingRate(desc);
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        result, __FUNCTION__, "GetHardwareOutputSamplingRate failed"));
    return result;
}

DirectPlaybackMode AudioStreamManager::GetDirectPlaybackSupport(const AudioStreamInfo &streamInfo,
    const StreamUsage &streamUsage)
{
    CHECK_AND_RETURN_RET(streamUsage > STREAM_USAGE_UNKNOWN && streamUsage < STREAM_USAGE_MAX,
        ReportClientFaultAndReturnDefault<DirectPlaybackMode>(AudioFaultCode::CTRL_QUERY_INVALID_PARAM,
        ERR_INVALID_PARAM, __FUNCTION__, DIRECT_PLAYBACK_NOT_SUPPORTED, "invalid streamUsage"));
    return AudioPolicyManager::GetInstance().GetDirectPlaybackSupport(streamInfo, streamUsage);
}

int32_t AudioStreamManager::SetAudioFormatUnsupportedErrorCallback(
    const std::shared_ptr<AudioFormatUnsupportedErrorCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioFormatUnsupportedErrorCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioFormatUnsupportedErrorCallback failed"));
    return ret;
}

int32_t AudioStreamManager::UnsetAudioFormatUnsupportedErrorCallback()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAudioFormatUnsupportedErrorCallback();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAudioFormatUnsupportedErrorCallback failed"));
    return ret;
}

int32_t AudioStreamManager::GetSupportedAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    int32_t ret = AudioPolicyManager::GetInstance().GetSupportedAudioEffectProperty(propertyArray);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetSupportedAudioEffectProperty failed"));
    return ret;
}

int32_t AudioStreamManager::GetSupportedAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray)
{
    int32_t ret = AudioPolicyManager::GetInstance().GetSupportedAudioEnhanceProperty(propertyArray);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetSupportedAudioEnhanceProperty failed"));
    return ret;
}

int32_t AudioStreamManager::SetAudioEffectProperty(const AudioEffectPropertyArray &propertyArray)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioEffectProperty(propertyArray);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAudioEffectProperty failed"));
    return ret;
}

int32_t AudioStreamManager::GetAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    int32_t ret = AudioPolicyManager::GetInstance().GetAudioEffectProperty(propertyArray);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetAudioEffectProperty failed"));
    return ret;
}

int32_t AudioStreamManager::SetAudioEnhanceProperty(const AudioEnhancePropertyArray &propertyArray)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioEnhanceProperty(propertyArray);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAudioEnhanceProperty failed"));
    return ret;
}

int32_t AudioStreamManager::GetAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray)
{
    int32_t ret = AudioPolicyManager::GetInstance().GetAudioEnhanceProperty(propertyArray);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetAudioEnhanceProperty failed"));
    return ret;
}

bool AudioStreamManager::IsAcousticEchoCancelerSupported(SourceType sourceType)
{
    return AudioPolicyManager::GetInstance().IsAcousticEchoCancelerSupported(sourceType);
}

int32_t AudioStreamManager::ForceStopAudioStream(StopAudioType audioType)
{
    int32_t ret = AudioPolicyManager::GetInstance().ForceStopAudioStream(audioType);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_STOP_EXECUTE_FAIL,
        ret, __FUNCTION__, "ForceStopAudioStream failed"));
    return ret;
}

bool AudioStreamManager::IsCapturerFocusAvailable(const AudioCapturerInfo &capturerInfo)
{
    return AudioPolicyManager::GetInstance().IsCapturerFocusAvailable(capturerInfo);
}

bool AudioStreamManager::IsAudioLoopbackSupported(AudioLoopbackMode mode)
{
    return AudioPolicyManager::GetInstance().IsAudioLoopbackSupported(mode, DEVICE_TYPE_USB_HEADSET) ||
        AudioPolicyManager::GetInstance().IsAudioLoopbackSupported(mode, DEVICE_TYPE_USB_ARM_HEADSET);
}

bool AudioStreamManager::IsIntelligentNoiseReductionEnabledForCurrentDevice(SourceType sourceType)
{
    return AudioPolicyManager::GetInstance().IsIntelligentNoiseReductionEnabledForCurrentDevice(sourceType);
}
} // namespace AudioStandard
} // namespace OHOS
