/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioSpatializationManager"
#endif

#include "audio_spatialization_manager.h"
#include "audio_errors.h"
#include "audio_policy_manager.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

AudioSpatializationManager::AudioSpatializationManager()
{
    AUDIO_DEBUG_LOG("AudioSpatializationManager start");
}

AudioSpatializationManager::~AudioSpatializationManager()
{
    AUDIO_DEBUG_LOG("AudioSpatializationManager::~AudioSpatializationManager");
}

AudioSpatializationManager *AudioSpatializationManager::GetInstance()
{
    static AudioSpatializationManager audioSpatializationManager;
    return &audioSpatializationManager;
}

bool AudioSpatializationManager::IsSpatializationEnabled()
{
    return AudioPolicyManager::GetInstance().IsSpatializationEnabled();
}

bool AudioSpatializationManager::IsSpatializationEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    return AudioPolicyManager::GetInstance().IsSpatializationEnabled(selectedAudioDevice->macAddress_);
}

bool AudioSpatializationManager::IsSpatializationEnabledForCurrentDevice()
{
    return AudioPolicyManager::GetInstance().IsSpatializationEnabledForCurrentDevice();
}

int32_t AudioSpatializationManager::SetSpatializationEnabled(const bool enable)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetSpatializationEnabled(enable);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetSpatializationEnabled failed"));
    return ret;
}

int32_t AudioSpatializationManager::SetSpatializationEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool enable)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetSpatializationEnabled(selectedAudioDevice, enable);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetSpatializationEnabled(device) failed"));
    return ret;
}

int32_t AudioSpatializationManager::SetAdaptiveSpatialRenderingEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool enable)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetAdaptiveSpatialRenderingEnabled(selectedAudioDevice, enable);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAdaptiveSpatialRenderingEnabled failed"));
    return ret;
}

bool AudioSpatializationManager::IsAdaptiveSpatialRenderingEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    return AudioPolicyManager::GetInstance().IsAdaptiveSpatialRenderingEnabled(selectedAudioDevice->macAddress_);
}

bool AudioSpatializationManager::IsHeadTrackingEnabled()
{
    return AudioPolicyManager::GetInstance().IsHeadTrackingEnabled();
}

bool AudioSpatializationManager::IsHeadTrackingEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    return AudioPolicyManager::GetInstance().IsHeadTrackingEnabled(selectedAudioDevice->macAddress_);
}

int32_t AudioSpatializationManager::SetHeadTrackingEnabled(const bool enable)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetHeadTrackingEnabled(enable);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetHeadTrackingEnabled failed"));
    return ret;
}

int32_t AudioSpatializationManager::SetHeadTrackingEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool enable)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetHeadTrackingEnabled(selectedAudioDevice, enable);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetHeadTrackingEnabled(device) failed"));
    return ret;
}

int32_t AudioSpatializationManager::RegisterSpatializationEnabledEventListener(
    const std::shared_ptr<AudioSpatializationEnabledChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterSpatializationEnabledEventListener(callback, true);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterSpatializationEnabledEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::RegisterSpatializationEnabledForCurrentDeviceEventListener(
    const std::shared_ptr<AudioSpatializationEnabledChangeForCurrentDeviceCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterSpatializationEnabledForCurrentDeviceEventListener(
        callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterSpatializationEnabledForCurrentDeviceEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::RegisterHeadTrackingEnabledEventListener(
    const std::shared_ptr<AudioHeadTrackingEnabledChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterHeadTrackingEnabledEventListener(callback, true);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterHeadTrackingEnabledEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::RegisterAdaptiveSpatialRenderingEnabledEventListener(
    const std::shared_ptr<AudioAdaptiveSpatialRenderingEnabledChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterAdaptiveSpatialRenderingEnabledEventListener(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterAdaptiveSpatialRenderingEnabledEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::RegisterSpatialAudioSourceTypeEventListener(
    const std::shared_ptr<AudioSpatialAudioSourceTypeChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterSpatialAudioSourceTypeEventListener(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterSpatialAudioSourceTypeEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::UnregisterSpatializationEnabledEventListener()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterSpatializationEnabledEventListener();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterSpatializationEnabledEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::UnregisterSpatializationEnabledForCurrentDeviceEventListener()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterSpatializationEnabledForCurrentDeviceEventListener();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterSpatializationEnabledForCurrentDeviceEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::UnregisterHeadTrackingEnabledEventListener()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterHeadTrackingEnabledEventListener();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterHeadTrackingEnabledEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::UnregisterAdaptiveSpatialRenderingEnabledEventListener()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterAdaptiveSpatialRenderingEnabledEventListener();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterAdaptiveSpatialRenderingEnabledEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::UnregisterSpatialAudioSourceTypeEventListener()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterSpatialAudioSourceTypeEventListener();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterSpatialAudioSourceTypeEventListener failed"));
    return ret;
}

bool AudioSpatializationManager::IsSpatializationSupported()
{
    return AudioPolicyManager::GetInstance().IsSpatializationSupported();
}

bool AudioSpatializationManager::IsSpatializationSupportedForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    return AudioPolicyManager::GetInstance().IsSpatializationSupportedForDevice(selectedAudioDevice->macAddress_);
}

bool AudioSpatializationManager::IsHeadTrackingSupported()
{
    return AudioPolicyManager::GetInstance().IsHeadTrackingSupported();
}

bool AudioSpatializationManager::IsHeadTrackingSupportedForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    return AudioPolicyManager::GetInstance().IsHeadTrackingSupportedForDevice(selectedAudioDevice->macAddress_);
}

int32_t AudioSpatializationManager::UpdateSpatialDeviceState(const AudioSpatialDeviceState audioSpatialDeviceState)
{
    int32_t ret = AudioPolicyManager::GetInstance().UpdateSpatialDeviceState(audioSpatialDeviceState);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "UpdateSpatialDeviceState failed"));
    return ret;
}

AudioSpatializationSceneType AudioSpatializationManager::GetSpatializationSceneType()
{
    return AudioPolicyManager::GetInstance().GetSpatializationSceneType();
}

int32_t AudioSpatializationManager::SetSpatializationSceneType(
    const AudioSpatializationSceneType spatializationSceneType)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetSpatializationSceneType(spatializationSceneType);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetSpatializationSceneType failed"));
    return ret;
}

bool AudioSpatializationManager::IsHeadTrackingDataRequested(const std::string &macAddress)
{
    return AudioPolicyManager::GetInstance().IsHeadTrackingDataRequested(macAddress);
}

int32_t AudioSpatializationManager::RegisterHeadTrackingDataRequestedEventListener(const std::string &macAddress,
    const std::shared_ptr<HeadTrackingDataRequestedChangeCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is null"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterHeadTrackingDataRequestedEventListener(macAddress,
        callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterHeadTrackingDataRequestedEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::UnregisterHeadTrackingDataRequestedEventListener(const std::string &macAddress)
{
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterHeadTrackingDataRequestedEventListener(macAddress);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterHeadTrackingDataRequestedEventListener failed"));
    return ret;
}

int32_t AudioSpatializationManager::GetCurrentSpatialAudioSourceType()
{
    return AudioPolicyManager::GetInstance().GetCurrentSpatialAudioSourceType();
}
} // namespace AudioStandard
} // namespace OHOS
