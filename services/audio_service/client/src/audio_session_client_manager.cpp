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
#ifndef LOG_TAG
#define LOG_TAG "AudioSessionClientManager"
#endif

#include "audio_session_client_manager.h"

#include "audio_errors.h"
#include "audio_service_log.h"
#include "audio_policy_manager.h"
#include "audio_session_info.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
AudioSessionClientManager &AudioSessionClientManager::GetInstance()
{
    static AudioSessionClientManager audioSessionManager;
    return audioSessionManager;
}

int32_t AudioSessionClientManager::ActivateAudioSession(const AudioSessionStrategy &strategy)
{
    AUDIO_INFO_LOG("Activate audio session with strategy: %{public}d", static_cast<int32_t>(strategy.concurrencyMode));
    int32_t ret = AudioPolicyManager::GetInstance().ActivateAudioSession(strategy);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_START_EXECUTE_FAIL,
        ret, __FUNCTION__, "ActivateAudioSession failed"), "ActivateAudioSession failed, ret:%{public}d", ret);

    std::lock_guard<std::mutex> lock(setDefaultOutputDeviceMutex_);
    if (setDefaultOutputDevice_) {
        AUDIO_INFO_LOG("need retain SetDefaultOutputDevice");
        AudioPolicyManager::GetInstance().SetDefaultOutputDevice(setDeviceType_);
    }

    RegisterAudioPolicyServerDiedCb();
    restoreParams_.RecordAudioSessionOpt(AudioSessionRestoreParams::OperationType::AUDIO_SESSION_ACTIVATE,
        static_cast<int32_t>(strategy.concurrencyMode));
    return ret;
}

int32_t AudioSessionClientManager::DeactivateAudioSession()
{
    AUDIO_INFO_LOG("in");
    int32_t ret = AudioPolicyManager::GetInstance().DeactivateAudioSession();
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_STOP_EXECUTE_FAIL,
        ret, __FUNCTION__, "DeactivateAudioSession failed"), "failed, ret:%{public}d", ret);

    restoreParams_.OnAudioSessionDeactive();
    return ret;
}

bool AudioSessionClientManager::IsAudioSessionActivated()
{
    AUDIO_INFO_LOG("in");
    return AudioPolicyManager::GetInstance().IsAudioSessionActivated();
}

bool AudioSessionClientManager::IsOtherMediaPlaying()
{
    return AudioPolicyManager::GetInstance().IsOtherMediaPlaying();
}

int32_t AudioSessionClientManager::SetAudioSessionCallback(
    const std::shared_ptr<AudioSessionCallback> &audioSessionCallback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_RET(audioSessionCallback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "audioSessionCallback is null"));

    int32_t result = AudioPolicyManager::GetInstance().SetAudioSessionCallback(audioSessionCallback);
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        result, __FUNCTION__, "SetAudioSessionCallback failed"));
    return result;
}

int32_t AudioSessionClientManager::UnsetAudioSessionCallback()
{
    AUDIO_INFO_LOG("Unset all audio session callbacks");
    int32_t result = AudioPolicyManager::GetInstance().UnsetAudioSessionCallback();
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        result, __FUNCTION__, "UnsetAudioSessionCallback(all) failed"));
    return result;
}

int32_t AudioSessionClientManager::UnsetAudioSessionCallback(
    const std::shared_ptr<AudioSessionCallback> &audioSessionCallback)
{
    AUDIO_INFO_LOG("Unset one audio session callback");
    CHECK_AND_RETURN_RET(audioSessionCallback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "audioSessionCallback is null"));

    int32_t result = AudioPolicyManager::GetInstance().UnsetAudioSessionCallback(audioSessionCallback);
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        result, __FUNCTION__, "UnsetAudioSessionCallback failed"));
    return result;
}

int32_t AudioSessionClientManager::SetAudioSessionScene(const AudioSessionScene audioSessionScene)
{
    AUDIO_INFO_LOG("Set audio session scene: %{public}d", static_cast<int32_t>(audioSessionScene));

    int32_t result = AudioPolicyManager::GetInstance().SetAudioSessionScene(audioSessionScene);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        result, __FUNCTION__, "SetAudioSessionScene failed"), "SetAudioSessionScene failed, result:%{public}d",
        result);

    RegisterAudioPolicyServerDiedCb();
    restoreParams_.RecordAudioSessionOpt(AudioSessionRestoreParams::OperationType::AUDIO_SESSION_SET_SCENE,
        static_cast<int32_t>(audioSessionScene));
    return result;
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioSessionClientManager::GetAvailableDevices(
    AudioDeviceUsage usage)
{
    auto descs = AudioPolicyManager::GetInstance().GetAvailableDevices(usage);
    AudioDeviceDescriptor::MapInputDeviceType(descs);
    return descs;
}

int32_t AudioSessionClientManager::SelectInputDevice(std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor)
{
    CHECK_AND_RETURN_RET(audioDeviceDescriptor != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "audioDeviceDescriptor is null"));
    int32_t ret = AudioPolicyManager::GetInstance().SelectInputDevice(audioDeviceDescriptor);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectInputDevice failed"));
    return ret;
}

std::shared_ptr<AudioDeviceDescriptor> AudioSessionClientManager::GetSelectedInputDevice()
{
    return AudioPolicyManager::GetInstance().GetSelectedInputDevice();
}

int32_t AudioSessionClientManager::ClearSelectedInputDevice()
{
    int32_t ret = AudioPolicyManager::GetInstance().ClearSelectedInputDevice();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "ClearSelectedInputDevice failed"));
    return ret;
}

int32_t AudioSessionClientManager::PreferBluetoothAndNearlinkRecord(
    BluetoothAndNearlinkPreferredRecordCategory category)
{
    int32_t ret = AudioPolicyManager::GetInstance().PreferBluetoothAndNearlinkRecord(category);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "PreferBluetoothAndNearlinkRecord failed"));
    return ret;
}

BluetoothAndNearlinkPreferredRecordCategory AudioSessionClientManager::GetPreferBluetoothAndNearlinkRecord()
{
    return AudioPolicyManager::GetInstance().GetPreferBluetoothAndNearlinkRecord();
}

int32_t AudioSessionClientManager::SetAudioSessionStateChangeCallback(
    const std::shared_ptr<AudioSessionStateChangedCallback> &stateChangedCallback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_RET(stateChangedCallback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "stateChangedCallback is null"));

    int32_t result = AudioPolicyManager::GetInstance().SetAudioSessionStateChangeCallback(stateChangedCallback);
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        result, __FUNCTION__, "SetAudioSessionStateChangeCallback failed"));
    return result;
}

int32_t AudioSessionClientManager::UnsetAudioSessionStateChangeCallback()
{
    AUDIO_INFO_LOG("Unset all audio session state callbacks");
    int32_t result = AudioPolicyManager::GetInstance().UnsetAudioSessionStateChangeCallback();
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        result, __FUNCTION__, "UnsetAudioSessionStateChangeCallback(all) failed"));
    return result;
}

int32_t AudioSessionClientManager::UnsetAudioSessionStateChangeCallback(
    const std::shared_ptr<AudioSessionStateChangedCallback> &stateChangedCallback)
{
    AUDIO_INFO_LOG("Unset one audio session state callback");
    CHECK_AND_RETURN_RET(stateChangedCallback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "stateChangedCallback is null"));

    int32_t result = AudioPolicyManager::GetInstance().UnsetAudioSessionStateChangeCallback(stateChangedCallback);
    CHECK_AND_RETURN_RET(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        result, __FUNCTION__, "UnsetAudioSessionStateChangeCallback failed"));
    return result;
}

int32_t AudioSessionClientManager::GetDefaultOutputDevice(DeviceType &deviceType)
{
    AUDIO_INFO_LOG("GetDefaultOutputDevice");
    int32_t ret = AudioPolicyManager::GetInstance().GetDefaultOutputDevice(deviceType);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetDefaultOutputDevice failed"));
    return ret;
}

int32_t AudioSessionClientManager::SetDefaultOutputDevice(DeviceType deviceType)
{
    AUDIO_INFO_LOG("SetDefaultOutputDevice with deviceType: %{public}d", static_cast<int32_t>(deviceType));
    int32_t ret = AudioPolicyManager::GetInstance().SetDefaultOutputDevice(deviceType);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetDefaultOutputDevice failed"), "SetDefaultOutputDevice failed ret:%{public}d", ret);

    AUDIO_INFO_LOG("SetDefaultOutputDevice successful.");
    std::lock_guard<std::mutex> lock(setDefaultOutputDeviceMutex_);
    setDefaultOutputDevice_ = true;
    setDeviceType_ = deviceType;

    RegisterAudioPolicyServerDiedCb();
    return ret;
}

int32_t AudioSessionClientManager::SetMediaOutputDevice(DeviceType deviceType)
{
    AUDIO_INFO_LOG("SetMediaOutputDevice with deviceType: %{public}d", static_cast<int32_t>(deviceType));
    int32_t ret = AudioPolicyManager::GetInstance().SetMediaOutputDevice(deviceType);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetMediaOutputDevice failed"), "SetMediaOutputDevice failed ret:%{public}d", ret);

    std::lock_guard<std::mutex> lock(setMediaOutputDeviceMutex_);
    setMediaOutputDevice_ = true;
    setMediaDeviceType_ = deviceType;

    RegisterAudioPolicyServerDiedCb();
    return ret;
}

int32_t AudioSessionClientManager::SetAudioSessionCurrentDeviceChangeCallback(
    const std::shared_ptr<AudioSessionCurrentDeviceChangedCallback> &deviceChangedCallback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_RET(deviceChangedCallback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "deviceChangedCallback is nullptr"));

    int32_t ret = AudioPolicyManager::GetInstance().SetAudioSessionCurrentDeviceChangeCallback(deviceChangedCallback);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioSessionCurrentDeviceChangeCallback failed"),
        "SetAudioSessionCurrentDeviceChangeCallback ret:%{public}d", ret);
    return ret;
}

int32_t AudioSessionClientManager::SetAudioSessionCurrentInputDeviceChangeCallback(
    const std::shared_ptr<AudioSessionCurrentInputDeviceChangedCallback> &deviceChangedCallback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_RET(deviceChangedCallback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "deviceChangedCallback is nullptr"));

    int32_t ret =
        AudioPolicyManager::GetInstance().SetAudioSessionCurrentInputDeviceChangeCallback(deviceChangedCallback);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioSessionCurrentInputDeviceChangeCallback failed"),
        "SetAudioSessionCurrentInputDeviceChangeCallback ret:%{public}d", ret);
    return ret;
}

int32_t AudioSessionClientManager::UnsetAudioSessionCurrentDeviceChangeCallback()
{
    AUDIO_INFO_LOG("Unset all audio session device callbacks");
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAudioSessionCurrentDeviceChangeCallback();
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAudioSessionCurrentDeviceChangeCallback(all) failed"),
        "UnsetAudioSessionCurrentDeviceChangeCallback(all) ret:%{public}d", ret);
    return ret;
}

int32_t AudioSessionClientManager::UnsetAudioSessionCurrentDeviceChangeCallback(
    const std::shared_ptr<AudioSessionCurrentDeviceChangedCallback> &deviceChangedCallback)
{
    AUDIO_INFO_LOG("Unset one audio session device callback");
    CHECK_AND_RETURN_RET(deviceChangedCallback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "deviceChangedCallback is nullptr"));

    int32_t ret = AudioPolicyManager::GetInstance().UnsetAudioSessionCurrentDeviceChangeCallback(deviceChangedCallback);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAudioSessionCurrentDeviceChangeCallback failed"),
        "UnsetAudioSessionCurrentDeviceChangeCallback ret:%{public}d", ret);
    return ret;
}

int32_t AudioSessionClientManager::UnsetAudioSessionCurrentInputDeviceChangeCallback(
    const std::optional<std::shared_ptr<AudioSessionCurrentInputDeviceChangedCallback>> &callback)
{
    AUDIO_INFO_LOG("AudioSessionClientManager::UnsetAudioSessionCurrentInputDeviceChangeCallback");
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAudioSessionCurrentInputDeviceChangeCallback(callback);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAudioSessionCurrentInputDeviceChangeCallback failed"),
        "UnsetAudioSessionCurrentInputDeviceChangeCallback ret:%{public}d", ret);
    return ret;
}

int32_t AudioSessionClientManager::EnableMuteSuggestionWhenMixWithOthers(bool enable)
{
    AUDIO_INFO_LOG("enable mute suggestion when mix with others, enable:%{public}d", enable);

    int32_t result = AudioPolicyManager::GetInstance().EnableMuteSuggestionWhenMixWithOthers(enable);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        result, __FUNCTION__, "EnableMuteSuggestionWhenMixWithOthers failed"),
        "EnableMuteSuggestionWhenMixWithOthers failed, result:%{public}d", result);

    restoreParams_.RecordAudioSessionOpt(AudioSessionRestoreParams::OperationType::AUDIO_SESSION_MUTE_SUGGESTION,
        static_cast<int32_t>(enable));
    return result;
}

int32_t AudioSessionClientManager::SetCapturerMuteHint(bool mute)
{
    AUDIO_INFO_LOG("set capturer mute hint, mute:%{public}d", mute);
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioSessionCapturerMuteHint(mute);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetCapturerMuteHint failed"));
    return ret;
}

void AudioSessionClientManager::RegisterAudioPolicyServerDiedCb()
{
    std::lock_guard<std::mutex> lock(sessionManagerRestoreMutex_);
    CHECK_AND_RETURN(!policyServerDiedCbRegistered_);

    sessionManagerRestoreCb_ = std::make_shared<AudioSessionManagerServiceDiedRestore>();
    CHECK_AND_RETURN_LOG(sessionManagerRestoreCb_ != nullptr,
        "get AudioSessionManagerServiceDiedRestore malloc failed.");

    AudioPolicyManager::GetInstance().RegisterAudioPolicyServerDiedCb(sessionManagerRestoreCb_);

    std::shared_ptr<AudioSessionManagerStateCallback> stateCallback =
        std::make_shared<AudioSessionManagerStateCallback>();
    CHECK_AND_RETURN_LOG(stateCallback != nullptr, "Failed to create AudioSessionState callback!");
    SetAudioSessionStateChangeCallback(stateCallback);

    std::shared_ptr<AudioSessionManagerDeactivedCallback> activeStateCallback =
        std::make_shared<AudioSessionManagerDeactivedCallback>();
    CHECK_AND_RETURN_LOG(activeStateCallback != nullptr, "Failed to create AudioSession actived callback!");
    SetAudioSessionCallback(activeStateCallback);

    policyServerDiedCbRegistered_ = true;
    AUDIO_INFO_LOG("Audio session RegisterAudioPolicyServerDiedCb successed");
}

void AudioSessionClientManager::OnAudioSessionDeactive(const AudioSessionDeactiveEvent &deactiveEvent)
{
    restoreParams_.OnAudioSessionDeactive();
}

void AudioSessionClientManager::OnAudioSessionStateChanged(const AudioSessionStateChangedEvent &stateChangedEvent)
{
    restoreParams_.OnAudioSessionStateChanged(stateChangedEvent.stateChangeHint);
}

int32_t AudioSessionClientManager::SetAudioSessionBehavior(const uint32_t behavior)
{
    int32_t result = AudioPolicyManager::GetInstance().SetAudioSessionBehavior(behavior);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        result, __FUNCTION__, "SetAudioSessionBehavior failed"),
        "SetAudioSessionBehavior failed, result:%{public}d", result);

    RegisterAudioPolicyServerDiedCb();
    restoreParams_.RecordAudioSessionOpt(AudioSessionRestoreParams::OperationType::AUDIO_SESSION_SET_BEHAVIOR,
        behavior);
    return result;
}

bool AudioSessionClientManager::Restore()
{
    AUDIO_INFO_LOG("start restore audio session manager params.");

    // restore devicetype
    {
        std::lock_guard<std::mutex> lock(setDefaultOutputDeviceMutex_);
        if (setDefaultOutputDevice_) {
            AUDIO_INFO_LOG("restore need SetDefaultOutputDevice");
            auto ret = AudioPolicyManager::GetInstance().SetDefaultOutputDevice(setDeviceType_);
            CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFaultBool(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
                ret, __FUNCTION__, "Restore SetDefaultOutputDevice failed"),
                "SetDefaultOutputDevice failed, ret:%{public}d", ret);
        }
    }
    
    {
        std::lock_guard<std::mutex> lock(setMediaOutputDeviceMutex_);
        if (setMediaOutputDevice_) {
            AUDIO_INFO_LOG("restore need SetMediaOutputDevice");
            auto ret = AudioPolicyManager::GetInstance().SetMediaOutputDevice(setMediaDeviceType_);
            CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFaultBool(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
                ret, __FUNCTION__, "Restore SetMediaOutputDevice failed"),
                "SetMediaOutputDevice failed, ret:%{public}d", ret);
        }
    }

    // restore active and setscene
    bool restoreResult = restoreParams_.RestoreParams();
    AUDIO_INFO_LOG("end restore audio session manager params.");

    return restoreResult;
}

void AudioSessionManagerServiceDiedRestore::OnAudioPolicyServiceDied()
{
    int32_t tryCounter = 10;
    uint32_t sleepTime = 300000;
    bool restoreResult = false;
    while (!restoreResult && tryCounter > 0) {
        tryCounter--;
        usleep(sleepTime);

        auto &sessionManager = AudioSessionClientManager::GetInstance();
        restoreResult = sessionManager.Restore();
    }
}

void AudioSessionManagerDeactivedCallback::OnAudioSessionDeactive(const AudioSessionDeactiveEvent &deactiveEvent)
{
    auto &sessionManager = AudioSessionClientManager::GetInstance();
    sessionManager.OnAudioSessionDeactive(deactiveEvent);
}

void AudioSessionManagerStateCallback::OnAudioSessionStateChanged(
    const AudioSessionStateChangedEvent &stateChangedEvent)
{
    auto &sessionManager = AudioSessionClientManager::GetInstance();
    sessionManager.OnAudioSessionStateChanged(stateChangedEvent);
}

void AudioSessionRestoreParams::OnAudioSessionDeactive()
{
    std::lock_guard<std::mutex> lock(actionsMutex_);
    actions_.clear();
}

void AudioSessionRestoreParams::OnAudioSessionStateChanged(AudioSessionStateChangeHint stateChangeHint)
{
    if ((stateChangeHint == AudioSessionStateChangeHint::STOP) ||
        (stateChangeHint == AudioSessionStateChangeHint::TIME_OUT_STOP) ||
        (stateChangeHint == AudioSessionStateChangeHint::PAUSE)) {
        std::lock_guard<std::mutex> lock(actionsMutex_);
        actions_.clear();
    }
}

void AudioSessionRestoreParams::EnsureMuteAfterScene()
{
    auto muteIt = std::find_if(actions_.begin(), actions_.end(),
        [](const std::unique_ptr<AudioSessionAction> &action) {
            return action && action->type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_MUTE_SUGGESTION;
        });
    auto sceneIt = std::find_if(actions_.begin(), actions_.end(),
        [](const std::unique_ptr<AudioSessionAction> &action) {
            return action && action->type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_SET_SCENE;
        });
    if (muteIt == actions_.end() || sceneIt == actions_.end() || muteIt >= sceneIt) {
        return;
    }
    std::rotate(muteIt, muteIt + 1, sceneIt + 1);
}

void AudioSessionRestoreParams::DeduplicateLastOperation(AudioSessionRestoreParams::OperationType type)
{
    bool firstFound = false;
    for (int32_t idx = static_cast<int32_t>(actions_.size()) - 1; idx >= 0; --idx) {
        CHECK_AND_CONTINUE(actions_[idx] != nullptr);
        if (actions_[idx]->type != type) {
            continue;
        }
        if (!firstFound) {
            firstFound = true;
        } else {
            actions_.erase(actions_.begin() + idx);
        }
    }
}

void AudioSessionRestoreParams::RecordAudioSessionOpt(const OperationType type, const int32_t value)
{
    std::lock_guard<std::mutex> lock(actionsMutex_);
    if (actions_.empty()) {
        auto action = std::make_unique<AudioSessionAction>(type, value);
        CHECK_AND_RETURN_LOG(action != nullptr, "get action failed, malloc failed.");
        actions_.push_back(std::move(action));
        return;
    }

    // Deduplication of continuous and repeated operations
    if (actions_.back() != nullptr && actions_.back()->type == type) {
        actions_.back()->optValue = value;
        return;
    }

    // iscontinuously repeated operation record
    auto action = std::make_unique<AudioSessionAction>(type, value);
    CHECK_AND_RETURN_LOG(action != nullptr, "get action failed, malloc failed.");
    actions_.push_back(std::move(action));

    // The previous active operation needs to be deleted and the set scene operation needs to be deduplicated.
    if (type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_ACTIVATE) {
        for (auto it = actions_.begin(); it != std::prev(actions_.end());) {
            CHECK_AND_CONTINUE(*it != nullptr);
            if ((*it)->type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_ACTIVATE) {
                it = actions_.erase(it);
            } else {
                ++it;
            }
        }

        DeduplicateLastOperation(AudioSessionRestoreParams::OperationType::AUDIO_SESSION_SET_SCENE);
        // After deduplication, SCENE operations might appear before MUTE operations.
        // However, MUTE settings need to be applied after SCENE settings in practice.
        // Therefore, we need to reorder MUTE operations to appear after SCENE operations.
        EnsureMuteAfterScene();
    } else if (type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_MUTE_SUGGESTION) {
        DeduplicateLastOperation(AudioSessionRestoreParams::OperationType::AUDIO_SESSION_MUTE_SUGGESTION);
    }
}

bool AudioSessionRestoreParams::RestoreParams()
{
    int32_t ret;
    std::lock_guard<std::mutex> lock(actionsMutex_);
    for (auto it = actions_.begin(); it != actions_.end(); ++it) {
        CHECK_AND_CONTINUE(*it != nullptr);

        AUDIO_INFO_LOG("AudioSessionManager RestoreParams type = %{public}d, value = %{public}d.",
            (*it)->type, (*it)->optValue);

        if ((*it)->type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_ACTIVATE) {
            AudioSessionStrategy strategy;
            strategy.concurrencyMode = static_cast<AudioConcurrencyMode>((*it)->optValue);
            ret = AudioPolicyManager::GetInstance().ActivateAudioSession(strategy);
            CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFaultBool(AudioFaultCode::CTRL_START_EXECUTE_FAIL,
                ret, __FUNCTION__, "Restore Activate params failed"),
                "Restore Activate params failed, ret:%{public}d", ret);
        }

        if ((*it)->type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_SET_SCENE) {
            AudioSessionScene audioSessionScene = static_cast<AudioSessionScene>((*it)->optValue);
            ret = AudioPolicyManager::GetInstance().SetAudioSessionScene(audioSessionScene);
            CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFaultBool(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
                ret, __FUNCTION__, "Restore SetAudioSessionScene failed"),
                "Restore DeviceType params failed, ret:%{public}d", ret);
        }

        if ((*it)->type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_MUTE_SUGGESTION) {
            bool enable = static_cast<bool>((*it)->optValue);
            ret = AudioPolicyManager::GetInstance().EnableMuteSuggestionWhenMixWithOthers(enable);
            CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFaultBool(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
                ret, __FUNCTION__, "Restore MuteSuggestion params failed"),
                "Restore MuteSuggestion params failed, ret:%{public}d", ret);
        }

        if ((*it)->type == AudioSessionRestoreParams::OperationType::AUDIO_SESSION_SET_BEHAVIOR) {
            uint32_t behavior = static_cast<uint32_t>((*it)->optValue);
            ret = AudioPolicyManager::GetInstance().SetAudioSessionBehavior(behavior);
            CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ReturnClientFaultBool(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
                ret, __FUNCTION__, "Restore AudioSessionBehavior failed"),
                "Restore Behavior params failed, ret:%{public}d", ret);
        }
    }

    return true;
}

} // namespace AudioStandard
} // namespace OHOS
