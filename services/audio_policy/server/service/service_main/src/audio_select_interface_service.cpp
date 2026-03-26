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
#define LOG_TAG "AudioSelectInterfaceService"
#endif

#include "audio_select_interface_service.h"

#include "audio_errors.h"
#include "audio_event_utils.h"
#include "audio_bundle_manager.h"
#include "bluetooth_device_manager.h"
#include "audio_bluetooth_manager.h"
#include "sle_audio_device_manager.h"
#include "media_monitor_manager.h"
#include "audio_affinity_manager.h"
#include "audio_stream_collector.h"
#include "audio_server_proxy.h"
#include "audio_core_service.h"
#include "audio_router_map.h"

namespace OHOS {
namespace AudioStandard {
static constexpr uint32_t INVAILD_STREAMID = 0;

void AudioSelectInterfaceService::Init(std::shared_ptr<AudioA2dpOffloadManager> audioA2dpOffloadManager)
{
    audioA2dpOffloadManager_ = audioA2dpOffloadManager;
}

void AudioRecoveryDevice::DeInit()
{
    audioA2dpOffloadManager_ = nullptr;
}

int32_t AudioSelectInterfaceService::SetDeviceActive(DeviceType deviceType, bool active,
    const std::string &address, const int32_t uid)
{
    CHECK_AND_RETURN_RET_LOG(deviceType != DEVICE_TYPE_NONE, ERR_DEVICE_NOT_SUPPORTED, "Invalid device");

    auto isPresent = [&deviceType, &address] (const std::shared_ptr<AudioDeviceDescriptor> &desc) {
        CHECK_AND_RETURN_RET_LOG(desc != nullptr, false, "SetDeviceActive::Invalid device descriptor");
        bool typeMatch = (deviceType == desc->deviceType_) || (address.empty() && deviceType == DEVICE_TYPE_FILE_SINK);
 	    bool addrMatch = address.empty() || (address == desc->macAddress_);
 	    return typeMatch && addrMatch;
    };
    auto callDevices = audioPolicyUtils_.GetAvailableDevicesInner(CALL_OUTPUT_DEVICES);
    auto itr = std::find_if(callDevices.begin(), callDevices.end(), isPresent);
    CHECK_AND_RETURN_RET_LOG(itr != callDevices.end(), ERR_OPERATION_FAILED,
        "Requested device not available %{public}d", deviceType);

    int32_t ownerUid = audioSceneManager_.GetAudioSceneOwnerUid();
    int32_t callerUid = GetPreferredUid(uid);
    // auto &Strategy = AudioRouterSelectStrategy::GetInstance();
    if (!active) {
        // Strategy.SetCallOutputDevice(uid, INVAILD_STREAMID, std::make_shared<AudioDeviceDescriptor>());
        audioPolicyUtils_.SetPreferredDevice(AUDIO_CALL_RENDER, 
            std::make_shared<AudioDeviceDescriptor>(), uid, "SetDeviceActive");
#ifdef BLUETOOTH_ENABLE
        CHECK_AND_RETURN_RET(callerUid == SYSTEM_UID || callerUid == ownerUid, SUCCESS);
        HandleNegtiveBt(deviceType);
#endif
    } else {
        if (!address.empty() && deviceType == DEVICE_TYPE_BLUETOOTH_SCO) {
            (*itr)->isEnable_ = true;
            audioDeviceManager_.UpdateDevicesListInfo(std::make_shared<AudioDeviceDescriptor>(**itr), ENABLE_UPDATE);
            audioPolicyUtils_.ClearScoDeviceSuspendState(address);
        }
        // Strategy.SetCallOutputDevice(uid, INVAILD_STREAMID, std::make_shared<AudioDeviceDescriptor>(**itr));
        audioPolicyUtils_.SetPreferredDevice(AUDIO_CALL_RENDER, *itr, uid, "SetDeviceActive");
#ifdef BLUETOOTH_ENABLE
        CHECK_AND_RETURN_RET(callerUid == SYSTEM_UID || callerUid == ownerUid, SUCCESS);
        HandleActiveBt(deviceType, (*itr)->macAddress_);
#endif
    }
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SetAudioClientInfoMgrCallback(sptr<IStandardAudioPolicyManagerListener> &callback)
{
    audioClientInfoMgrCallback_ = callback;
    return 0;
}

int32_t AudioSelectInterfaceService::GetPreferredUid(int32_t uid)
{
    int32_t callerUid = uid;
    if (audioClientInfoMgrCallback_ != nullptr) {
        auto callerPid = IPCSkeleton::GetCallingPid();
        std::string bundleName = AudioBundleManager::GetBundleNameFromUid(callerUid);
        bool ret = false;
        audioClientInfoMgrCallback_->OnCheckClientInfo(bundleName, callerUid, callerPid, ret);
    }
    return callerUid;
}

void AudioSelectInterfaceService::HandleNegtiveBt(DeviceType deviceType)
{
    auto currentOutputDevice = audioActiveDevice_.GetCurrentOutputDevice();
    if (currentOutputDevice.deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO &&
        deviceType == DEVICE_TYPE_BLUETOOTH_SCO) {
        Bluetooth::SendUserSelectionEvent(DEVICE_TYPE_BLUETOOTH_SCO,
            currentOutputDevice.macAddress_, USER_NOT_SELECT_SLE);
        Bluetooth::AudioHfpManager::DisconnectSco();
    }
    if (currentOutputDevice.deviceType_ == DEVICE_TYPE_NEARLINK &&
        deviceType == DEVICE_TYPE_NEARLINK) {
        SleAudioDeviceManager::GetInstance().SendUserSelection(currentOutputDevice,
            STREAM_USAGE_VOICE_COMMUNICATION, USER_NOT_SELECT_SLE);
    }
}

void AudioSelectInterfaceService::HandleActiveBt(DeviceType deviceType, std::string macAddress)
{
    auto currentOutputDevice = audioActiveDevice_.GetCurrentOutputDevice();
    if (currentOutputDevice.deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO &&
        deviceType != DEVICE_TYPE_BLUETOOTH_SCO) {
        Bluetooth::SendUserSelectionEvent(DEVICE_TYPE_BLUETOOTH_SCO,
            currentOutputDevice.macAddress_, USER_NOT_SELECT_SLE);
        Bluetooth::AudioHfpManager::DisconnectSco();
    }
    if (currentOutputDevice.deviceType_ != DEVICE_TYPE_BLUETOOTH_SCO &&
        deviceType == DEVICE_TYPE_BLUETOOTH_SCO) {
        Bluetooth::SendUserSelectionEvent(DEVICE_TYPE_BLUETOOTH_SCO,
            macAddress, USER_SELECT_SLE);
    }
    if (currentOutputDevice.deviceType_ == DEVICE_TYPE_NEARLINK &&
        deviceType != DEVICE_TYPE_NEARLINK) {
        SleAudioDeviceManager::GetInstance().SendUserSelection(currentOutputDevice,
            STREAM_USAGE_VOICE_COMMUNICATION, USER_NOT_SELECT_SLE);
    }
    if (deviceType == DEVICE_TYPE_NEARLINK) {
        SleAudioDeviceManager::GetInstance().SendUserSelection(currentOutputDevice,
            STREAM_USAGE_VOICE_COMMUNICATION, USER_SELECT_SLE);
    }
}

int32_t AudioSelectInterfaceService::SelectOutputDevice(sptr<AudioRendererFilter> audioRendererFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc, const int32_t audioDeviceSelectMode,
    const bool isNeedNotifyBt)
{
    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr && !selectedDesc.empty() && selectedDesc[0] != nullptr,
        ERROR, "ptr exception");
    SelectOutputDeviceLog(audioRendererFilter, selectedDesc, audioDeviceSelectMode);
    CHECK_AND_RETURN_RET_LOG(selectedDesc.size() == 1 && selectedDesc[0] &&
        selectedDesc[0]->deviceRole_ == DeviceRole::OUTPUT_DEVICE, ERR_INVALID_OPERATION, "DeviceCheck no success");

    int32_t res = SUCCESS;
    StreamUsage strUsage = audioRendererFilter->rendererInfo.streamUsage;
    auto audioDevUsage = audioPolicyUtils_.GetAudioDeviceUsageByStreamUsage(strUsage);

    if (audioStateManager_.IsExcludedDevice(audioDevUsage, selectedDesc[0])) {
        res = UnexcludeOutputDevicesInner(audioDevUsage, selectedDesc);
        CHECK_AND_RETURN_RET_LOG(res == SUCCESS, res, "UnexcludeOutputDevicesInner fail");
    }

    audioActiveDevice_.NotifyUserSelectionEventToRemote(selectedDesc[0]);

    bool isVirtualDevice = audioDeviceManager_.IsVirtualConnectedDevice(selectedDesc[0]);
    if (isVirtualDevice == true) {
        selectedDesc[0]->connectState_ = VIRTUAL_CONNECTED;
    }

    SetDeviceEnableAndUsage(selectedDesc[0]);

    RestoreSelectRendererDevice(selectedDesc[0], audioRendererFilter->uid);
    if (audioDeviceSelectMode == SELECT_STRATEGY_INDEPENDENT && audioRendererFilter->uid >= 0) {
        return SelectOutputDeviceByFilterInner(audioRendererFilter, selectedDesc);
    }
    if (audioRendererFilter->rendererInfo.rendererFlags == STREAM_FLAG_FAST) {
        return SelectOutputDeviceForFastInner(audioRendererFilter, selectedDesc);
    }

    if (selectedDesc[0]->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO) {
        audioPolicyUtils_.ClearScoDeviceSuspendState(selectedDesc[0]->macAddress_);
    }

    res = SetRenderDeviceForUsage(strUsage, selectedDesc[0], audioRendererFilter->uid);
    CHECK_AND_RETURN_RET_LOG(res == SUCCESS, res, "SetRenderDeviceForUsage fail");

    // If the selected device is virtual device, connect it.
    if (isVirtualDevice) {
        int32_t ret = ConnectVirtualDevice(selectedDesc[0]);
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Connect device [%{public}s] failed",
            GetEncryptStr(selectedDesc[0]->macAddress_).c_str());
        return SUCCESS;
    }

    if (isNeedNotifyBt) {
        audioActiveDevice_.NotifyUserSelectionEventToBt(selectedDesc[0], strUsage);
    }
    HandleFetchDeviceChange(AudioStreamDeviceChangeReason::OVERRODE, "SelectOutputDevice");
    audioDeviceCommon_.OnPreferredOutputDeviceUpdated(audioActiveDevice_.GetCurrentOutputDevice(),
        AudioStreamDeviceChangeReason::OVERRODE);
    WriteSelectOutputSysEvents(selectedDesc, strUsage);
    return SUCCESS;
}

void AudioSelectInterfaceService::SelectOutputDeviceLog(sptr<AudioRendererFilter> audioRendererFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc, const int32_t audioDeviceSelectMode)
{
    AUDIO_WARNING_LOG("[ADeviceEvent] uid[%{public}d] type[%{public}d] islocal [%{public}d] mac[%{public}s] " \
        "streamUsage[%{public}d] callerUid[%{public}d] audioDeviceSelectMode[%{public}d]", audioRendererFilter->uid,
        selectedDesc[0]->deviceType_, selectedDesc[0]->networkId_ == LOCAL_NETWORK_ID,
        audioPolicyUtils_.GetEncryptAddr(selectedDesc[0]->macAddress_).c_str(),
        audioRendererFilter->rendererInfo.streamUsage, IPCSkeleton::GetCallingUid(), audioDeviceSelectMode);
}

int32_t AudioSelectInterfaceService::UnexcludeOutputDevicesInner(AudioDeviceUsage audioDevUsage,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    CHECK_AND_RETURN_RET_LOG(audioDeviceDescriptors.size() > 0, ERR_INVALID_PARAM, "No device to exclude");

    for (const auto &desc : audioDeviceDescriptors) {
        CHECK_AND_RETURN_RET_LOG(desc != nullptr, ERR_INVALID_PARAM, "Invalid device descriptor");
        WriteUnexcludeOutputSysEvents(audioDevUsage, desc);
    }
    audioStateManager_.UnexcludeOutputDevices(audioDevUsage, audioDeviceDescriptors);
    return SUCCESS;
}

void AudioSelectInterfaceService::WriteUnexcludeOutputSysEvents(const AudioDeviceUsage audioDevUsage,
    const std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    int64_t timeStamp = audioPolicyUtils_.GetCurrentTimeMS();
    auto uid = IPCSkeleton::GetCallingUid();
    shared_ptr<Media::MediaMonitor::EventBean> bean = make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::EXCLUDE_OUTPUT_DEVICE,
        Media::MediaMonitor::BEHAVIOR_EVENT);
    bean->Add("CLIENT_UID", static_cast<int32_t>(uid));
    bean->Add("TIME_STAMP", static_cast<uint64_t>(timeStamp));
    bean->Add("EXCLUSION_STATUS", UNEXCLUDED);
    bean->Add("AUDIO_DEVICE_USAGE", static_cast<int32_t>(audioDevUsage));
    bean->Add("DEVICE_TYPE", desc->deviceType_);
    bean->Add("NETWORKID", desc->networkId_);
    bean->Add("ADDRESS", desc->macAddress_);
    bean->Add("DEVICE_NAME", desc->deviceName_);
    bean->Add("BT_TYPE", desc->deviceCategory_);
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

void AudioSelectInterfaceService::SetDeviceEnableAndUsage(const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc)
{
    deviceDesc->isEnable_ = true;
    audioDeviceManager_.UpdateDevicesListInfo(deviceDesc, ENABLE_UPDATE);
    deviceDesc->deviceUsage_ = ALL_USAGE;
    audioDeviceManager_.UpdateDevicesListInfo(deviceDesc, USAGE_UPDATE);
    deviceDesc->exceptionFlag_ = false;
    audioDeviceManager_.UpdateDevicesListInfo(deviceDesc, EXCEPTION_FLAG_UPDATE);
}

void AudioSelectInterfaceService::RestoreSelectRendererDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc, const int32_t uid)
{
    CHECK_AND_RETURN_LOG(deviceDesc != nullptr, "deviceDesc is nullptr");
    if (deviceDesc->deviceType_ == DEVICE_TYPE_NONE && uid >= 0) {
        AudioAffinityManager::GetAudioAffinityManager().DelSelectRendererDevice(uid);
    }
}

int32_t AudioSelectInterfaceService::SelectOutputDeviceByFilterInner(sptr<AudioRendererFilter> audioRendererFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc)
{
    AudioAffinityManager::GetAudioAffinityManager().AddSelectRendererDevice(audioRendererFilter->uid, selectedDesc[0]);
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> rendererChangeInfos;
    AudioStreamCollector::GetAudioStreamCollector().GetCurrentRendererChangeInfos(rendererChangeInfos);
    for (auto &changeInfo : rendererChangeInfos) {
        if (changeInfo->clientUID == audioRendererFilter->uid && changeInfo->sessionId != 0) {
            RestoreInfo restoreInfo;
            restoreInfo.restoreReason = STREAM_SPLIT;
            AudioServerProxy::GetInstance().RestoreSessionProxy(changeInfo->sessionId, restoreInfo);
        }
    }
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SelectOutputDeviceForFastInner(sptr<AudioRendererFilter> audioRendererFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc)
{
    int32_t res = SetRenderDeviceForUsage(audioRendererFilter->rendererInfo.streamUsage, selectedDesc[0]);
    CheckAndWriteDeviceChangeExceptionEvent(res == SUCCESS, AudioStreamDeviceChangeReason::OVERRODE,
        selectedDesc[0]->deviceType_, selectedDesc[0]->deviceRole_, res, "SetRenderDeviceForUsage fail");
    CHECK_AND_RETURN_RET_LOG(res == SUCCESS, res, "SetRenderDeviceForUsage fail");
    SetRenderDeviceForUsage(audioRendererFilter->rendererInfo.streamUsage, selectedDesc[0]);
    res = SelectFastOutputDevice(audioRendererFilter, selectedDesc[0]);
    CheckAndWriteDeviceChangeExceptionEvent(res == SUCCESS, AudioStreamDeviceChangeReason::OVERRODE,
        selectedDesc[0]->deviceType_, selectedDesc[0]->deviceRole_, res, "AddFastRouteMapInfo failed");
    CHECK_AND_RETURN_RET_LOG(res == SUCCESS, res,
        "AddFastRouteMapInfo failed! fastRouteMap is too large!");
    AudioCoreService::GetCoreService()->FetchOutputDeviceAndRoute("SelectOutputDeviceForFastInner",
        AudioStreamDeviceChangeReason::OVERRODE);
    return true;
}

int32_t AudioSelectInterfaceService::SetRenderDeviceForUsage(StreamUsage streamUsage,
    std::shared_ptr<AudioDeviceDescriptor> desc, const int32_t uid)
{
    // get deviceUsage and preferredType
    auto deviceUsage = audioPolicyUtils_.GetAudioDeviceUsageByStreamUsage(streamUsage);
    auto preferredType = audioPolicyUtils_.GetPreferredTypeByStreamUsage(streamUsage);
    auto tempId = desc->deviceId_;

    // find device
    auto devices = audioPolicyUtils_.GetAvailableDevicesInner(deviceUsage);
    auto itr = std::find_if(devices.begin(), devices.end(), [&desc](const auto &device) {
        return (desc->deviceType_ == device->deviceType_) &&
            (desc->macAddress_ == device->macAddress_) &&
            (desc->networkId_ == device->networkId_) &&
            (!IsUsb(desc->deviceType_) || desc->deviceRole_ == device->deviceRole_);
    });
    CHECK_AND_RETURN_RET_LOG(itr != devices.end() || desc->deviceType_ == DEVICE_TYPE_NONE, ERR_INVALID_OPERATION,
        "device not available type:%{public}d macAddress:%{public}s id:%{public}d networkId:%{public}s",
        desc->deviceType_, GetEncryptAddr(desc->macAddress_).c_str(),
        tempId, GetEncryptStr(desc->networkId_).c_str());
    // set preferred device
    std::shared_ptr<AudioDeviceDescriptor> descriptor = (desc->deviceType_ == DEVICE_TYPE_NONE ?
        desc : std::make_shared<AudioDeviceDescriptor>(**itr));
    CHECK_AND_RETURN_RET_LOG(descriptor != nullptr, ERR_INVALID_OPERATION, "Create device descriptor failed");

    auto callerUid = uid == -1 ? IPCSkeleton::GetCallingUid() : uid;
    // auto &Strategy = AudioRouterSelectStrategy::GetInstance();
    if (preferredType == AUDIO_CALL_RENDER) {
        int32_t PreferUid = GetPreferredUid(callerUid);
        audioPolicyUtils_.SetPreferredDevice(preferredType, descriptor, callerUid, "SelectOutputDevice");
        // Strategy.SetCallOutputDevice(PreferUid, INVAILD_STREAMID, descriptor);
    } else {
        audioPolicyUtils_.SetPreferredDevice(preferredType, descriptor);
        // Strategy.SetMediaOutputDevice(SYSTEM_UID, INVAILD_STREAMID, descriptor);
    }
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SelectFastOutputDevice(sptr<AudioRendererFilter> audioRendererFilter,
    std::shared_ptr<AudioDeviceDescriptor> deviceDescriptor)
{
    AUDIO_INFO_LOG("Start for uid[%{public}d] device[%{public}s]", audioRendererFilter->uid,
        GetEncryptStr(deviceDescriptor->networkId_).c_str());
    // note: check if stream is already running
    // if is running, call moveProcessToEndpoint.

    // otherwises, keep router info in the map
    int32_t res = AudioRouteMap::GetInstance().AddFastRouteMapInfo(audioRendererFilter->uid, deviceDescriptor->networkId_,
        OUTPUT_DEVICE);
    return res;
}

int32_t AudioSelectInterfaceService::ConnectVirtualDevice(std::shared_ptr<AudioDeviceDescriptor> &selectedDesc)
{
    CHECK_AND_RETURN_RET_LOG(selectedDesc != nullptr, ERROR_INVALID_PARAM, "selectedDesc is nullptr");
    CHECK_AND_RETURN_RET_LOG(selectedDesc->networkId_ == LOCAL_NETWORK_ID, SUCCESS,
        "Virtual remote device, not process");

    AUDIO_INFO_LOG("Connect virtual device[%{public}s]", GetEncryptAddr(selectedDesc->macAddress_).c_str());
    if (selectedDesc->deviceType_ == DEVICE_TYPE_BLUETOOTH_A2DP ||
        selectedDesc->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO) {
        Bluetooth::AudioA2dpManager::Connect(selectedDesc->macAddress_);
        Bluetooth::AudioHfpManager::Connect(selectedDesc->macAddress_);
    } else {
        int32_t result = SleAudioDeviceManager::GetInstance().ConnectAllowedProfiles(selectedDesc->macAddress_);
        CHECK_AND_RETURN_RET_LOG(result == SUCCESS, result, "Nearlink connect failed");
    }
    return SUCCESS;
}

void AudioSelectInterfaceService::HandleFetchDeviceChange(const AudioStreamDeviceChangeReason &reason,
    const std::string &caller)
{
    AudioCoreService::GetCoreService()->FetchOutputDeviceAndRoute("HandleFetchDeviceChange", reason);
    AudioCoreService::GetCoreService()->FetchInputDeviceAndRoute("HandleFetchDeviceChange");
    auto currentInputDevice = audioActiveDevice_.GetCurrentInputDevice();
    auto currentOutputDevice = audioActiveDevice_.GetCurrentOutputDevice();
    AudioCoreService::GetCoreService()->ReloadSourceForDeviceChange(
        currentInputDevice,
        currentOutputDevice, caller);
    CHECK_AND_RETURN_LOG(audioA2dpOffloadManager_ != nullptr, "audioA2dpOffloadManager_ is nullptr");
    if ((currentOutputDevice.deviceType_ != DEVICE_TYPE_BLUETOOTH_A2DP) ||
        (currentOutputDevice.networkId_ != LOCAL_NETWORK_ID)) {
        audioA2dpOffloadManager_->UpdateA2dpOffloadFlagForA2dpDeviceOut();
    } else {
        audioA2dpOffloadManager_->UpdateA2dpOffloadFlagForAllStream(currentOutputDevice.deviceType_);
    }
}

void AudioSelectInterfaceService::WriteSelectOutputSysEvents(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &selectedDesc,
    StreamUsage strUsage)
{
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::SET_FORCE_USE_AUDIO_DEVICE,
        Media::MediaMonitor::BEHAVIOR_EVENT);
    AudioDeviceDescriptor curOutputDeviceDesc = audioActiveDevice_.GetCurrentOutputDevice();
    bean->Add("CLIENT_UID", static_cast<int32_t>(IPCSkeleton::GetCallingUid()));
    bean->Add("DEVICE_TYPE", curOutputDeviceDesc.deviceType_);
    bean->Add("STREAM_TYPE", strUsage);
    bean->Add("BT_TYPE", curOutputDeviceDesc.deviceCategory_);
    bean->Add("DEVICE_NAME", curOutputDeviceDesc.deviceName_);
    bean->Add("ADDRESS", curOutputDeviceDesc.macAddress_);
    bean->Add("IS_PLAYBACK", 1);
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

int32_t AudioSelectInterfaceService::SelectInputDevice(sptr<AudioCapturerFilter> audioCapturerFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc)
{
    return SUCCESS;
}

int32_t AudioSelectInterfaceService::SelectInputDeviceByUid(const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc,
    int32_t uid)
{
    return SUCCESS;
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
