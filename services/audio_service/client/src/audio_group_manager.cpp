/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioGroupManager"
#endif

#include "audio_errors.h"
#include "audio_policy_manager.h"
#include "audio_service_log.h"
#include "iservice_registry.h"
#include "system_ability_definition.h"
#include "audio_utils.h"

#include "audio_group_manager.h"
#include "client_fault_reporter.h"
#include "istandard_audio_service.h"

namespace OHOS {
namespace AudioStandard {
static sptr<IStandardAudioService> g_sProxy = nullptr;
namespace {
int32_t ReturnStatusOrFault(uint32_t faultCode, int32_t ret, const char *funcName, const std::string &extraInfo)
{
    if (ret != SUCCESS) {
        return ReturnClientFault(faultCode, ret, funcName, extraInfo);
    }
    return ret;
}

int32_t ReturnLegacyQueryOrReport(int32_t value, const char *funcName, const std::string &extraInfo)
{
    if (value < SUCCESS) {
        return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, value, funcName, extraInfo);
    }
    return value;
}
} // namespace

AudioGroupManager::AudioGroupManager(int32_t groupId) : groupId_(groupId)
{
}
AudioGroupManager::~AudioGroupManager()
{
    AUDIO_DEBUG_LOG("AudioGroupManager start");
    if (cbClientId_ != -1) {
        UnsetRingerModeCallback(cbClientId_);
        cbClientId_ = -1;
    }
}

int32_t AudioGroupManager::SetVolume(AudioVolumeType volumeType, int32_t volume, int32_t volumeFlag, int32_t uid)
{
    std::lock_guard<std::mutex> lock(volumeMutex_);
    if (connectType_ == CONNECT_TYPE_DISTRIBUTED) {
        std::string condition = "EVENT_TYPE=1;VOLUME_GROUP_ID=" + std::to_string(groupId_) + ";AUDIO_VOLUME_TYPE="
            + std::to_string(volumeType) + ";";
        std::string value = std::to_string(volume);
        g_sProxy->SetAudioParameter(netWorkId_, AudioParamKey::VOLUME, condition, value);
        return SUCCESS;
    }

    AUDIO_INFO_LOG("SetSystemVolume: volumeType[%{public}d], volume[%{public}d], flag[%{public}d]",
        volumeType, volume, volumeFlag);

    /* Validate volume type and return INVALID_PARAMS error */
    switch (volumeType) {
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_RING:
        case STREAM_MUSIC:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_ASSISTANT:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("SetVolume: volumeType[%{public}d] is not supported", volumeType);
            return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    /* Call Audio Policy SetSystemVolumeLevel */
    int32_t ret = AudioPolicyManager::GetInstance().SetSystemVolumeLevel(volumeType, volume, false, volumeFlag, uid);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__, "SetVolume failed");
}

AudioStreamType AudioGroupManager::GetActiveVolumeType(const int32_t clientUid)
{
    return AudioPolicyManager::GetInstance().GetSystemActiveVolumeType(clientUid);
}

int32_t AudioGroupManager::GetVolume(AudioVolumeType volumeType, int32_t uid)
{
    if (connectType_ == CONNECT_TYPE_DISTRIBUTED) {
        std::string condition = "EVENT_TYPE=1;VOLUME_GROUP_ID=" + std::to_string(groupId_) + ";AUDIO_VOLUME_TYPE="
            + std::to_string(volumeType) + ";";
        std::string value;
        CHECK_AND_RETURN_RET(g_sProxy != nullptr, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__, "g_sProxy is nullptr"));
        g_sProxy->GetAudioParameter(netWorkId_, AudioParamKey::VOLUME, condition, value);
        int32_t convertValue = 0;
        CHECK_AND_RETURN_RET(StringConverter(value, convertValue), ReportClientFaultAndReturnDefault<int32_t>(
            AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL, ERROR, __FUNCTION__, 0, "convert invalid value"));
        return convertValue;
    }

    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
                AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
                "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("GetVolume volumeType=%{public}d not supported", volumeType);
            return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
                ERR_NOT_SUPPORTED, __FUNCTION__, "volumeType is not supported");
    }

    int32_t volume = AudioPolicyManager::GetInstance().GetSystemVolumeLevel(volumeType, uid);
    return ReturnLegacyQueryOrReport(volume, __FUNCTION__, "GetVolume failed");
}

int32_t AudioGroupManager::GetMaxVolume(AudioVolumeType volumeType)
{
    if (!IsAlived()) {
        CHECK_AND_RETURN_RET(g_sProxy != nullptr, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERR_OPERATION_FAILED, __FUNCTION__,
            "GetMaxVolume service unavailable"));
    }
    if (connectType_ == CONNECT_TYPE_DISTRIBUTED) {
        std::string condition = "EVENT_TYPE=3;VOLUME_GROUP_ID=" + std::to_string(groupId_) + ";AUDIO_VOLUME_TYPE=" +
            std::to_string(volumeType) + ";";
        std::string value;
        g_sProxy->GetAudioParameter(netWorkId_, AudioParamKey::VOLUME, condition, value);
        int32_t convertValue = 0;
        CHECK_AND_RETURN_RET(StringConverter(value, convertValue), ReportClientFaultAndReturnDefault<int32_t>(
            AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL, ERROR, __FUNCTION__, 0, "convert invalid value"));
        return convertValue;
    }

    if (volumeType == STREAM_ALL) {
        bool ret = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied"));
    }

    if (volumeType == STREAM_ULTRASONIC) {
        bool ret = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied for ultrasonic"));
    }
    int32_t maxVolume = AudioPolicyManager::GetInstance().GetMaxVolumeLevel(volumeType);
    return ReturnLegacyQueryOrReport(maxVolume, __FUNCTION__, "GetMaxVolume failed");
}

int32_t AudioGroupManager::GetMinVolume(AudioVolumeType volumeType)
{
    if (!IsAlived()) {
        CHECK_AND_RETURN_RET(g_sProxy != nullptr, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERR_OPERATION_FAILED, __FUNCTION__,
            "GetMinVolume service unavailable"));
    }
    if (connectType_ == CONNECT_TYPE_DISTRIBUTED) {
        std::string condition = "EVENT_TYPE=2;VOLUME_GROUP_ID=" + std::to_string(groupId_) + ";AUDIO_VOLUME_TYPE" +
            std::to_string(volumeType) + ";";
        std::string value;
        g_sProxy->GetAudioParameter(netWorkId_, AudioParamKey::VOLUME, condition, value);
        int32_t convertValue = 0;
        CHECK_AND_RETURN_RET(StringConverter(value, convertValue), ReportClientFaultAndReturnDefault<int32_t>(
            AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL, ERROR, __FUNCTION__, 0, "convert invalid value"));
        return convertValue;
    }

    if (volumeType == STREAM_ALL) {
        bool ret = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied"));
    }

    if (volumeType == STREAM_ULTRASONIC) {
        bool ret = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied for ultrasonic"));
    }
    int32_t minVolume = AudioPolicyManager::GetInstance().GetMinVolumeLevel(volumeType);
    return ReturnLegacyQueryOrReport(minVolume, __FUNCTION__, "GetMinVolume failed");
}

int32_t AudioGroupManager::SetMute(AudioVolumeType volumeType, bool mute, const DeviceType &deviceType)
{
    std::lock_guard<std::mutex> lock(volumeMutex_);
    if (connectType_ == CONNECT_TYPE_DISTRIBUTED) {
        std::string conditon = "EVENT_TYPE=4;VOLUME_GROUP_ID=" + std::to_string(groupId_) + ";AUDIO_VOLUME_TYPE="
            + std::to_string(volumeType) + ";";
        std::string value = mute ? "1" : "0";
        g_sProxy->SetAudioParameter(netWorkId_, AudioParamKey::VOLUME, conditon, value);
        return SUCCESS;
    }

    if (deviceType != DEVICE_TYPE_NONE) {
        AUDIO_INFO_LOG("SetMute: deviceType [%{public}d], mute [%{public}d]", deviceType, mute);
    }

    AUDIO_INFO_LOG("SetStreamMute: volumeType [%{public}d], mute [%{public}d]", volumeType, mute);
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
        case STREAM_ULTRASONIC:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
        case STREAM_ALL:
            break;
        default:
            AUDIO_ERR_LOG("volumeType [%{public}d] is not supported", volumeType);
            return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    /* Call Audio Policy SetStreamMute */
    int32_t ret = AudioPolicyManager::GetInstance().SetStreamMute(volumeType, mute, false, deviceType);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__, "SetMute failed");
}

int32_t AudioGroupManager::IsStreamMute(AudioVolumeType volumeType, bool &isMute)
{
    AUDIO_DEBUG_LOG("GetMute Client");
    if (connectType_ == CONNECT_TYPE_DISTRIBUTED) {
        std::string condition = "EVENT_TYPE=4;VOLUME_GROUP_ID=" + std::to_string(groupId_) + ";AUDIO_VOLUME_TYPE="
            + std::to_string(volumeType) + ";";
        CHECK_AND_RETURN_RET(g_sProxy != nullptr, ReturnClientFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE,
            ERROR, __FUNCTION__, "g_sProxy is nullptr"));
        std::string ret;
        g_sProxy->GetAudioParameter(netWorkId_, AudioParamKey::VOLUME, condition, ret);
        isMute = (ret == "1" ? true : false);
        return SUCCESS;
    }

    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType [%{public}d] is not supported", volumeType);
            return ReturnClientFault(AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    isMute = AudioPolicyManager::GetInstance().GetStreamMute(volumeType);
    return SUCCESS;
}

int32_t AudioGroupManager::Init()
{
    // init networkId_
    std::string netWorkId;
    int32_t ret = AudioPolicyManager::GetInstance().GetNetworkIdByGroupId(groupId_, netWorkId);
    if (ret == SUCCESS) {
        netWorkId_ = netWorkId;
        connectType_ = netWorkId_ == LOCAL_NETWORK_ID ? CONNECT_TYPE_LOCAL : CONNECT_TYPE_DISTRIBUTED;
        AUDIO_INFO_LOG("AudioGroupManager::init set networkId %{public}s.", netWorkId_.c_str());
    } else {
        AUDIO_ERR_LOG("AudioGroupManager::init failed, has no valid group");
        return ReturnClientFault(AudioFaultCode::CTRL_CREATE_RESULT_INVALID, ERROR, __FUNCTION__,
            "failed, has no valid group");
    }

    // init g_sProxy
    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    CHECK_AND_RETURN_RET(samgr != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE,
        ERROR, __FUNCTION__, "AudioSystemManager::init failed"));

    sptr<IRemoteObject> object = samgr->GetSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID);
    CHECK_AND_RETURN_RET(object != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CREATE_OBJECT_NULL,
        ERROR, __FUNCTION__, "AudioSystemManager::object is NULL."));
    g_sProxy = iface_cast<IStandardAudioService>(object);
    if (g_sProxy == nullptr) {
        AUDIO_DEBUG_LOG("AudioSystemManager::init g_sProxy is NULL.");
        return ReturnClientFault(AudioFaultCode::CTRL_CREATE_RESULT_INVALID, ERROR, __FUNCTION__,
            "AudioSystemManager::init g_sProxy is NULL.");
    } else {
        AUDIO_DEBUG_LOG("AudioSystemManager::init g_sProxy is assigned.");
        return SUCCESS;
    }
}
// LCOV_EXCL_STOP

bool AudioGroupManager::IsAlived()
{
    if (g_sProxy == nullptr) {
        Init();
    }

    return (g_sProxy != nullptr) ? true : false;
}

int32_t AudioGroupManager::GetGroupId()
{
    return groupId_;
}

int32_t AudioGroupManager::SetRingerModeCallback(const int32_t clientId,
    const std::shared_ptr<AudioRingerModeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "AudioSystemManager: callback is nullptr"));

    cbClientId_ = clientId;

    int32_t ret = AudioPolicyManager::GetInstance().SetRingerModeCallback(clientId, callback, API_9);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "SetRingerModeCallback failed");
}

int32_t AudioGroupManager::UnsetRingerModeCallback(const int32_t clientId) const
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetRingerModeCallback(clientId);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnsetRingerModeCallback(all) failed");
}

int32_t AudioGroupManager::UnsetRingerModeCallback(const int32_t clientId,
    const std::shared_ptr<AudioRingerModeCallback> &callback) const
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetRingerModeCallback(clientId, callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnsetRingerModeCallback failed");
}

int32_t AudioGroupManager::SetRingerMode(AudioRingerMode ringMode) const
{
    AUDIO_INFO_LOG("ringer mode: %{public}d", ringMode);
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED,
        ERROR, __FUNCTION__, "SetRingerMode is only supported for LOCAL_NETWORK_ID"));
    /* Call Audio Policy SetRingerMode */
    int32_t ret = AudioPolicyManager::GetInstance().SetRingerMode(ringMode);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__, "SetRingerMode failed");
}

AudioRingerMode AudioGroupManager::GetRingerMode() const
{
    /* Call Audio Policy GetRingerMode */
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReportClientFaultAndReturnDefault<AudioRingerMode>(
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERROR, __FUNCTION__, AudioRingerMode::RINGER_MODE_NORMAL,
        "GetRingerMode is only supported for LOCAL_NETWORK_ID"));
    return (AudioPolicyManager::GetInstance().GetRingerMode());
}

int32_t AudioGroupManager::SetMicrophoneMute(bool isMute)
{
    /* Call Audio Policy GetRingerMode */
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED,
        ERROR, __FUNCTION__, "SetMicrophoneMute is only supported for LOCAL_NETWORK_ID"));
    int32_t ret = AudioPolicyManager::GetInstance().SetMicrophoneMuteAudioConfig(isMute);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetMicrophoneMute failed");
}

int32_t AudioGroupManager::SetMicrophoneMutePersistent(const bool isMute, const PolicyType type)
{
    AUDIO_INFO_LOG("Set persistent mic mute state, isMute is %{public}d", isMute);
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED,
        ERROR, __FUNCTION__, "SetMicrophoneMutePersistent is only supported for LOCAL_NETWORK_ID"));
    int32_t ret = AudioPolicyManager::GetInstance().SetMicrophoneMutePersistent(isMute, type);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetMicrophoneMutePersistent failed");
}

bool AudioGroupManager::GetPersistentMicMuteState()
{
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReturnClientFaultBool(
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERROR, __FUNCTION__,
        "GetPersistentMicMuteState is only supported for LOCAL_NETWORK_ID"));
    return AudioPolicyManager::GetInstance().GetPersistentMicMuteState();
}

bool AudioGroupManager::IsMicrophoneMuteLegacy()
{
    /* Call Audio Policy GetRingerMode */
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReturnClientFaultBool(
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERROR, __FUNCTION__,
        "IsMicrophoneMuteLegacy is only supported for LOCAL_NETWORK_ID"));
    return AudioPolicyManager::GetInstance().IsMicrophoneMuteLegacy();
}

bool AudioGroupManager::IsMicrophoneMute()
{
    /* Call Audio Policy GetRingerMode */
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReturnClientFaultBool(
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERROR, __FUNCTION__,
        "IsMicrophoneMute is only supported for LOCAL_NETWORK_ID"));
    return AudioPolicyManager::GetInstance().IsMicrophoneMute();
}

int32_t AudioGroupManager::SetMicStateChangeCallback(
    const std::shared_ptr<AudioManagerMicStateChangeCallback> &callback)
{
    AUDIO_INFO_LOG("Entered AudioRoutingManager::%{public}s", __func__);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "setMicrophoneMuteCallback::callback is null"));
    int32_t clientId = static_cast<int32_t>(getpid());
    int32_t ret = AudioPolicyManager::GetInstance().SetMicStateChangeCallback(clientId, callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "SetMicStateChangeCallback failed");
}

int32_t AudioGroupManager::UnsetMicStateChangeCallback(
    const std::shared_ptr<AudioManagerMicStateChangeCallback> &callback)
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetMicStateChangeCallback(callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnsetMicStateChangeCallback failed");
}

bool AudioGroupManager::IsVolumeUnadjustable()
{
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReturnClientFaultBool(
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERROR, __FUNCTION__,
        "IsVolumeUnadjustable is only supported for LOCAL_NETWORK_ID"));
    return AudioPolicyManager::GetInstance().IsVolumeUnadjustable();
}

int32_t AudioGroupManager::AdjustVolumeByStep(VolumeAdjustType adjustType)
{
    int32_t ret = AudioPolicyManager::GetInstance().AdjustVolumeByStep(adjustType);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "AdjustVolumeByStep failed");
}

int32_t AudioGroupManager::AdjustSystemVolumeByStep(AudioVolumeType volumeType, VolumeAdjustType adjustType)
{
    int32_t ret = AudioPolicyManager::GetInstance().AdjustSystemVolumeByStep(volumeType, adjustType);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "AdjustSystemVolumeByStep failed");
}

float AudioGroupManager::GetSystemVolumeInDb(AudioVolumeType volumeType, int32_t volumeLevel, DeviceType deviceType)
{
    /* Call Audio Policy GetSystemVolumeInDb */
    CHECK_AND_RETURN_RET(netWorkId_ == LOCAL_NETWORK_ID, ReportClientFaultAndReturnDefault<float>(
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERROR, __FUNCTION__, static_cast<float>(ERROR),
        "GetSystemVolumeInDb is only supported for LOCAL_NETWORK_ID"));
    return AudioPolicyManager::GetInstance().GetSystemVolumeInDb(volumeType, volumeLevel, deviceType);
}

float AudioGroupManager::GetMaxAmplitude(const int32_t deviceId)
{
    return AudioPolicyManager::GetInstance().GetMaxAmplitude(deviceId);
}
} // namespace AudioStandard
} // namespace OHOS
