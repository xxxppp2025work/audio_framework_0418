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
#define LOG_TAG "AudioCollaborativeService"
#endif
#include <array>
#include <cstring>
#include <unordered_set>
#include "ipc_skeleton.h"
#include "audio_collaborative_service.h"
#include "media_monitor_manager.h"
#include "audio_core_service.h"
#include "audio_active_device.h"
#include "audio_connected_device.h"
#include "audio_pipe_manager.h"
#include "audio_stream_enum.h"
#include "manager/hdi_adapter_manager.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
namespace OHOS {
namespace AudioStandard {
static const std::string AUDIO_COLLABORATIVE_SERVICE_LABEL = "COLLABORATIVE";
static const std::string BLUETOOTH_EFFECT_CHAIN_NAME = "EFFECTCHAIN_COLLABORATIVE";
const int ADDRESS_STR_LEN = 17;
const int START_POS = 6;
const int END_POS = 13;
static constexpr int32_t SET_COLLABORATIVE_PLAYBACK_ENABLED_FOR_DEVICE_TIMEOUT = 15;
static constexpr int32_t COLLABORATIVE_CAPTURE_SAMPLE_RATE = 48000;
static constexpr int32_t COLLABORATIVE_CAPTURE_CHANNELS = 2;
static constexpr int32_t COLLABORATIVE_CAPTURE_SELECT_UID = 1041;

static std::string GetEncryptAddr(const std::string &addr)
{
    if (addr.empty() || addr.length() != ADDRESS_STR_LEN) {
        return std::string("");
    }
    std::string tmp = "**:**:**:**:**:**";
    std::string out = addr;
    for (int i = START_POS; i <= END_POS; i++) {
        out[i] = tmp[i];
    }
    return out;
}

void AudioCollaborativeService::Init(const std::vector<EffectChain> &effectChains)
{
    AUDIO_INFO_LOG("AudioCollaborative service initialized!");
    isCollaborativePlaybackSupported_ = false;
    for (auto effectChain: effectChains) {
        if (effectChain.name != BLUETOOTH_EFFECT_CHAIN_NAME) { // only support bluebooth effectchain?
            continue;
        }
        if (effectChain.label == AUDIO_COLLABORATIVE_SERVICE_LABEL) {
            isCollaborativePlaybackSupported_ = true;
        }
    }
    RecoverCollaborativeState();
    UpdateCollaborativeStateReal();
    LoadCollaborationConfig();
}

bool AudioCollaborativeService::IsCollaborativePlaybackSupported()
{
    return isCollaborativePlaybackSupported_;
}

bool AudioCollaborativeService::IsCollaborativePlaybackSupportedForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    if (!isCollaborativePlaybackSupported_ || selectedAudioDevice == nullptr) {
        return false;
    }
#ifdef BLUETOOTH_ENABLE
    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    Bluetooth::BluetoothRemoteDevice device = Bluetooth::BluetoothRemoteDevice(selectedAudioDevice->macAddress_);
    std::string productId;
    device.GetDeviceProductId(productId);
    int ret = audioPolicyManager_.UpdateCollaborativeProductId(productId);
    if (ret != SUCCESS) {
        AUDIO_INFO_LOG("IsCollaborativePlaybackSupportedForDevice false productId: %{public}s update ret=%{public}d",
            productId.c_str(), ret);
        return false;
    }
    return true;
#endif
    return false;
}

void AudioCollaborativeService::UpdateCurrentDevice(const AudioDeviceDescriptor &selectedAudioDevice)
{
    AUDIO_INFO_LOG("UpdateCurrentDevice Entered, seletedAudioDevice.deviceType_: %{public}d",
        selectedAudioDevice.deviceType_);
    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    
    if (selectedAudioDevice.macAddress_ != curDeviceAddress_) {
        curDeviceAddress_ = selectedAudioDevice.macAddress_;
        AUDIO_INFO_LOG("Update current device macAddress %{public}s for AudioCollaborativeSerivce",
            GetEncryptAddr(curDeviceAddress_).c_str());
    }
    // current device is not A2DP but already in map and opened. May change from A2DP to SCO
    // collaborative closed when SCO but reserved, will recover to opened later
    if ((selectedAudioDevice.deviceType_ != DEVICE_TYPE_BLUETOOTH_A2DP) &&
        addressToCollaborativeEnabledMap_.find(curDeviceAddress_) != addressToCollaborativeEnabledMap_.end() &&
        addressToCollaborativeEnabledMap_[curDeviceAddress_] == COLLABORATIVE_OPENED) {
        addressToCollaborativeEnabledMap_[curDeviceAddress_] = COLLABORATIVE_RESERVED;
        WriteCollaborativeStateSysEvents(curDeviceAddress_, addressToCollaborativeEnabledMap_[curDeviceAddress_]);
    }
    // current device is A2DP and is reserved state, which comes back from other type like SCO, should be opened
    if ((selectedAudioDevice.deviceType_ == DEVICE_TYPE_BLUETOOTH_A2DP) &&
        addressToCollaborativeEnabledMap_.find(curDeviceAddress_) != addressToCollaborativeEnabledMap_.end() &&
        addressToCollaborativeEnabledMap_[curDeviceAddress_] == COLLABORATIVE_RESERVED) {
        addressToCollaborativeEnabledMap_[curDeviceAddress_] = COLLABORATIVE_OPENED;
        WriteCollaborativeStateSysEvents(curDeviceAddress_, addressToCollaborativeEnabledMap_[curDeviceAddress_]);
    }
    UpdateCollaborativeStateReal();
}

int32_t AudioCollaborativeService::SetCollaborativePlaybackEnabledForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, bool enabled)
{
    AUDIO_INFO_LOG("SetCollaborativePlaybackEnabledForDevice Entered!");
    int32_t ret;
    {
        std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
        std::string deviceAddress = selectedAudioDevice->macAddress_;
        AUDIO_INFO_LOG("Device Collaborative Enabled should be set to: %{public}d", enabled);
        addressToCollaborativeEnabledMap_[deviceAddress] = enabled ? COLLABORATIVE_OPENED : COLLABORATIVE_CLOSED;
        WriteCollaborativeStateSysEvents(deviceAddress, addressToCollaborativeEnabledMap_[deviceAddress]);
        ret = UpdateCollaborativeStateReal();
    }
    
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "UpdateCollaborativeStateReal failed!");
    AudioXCollie AudioXCollie("AudioCollaborativeService::SetCollaborativePlaybackEnabledForDevice",
        SET_COLLABORATIVE_PLAYBACK_ENABLED_FOR_DEVICE_TIMEOUT,
        [](void *) {
            AUDIO_ERR_LOG("SetCollaborativePlaybackEnabledForDevice timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG | AUDIO_XCOLLIE_FLAG_RECOVERY);
    CHECK_AND_RETURN_RET_LOG(AudioCoreService::GetCoreService() != nullptr &&
        AudioCoreService::GetCoreService()->GetEventEntry() != nullptr,  ERR_OPERATION_FAILED, "nullptr");
    AudioCoreService::GetCoreService()->GetEventEntry()->
        FetchOutputDeviceAndRoute("SetCollaborativePlaybackEnabledForDevice");
    return SUCCESS;
}

bool AudioCollaborativeService::IsExternalCollaborativeCaptureDevice(DeviceType deviceType) const
{
    static const std::unordered_set<DeviceType> externalInputTypes = {
        DEVICE_TYPE_WIRED_HEADSET,
        DEVICE_TYPE_USB_HEADSET,
        DEVICE_TYPE_USB_ARM_HEADSET,
        DEVICE_TYPE_BLUETOOTH_SCO,
        DEVICE_TYPE_BLUETOOTH_A2DP_IN,
        DEVICE_TYPE_ACCESSORY,
        DEVICE_TYPE_DP,
        DEVICE_TYPE_LINE_DIGITAL,
        DEVICE_TYPE_WIRED_MICIN
    };
    return externalInputTypes.count(deviceType) > 0;
}

bool AudioCollaborativeService::IsCollaborativeCaptureDevicePairValid(
    const std::shared_ptr<AudioDeviceDescriptor> &primaryDevice,
    const std::shared_ptr<AudioDeviceDescriptor> &collaborativeDevice) const
{
    CHECK_AND_RETURN_RET(primaryDevice != nullptr && collaborativeDevice != nullptr, false);
    const DeviceType primaryType = primaryDevice->deviceType_;
    const DeviceType collaborativeType = collaborativeDevice->deviceType_;
    const bool hasOnboardMic = (primaryType == DEVICE_TYPE_MIC) || (collaborativeType == DEVICE_TYPE_MIC);
    CHECK_AND_RETURN_RET(hasOnboardMic, false);

    const DeviceType externalType = primaryType == DEVICE_TYPE_MIC ? collaborativeType : primaryType;
    return IsExternalCollaborativeCaptureDevice(externalType);
}

std::shared_ptr<AudioDeviceDescriptor> AudioCollaborativeService::ResolvePreferredInputDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &primaryDevice,
    const std::shared_ptr<AudioDeviceDescriptor> &collaborativeDevice) const
{
    AudioConnectedDevice &connectedDevice = AudioConnectedDevice::GetInstance();
    const std::array<std::shared_ptr<AudioDeviceDescriptor>, 2> requestedDevices = {primaryDevice, collaborativeDevice};
    for (const auto &device : requestedDevices) {
        if (device == nullptr || !IsExternalCollaborativeCaptureDevice(device->deviceType_)) {
            continue;
        }
        auto desc = connectedDevice.CheckExistInputDevice(device->deviceType_);
        if (desc != nullptr) {
            return desc;
        }
    }

    static const std::array<DeviceType, 9> fallbackPriority = {
        DEVICE_TYPE_USB_ARM_HEADSET,
        DEVICE_TYPE_USB_HEADSET,
        DEVICE_TYPE_WIRED_HEADSET,
        DEVICE_TYPE_BLUETOOTH_SCO,
        DEVICE_TYPE_BLUETOOTH_A2DP_IN,
        DEVICE_TYPE_ACCESSORY,
        DEVICE_TYPE_DP,
        DEVICE_TYPE_LINE_DIGITAL,
        DEVICE_TYPE_WIRED_MICIN
    };
    for (const auto deviceType : fallbackPriority) {
        auto desc = connectedDevice.CheckExistInputDevice(deviceType);
        if (desc != nullptr) {
            return desc;
        }
    }
    return nullptr;
}

int32_t AudioCollaborativeService::SelectFallbackInputDeviceIfNeeded(
    const std::shared_ptr<AudioDeviceDescriptor> &primaryDevice,
    const std::shared_ptr<AudioDeviceDescriptor> &collaborativeDevice)
{
    int32_t callerUid = IPCSkeleton::GetCallingUid();
    if (callerUid <= 0) {
        callerUid = COLLABORATIVE_CAPTURE_SELECT_UID;
    }
    AudioActiveDevice &activeDevice = AudioActiveDevice::GetInstance();
    AudioDeviceDescriptor currentInput = activeDevice.GetCurrentInputDevice(callerUid);
    if (currentInput.deviceType_ == DEVICE_TYPE_NONE) {
        currentInput = activeDevice.GetCurrentInputDevice();
    }
    if (currentInput.deviceType_ != DEVICE_TYPE_MIC) {
        return SUCCESS;
    }

    auto targetInputDevice = ResolvePreferredInputDevice(primaryDevice, collaborativeDevice);
    CHECK_AND_RETURN_RET_LOG(targetInputDevice != nullptr, ERR_INVALID_PARAM,
        "no headset-like input device available to switch from onboard mic");
    CHECK_AND_RETURN_RET_LOG(AudioCoreService::GetCoreService() != nullptr &&
        AudioCoreService::GetCoreService()->GetEventEntry() != nullptr, ERR_OPERATION_FAILED, "core service nullptr");

    AUDIO_INFO_LOG("current input is onboard mic, switch to deviceType:%{public}d before opening collaborative "
        "capture path", targetInputDevice->deviceType_);
    return AudioCoreService::GetCoreService()->GetEventEntry()->SelectInputDeviceByUid(
        targetInputDevice, callerUid);
}

bool AudioCollaborativeService::BuildOnboardMicModuleInfo(AudioModuleInfo &moduleInfo)
{
    std::shared_ptr<AudioPipeManager> pipeManager = AudioPipeManager::GetPipeManager();
    CHECK_AND_RETURN_RET_LOG(pipeManager != nullptr, false, "pipeManager is null");

    std::list<AudioModuleInfo> moduleInfoList;
    CHECK_AND_RETURN_RET_LOG(pipeManager->GetModuleListByType(ClassType::TYPE_PRIMARY, moduleInfoList), false,
        "can not get primary module list");

    bool hasSource = false;
    for (const auto &candidate : moduleInfoList) {
        if (candidate.role != ROLE_SOURCE) {
            continue;
        }
        moduleInfo = candidate;
        hasSource = true;
        if (candidate.name == PRIMARY_MIC) {
            break;
        }
    }
    CHECK_AND_RETURN_RET_LOG(hasSource, false, "can not find primary source module");

    moduleInfo.name = PRIMARY_ONBOARD_MIC;
    moduleInfo.networkId = LOCAL_NETWORK_ID;
    moduleInfo.deviceType = std::to_string(DEVICE_TYPE_MIC);
    moduleInfo.sourceType = std::to_string(SOURCE_TYPE_ONBOARD_MIC);
    moduleInfo.routeFlag = AUDIO_INPUT_FLAG_ONBOARD_MIC;
    moduleInfo.rate = std::to_string(COLLABORATIVE_CAPTURE_SAMPLE_RATE);
    moduleInfo.channels = std::to_string(COLLABORATIVE_CAPTURE_CHANNELS);
    moduleInfo.channelLayout = std::to_string(CH_LAYOUT_STEREO);
    moduleInfo.ecType.clear();
    moduleInfo.ecAdapter.clear();
    moduleInfo.ecSamplingRate.clear();
    moduleInfo.ecFormat.clear();
    moduleInfo.ecChannels.clear();
    moduleInfo.openMicRef.clear();
    moduleInfo.micRefRate.clear();
    moduleInfo.micRefFormat.clear();
    moduleInfo.micRefChannels.clear();
    moduleInfo.micInRate.clear();
    moduleInfo.micInFormat.clear();
    moduleInfo.micInChannels.clear();
    return true;
}

int32_t AudioCollaborativeService::OpenCollaborativeCapturePort()
{
    {
        std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
        if (collaborativeCaptureHandle_ != HDI_INVALID_ID) {
            isCollaborativeCaptureEnabled_ = true;
            return SUCCESS;
        }
    }

    AudioModuleInfo moduleInfo;
    CHECK_AND_RETURN_RET_LOG(BuildOnboardMicModuleInfo(moduleInfo), ERR_OPERATION_FAILED,
        "build onboard mic module info failed");

    uint32_t paIndex = OPEN_PORT_FAILURE;
    AudioIOHandle ioHandle = audioPolicyManager_.OpenAudioPort(moduleInfo, paIndex);
    CHECK_AND_RETURN_RET_LOG(ioHandle != HDI_INVALID_ID && paIndex != OPEN_PORT_FAILURE, ERR_OPERATION_FAILED,
        "open collaborative capture port failed, ioHandle:%{public}u paIndex:%{public}u", ioHandle, paIndex);

    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    collaborativeCaptureHandle_ = ioHandle;
    collaborativeCapturePaIndex_ = paIndex;
    isCollaborativeCaptureEnabled_ = true;
    AUDIO_INFO_LOG("collaborative capture port opened, ioHandle:%{public}u paIndex:%{public}u",
        collaborativeCaptureHandle_, collaborativeCapturePaIndex_);
    return SUCCESS;
}

int32_t AudioCollaborativeService::CloseCollaborativeCapturePort()
{
    AudioIOHandle ioHandle = HDI_INVALID_ID;
    uint32_t paIndex = OPEN_PORT_FAILURE;
    {
        std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
        isCollaborativeCaptureEnabled_ = false;
        if (collaborativeCaptureHandle_ == HDI_INVALID_ID) {
            return SUCCESS;
        }
        ioHandle = collaborativeCaptureHandle_;
        paIndex = collaborativeCapturePaIndex_;
        collaborativeCaptureHandle_ = HDI_INVALID_ID;
        collaborativeCapturePaIndex_ = OPEN_PORT_FAILURE;
    }
    AUDIO_INFO_LOG("close collaborative capture port, ioHandle:%{public}u paIndex:%{public}u", ioHandle, paIndex);
    return audioPolicyManager_.CloseAudioPort(ioHandle, paIndex);
}

int32_t AudioCollaborativeService::SetCollaborativeCaptureEnabledForDevices(
    const std::shared_ptr<AudioDeviceDescriptor> &primaryDevice,
    const std::shared_ptr<AudioDeviceDescriptor> &collaborativeDevice, bool enabled)
{
    if (!enabled) {
        return CloseCollaborativeCapturePort();
    }
    CHECK_AND_RETURN_RET_LOG(IsCollaborativeCaptureDevicePairValid(primaryDevice, collaborativeDevice),
        ERR_INVALID_PARAM, "invalid collaborative capture device pair");
    int32_t switchResult = SelectFallbackInputDeviceIfNeeded(primaryDevice, collaborativeDevice);
    CHECK_AND_RETURN_RET_LOG(switchResult == SUCCESS, switchResult, "switch input device failed");
    return OpenCollaborativeCapturePort();
}

bool AudioCollaborativeService::IsCollaborativePlaybackEnabledForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice)
{
    AUDIO_INFO_LOG("isCollaborativePlaybackEnabledForDevice Entered!");
    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    if (addressToCollaborativeEnabledMap_.find(selectedAudioDevice->macAddress_) !=
        addressToCollaborativeEnabledMap_.end()) {
        AUDIO_INFO_LOG("selected device address %{public}s is in addressToCollaborativeEnabledMap_, state %{public}d",
            GetEncryptAddr(selectedAudioDevice->macAddress_).c_str(),
            addressToCollaborativeEnabledMap_[selectedAudioDevice->macAddress_]);
        return addressToCollaborativeEnabledMap_[selectedAudioDevice->macAddress_] == COLLABORATIVE_OPENED;
    }
    AUDIO_INFO_LOG("address %{public}s is not in map", GetEncryptAddr(selectedAudioDevice->macAddress_).c_str());
    return false;
}

int32_t AudioCollaborativeService::UpdateCollaborativeStateReal()
{
    if (!isCollaborativePlaybackSupported_) {
        AUDIO_INFO_LOG("Local device does not support collaborative service!");
        return ERROR;
    }
    if (addressToCollaborativeEnabledMap_.find(curDeviceAddress_) == addressToCollaborativeEnabledMap_.end()) {
        if (isCollaborativeStateEnabled_) {
            isCollaborativeStateEnabled_ = false;
            HILOG_COMM_INFO("[UpdateCollaborativeStateReal]current device %{public}s is not in "
                "addressToCollaborativeEnabledMap_, close collaborative service",
                GetEncryptAddr(curDeviceAddress_).c_str());
            UpdateCollaborativeStateToHdi(isCollaborativeStateEnabled_);
            return audioPolicyManager_.UpdateCollaborativeState(isCollaborativeStateEnabled_);
        }
        return SUCCESS;
    }
    bool isCurrentCollaborativeEnabled = (addressToCollaborativeEnabledMap_[curDeviceAddress_] == COLLABORATIVE_OPENED);
    if (isCollaborativeStateEnabled_ != isCurrentCollaborativeEnabled) {
        isCollaborativeStateEnabled_ = isCurrentCollaborativeEnabled;
        HILOG_COMM_INFO("[UpdateCollaborativeStateReal]current collaborative enabled state changed to %{public}d "
            "for Mac address %{public}s", isCollaborativeStateEnabled_, GetEncryptAddr(curDeviceAddress_).c_str());
        UpdateCollaborativeStateToHdi(isCollaborativeStateEnabled_);
        return audioPolicyManager_.UpdateCollaborativeState(isCollaborativeStateEnabled_); // send to HpaeManager
    }
    AUDIO_INFO_LOG("No need to real collaborative state: %{public}d", isCollaborativeStateEnabled_);
    return SUCCESS;
}

bool AudioCollaborativeService::GetRealCollaborativeState()
{
    AUDIO_DEBUG_LOG("GetRealCollaborativeState Entered!");
    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    return isCollaborativeStateEnabled_;
}

void AudioCollaborativeService::WriteCollaborativeStateSysEvents(std::string macAddress_, CollaborativeState state)
{
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::SET_DEVICE_COLLABORATIVE_STATE,
        Media::MediaMonitor::BEHAVIOR_EVENT);
    bean->Add("ADDRESS", macAddress_);
    bean->Add("COLLABORATIVE_STATE", static_cast<int32_t>(state));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

void AudioCollaborativeService::RecoverCollaborativeState()
{
    std::map<std::string, uint32_t> storedCollaborativeState;
    Media::MediaMonitor::MediaMonitorManager::GetInstance().GetCollaborativeDeviceState(storedCollaborativeState);
    for (auto p: storedCollaborativeState) {
        addressToCollaborativeEnabledMap_[p.first] = static_cast<CollaborativeState>(p.second);
    }
}

AudioCollaborativeService::~AudioCollaborativeService()
{
    (void)CloseCollaborativeCapturePort();
    AUDIO_ERR_LOG("~AudioCollaborativeService");
}

int32_t AudioCollaborativeService::UpdateCollaborativeProductId(const std::string &productId)
{
    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    return audioPolicyManager_.UpdateCollaborativeProductId(productId);
}

void AudioCollaborativeService::LoadCollaborationConfig()
{
    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    audioPolicyManager_.LoadCollaborationConfig();
}

bool AudioCollaborativeService::IsCollaborativePlaybackOpenedOrReservedForDevice(
    const AudioDeviceDescriptor &selectedAudioDevice)
{
    std::lock_guard<std::mutex> lock(collaborativeServiceMutex_);
    AUDIO_INFO_LOG("IsCollaborativePlaybackOpenedOrReservedForDevice Entered!");
    auto it = addressToCollaborativeEnabledMap_.find(selectedAudioDevice.macAddress_);
    CHECK_AND_RETURN_RET_LOG(it != addressToCollaborativeEnabledMap_.end(), false,
        "address %{public}s is not in map", GetEncryptAddr(selectedAudioDevice.macAddress_).c_str());
    return it->second == COLLABORATIVE_OPENED || it->second == COLLABORATIVE_RESERVED;
}

void AudioCollaborativeService::UpdateCollaborativeStateToHdi(bool collaborativeState)
{
    HdiAdapterManager &manager = HdiAdapterManager::GetInstance();
    std::shared_ptr<IDeviceManager> deviceManager = manager.GetDeviceManager(HDI_DEVICE_MANAGER_TYPE_LOCAL);
    CHECK_AND_RETURN_LOG(deviceManager != nullptr, "local device manager is nullptr");
    std::string keyValue = std::string("collaborative_state=") + (collaborativeState ? "true" : "false");
    deviceManager->SetAudioParameter("primary", AudioParamKey::NONE, "", keyValue);
    AUDIO_INFO_LOG("UpdateCollaborativeStateToHdi, value: %{public}s", keyValue.c_str());
}
} // AudioStandard
} // OHOS