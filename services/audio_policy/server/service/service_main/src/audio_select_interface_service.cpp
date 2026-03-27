/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with License.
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
#define LOG_TAG "AudioSelectInterfaceService"
#endif

#include "audio_select_interface_service.h"

#include "audio_errors.h"
#include "audio_router_infra.h"
#include "audio_device_simple_descriptor.h"
#include "audio_policy_utils.h"
#include "audio_core_service.h"
#include "audio_scene_manager.h"
#include "audio_policy_log.h"
#include "audio_device_manager.h"
#include "audio_active_device.h"
#include "audio_recovery_device.h"
#include "ipc_skeleton.h"

namespace OHOS {
namespace AudioStandard {
int32_t AudioSelectInterfaceService::SetDeviceActive(DeviceType deviceType, bool active,
    const std::string &address, const int32_t uid)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SelectOutputDevice(sptr<AudioRendererFilter> audioRendererFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc, const int32_t audioDeviceSelectMode,
    const bool isNeedNotifyBt)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SelectInputDevice(sptr<AudioCapturerFilter> audioCapturerFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc)
{
    CHECK_AND_RETURN_RET_LOG(audioCapturerFilter != nullptr && !selectedDesc.empty() && selectedDesc[0] != nullptr,
        ERROR, "ptr exception");
    AUDIO_WARNING_LOG("uid[%{public}d] type[%{public}d] mac[%{public}s] pid[%{public}d]",
        audioCapturerFilter->uid, selectedDesc[0]->deviceType_,
        GetEncryptAddr(selectedDesc[0]->macAddress_).c_str(), IPCSkeleton::GetCallingPid());
    
    int32_t res = AudioPolicyUtils::GetInstance().DeviceParamsCheck(DeviceRole::INPUT_DEVICE, selectedDesc);
    CHECK_AND_RETURN_RET(res == SUCCESS, res);
    
    SourceType srcType = audioCapturerFilter->capturerInfo.sourceType;
    AudioScene scene = AudioSceneManager::GetInstance().GetAudioScene(true);
    
    auto simpleDesc = std::make_shared<AudioDeviceSimpleDescriptor>(
        selectedDesc[0]->deviceType_, selectedDesc[0]->deviceRole_,
        selectedDesc[0]->deviceId_, selectedDesc[0]->networkId_);
    
    AudioRouterInfra::GetInstance().RefreshSelectDevice(SelectDeviceType::MEDIA_INPUT,
        audioCapturerFilter->uid, simpleDesc);
    
    AudioPolicyUtils::GetInstance().SetPreferredDevice(AUDIO_RECORD_CAPTURE, selectedDesc[0]);
    
    AudioCoreService::GetCoreService()->FetchInputDeviceAndRoute("SelectInputDevice");
    AudioCoreService::GetCoreService()->ReloadSourceForDeviceChange(
        AudioActiveDevice::GetInstance().GetCurrentInputDevice(),
        AudioActiveDevice::GetInstance().GetCurrentOutputDevice(), "SelectInputDevice");
    
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SelectInputDeviceByUid(const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc,
    int32_t uid)
{
    auto desc = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(deviceDesc->deviceId_);
    CHECK_AND_RETURN_RET_LOG(desc != nullptr, ERROR, "device not found, device id: %{public}d", deviceDesc->deviceId_);
    
    bool isVirtualDevice = AudioDeviceManager::GetAudioDeviceManager().IsVirtualConnectedDevice(desc);
    if (isVirtualDevice) {
        AUDIO_INFO_LOG("is a virtual device, deviceId: %{public}d", desc->deviceId_);
        int32_t ret = AudioRecoveryDevice::GetInstance().ConnectVirtualDevice(desc);
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ERROR, "Connect device [%{public}s] failed",
            GetEncryptStr(desc->macAddress_).c_str());
    }
    
    auto simpleDesc = std::make_shared<AudioDeviceSimpleDescriptor>(
        desc->deviceType_, desc->deviceRole_, desc->deviceId_, desc->networkId_);
    
    AudioRouterInfra::GetInstance().RefreshSelectDevice(SelectDeviceType::MEDIA_INPUT, uid, simpleDesc);
    
    AudioScene scene = AudioSceneManager::GetInstance().GetAudioScene(true);
    CHECK_AND_RETURN_RET(scene != AUDIO_SCENE_PHONE_CALL && scene != AUDIO_SCENE_PHONE_CHAT, SUCCESS);
    
    int32_t result = AudioCoreService::GetCoreService()->FetchInputDeviceAndRoute("SelectInputDeviceByUid");
    return result;
}

int32_t AudioSelectInterfaceService::ExcludeOutputDevices(AudioDeviceUsage audioDevUsage,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::UnexcludeOutputDevices(AudioDeviceUsage audioDevUsage,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SetSessionDefaultOutputDevice(const int32_t callerPid,
    const DeviceType &deviceType)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SetDefaultOutputDevice(
    const DeviceType deviceType, const uint32_t sessionID, const StreamUsage streamUsage, bool isRunning,
    bool skipForce)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SetInputDevice(const DeviceType deviceType, const uint32_t sessionID,
    const SourceType sourceType, bool isRunning)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::PreferBluetoothAndNearlinkRecordByUid(int32_t uid,
    BluetoothAndNearlinkPreferredRecordCategory category)
{
    return SUCCESS;
}

void AudioSelectInterfaceService::SetPreferredInputDeviceIfValid(std::shared_ptr<AudioStreamDescriptor> streamDesc)
{
    return;
}

void AudioSelectInterfaceService::OnForcedDeviceSelected(DeviceType devType, const std::string &macAddress,
    sptr<AudioRendererFilter> filter, const std::string &caller)
{
    return;
}

void AudioSelectInterfaceService::OnPrivacyDeviceSelected(DeviceType devType, const std::string &macAddress,
    const std::string &caller)
{
    return;
}

} // namespace AudioStandard
} // namespace OHOS
