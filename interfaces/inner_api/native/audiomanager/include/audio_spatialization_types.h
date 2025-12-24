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

#ifndef AUDIO_SPATIALIZATION_TYPES_H
#define AUDIO_SPATIALIZATION_TYPES_H

#include <mutex>
#include "audio_device_info.h"

namespace OHOS {
namespace AudioStandard {
struct AudioSpatialEnabledStateForDevice {
    std::shared_ptr<AudioDeviceDescriptor> deviceDescriptor;
    bool enabled;
};

enum AudioSpatializationSceneType {
    SPATIALIZATION_SCENE_TYPE_DEFAULT = 0,
    SPATIALIZATION_SCENE_TYPE_MUSIC = 1,
    SPATIALIZATION_SCENE_TYPE_MOVIE = 2,
    SPATIALIZATION_SCENE_TYPE_AUDIOBOOK = 3,
    SPATIALIZATION_SCENE_TYPE_MAX = SPATIALIZATION_SCENE_TYPE_AUDIOBOOK,
};

struct AudioRendererInfoForSpatialization {
    RendererState rendererState;
    std::string deviceMacAddress;
    StreamUsage streamUsage;
};

struct AudioSpatializationState : public Parcelable {
    bool spatializationEnabled = false;
    bool headTrackingEnabled = false;
    bool adaptiveSpatialRenderingEnabled = false;

    AudioSpatializationState() = default;
    AudioSpatializationState(bool spatializationEnabled, bool headTrackingEnabled)
    {
        this->spatializationEnabled = spatializationEnabled;
        this->headTrackingEnabled = headTrackingEnabled;
    }

    AudioSpatializationState(bool spatializationEnabled, bool headTrackingEnabled, bool adaptiveSpatialRenderingEnabled)
    {
        this->spatializationEnabled = spatializationEnabled;
        this->headTrackingEnabled = headTrackingEnabled;
        this->adaptiveSpatialRenderingEnabled = adaptiveSpatialRenderingEnabled;
    }

    bool Marshalling(Parcel &parcel) const override
    {
        return parcel.WriteBool(spatializationEnabled)
            && parcel.WriteBool(headTrackingEnabled);
    }

    static AudioSpatializationState *Unmarshalling(Parcel &parcel)
    {
        auto info = new(std::nothrow) AudioSpatializationState();
        if (info == nullptr) {
            return nullptr;
        }
        info->spatializationEnabled = parcel.ReadBool();
        info->headTrackingEnabled = parcel.ReadBool();
        return info;
    }
};

class AudioSpatializationEnabledChangeCallback {
public:
    virtual ~AudioSpatializationEnabledChangeCallback() = default;
    /**
     * @brief AudioSpatializationEnabledChangeCallback will be executed when spatialization enabled state changes
     *
     * @param enabled the spatialization enabled state.
     * @since 11
     */
    virtual void OnSpatializationEnabledChange(const bool &enabled) = 0;

    /**
     * @brief AudioSpatializationEnabledChangeCallback will be executed when spatialization enabled state changes
     *
     * @param deviceDescriptor audio device description.
     * @param enabled the spatialization enabled state.
     * @since 12
     */
    virtual void OnSpatializationEnabledChangeForAnyDevice(
        const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor, const bool &enabled) = 0;
};

class AudioSpatializationEnabledChangeForCurrentDeviceCallback {
public:
    virtual ~AudioSpatializationEnabledChangeForCurrentDeviceCallback() = default;
    /**
     * @brief AudioSpatializationEnabledChangeForAnyDeviceCallback will be executed
     *  when spatialization enabled state changes
     *
     * @param enabled the spatialization enabled state for current device.
     * @since 16
     */
    virtual void OnSpatializationEnabledChangeForCurrentDevice(const bool &enabled) = 0;
};

class AudioHeadTrackingEnabledChangeCallback {
public:
    virtual ~AudioHeadTrackingEnabledChangeCallback() = default;
    /**
     * @brief AudioHeadTrackingEnabledChangeCallback will be executed when head tracking enabled state changes
     *
     * @param enabled the head tracking enabled state.
     * @since 11
     */
    virtual void OnHeadTrackingEnabledChange(const bool &enabled) = 0;

    /**
     * @brief AudioHeadTrackingEnabledChangeCallback will be executed when head tracking enabled state changes
     *
     * @param deviceDescriptor audio device description.
     * @param enabled the head tracking enabled state.
     * @since 12
     */
    virtual void OnHeadTrackingEnabledChangeForAnyDevice(
        const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor, const bool &enabled) = 0;
};

class AudioSpatializationStateChangeCallback {
public:
    virtual ~AudioSpatializationStateChangeCallback() = default;
    /**
     * @brief AudioSpatializationStateChangeCallback will be executed when spatialization state changes
     *
     * @param enabled the spatialization state.
     * @since 11
     */
    virtual void OnSpatializationStateChange(const AudioSpatializationState &spatializationState) = 0;
};

class AudioAdaptiveSpatialRenderingEnabledChangeCallback {
public:
    virtual ~AudioAdaptiveSpatialRenderingEnabledChangeCallback() = default;

    /**
     * @brief AudioAdaptiveSpatialRenderingEnabledChangeCallback will be executed
     * when adaptive spatial rendering enabled state changes
     *
     * @param deviceDescriptor audio device description.
     * @param enabled the adaptive spatial rendering enabled state.
     * @since 23
     */
    virtual void OnAdaptiveSpatialRenderingEnabledChangeForAnyDevice(
        const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor, const bool &enabled) = 0;
};

class HeadTrackingDataRequestedChangeCallback {
public:
    virtual ~HeadTrackingDataRequestedChangeCallback() = default;
    /**
     * @brief HeadTrackingDataRequestedChangeCallback will be executed when
     * whether head tracking data is requested changes
     *
     * @param isRequested whethet the head tracking data is requested.
     * @since 12
     */
    virtual void OnHeadTrackingDataRequestedChange(bool isRequested) = 0;
};

} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_SPATIALIZATION_TYPES_H
