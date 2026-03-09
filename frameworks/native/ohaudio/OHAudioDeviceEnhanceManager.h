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

#ifndef OH_AUDIO_DEVICE_ENHANCE_MANAGER_H
#define OH_AUDIO_DEVICE_ENHANCE_MANAGER_H

#include <vector>
#include <memory>

#include "native_audio_device_enhance_manager.h"
#include "OHAudioDeviceDescriptor.h"

namespace OHOS {
namespace AudioStandard {

// Bridge callback from AudioRoutingManager enhance preferred-output change to C callback.
class OHAudioOutputDeviceEnhancedChangeCallback : public AudioEnhancePreferredOutputDeviceChangeCallback {
public:
    explicit OHAudioOutputDeviceEnhancedChangeCallback(
        OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback callback)
        : callback_(callback) {}
    ~OHAudioOutputDeviceEnhancedChangeCallback() override = default;

    void OnPreferredOutputDeviceUpdated(const CurrentOutputDeviceChangedEvent &event) override;
    OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback GetCallback() const
    {
        return callback_;
    }

private:
    OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback callback_ = nullptr;
};

// Bridge callback from AudioRoutingManager enhance preferred-input change to C callback.
class OHAudioInputDeviceEnhancedChangeCallback : public AudioEnhancePreferredInputDeviceChangeCallback {
public:
    explicit OHAudioInputDeviceEnhancedChangeCallback(OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback cb)
        : callback_(cb) {}
    ~OHAudioInputDeviceEnhancedChangeCallback() override = default;

    void OnPreferredInputDeviceUpdated(const CurrentInputDeviceChangedEvent &event) override;
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback GetCallback() const
    {
        return callback_;
    }

private:
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback callback_ = nullptr;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // OH_AUDIO_DEVICE_ENHANCE_MANAGER_H
