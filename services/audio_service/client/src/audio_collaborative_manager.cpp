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
#ifndef LOG_TAG
#define LOG_TAG "AudioCollaborativeManager"
#endif

#include "audio_collaborative_manager.h"

#include "audio_service_log.h"
#include "audio_errors.h"
#include "audio_policy_manager.h"
#include "client_fault_reporter.h"


namespace OHOS {
namespace AudioStandard {

AudioCollaborativeManager::AudioCollaborativeManager()
{
    AUDIO_DEBUG_LOG("AudioCollaborativeManager start");
}

AudioCollaborativeManager::~AudioCollaborativeManager()
{
    AUDIO_DEBUG_LOG("AudioCollaborativeManager::~AudioCollaborativeManager");
}

AudioCollaborativeManager *AudioCollaborativeManager::GetInstance()
{
    static AudioCollaborativeManager audioCollaborativeManager;
    return &audioCollaborativeManager;
}

bool AudioCollaborativeManager::IsCollaborativePlaybackSupported()
{
    return AudioPolicyManager::GetInstance().IsCollaborativePlaybackSupported();
}

bool AudioCollaborativeManager::IsCollaborativePlaybackSupportedForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    return AudioPolicyManager::GetInstance().IsCollaborativePlaybackSupportedForDevice(selectedAudioDevice);
}

bool AudioCollaborativeManager::IsCollaborativePlaybackEnabledForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    return AudioPolicyManager::GetInstance().IsCollaborativePlaybackEnabledForDevice(selectedAudioDevice);
}

int32_t AudioCollaborativeManager::SetCollaborativePlaybackEnabledForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, bool enabled)
{
    CHECK_AND_RETURN_RET(selectedAudioDevice != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "selectedAudioDevice is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetCollaborativePlaybackEnabledForDevice(selectedAudioDevice,
        enabled);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetCollaborativePlaybackEnabledForDevice failed"));
    return ret;
}

int32_t AudioCollaborativeManager::RegisterCollaborationEnabledForCurrentDeviceEventListener(
    const std::shared_ptr<AudioCollaborationEnabledChangeForCurrentDeviceCallback> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().RegisterCollaborationEnabledForCurrentDeviceEventListener(
        callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "RegisterCollaborationEnabledForCurrentDeviceEventListener failed"));
    return ret;
}

int32_t AudioCollaborativeManager::UnregisterCollaborationEnabledForCurrentDeviceEventListener()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnregisterCollaborationEnabledForCurrentDeviceEventListener();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnregisterCollaborationEnabledForCurrentDeviceEventListener failed"));
    return ret;
}
} // AudioStandard
} // OHOS
