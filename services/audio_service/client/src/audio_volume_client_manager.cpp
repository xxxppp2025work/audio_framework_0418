/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include "audio_volume_client_manager.h"
#include "audio_common_log.h"
#include "audio_errors.h"
#include "audio_policy_manager.h"
#include "audio_utils.h"
#include "ipc_skeleton.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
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

AudioVolumeClientManager &AudioVolumeClientManager::GetInstance()
{
    static AudioVolumeClientManager instance;
    return instance;
}

AudioVolumeClientManager::AudioVolumeClientManager()
{
}

AudioVolumeClientManager::~AudioVolumeClientManager()
{
    if (volumeChangeClientPid_ != -1) {
        AUDIO_DEBUG_LOG("UnregisterVolumeKeyEventCallback");
        (void)UnregisterVolumeKeyEventCallback(volumeChangeClientPid_);
        (void)UnregisterStreamVolumeChangeCallback(volumeChangeClientPid_);
        (void)UnregisterSystemVolumeChangeCallback(volumeChangeClientPid_);
        (void)UnregisterVolumeDegreeCallback(volumeChangeClientPid_);
    }
}

int32_t AudioVolumeClientManager::SetVolume(AudioVolumeType volumeType, int32_t volumeLevel, int32_t uid)
{
    HILOG_COMM_INFO("[SetVolume]SetSystemVolume: volumeType[%{public}d], volumeLevel[%{public}d]",
        volumeType, volumeLevel);
    std::lock_guard<std::mutex> lock(volumeMutex_);

    /* Validate volumeType and return INVALID_PARAMS error */
    switch (volumeType) {
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_RING:
        case STREAM_MUSIC:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_VOICE_RING:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType[%{public}d] is not supported", volumeType);
            return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    /* Call Audio Policy SetSystemVolumeLevel */
    int32_t ret = AudioPolicyManager::GetInstance().SetSystemVolumeLevel(volumeType, volumeLevel, uid == 0, 0, uid);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__, "SetVolume failed");
}

int32_t AudioVolumeClientManager::SetVolumeWithDevice(AudioVolumeType volumeType, int32_t volumeLevel,
    DeviceType deviceType)
{
    AUDIO_INFO_LOG("%{public}s: volumeType[%{public}d], volumeLevel[%{public}d], deviceType[%{public}d]",
        __func__, volumeType, volumeLevel, deviceType);
    std::lock_guard<std::mutex> lock(volumeMutex_);

    /* Validate volumeType and return INVALID_PARAMS error */
    switch (volumeType) {
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_RING:
        case STREAM_MUSIC:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_VOICE_RING:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType[%{public}d] is not supported", volumeType);
            return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    /* Call Audio Policy SetSystemVolumeLevel */
    int32_t ret = AudioPolicyManager::GetInstance().SetSystemVolumeLevelWithDevice(volumeType, volumeLevel,
        deviceType);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetVolumeWithDevice failed");
}

int32_t AudioVolumeClientManager::GetVolume(AudioVolumeType volumeType, int32_t uid) const
{
    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_RING:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
                AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
                "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType[%{public}d] is not supported", volumeType);
            return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
                ERR_NOT_SUPPORTED, __FUNCTION__, "volumeType is not supported");
    }

    int32_t volumeLevel = AudioPolicyManager::GetInstance().GetSystemVolumeLevel(volumeType, uid);
    return ReturnLegacyQueryOrReport(volumeLevel, __FUNCTION__, "GetVolume failed");
}

int32_t AudioVolumeClientManager::SetLowPowerVolume(int32_t streamId, float volume) const
{
    AUDIO_INFO_LOG("streamId:%{public}d, vol:%{public}f.", streamId, volume);
    CHECK_AND_RETURN_RET((volume >= 0) && (volume <= 1.0), ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__, "Invalid Volume Input!"));

    int32_t ret = AudioPolicyManager::GetInstance().SetLowPowerVolume(streamId, volume);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetLowPowerVolume failed");
}

float AudioVolumeClientManager::GetLowPowerVolume(int32_t streamId) const
{
    return AudioPolicyManager::GetInstance().GetLowPowerVolume(streamId);
}

float AudioVolumeClientManager::GetSingleStreamVolume(int32_t streamId) const
{
    return AudioPolicyManager::GetInstance().GetSingleStreamVolume(streamId);
}

int32_t AudioVolumeClientManager::GetMaxVolume(AudioVolumeType volumeType)
{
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

int32_t AudioVolumeClientManager::GetMinVolume(AudioVolumeType volumeType)
{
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

int32_t AudioVolumeClientManager::GetDeviceMaxVolume(AudioVolumeType volumeType, DeviceType deviceType)
{
    if (volumeType == STREAM_ALL) {
        bool ret1 = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret1, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied"));
    }

    if (volumeType == STREAM_ULTRASONIC) {
        bool ret2 = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret2, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied for ultrasonic"));
    }

    int32_t maxVolume = AudioPolicyManager::GetInstance().GetMaxVolumeLevel(volumeType, deviceType);
    return ReturnLegacyQueryOrReport(maxVolume, __FUNCTION__, "GetDeviceMaxVolume failed");
}

int32_t AudioVolumeClientManager::GetDeviceMinVolume(AudioVolumeType volumeType, DeviceType deviceType)
{
    if (volumeType == STREAM_ALL) {
        bool ret1 = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret1, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied"));
    }

    if (volumeType == STREAM_ULTRASONIC) {
        bool ret2 = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret2, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied for ultrasonic"));
    }

    int32_t minVolume = AudioPolicyManager::GetInstance().GetMinVolumeLevel(volumeType, deviceType);
    return ReturnLegacyQueryOrReport(minVolume, __FUNCTION__, "GetDeviceMinVolume failed");
}

int32_t AudioVolumeClientManager::SetMute(AudioVolumeType volumeType, bool mute, const DeviceType &deviceType)
{
    AUDIO_INFO_LOG("SetStreamMute for volumeType [%{public}d], mute [%{public}d]", volumeType, mute);
    std::lock_guard<std::mutex> lock(volumeMutex_);
    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_RING:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType=%{public}d not supported", volumeType);
            return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    /* Call Audio Policy SetStreamMute */
    int32_t ret = AudioPolicyManager::GetInstance().SetStreamMute(volumeType, mute, true, deviceType);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__, "SetMute failed");
}

bool AudioVolumeClientManager::IsStreamMute(AudioVolumeType volumeType) const
{
    AUDIO_DEBUG_LOG("AudioVolumeClientManager::GetMute Client");

    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_RING:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType=%{public}d not supported", volumeType);
            return ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    return AudioPolicyManager::GetInstance().GetStreamMute(volumeType);
}


bool AudioVolumeClientManager::IsStreamActive(AudioVolumeType volumeType) const
{
    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_RING:
        case STREAM_CAMCORDER:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        case STREAM_ALL:
        default:
            AUDIO_ERR_LOG("volumeType=%{public}d not supported", volumeType);
            return ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    return AudioPolicyManager::GetInstance().IsStreamActive(volumeType);
}

float AudioVolumeClientManager::GetVolumeInUnitOfDb(AudioVolumeType volumeType, int32_t volumeLevel, DeviceType device)
{
    AUDIO_INFO_LOG("enter AudioVolumeClientManager::GetVolumeInUnitOfDb");
    return AudioPolicyManager::GetInstance().GetSystemVolumeInDb(volumeType, volumeLevel, device);
}

int32_t AudioVolumeClientManager::SetMicrophoneMute(bool isMute)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetMicrophoneMute(isMute);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetMicrophoneMute failed");
}

int32_t AudioVolumeClientManager::SetVoiceRingtoneMute(bool isMute)
{
    AUDIO_INFO_LOG("Set Voice Ringtone is %{public}d", isMute);
    int32_t ret = AudioPolicyManager::GetInstance().SetVoiceRingtoneMute(isMute);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetVoiceRingtoneMute failed");
}

bool AudioVolumeClientManager::IsMicrophoneMute()
{
    std::shared_ptr<AudioGroupManager> groupManager = GetGroupManager(DEFAULT_VOLUME_GROUP_ID);
    CHECK_AND_RETURN_RET(groupManager != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERROR, __FUNCTION__, "failed, groupManager is null"));
    return groupManager->IsMicrophoneMuteLegacy();
}

std::shared_ptr<AudioGroupManager> AudioVolumeClientManager::GetGroupManager(int32_t groupId)
{
    std::lock_guard<std::mutex> lock(groupManagerMapMutex_);
    std::vector<std::shared_ptr<AudioGroupManager>>::iterator iter = groupManagerMap_.begin();
    while (iter != groupManagerMap_.end()) {
        if ((*iter)->GetGroupId() == groupId) {
            return *iter;
        } else {
            iter++;
        }
    }

    std::shared_ptr<AudioGroupManager> groupManager = std::make_shared<AudioGroupManager>(groupId);
    if (groupManager->Init() == SUCCESS) {
        groupManagerMap_.push_back(groupManager);
    } else {
        groupManager = nullptr;
    }
    return groupManager;
}

int32_t AudioVolumeClientManager::RegisterVolumeKeyEventCallback(const int32_t clientPid,
    const std::shared_ptr<VolumeKeyEventCallback> &callback, API_VERSION api_v)
{
    AUDIO_DEBUG_LOG("AudioVolumeClientManager RegisterVolumeKeyEventCallback");

    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "RegisterVolumeKeyEventCallbackcallback is nullptr"));
    volumeChangeClientPid_ = clientPid;

    int32_t ret = AudioPolicyManager::GetInstance().SetVolumeKeyEventCallback(clientPid, callback, api_v);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "RegisterVolumeKeyEventCallback failed");
}

int32_t AudioVolumeClientManager::UnregisterVolumeKeyEventCallback(const int32_t clientPid,
    const std::shared_ptr<VolumeKeyEventCallback> &callback)
{
    AUDIO_DEBUG_LOG("UnregisterVolumeKeyEventCallback");
    int32_t ret = AudioPolicyManager::GetInstance().UnsetVolumeKeyEventCallback(callback);
    if (!ret) {
        AUDIO_DEBUG_LOG("UnsetVolumeKeyEventCallback success");
    }
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnregisterVolumeKeyEventCallback failed");
}

int32_t AudioVolumeClientManager::RegisterVolumeDegreeCallback(const int32_t clientPid,
    const std::shared_ptr<VolumeKeyEventCallback> &callback, API_VERSION api_v)
{
    AUDIO_DEBUG_LOG("register");

    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    volumeChangeClientPid_ = clientPid;

    int32_t ret = AudioPolicyManager::GetInstance().SetVolumeDegreeCallback(clientPid, callback, api_v);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "RegisterVolumeDegreeCallback failed");
}

int32_t AudioVolumeClientManager::UnregisterVolumeDegreeCallback(const int32_t clientPid,
    const std::shared_ptr<VolumeKeyEventCallback> &callback)
{
    AUDIO_DEBUG_LOG("unregister");
    int32_t ret = AudioPolicyManager::GetInstance().UnsetVolumeDegreeCallback(callback);
    if (!ret) {
        AUDIO_DEBUG_LOG("success");
    }
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnregisterVolumeDegreeCallback failed");
}

int32_t AudioVolumeClientManager::RegisterSystemVolumeChangeCallback(const int32_t clientPid,
    const std::shared_ptr<SystemVolumeChangeCallback> &callback)
{
    AUDIO_DEBUG_LOG("AudioVolumeClientManager RegisterSystemVolumeChangeCallback");

    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "RegisterSystemVolumeChangeCallback callback is nullptr"));
    volumeChangeClientPid_ = clientPid;

    int32_t ret = AudioPolicyManager::GetInstance().SetSystemVolumeChangeCallback(clientPid, callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "RegisterSystemVolumeChangeCallback failed");
}

int32_t AudioVolumeClientManager::UnregisterSystemVolumeChangeCallback(const int32_t clientPid,
    const std::shared_ptr<SystemVolumeChangeCallback> &callback)
{
    AUDIO_DEBUG_LOG("UnregisterSystemVolumeChangeCallback");
    int32_t ret = AudioPolicyManager::GetInstance().UnsetSystemVolumeChangeCallback(callback);
    if (!ret) {
        AUDIO_DEBUG_LOG("UnsetSystemVolumeChangeCallback success");
    }
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnregisterSystemVolumeChangeCallback failed");
}

int32_t AudioVolumeClientManager::SetVolumeDegree(AudioVolumeType volumeType, int32_t degree, int32_t uid)
{
    AUDIO_INFO_LOG("volumeType[%{public}d], volumeDegree[%{public}d]", volumeType, degree);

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
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
                ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType[%{public}d] is not supported", volumeType);
            return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "volumeType is not supported");
    }

    int32_t ret = AudioPolicyManager::GetInstance().SetSystemVolumeDegree(volumeType, degree, 0, uid);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetVolumeDegree failed");
}

int32_t AudioVolumeClientManager::GetVolumeDegree(AudioVolumeType volumeType, int32_t uid)
{
    switch (volumeType) {
        case STREAM_MUSIC:
        case STREAM_RING:
        case STREAM_VOICE_CALL:
        case STREAM_VOICE_COMMUNICATION:
        case STREAM_VOICE_ASSISTANT:
        case STREAM_ALARM:
        case STREAM_SYSTEM:
        case STREAM_ACCESSIBILITY:
        case STREAM_VOICE_RING:
#ifdef FEATURE_AUDIO_ZONE
        case STREAM_NAVIGATION:
#endif
            break;
        // SystemAPI
        case STREAM_NOTIFICATION:
        case STREAM_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_ANNOUNCEMENT:
        case STREAM_EMERGENCY:
#endif
        case STREAM_ALL:{
            bool ret = PermissionUtil::VerifySelfPermission();
            CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
                AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
                "self permission denied"));
            break;
        }
        default:
            AUDIO_ERR_LOG("volumeType[%{public}d] is not supported", volumeType);
            return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
                ERR_NOT_SUPPORTED, __FUNCTION__, "volumeType is not supported");
    }

    int32_t degree = AudioPolicyManager::GetInstance().GetSystemVolumeDegree(volumeType, uid);
    return ReturnLegacyQueryOrReport(degree, __FUNCTION__, "GetVolumeDegree failed");
}

int32_t AudioVolumeClientManager::GetMinVolumeDegree(AudioVolumeType volumeType)
{
    if (volumeType == STREAM_ALL ||
        volumeType == STREAM_ULTRASONIC) {
        bool ret = PermissionUtil::VerifySelfPermission();
        CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
            AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
            "self permission denied"));
    }

    int32_t minDegree = AudioPolicyManager::GetInstance().GetMinVolumeDegree(volumeType);
    return ReturnLegacyQueryOrReport(minDegree, __FUNCTION__, "GetMinVolumeDegree failed");
}

int32_t AudioVolumeClientManager::UpdateSafeVolumeByStrMode()
{
    AUDIO_INFO_LOG("AudioVolumeClientManager::UpdateSafeVolumeByStrMode");
    int32_t ret = AudioPolicyManager::GetInstance().UpdateSafeVolumeByStrMode();
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "UpdateSafeVolumeByStrMode failed");
}

int32_t AudioVolumeClientManager::GetMaxVolumeByUsage(StreamUsage streamUsage)
{
    AUDIO_INFO_LOG("GetMaxVolumeByUsage for streamUsage [%{public}d]", streamUsage);
    switch (streamUsage) {
        case STREAM_USAGE_UNKNOWN:
        case STREAM_USAGE_MUSIC:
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
            break;
        case STREAM_USAGE_SYSTEM:
        case STREAM_USAGE_DTMF:
        case STREAM_USAGE_ENFORCED_TONE:
        case STREAM_USAGE_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_USAGE_ANNOUNCEMENT:
        case STREAM_USAGE_EMERGENCY:
#endif
            {
                bool ret = PermissionUtil::VerifySelfPermission();
                CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
                    AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
                    "self permission denied"));
                break;
            }
        default:
            AUDIO_ERR_LOG("streamUsage=%{public}d not supported", streamUsage);
            return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
                ERR_NOT_SUPPORTED, __FUNCTION__, "streamUsage is not supported");
    }
    int32_t maxVolume = AudioPolicyManager::GetInstance().GetMaxVolumeLevelByUsage(streamUsage);
    return ReturnLegacyQueryOrReport(maxVolume, __FUNCTION__, "GetMaxVolumeByUsage failed");
}

int32_t AudioVolumeClientManager::GetMinVolumeByUsage(StreamUsage streamUsage)
{
    AUDIO_INFO_LOG("GetMinVolumeByUsage for streamUsage [%{public}d]", streamUsage);
    switch (streamUsage) {
        case STREAM_USAGE_UNKNOWN:
        case STREAM_USAGE_MUSIC:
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
            break;
        case STREAM_USAGE_SYSTEM:
        case STREAM_USAGE_DTMF:
        case STREAM_USAGE_ENFORCED_TONE:
        case STREAM_USAGE_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_USAGE_ANNOUNCEMENT:
        case STREAM_USAGE_EMERGENCY:
#endif
            {
                bool ret = PermissionUtil::VerifySelfPermission();
                CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
                    AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
                    "self permission denied"));
                break;
            }
        default:
            AUDIO_ERR_LOG("streamUsage=%{public}d not supported", streamUsage);
            return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
                ERR_NOT_SUPPORTED, __FUNCTION__, "streamUsage is not supported");
    }
    int32_t minVolume = AudioPolicyManager::GetInstance().GetMinVolumeLevelByUsage(streamUsage);
    return ReturnLegacyQueryOrReport(minVolume, __FUNCTION__, "GetMinVolumeByUsage failed");
}

int32_t AudioVolumeClientManager::GetVolumeByUsage(StreamUsage streamUsage)
{
    AUDIO_INFO_LOG("GetVolumeByUsage for streamUsage [%{public}d]", streamUsage);
    switch (streamUsage) {
        case STREAM_USAGE_UNKNOWN:
        case STREAM_USAGE_MUSIC:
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
            break;
        case STREAM_USAGE_SYSTEM:
        case STREAM_USAGE_DTMF:
        case STREAM_USAGE_ENFORCED_TONE:
        case STREAM_USAGE_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_USAGE_ANNOUNCEMENT:
        case STREAM_USAGE_EMERGENCY:
#endif
            {
                bool ret = PermissionUtil::VerifySelfPermission();
                CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnLegacy(
                    AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__,
                    "self permission denied"));
                break;
            }
        default:
            AUDIO_ERR_LOG("streamUsage=%{public}d not supported", streamUsage);
            return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
                ERR_NOT_SUPPORTED, __FUNCTION__, "streamUsage is not supported");
    }
    int32_t volume = AudioPolicyManager::GetInstance().GetVolumeLevelByUsage(streamUsage);
    return ReturnLegacyQueryOrReport(volume, __FUNCTION__, "GetVolumeByUsage failed");
}

int32_t AudioVolumeClientManager::IsStreamMuteByUsage(StreamUsage streamUsage, bool &isMute)
{
    AUDIO_INFO_LOG("IsStreamMuteByUsage for streamUsage [%{public}d]", streamUsage);
    switch (streamUsage) {
        case STREAM_USAGE_UNKNOWN:
        case STREAM_USAGE_MUSIC:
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
            break;
        case STREAM_USAGE_SYSTEM:
        case STREAM_USAGE_DTMF:
        case STREAM_USAGE_ENFORCED_TONE:
        case STREAM_USAGE_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_USAGE_ANNOUNCEMENT:
        case STREAM_USAGE_EMERGENCY:
#endif
            {
                bool ret = PermissionUtil::VerifySelfPermission();
                CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
                    ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
                break;
            }
        default:
            AUDIO_ERR_LOG("streamUsage=%{public}d not supported", streamUsage);
            return ReturnClientFault(AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
                "streamUsage is not supported");
    }
    isMute = AudioPolicyManager::GetInstance().GetStreamMuteByUsage(streamUsage);
    return SUCCESS;
}

float AudioVolumeClientManager::GetVolumeInDbByStream(StreamUsage streamUsage,
    int32_t volumeLevel, DeviceType deviceType)
{
    AUDIO_INFO_LOG("GetVolumeInDbByStream for streamUsage [%{public}d]", streamUsage);
    switch (streamUsage) {
        case STREAM_USAGE_UNKNOWN:
        case STREAM_USAGE_MUSIC:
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
            break;
        case STREAM_USAGE_SYSTEM:
        case STREAM_USAGE_DTMF:
        case STREAM_USAGE_ENFORCED_TONE:
        case STREAM_USAGE_ULTRASONIC:
#ifdef MULTI_ALARM_LEVEL
        case STREAM_USAGE_ANNOUNCEMENT:
        case STREAM_USAGE_EMERGENCY:
#endif
            {
                bool ret = PermissionUtil::VerifySelfPermission();
                CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnDefault<float>(
                    AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__, 0.0f,
                    "self permission denied"));
                break;
            }
        default:
            AUDIO_ERR_LOG("streamUsage=%{public}d not supported", streamUsage);
            return ReportClientFaultAndReturnDefault<float>(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
                ERR_NOT_SUPPORTED, __FUNCTION__, 0.0f, "streamUsage is not supported");
    }
    return AudioPolicyManager::GetInstance().GetVolumeInDbByStream(streamUsage, volumeLevel, deviceType);
}

std::vector<AudioVolumeType> AudioVolumeClientManager::GetSupportedAudioVolumeTypes()
{
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnDefault<std::vector<AudioVolumeType>>(
        AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__, {},
        "self permission denied"));
    AUDIO_INFO_LOG("enter AudioVolumeClientManager::GetSupportedAudioVolumeTypes");
    return AudioPolicyManager::GetInstance().GetSupportedAudioVolumeTypes();
}

AudioVolumeType AudioVolumeClientManager::GetAudioVolumeTypeByStreamUsage(StreamUsage streamUsage)
{
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnDefault<AudioVolumeType>(
        AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__, STREAM_DEFAULT,
        "self permission denied"));
    AUDIO_INFO_LOG("enter AudioVolumeClientManager::GetAudioVolumeTypeByStreamUsage");
    return AudioPolicyManager::GetInstance().GetAudioVolumeTypeByStreamUsage(streamUsage);
}

std::vector<StreamUsage> AudioVolumeClientManager::GetStreamUsagesByVolumeType(AudioVolumeType audioVolumeType)
{
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReportClientFaultAndReturnDefault<std::vector<StreamUsage>>(
        AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED, ERR_PERMISSION_DENIED, __FUNCTION__, {},
        "self permission denied"));
    AUDIO_INFO_LOG("enter AudioVolumeClientManager::GetStreamUsagesByVolumeType");
    return AudioPolicyManager::GetInstance().GetStreamUsagesByVolumeType(audioVolumeType);
}


int32_t AudioVolumeClientManager::RegisterStreamVolumeChangeCallback(const int32_t clientPid,
    const std::set<StreamUsage> &streamUsages, const std::shared_ptr<StreamVolumeChangeCallback> &callback)
{
    AUDIO_DEBUG_LOG("register StreamVolumeChangeCallback clientPid:%{public}d", clientPid);

    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    volumeChangeClientPid_ = clientPid;

    int32_t ret = AudioPolicyManager::GetInstance().SetStreamVolumeChangeCallback(clientPid, streamUsages, callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "RegisterStreamVolumeChangeCallback failed");
}

int32_t AudioVolumeClientManager::UnregisterStreamVolumeChangeCallback(const int32_t clientPid,
    const std::shared_ptr<StreamVolumeChangeCallback> &callback)
{
    AUDIO_DEBUG_LOG("unregister StreamVolumeChangeCallback clientPid:%{public}d", clientPid);
    int32_t ret = AudioPolicyManager::GetInstance().UnsetStreamVolumeChangeCallback(callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnregisterStreamVolumeChangeCallback failed");
}

int32_t AudioVolumeClientManager::SetDeviceAbsVolumeSupported(const std::string &macAddress, const bool support,
    int32_t volume)
{
    AUDIO_INFO_LOG("AudioVolumeClientManager::SetDeviceAbsVolumeSupported");
    int32_t ret = AudioPolicyManager::GetInstance().SetDeviceAbsVolumeSupported(macAddress, support, volume);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetDeviceAbsVolumeSupported failed");
}

int32_t AudioVolumeClientManager::SetAdjustVolumeForZone(int32_t zoneId)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetAdjustVolumeForZone(zoneId);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetAdjustVolumeForZone failed");
}

int32_t AudioVolumeClientManager::SetA2dpDeviceVolume(const std::string &macAddress, const int32_t volume,
    const bool updateUi)
{
    AUDIO_INFO_LOG("volume: %{public}d, update ui: %{public}d", volume, updateUi);
    int32_t ret = AudioPolicyManager::GetInstance().SetA2dpDeviceVolume(macAddress, volume, updateUi);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetA2dpDeviceVolume failed");
}

int32_t AudioVolumeClientManager::SetNearlinkDeviceVolume(const std::string &macAddress, AudioVolumeType volumeType,
    const int32_t volume, const bool updateUi)
{
    AUDIO_INFO_LOG("volume: %{public}d, update ui: %{public}d", volume, updateUi);
    int32_t ret = AudioPolicyManager::GetInstance().SetNearlinkDeviceVolume(macAddress, volumeType, volume,
        updateUi);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetNearlinkDeviceVolume failed");
}

int32_t AudioVolumeClientManager::GetVolumeGroups(std::string networkId, std::vector<sptr<VolumeGroupInfo>> &infos)
{
    int32_t ret = AudioPolicyManager::GetInstance().GetVolumeGroupInfos(networkId, infos);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "GetVolumeGroups failed");
}


int32_t AudioVolumeClientManager::SetSelfAppVolume(int32_t volume, int32_t flag)
{
    AUDIO_INFO_LOG("enter AudioVolumeClientManager::SetSelfAppVolume");
    int32_t ret = AudioPolicyManager::GetInstance().SetSelfAppVolumeLevel(volume);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetSelfAppVolume failed");
}

// LCOV_EXCL_START
int32_t AudioVolumeClientManager::SetSystemAppVolumePercentageForUid(int32_t appUid, int32_t volumePercentage)
{
    AUDIO_INFO_LOG("enter");
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
        ERR_SYSTEM_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    int32_t result = AudioPolicyManager::GetInstance().SetSystemAppVolumePercentageForUid(appUid, volumePercentage);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, result, __FUNCTION__,
        "SetSystemAppVolumePercentageForUid failed");
}

int32_t AudioVolumeClientManager::GetSystemAppVolumePercentageForUid(int32_t appUid, int32_t &volumePercentage) const
{
    AUDIO_INFO_LOG("enter");
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
        ERR_SYSTEM_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    int32_t result = AudioPolicyManager::GetInstance().GetSystemAppVolumePercentageForUid(appUid, volumePercentage);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, result, __FUNCTION__,
        "GetSystemAppVolumePercentageForUid failed");
}

int32_t AudioVolumeClientManager::GetSelfAppVolume(int32_t &volumeLevel) const
{
    AUDIO_INFO_LOG("enter AudioVolumeClientManager::GetSelfAppVolume");
    int32_t ret = AudioPolicyManager::GetInstance().GetSelfAppVolumeLevel(volumeLevel);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "GetSelfAppVolume failed");
}

int32_t AudioVolumeClientManager::SetAppVolumeMuted(int32_t appUid, bool muted, int32_t volumeFlag)
{
    AUDIO_INFO_LOG("SetAppVolumeMuted: appUid[%{public}d], muted[%{public}d], flag[%{public}d]",
        appUid, muted, volumeFlag);
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
        ERR_SYSTEM_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    int32_t result = AudioPolicyManager::GetInstance().SetAppVolumeMuted(appUid, muted, volumeFlag);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, result, __FUNCTION__,
        "SetAppVolumeMuted failed");
}

int32_t AudioVolumeClientManager::SetAppRingMuted(int32_t appUid, bool muted)
{
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
        ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    int32_t result = AudioPolicyManager::GetInstance().SetAppRingMuted(appUid, muted);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, result, __FUNCTION__,
        "SetAppRingMuted failed");
}
// LCOV_EXCL_STOP

int32_t AudioVolumeClientManager::UnsetSelfAppVolumeCallback(
    const std::shared_ptr<AudioManagerAppVolumeChangeCallback> &callback)
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetSelfAppVolumeCallback(callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnsetSelfAppVolumeCallback failed");
}

int32_t AudioVolumeClientManager::SetSelfAppVolumeCallback(
    const std::shared_ptr<AudioManagerAppVolumeChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "SetSelfAppVolumeCallback: callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetSelfAppVolumeChangeCallback(callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "SetSelfAppVolumeCallback failed");
}

int32_t AudioVolumeClientManager::SetAppVolumeCallbackForUid(const int32_t appUid,
    const std::shared_ptr<AudioManagerAppVolumeChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "SetAppVolumeCallbackForUid: callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetAppVolumeChangeCallbackForUid(appUid, callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "SetAppVolumeCallbackForUid failed");
}

int32_t AudioVolumeClientManager::UnsetAppVolumeCallbackForUid(
    const std::shared_ptr<AudioManagerAppVolumeChangeCallback> &callback)
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAppVolumeCallbackForUid(callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnsetAppVolumeCallbackForUid failed");
}

int32_t AudioVolumeClientManager::IsAppVolumeMute(int32_t appUid, bool owned, bool &isMute)
{
    AUDIO_INFO_LOG("IsAppVolumeMute: appUid[%{public}d], muted[%{public}d]", appUid, owned);
    bool ret = PermissionUtil::VerifyIsSystemApp();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
        ERR_SYSTEM_PERMISSION_DENIED, __FUNCTION__, "system app permission denied"));
    ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
        ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    int32_t result = AudioPolicyManager::GetInstance().IsAppVolumeMute(appUid, owned, isMute);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, result, __FUNCTION__,
        "IsAppVolumeMute failed");
}

int32_t AudioVolumeClientManager::UnsetActiveVolumeTypeCallback(
    const std::shared_ptr<AudioManagerActiveVolumeTypeChangeCallback> &callback)
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetActiveVolumeTypeCallback(callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
        "UnsetActiveVolumeTypeCallback failed");
}

int32_t AudioVolumeClientManager::SetActiveVolumeTypeCallback(
    const std::shared_ptr<AudioManagerActiveVolumeTypeChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "SetActiveVolumeTypeCallback: callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetActiveVolumeTypeCallback(callback);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
        "SetActiveVolumeTypeCallback failed");
}

int32_t AudioVolumeClientManager::GetActiveStreamsVolumeInfo(
    std::vector<ActiveStreamVolumeInfo> &activeStreamsVolumeInfo)
{
    AUDIO_INFO_LOG("enter");
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED,
        ERR_SYSTEM_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    int32_t result = AudioPolicyManager::GetInstance().GetActiveStreamsVolumeInfo(activeStreamsVolumeInfo);
    return ReturnStatusOrFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, result, __FUNCTION__,
        "GetActiveStreamsVolumeInfo failed");
}
} // namespace AudioStandard
} // namespace OHOS
