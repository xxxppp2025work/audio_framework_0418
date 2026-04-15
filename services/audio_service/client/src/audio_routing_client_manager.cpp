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
#define LOG_TAG "AudioRoutingClientManager"
#endif

#include "audio_routing_client_manager.h"

#include "audio_common_log.h"
#include "audio_errors.h"
#include "audio_policy_manager.h"
#include "audio_type_convert.h"
#include "audio_volume_client_manager.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
AudioRoutingClientManager &AudioRoutingClientManager::GetInstance()
{
    static AudioRoutingClientManager instance;
    return instance;
}

int32_t AudioRoutingClientManager::SetMicStateChangeCallback(
    const std::shared_ptr<AudioManagerMicStateChangeCallback> &callback)
{
    auto groupManager = AudioVolumeClientManager::GetInstance().GetGroupManager(DEFAULT_VOLUME_GROUP_ID);
    CHECK_AND_RETURN_RET(groupManager != nullptr, ReturnClientFault(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "setMicrophoneMuteCallback falied, groupManager is null"));
    return groupManager->SetMicStateChangeCallback(callback);
}

int32_t AudioRoutingClientManager::GetPreferredOutputDeviceForRendererInfo(AudioRendererInfo rendererInfo,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc)
{
    desc = AudioPolicyManager::GetInstance().GetPreferredOutputDeviceDescriptors(rendererInfo);

    return SUCCESS;
}

int32_t AudioRoutingClientManager::GetPreferredInputDeviceForCapturerInfo(AudioCapturerInfo captureInfo,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc)
{
    desc = AudioPolicyManager::GetInstance().GetPreferredInputDeviceDescriptors(captureInfo);

    return SUCCESS;
}

int32_t AudioRoutingClientManager::SetDeclaredDeviceTypes(std::vector<DeviceType> &deviceTypeVector)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetDeclaredDeviceTypes(deviceTypeVector);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetDeclaredDeviceTypes failed"));
    return ret;
}

int32_t AudioRoutingClientManager::SetPreferredOutputDeviceChangeCallback(AudioRendererInfo rendererInfo,
    const std::shared_ptr<AudioPreferredOutputDeviceChangeCallback>& callback, const int32_t uid)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));

    int32_t ret = AudioPolicyManager::GetInstance().SetPreferredOutputDeviceChangeCallback(rendererInfo, callback, uid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetPreferredOutputDeviceChangeCallback failed"));
    return ret;
}

int32_t AudioRoutingClientManager::SetPreferredInputDeviceChangeCallback(AudioCapturerInfo capturerInfo,
    const std::shared_ptr<AudioPreferredInputDeviceChangeCallback> &callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));

    int32_t ret = AudioPolicyManager::GetInstance().SetPreferredInputDeviceChangeCallback(capturerInfo, callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetPreferredInputDeviceChangeCallback failed"));
    return ret;
}

int32_t AudioRoutingClientManager::UnsetPreferredOutputDeviceChangeCallback(
    const std::shared_ptr<AudioPreferredOutputDeviceChangeCallback> &callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    int32_t ret = AudioPolicyManager::GetInstance().UnsetPreferredOutputDeviceChangeCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetPreferredOutputDeviceChangeCallback failed"));
    return ret;
}

int32_t AudioRoutingClientManager::UnsetPreferredInputDeviceChangeCallback(
    const std::shared_ptr<AudioPreferredInputDeviceChangeCallback> &callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    int32_t ret = AudioPolicyManager::GetInstance().UnsetPreferredInputDeviceChangeCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetPreferredInputDeviceChangeCallback failed"));
    return ret;
}

std::vector<sptr<MicrophoneDescriptor>> AudioRoutingClientManager::GetAvailableMicrophones()
{
    return AudioPolicyManager::GetInstance().GetAvailableMicrophones();
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioRoutingClientManager::GetAvailableDevices(
    AudioDeviceUsage usage)
{
    return AudioPolicyManager::GetInstance().GetAvailableDevices(usage);
}

std::shared_ptr<AudioDeviceDescriptor> AudioRoutingClientManager::GetActiveBluetoothDevice()
{
    return AudioPolicyManager::GetInstance().GetActiveBluetoothDevice();
}

int32_t AudioRoutingClientManager::SetAudioDeviceRefinerCallback(const std::shared_ptr<AudioDeviceRefiner> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));

    int32_t ret = AudioPolicyManager::GetInstance().SetAudioDeviceRefinerCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioDeviceRefinerCallback failed"));
    return ret;
}

int32_t AudioRoutingClientManager::UnsetAudioDeviceRefinerCallback()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAudioDeviceRefinerCallback();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAudioDeviceRefinerCallback failed"));
    return ret;
}

int32_t AudioRoutingClientManager::SetPreferredDevice(const PreferredType preferredType,
    const std::shared_ptr<AudioDeviceDescriptor> &desc, const int32_t uid)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetPreferredDevice(preferredType, desc, uid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetPreferredDevice failed"));
    return ret;
}

int32_t AudioRoutingClientManager::RestoreOutputDevice(sptr<AudioRendererFilter> audioRendererFilter)
{
    CHECK_AND_RETURN_RET(audioRendererFilter != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM,
        ERR_INVALID_PARAM, __FUNCTION__, "invalid parameter"));

    audioRendererFilter->streamType = AudioTypeConvert::GetStreamType(
        audioRendererFilter->rendererInfo.contentType, audioRendererFilter->rendererInfo.streamUsage);

    CHECK_AND_RETURN_RET(audioRendererFilter->uid >= -1, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM,
        ERR_INVALID_PARAM, __FUNCTION__, "invalid uid."));

    AUDIO_DEBUG_LOG("[%{public}d] RestoreOutputDevice: uid<%{public}d> streamType<%{public}d>",
        getpid(), audioRendererFilter->uid, static_cast<int32_t>(audioRendererFilter->streamType));

    int32_t ret = AudioPolicyManager::GetInstance().RestoreOutputDevice(audioRendererFilter);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "RestoreOutputDevice failed"));
    return ret;
}

int32_t AudioRoutingClientManager::SetDeviceVolumeBehavior(const std::string &networkId,
    DeviceType deviceType, VolumeBehavior volumeBehavior)
{
    int32_t ret = AudioPolicyManager::GetInstance().SetDeviceVolumeBehavior(networkId, deviceType, volumeBehavior);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetDeviceVolumeBehavior failed"));
    return ret;
}

int32_t AudioRoutingClientManager::SetDeviceConnectionStatus(const std::shared_ptr<AudioDeviceDescriptor> &desc,
    const bool isConnected)
{
    CHECK_AND_RETURN_RET(desc != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "desc is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetDeviceConnectionStatus(desc, isConnected);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetDeviceConnectionStatus failed"));
    return ret;
}

int32_t AudioRoutingClientManager::SetCustomAudioMix(const std::string &zoneName,
    const std::vector<AudioZoneMix> &audioMixes)
{
    CHECK_AND_RETURN_RET(zoneName != "" && audioMixes.size() > 0, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
        "zoneName is empty or audioMix is empty."));
    int32_t ret = AudioPolicyManager::GetInstance().SetCustomAudioMix(zoneName, audioMixes);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetCustomAudioMix failed"));
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
