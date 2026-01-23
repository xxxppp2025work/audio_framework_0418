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
#define LOG_TAG "AudioDeviceFactory"
#endif

#include "audio_device_factory.h"

#include "audio_log.h"
#include "audio_errors.h"
#include "pnp/audio_arm_device_behavior.h"
#include "a2dp/audio_a2dp_device_behavior.h"
#include "sco/audio_sco_device_behavior.h"
#include "hearing_aid/audio_hearing_aid_device_behavior.h"
#include "sle/audio_sle_device_behavior.h"

namespace OHOS {
namespace AudioStandard {
std::shared_ptr<IDeviceBehaviorBase> AudioDeviceFactory::CreateDeviceBehavior(DeviceType deviceType)
{
    switch (deviceType) {
        case DEVICE_TYPE_BLUETOOTH_SCO:
            return std::make_shared<AudioScoDeviceBehavior>(deviceType);
        case DEVICE_TYPE_BLUETOOTH_A2DP:
            return std::make_shared<AudioA2dpDeviceBehavior>(deviceType);
        case DEVICE_TYPE_NEARLINK:
            return std::make_shared<AudioSleDeviceBehavior>(deviceType);
        case DEVICE_TYPE_USB_ARM_HEADSET:
            return std::make_shared<AudioArmDeviceBehavior>(deviceType);
        case DEVICE_TYPE_HEARING_AID:
            return std::make_shared<AudioHearingAidDeviceBehavior>(deviceType);
        default:
            AUDIO_ERR_LOG("Failed to create device behavior for deviceType: %{public}d", deviceType);
            return nullptr;
    }
}

int32_t AudioDeviceFactory::ActivateDevice(std::shared_ptr<AudioStreamDescriptor> &streamDesc,
    const AudioStreamDeviceChangeReasonExt reason)
{
    std::lock_guard<std::mutex> lock(cacheMutex_);

    CHECK_AND_RETURN_RET_LOG(streamDesc != nullptr, ERR_NULL_POINTER, "streamDesc is nullptr");
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = streamDesc->newDeviceDescs_.front();
    CHECK_AND_RETURN_RET_LOG(deviceDesc != nullptr, ERR_NULL_POINTER, "deviceDesc is nullptr");
    DeviceType deviceType = deviceDesc->deviceType_;

    auto it = deviceBehaviorCache_.find(deviceType);
    std::shared_ptr<IDeviceBehaviorBase> deviceBehavior;

    if (it != deviceBehaviorCache_.end()) {
        deviceBehavior = it->second;
    } else {
        deviceBehavior = CreateDeviceBehavior(deviceType);
        if (deviceBehavior == nullptr) {
            AUDIO_ERR_LOG("Failed to create device behavior for deviceType: %{public}d", deviceType);
            return ERR_OPERATION_FAILED;
        }
        deviceBehaviorCache_[deviceType] = deviceBehavior;
    }

    return deviceBehavior->ActivateDevice(streamDesc, reason);
}

} // namespace AudioStandard
} // namespace OHOS
