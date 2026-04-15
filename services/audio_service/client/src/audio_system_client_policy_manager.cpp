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


#include "audio_utils.h"
#include "audio_errors.h"
#include "audio_system_client_policy_manager.h"
#include "audio_policy_manager.h"
#include "app_bundle_manager.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
const std::string BUNDLE_NAME_SCENE_BOARD = "com.ohos.sceneboard";

class AudioDistributedRoutingRoleCallbackImpl : public AudioDistributedRoutingRoleCallback {
public:
    explicit AudioDistributedRoutingRoleCallbackImpl()
    {
        AUDIO_INFO_LOG("AudioDistributedRoutingRoleCallbackImpl constructor");
    }
    virtual ~AudioDistributedRoutingRoleCallbackImpl()
    {
        AUDIO_INFO_LOG("AudioDistributedRoutingRoleCallbackImpl destroy");
    }

    /**
     * Called when audio device descriptor change.
     *
     * @param descriptor Indicates the descriptor needed by client.
     * For details, refer AudioDeviceDescriptor in audio_system_manager.h
     * @since 9
     */
    void OnDistributedRoutingRoleChange(std::shared_ptr<AudioDeviceDescriptor>descriptor,
        const CastType type) override
    {
        std::vector<std::shared_ptr<AudioDistributedRoutingRoleCallback>> temp_;
        std::unique_lock<std::mutex> cbListLock(cbListMutex_);
        for (auto callback = callbackList_.begin(); callback != callbackList_.end(); ++callback) {
            callback_ = (*callback);
            if (callback_ != nullptr) {
                AUDIO_DEBUG_LOG("OnDistributedRoutingRoleChange : Notify event to app complete");
                temp_.push_back(callback_);
            } else {
                AUDIO_ERR_LOG("OnDistributedRoutingRoleChange: callback is null");
            }
        }
        cbListLock.unlock();
        for (uint32_t i = 0; i < temp_.size(); i++) {
            temp_[i]->OnDistributedRoutingRoleChange(descriptor, type);
        }
        return;
    }

    void SaveCallback(const std::shared_ptr<AudioDistributedRoutingRoleCallback> &callback)
    {
        bool hasCallback = false;
        std::lock_guard<std::mutex> cbListLock(cbListMutex_);
        for (auto it = callbackList_.begin(); it != callbackList_.end(); ++it) {
            if ((*it) == callback) {
                hasCallback = true;
            }
        }
        if (!hasCallback) {
            callbackList_.push_back(callback);
        }
    }

    void RemoveCallback(const std::shared_ptr<AudioDistributedRoutingRoleCallback> &callback)
    {
        AUDIO_INFO_LOG("Entered %{public}s", __func__);
        std::lock_guard<std::mutex> cbListLock(cbListMutex_);
        callbackList_.remove_if([&callback](std::shared_ptr<AudioDistributedRoutingRoleCallback> &callback_) {
            return callback_ == callback;
        });
    }

private:
    std::list<std::shared_ptr<AudioDistributedRoutingRoleCallback>> callbackList_;
    std::shared_ptr<AudioDistributedRoutingRoleCallback> callback_;
    std::mutex cbListMutex_;
};

int32_t AudioSystemClientPolicyManager::ConfigDistributedRoutingRole(
    std::shared_ptr<AudioDeviceDescriptor> descriptor, CastType type)
{
    if (descriptor == nullptr) {
        return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL, ERR_INVALID_PARAM, __FUNCTION__,
            "ConfigDistributedRoutingRole: invalid parameter");
    }
    AUDIO_INFO_LOG(" Entered ConfigDistributedRoutingRole casttype %{public}d", type);
    if (descriptor->deviceRole_ != DeviceRole::OUTPUT_DEVICE) {
        return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_DEVICE_ROLE_INVALID, ERR_INVALID_PARAM, __FUNCTION__,
            "ConfigDistributedRoutingRole: not an output device");
    }

    int32_t ret = AudioPolicyManager::GetInstance().ConfigDistributedRoutingRole(descriptor, type);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "ConfigDistributedRoutingRole failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetDistributedRoutingRoleCallback(
    const std::shared_ptr<AudioDistributedRoutingRoleCallback> &callback)
{
    if (callback == nullptr) {
        return ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL, ERR_INVALID_PARAM, __FUNCTION__,
            "SetDistributedRoutingRoleCallback: callback is nullptr");
    }

    if (audioDistributedRoutingRoleCallback_ == nullptr) {
        audioDistributedRoutingRoleCallback_ = std::make_shared<AudioDistributedRoutingRoleCallbackImpl>();
        if (audioDistributedRoutingRoleCallback_ == nullptr) {
            return ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_DEPENDENCY_NULL, ERROR, __FUNCTION__,
                "failed to allocate memory for distributedRoutingRole callback");
        }
        int32_t ret = AudioPolicyManager::GetInstance().
            SetDistributedRoutingRoleCallback(audioDistributedRoutingRoleCallback_);
        if (ret != SUCCESS) {
            return ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL, ret, __FUNCTION__,
                "failed to set distributedRoutingRole callback");
        }
    }

    std::shared_ptr<AudioDistributedRoutingRoleCallbackImpl> cbImpl =
        std::static_pointer_cast<AudioDistributedRoutingRoleCallbackImpl>(audioDistributedRoutingRoleCallback_);
    if (cbImpl == nullptr) {
        return ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "AudioSystemManger cbImpl is nullptr");
    }
    cbImpl->SaveCallback(callback);
    return SUCCESS;
}

int32_t AudioSystemClientPolicyManager::UnsetDistributedRoutingRoleCallback(
    const std::shared_ptr<AudioDistributedRoutingRoleCallback> &callback)
{
    std::shared_ptr<AudioDistributedRoutingRoleCallbackImpl> cbImpl =
        std::static_pointer_cast<AudioDistributedRoutingRoleCallbackImpl>(audioDistributedRoutingRoleCallback_);
    CHECK_AND_RETURN_RET(cbImpl != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_DEPENDENCY_NULL,
        ERROR, __FUNCTION__, "AudioSystemManger cbImpl is nullptr"));
    cbImpl->RemoveCallback(callback);

    int32_t ret = AudioPolicyManager::GetInstance().UnsetDistributedRoutingRoleCallback();
    if (ret != SUCCESS) {
        return ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL, ret, __FUNCTION__,
            "UnsetDistributedRoutingRoleCallback failed");
    }
    audioDistributedRoutingRoleCallback_.reset();
    audioDistributedRoutingRoleCallback_ = nullptr;
    return ret;
}

AudioSystemClientPolicyManager &AudioSystemClientPolicyManager::GetInstance()
{
    static AudioSystemClientPolicyManager instance;
    return instance;
}

AudioSystemClientPolicyManager::~AudioSystemClientPolicyManager()
{
    AUDIO_DEBUG_LOG("~AudioSystemClientPolicyManager");
    if (cbClientId_ != -1) {
        UnsetRingerModeCallback(cbClientId_);
        cbClientId_ = -1;
    }
}

int32_t AudioSystemClientPolicyManager::SetMicrophoneBlockedCallback(
    const std::shared_ptr<AudioManagerMicrophoneBlockedCallback>& callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));

    int32_t clientId = getpid();
    int32_t ret = AudioPolicyManager::GetInstance().SetMicrophoneBlockedCallback(clientId, callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetMicrophoneBlockedCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::UnsetMicrophoneBlockedCallback(
    const std::shared_ptr<AudioManagerMicrophoneBlockedCallback> callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    int32_t clientId = getpid();
    int32_t ret = AudioPolicyManager::GetInstance().UnsetMicrophoneBlockedCallback(clientId, callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetMicrophoneBlockedCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetAudioSceneChangeCallback(
    const std::shared_ptr<AudioManagerAudioSceneChangedCallback>& callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));

    int32_t clientId = getpid();
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioSceneChangeCallback(clientId, callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioSceneChangeCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::UnsetAudioSceneChangeCallback(
    const std::shared_ptr<AudioManagerAudioSceneChangedCallback> callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAudioSceneChangeCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAudioSceneChangeCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetQueryClientTypeCallback(
    const std::shared_ptr<AudioQueryClientTypeCallback> &callback)
{
    AUDIO_INFO_LOG("In");
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetQueryClientTypeCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetQueryClientTypeCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetAncoSourceOutputStreamMute(int32_t uid, bool setMute)
{
    AUDIO_INFO_LOG("In");
    int32_t ret = AudioPolicyManager::GetInstance().SetAncoSourceOutputStreamMute(uid, setMute);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAncoSourceOutputStreamMute failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetAudioClientInfoMgrCallback(
    const std::shared_ptr<AudioClientInfoMgrCallback> &callback)
{
    AUDIO_INFO_LOG("In");
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioClientInfoMgrCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioClientInfoMgrCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetAudioVKBInfoMgrCallback(
    const std::shared_ptr<AudioVKBInfoMgrCallback> &callback)
{
    AUDIO_INFO_LOG("In");
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioVKBInfoMgrCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioVKBInfoMgrCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::CheckVKBInfo(const std::string &bundleName, bool &isValid)
{
    AUDIO_INFO_LOG("In");
    int32_t ret = AudioPolicyManager::GetInstance().CheckVKBInfo(bundleName, isValid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "CheckVKBInfo failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetQueryBundleNameListCallback(
    const std::shared_ptr<AudioQueryBundleNameListCallback> &callback)
{
    AUDIO_INFO_LOG("In");
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetQueryBundleNameListCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetQueryBundleNameListCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetSystemSoundUri(const std::string &key, const std::string &uri)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetSystemSoundUri(key, uri);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetSystemSoundUri failed"));
    return ret;
}

std::string AudioSystemClientPolicyManager::GetSystemSoundUri(const std::string &key)
{
    return AudioPolicyManager::GetInstance().GetSystemSoundUri(key);
}

std::string AudioSystemClientPolicyManager::GetSystemSoundPath(int32_t systemSoundType)
{
    std::string systemSoundPath = AudioPolicyManager::GetInstance().GetSystemSoundPath(systemSoundType);
    AUDIO_INFO_LOG("systemSoundType: %{public}d, systemSoundType: %{public}s",
        systemSoundType, systemSoundPath.c_str());
    return systemSoundPath;
}

int32_t AudioSystemClientPolicyManager::SetAppSilentOnDisplay(int32_t displayId)
{
    bool ret = PermissionUtil::VerifyIsSystemApp();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
        ERR_SYSTEM_PERMISSION_DENIED, __FUNCTION__, "system app permission denied"));
    ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED,
        ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    int32_t result = AudioPolicyManager::GetInstance().SetAppSilentOnDisplay(displayId);
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        result, __FUNCTION__, "SetAppSilentOnDisplay failed"));
    return result;
}

int32_t AudioSystemClientPolicyManager::ActivatePreemptMode() const
{
    AUDIO_DEBUG_LOG("ActivatePreemptMode");
    int32_t ret = AudioPolicyManager::GetInstance().ActivatePreemptMode();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_START_EXECUTE_FAIL,
        ret, __FUNCTION__, "ActivatePreemptMode failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::DeactivatePreemptMode() const
{
    AUDIO_DEBUG_LOG("DeactivatePreemptMode");
    int32_t ret = AudioPolicyManager::GetInstance().DeactivatePreemptMode();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_STOP_EXECUTE_FAIL,
        ret, __FUNCTION__, "DeactivatePreemptMode failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::UpdateStreamState(int32_t clientUid,
    StreamSetState streamSetState, StreamUsage streamUsage)
{
    AUDIO_INFO_LOG("clientUid:%{public}d streamSetState:%{public}d streamUsage:%{public}d",
        clientUid, streamSetState, streamUsage);
    int32_t ret = AudioPolicyManager::GetInstance().UpdateStreamState(clientUid, streamSetState, streamUsage);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "UpdateStreamState failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetSleVoiceStatusFlag(bool isSleVoiceStatus)
{
    AUDIO_INFO_LOG("isSleVoiceStatus: %{public}d", isSleVoiceStatus);
    int32_t ret = AudioPolicyManager::GetInstance().SetSleVoiceStatusFlag(isSleVoiceStatus);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetSleVoiceStatusFlag failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetAvailableDeviceChangeCallback(AudioDeviceUsage usage,
    const std::shared_ptr<AudioManagerAvailableDeviceChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t clientId = getpid();
    int32_t ret = AudioPolicyManager::GetInstance().SetAvailableDeviceChangeCallback(clientId, usage, callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAvailableDeviceChangeCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::UnsetAvailableDeviceChangeCallback(AudioDeviceUsage usage)
{
    int32_t clientId = getpid();
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAvailableDeviceChangeCallback(clientId, usage);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAvailableDeviceChangeCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetCallDeviceActive(DeviceType deviceType, bool flag,
    std::string &address, int32_t clientUid) const
{
    int32_t uid = clientUid == -1 ? getuid() : clientUid;
    int32_t ret = AudioPolicyManager::GetInstance().SetCallDeviceActive(
        static_cast<InternalDeviceType>(deviceType), flag, address, uid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetCallDeviceActive failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::DisableSafeMediaVolume()
{
    int32_t ret = AudioPolicyManager::GetInstance().DisableSafeMediaVolume();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "DisableSafeMediaVolume failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::LoadSplitModule(const std::string &splitArgs, const std::string &networkId)
{
    int32_t ret = AudioPolicyManager::GetInstance().LoadSplitModule(splitArgs, networkId);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "LoadSplitModule failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetVirtualCall(bool isVirtual)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetVirtualCall(isVirtual);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetVirtualCall failed"));
    return ret;
}

bool AudioSystemClientPolicyManager::GetVirtualCall()
{
    return AudioPolicyManager::GetInstance().GetVirtualCall();
}

int32_t AudioSystemClientPolicyManager::SetQueryAllowedPlaybackCallback(
    const std::shared_ptr<AudioQueryAllowedPlaybackCallback> &callback)
{
    AUDIO_INFO_LOG("In");
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetQueryAllowedPlaybackCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetQueryAllowedPlaybackCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::SetBackgroundMuteCallback(
    const std::shared_ptr<AudioBackgroundMuteCallback> &callback)
{
    AUDIO_INFO_LOG("In");
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetBackgroundMuteCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetBackgroundMuteCallback failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::NotifySessionStateChange(int32_t uid, int32_t pid, bool hasSession)
{
    AUDIO_INFO_LOG("Set uid:%{public}d, pid:%{public}d, Session state:%{public}d", uid, pid, hasSession);
    int32_t ret = AudioPolicyManager::GetInstance().NotifySessionStateChange(uid, pid, hasSession);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "NotifySessionStateChange failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::NotifyFreezeStateChange(const std::set<int32_t> &pidList, bool isFreeze)
{
    int32_t ret = AudioPolicyManager::GetInstance().NotifyFreezeStateChange(pidList, isFreeze);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "NotifyFreezeStateChange failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::ResetAllProxy()
{
    AUDIO_INFO_LOG("RSS IN");
    int32_t ret = AudioPolicyManager::GetInstance().ResetAllProxy();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_RELEASE_EXECUTE_FAIL,
        ret, __FUNCTION__, "ResetAllProxy failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::NotifyProcessBackgroundState(int32_t uid, int32_t pid)
{
    AUDIO_INFO_LOG("RSS IN");
    int32_t ret = AudioPolicyManager::GetInstance().NotifyProcessBackgroundState(uid, pid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "NotifyProcessBackgroundState failed"));
    return ret;
}

int32_t AudioSystemClientPolicyManager::ForceVolumeKeyControlType(AudioVolumeType volumeType, int32_t duration)
{
    AUDIO_INFO_LOG("volumeType:%{public}d, duration:%{public}d", volumeType, duration);
    int32_t ret = AudioPolicyManager::GetInstance().ForceVolumeKeyControlType(volumeType, duration);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "ForceVolumeKeyControlType failed"));
    return ret;
}

void AudioSystemClientPolicyManager::CleanUpResource()
{
    AudioPolicyManager::GetInstance().CleanUpResource();
}

int32_t AudioSystemClientPolicyManager::SetRingerModeCallback(const int32_t clientId,
    const std::shared_ptr<AudioRingerModeCallback> &callback)
{
    std::lock_guard<std::mutex> lockSet(ringerModeCallbackMutex_);
    bool ret = PermissionUtil::VerifySelfPermission();
    CHECK_AND_RETURN_RET(ret, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PERMISSION_DENIED,
        ERR_PERMISSION_DENIED, __FUNCTION__, "self permission denied"));
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));

    cbClientId_ = clientId;
    ringerModeCallback_ = callback;

    return SUCCESS;
}

int32_t AudioSystemClientPolicyManager::UnsetRingerModeCallback(const int32_t clientId) const
{
    CHECK_AND_RETURN_RET(clientId == cbClientId_, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_STATE_ILLEGAL,
        ERR_INVALID_OPERATION, __FUNCTION__, "clientId does not match"));

    return SUCCESS;
}

int32_t AudioSystemClientPolicyManager::SetRingerMode(AudioRingerMode ringMode)
{
    // Deprecated. Please use the SetRingerMode interface of AudioGroupManager.
    AUDIO_WARNING_LOG("Use the deprecated SetRingerMode func. ringer mode [%{public}d]", ringMode);
    std::lock_guard<std::mutex> lockSet(ringerModeCallbackMutex_);
    ringModeBackup_ = ringMode;
    if (ringerModeCallback_ != nullptr) {
        ringerModeCallback_->OnRingerModeUpdated(ringModeBackup_);
    }

    return SUCCESS;
}

AudioRingerMode AudioSystemClientPolicyManager::GetRingerMode()
{
    return ringModeBackup_;
}

int32_t AudioSystemClientPolicyManager::SetAudioScene(const AudioScene &scene)
{
    AUDIO_DEBUG_LOG("audioScene_=%{public}d done", scene);
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioScene(scene);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAudioScene failed"));
    return ret;
}

AudioScene AudioSystemClientPolicyManager::GetAudioScene() const
{
    auto audioScene = AudioPolicyManager::GetInstance().GetAudioScene();
    std::string bundleName = AppBundleManager::GetBundleNameFromUid(static_cast<int32_t>(getuid()));
    if (bundleName == BUNDLE_NAME_SCENE_BOARD) {
        audioScene = AudioPolicyManager::GetInstance().GetAudioSceneFromAllZones();
    }
    AUDIO_DEBUG_LOG("origin audioScene: %{public}d", audioScene);
    switch (audioScene) {
        case AUDIO_SCENE_CALL_START:
        case AUDIO_SCENE_CALL_END:
            return AUDIO_SCENE_DEFAULT;

        case AUDIO_SCENE_VOICE_RINGING:
            return AUDIO_SCENE_RINGING;

        default:
            return audioScene;
    }
}
} // namespace AudioStandard
} // namespace OHOS
