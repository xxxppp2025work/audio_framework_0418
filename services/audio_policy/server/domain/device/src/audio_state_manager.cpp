/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioStateManager"
#endif

#include "audio_state_manager.h"
#include "audio_policy_log.h"
#include "audio_utils.h"

#include "bundle_mgr_interface.h"
#include "bundle_mgr_proxy.h"
#include "iservice_registry.h"
#include "system_ability_definition.h"
#include "ipc_skeleton.h"
#include "audio_bundle_manager.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {

constexpr int32_t AUDIO_UID = 1041;
constexpr int32_t ANCO_SERVICE_BROKER_UID = 5557;
constexpr AudioDeviceUsage EXCLUDED_DEVICE_USAGES[] {
    MEDIA_OUTPUT_DEVICES, MEDIA_INPUT_DEVICES, CALL_OUTPUT_DEVICES, CALL_INPUT_DEVICES};

void AudioStateManager::SetPreferredCallCaptureDevice(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor)
{
    std::lock_guard<std::mutex> lock(mutex_);
    preferredCallCaptureDevice_ = deviceDescriptor;
}

void AudioStateManager::SetPreferredRingRenderDevice(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor)
{
    std::lock_guard<std::mutex> lock(mutex_);
    preferredRingRenderDevice_ = deviceDescriptor;
}

void AudioStateManager::SetPreferredRecordCaptureDevice(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor)
{
    std::lock_guard<std::mutex> lock(mutex_);
    preferredRecordCaptureDevice_ = deviceDescriptor;
}

void AudioStateManager::SetPreferredToneRenderDevice(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor)
{
    std::lock_guard<std::mutex> lock(mutex_);
    preferredToneRenderDevice_ = deviceDescriptor;
}

void AudioStateManager::ExcludeOutputDevices(AudioDeviceUsage audioDevUsage,
    vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    if ((audioDevUsage & MEDIA_OUTPUT_DEVICES) || (audioDevUsage & CALL_OUTPUT_DEVICES)) {
        ExcludeDevices(audioDevUsage, audioDeviceDescriptors);
    }
}

void AudioStateManager::UnexcludeOutputDevices(AudioDeviceUsage audioDevUsage,
    vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    if ((audioDevUsage & MEDIA_OUTPUT_DEVICES) || (audioDevUsage & CALL_OUTPUT_DEVICES)) {
        UnexcludeDevices(audioDevUsage, audioDeviceDescriptors);
    }
}

void AudioStateManager::ExcludeDevices(uint32_t usages, const vector<shared_ptr<AudioDeviceDescriptor>> &descs)
{
    for (auto item : EXCLUDED_DEVICE_USAGES) {
        CHECK_AND_CONTINUE(item & usages);
        auto devs = FindExcludedDevices(item);
        CHECK_AND_RETURN(devs);
        lock_guard<shared_mutex> lock(devs->sMtx_);
        for (const auto &desc : descs) {
            CHECK_AND_CONTINUE_LOG(desc != nullptr, "desc is nullptr");
            devs->devices_.insert(desc);
        }
    }
}

void AudioStateManager::UnexcludeDevices(uint32_t usages, const vector<shared_ptr<AudioDeviceDescriptor>> &descs)
{
    for (auto item : EXCLUDED_DEVICE_USAGES) {
        CHECK_AND_CONTINUE(item & usages);
        auto devs = FindExcludedDevices(item);
        CHECK_AND_RETURN(devs);
        lock_guard<shared_mutex> lock(devs->sMtx_);
        for (const auto &desc : descs) {
            CHECK_AND_CONTINUE_LOG(desc != nullptr, "desc is nullptr");
            devs->devices_.erase(desc);
        }
    }
}

shared_ptr<AudioDeviceDescriptor> AudioStateManager::GetPreferredCallCaptureDevice()
{
    std::lock_guard<std::mutex> lock(mutex_);
    shared_ptr<AudioDeviceDescriptor> devDesc = make_shared<AudioDeviceDescriptor>(preferredCallCaptureDevice_);
    return devDesc;
}

shared_ptr<AudioDeviceDescriptor> AudioStateManager::GetPreferredRingRenderDevice()
{
    std::lock_guard<std::mutex> lock(mutex_);
    shared_ptr<AudioDeviceDescriptor> devDesc = make_shared<AudioDeviceDescriptor>(preferredRingRenderDevice_);
    return devDesc;
}

shared_ptr<AudioDeviceDescriptor> AudioStateManager::GetPreferredRecordCaptureDevice()
{
    std::lock_guard<std::mutex> lock(mutex_);
    shared_ptr<AudioDeviceDescriptor> devDesc = make_shared<AudioDeviceDescriptor>(preferredRecordCaptureDevice_);
    return devDesc;
}

shared_ptr<AudioDeviceDescriptor> AudioStateManager::GetPreferredToneRenderDevice()
{
    std::lock_guard<std::mutex> lock(mutex_);
    shared_ptr<AudioDeviceDescriptor> devDesc = make_shared<AudioDeviceDescriptor>(preferredToneRenderDevice_);
    return devDesc;
}

void AudioStateManager::SetPreferredRecognitionCaptureDevice(const shared_ptr<AudioDeviceDescriptor> &desc)
{
    std::lock_guard<std::mutex> lock(mutex_);
    preferredRecognitionCaptureDevice_ = desc;
}

shared_ptr<AudioDeviceDescriptor> AudioStateManager::GetPreferredRecognitionCaptureDevice()
{
    lock_guard<std::mutex> lock(mutex_);
    return preferredRecognitionCaptureDevice_;
}

bool AudioStateManager::IsPreferredDevice(AudioDeviceDescriptor &desc)
{
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> preferredDescs = {
        preferredMediaRenderDevice_,
        preferredCallCaptureDevice_,
        preferredRingRenderDevice_,
        preferredRecordCaptureDevice_,
        preferredToneRenderDevice_,
        preferredRecognitionCaptureDevice_,
        AudioUsrSelectManager::GetAudioUsrSelectManager().GetCapturerDevice(-1, SOURCE_TYPE_MIC)
    };
    bool isPreferred = std::any_of(preferredDescs.begin(), preferredDescs.end(), [&desc](const auto &preferred) {
        return preferred && preferred->deviceType_ == desc.deviceType_ && preferred->macAddress_ == desc.macAddress_ &&
            preferred->networkId_ == desc.networkId_;
    });
    if (isPreferred) {
        return true;
    }

    return std::any_of(forcedDeviceMapList_.begin(), forcedDeviceMapList_.end(), [&desc](const auto &map) {
        return std::any_of(map.begin(), map.end(), [&desc](const auto &pair) {
            return pair.second && pair.second->deviceType_ == desc.deviceType_ &&
                pair.second->macAddress_ == desc.macAddress_ && pair.second->networkId_ == desc.networkId_;
        });
    });
}

void AudioStateManager::UpdatePreferredMediaRenderDeviceConnectState(ConnectState state)
{
    CHECK_AND_RETURN_LOG(preferredMediaRenderDevice_ != nullptr, "preferredMediaRenderDevice_ is nullptr");
    preferredMediaRenderDevice_->connectState_ = state;
}

void AudioStateManager::UpdatePreferredCallRenderDeviceConnectState(ConnectState state)
{
    CHECK_AND_RETURN_LOG(preferredCallRenderDevice_ != nullptr, "preferredCallRenderDevice_ is nullptr");
    preferredCallRenderDevice_->connectState_ = state;
}

void AudioStateManager::UpdatePreferredCallCaptureDeviceConnectState(ConnectState state)
{
    CHECK_AND_RETURN_LOG(preferredCallCaptureDevice_ != nullptr, "preferredCallCaptureDevice_ is nullptr");
    preferredCallCaptureDevice_->connectState_ = state;
}

void AudioStateManager::UpdatePreferredRecordCaptureDeviceConnectState(ConnectState state)
{
    CHECK_AND_RETURN_LOG(preferredRecordCaptureDevice_ != nullptr, "preferredRecordCaptureDevice_ is nullptr");
    preferredRecordCaptureDevice_->connectState_ = state;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioStateManager::GetExcludedDevices(AudioDeviceUsage usage)
{
    vector<shared_ptr<AudioDeviceDescriptor>> devices;
    for (auto item : EXCLUDED_DEVICE_USAGES) {
        CHECK_AND_CONTINUE(item & usage);
        auto devs = FindExcludedDevices(item);
        CHECK_AND_RETURN_RET(devs, devices);
        shared_lock<shared_mutex> lock(devs->sMtx_);
        for (const auto &desc : devs->devices_) {
            devices.push_back(make_shared<AudioDeviceDescriptor>(*desc));
        }
    }
    return devices;
}

ExcludedDevices *AudioStateManager::FindExcludedDevices(AudioDeviceUsage usage)
{
    switch (usage) {
        case MEDIA_OUTPUT_DEVICES:
            return &excludedMediaOutputDevices_;
        case MEDIA_INPUT_DEVICES:
            return &excludedMediaInputDevices_;
        case CALL_OUTPUT_DEVICES:
            return &excludedCallOutputDevices_;
        case CALL_INPUT_DEVICES:
            return &excludedCallInputDevices_;
        default:
            return nullptr;
    }
}

bool AudioStateManager::IsExcludedDevice(AudioDeviceUsage audioDevUsage,
    const shared_ptr<AudioDeviceDescriptor> &audioDeviceDescriptor)
{
    for (auto item : EXCLUDED_DEVICE_USAGES) {
        CHECK_AND_CONTINUE(item & audioDevUsage);
        auto devs = FindExcludedDevices(item);
        CHECK_AND_RETURN_RET(devs, false);
        shared_lock<shared_mutex> lock(devs->sMtx_);
        if (devs->devices_.contains(audioDeviceDescriptor)) {
            return true;
        }
    }
    return false;
}

int32_t AudioStateManager::SetAudioVKBInfoMgrCallback(sptr<IStandardAudioPolicyManagerListener> &callback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    audioVKBInfoMgrCallback_ = callback;
    AUDIO_INFO_LOG("VKB audioVKBInfoMgrCallback_ is nullptr:%{public}s",
        audioVKBInfoMgrCallback_ == nullptr ? "T" : "F");
    return 0;
}

int32_t AudioStateManager::CheckVKBInfo(const std::string &bundleName, bool &isValid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (audioVKBInfoMgrCallback_ != nullptr) {
        audioVKBInfoMgrCallback_->OnCheckVKBInfo(bundleName, isValid);
    }
    AUDIO_INFO_LOG("isVKB:%{public}s", isValid ? "T" : "F");
    return 0;
}
} // namespace AudioStandard
} // namespace OHOS
