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

#ifndef AUDIO_NOISE_REDUCTION_TYPES_H
#define AUDIO_NOISE_REDUCTION_TYPES_H

#include <memory>
#include <string>
#include <vector>

#include "audio_device_descriptor.h"

namespace OHOS {
namespace AudioStandard {

enum NoiseReductionMode : int32_t {
    NOISE_REDUCTION_MODE_FIDELITY = 0,
    NOISE_REDUCTION_MODE_WIND_NOISE_CANCEL = 1,
    NOISE_REDUCTION_MODE_BALANCED = 2,
    NOISE_REDUCTION_MODE_PURE_VOCALS = 3,
    // Compatibility alias for previous enum naming.
    NOISE_REDUCTION_MODE_ORIGINAL = NOISE_REDUCTION_MODE_FIDELITY,
    NOISE_REDUCTION_MODE_MAX
};

struct NoiseReductionCapability : public Parcelable {
    std::shared_ptr<AudioDeviceDescriptor> device;
    std::vector<NoiseReductionMode> supportedModes;
    static constexpr int32_t MAX_SUPPORTED_MODES = 8;

    bool Marshalling(Parcel &parcel) const override
    {
        const bool hasDevice = (device != nullptr);
        if (!parcel.WriteBool(hasDevice)) {
            return false;
        }
        if (hasDevice && !device->Marshalling(parcel)) {
            return false;
        }
        int32_t size = static_cast<int32_t>(supportedModes.size());
        if (!parcel.WriteInt32(size)) {
            return false;
        }
        for (auto mode : supportedModes) {
            if (!parcel.WriteInt32(static_cast<int32_t>(mode))) {
                return false;
            }
        }
        return true;
    }

    static NoiseReductionCapability *Unmarshalling(Parcel &parcel)
    {
        auto capability = new(std::nothrow) NoiseReductionCapability();
        if (capability == nullptr) {
            return nullptr;
        }
        if (parcel.ReadBool()) {
            capability->device.reset(AudioDeviceDescriptor::Unmarshalling(parcel));
            if (capability->device == nullptr) {
                delete capability;
                return nullptr;
            }
        }
        int32_t size = parcel.ReadInt32();
        if (size < 0 || size > MAX_SUPPORTED_MODES) {
            delete capability;
            return nullptr;
        }
        for (int32_t i = 0; i < size; ++i) {
            int32_t mode = parcel.ReadInt32();
            capability->supportedModes.emplace_back(static_cast<NoiseReductionMode>(mode));
        }
        return capability;
    }
};

struct NoiseReductionConfigAction : public Parcelable {
    std::shared_ptr<AudioDeviceDescriptor> device;
    NoiseReductionMode noiseReductionMode = NOISE_REDUCTION_MODE_BALANCED;
    std::string appName;

    bool Marshalling(Parcel &parcel) const override
    {
        const bool hasDevice = (device != nullptr);
        if (!parcel.WriteBool(hasDevice)) {
            return false;
        }
        if (hasDevice && !device->Marshalling(parcel)) {
            return false;
        }
        return parcel.WriteInt32(static_cast<int32_t>(noiseReductionMode)) &&
            parcel.WriteString(appName);
    }

    static NoiseReductionConfigAction *Unmarshalling(Parcel &parcel)
    {
        auto action = new(std::nothrow) NoiseReductionConfigAction();
        if (action == nullptr) {
            return nullptr;
        }
        if (parcel.ReadBool()) {
            action->device.reset(AudioDeviceDescriptor::Unmarshalling(parcel));
            if (action->device == nullptr) {
                delete action;
                return nullptr;
            }
        }
        int32_t mode = parcel.ReadInt32();
        action->noiseReductionMode = static_cast<NoiseReductionMode>(mode);
        action->appName = parcel.ReadString();
        return action;
    }
};

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_NOISE_REDUCTION_TYPES_H
