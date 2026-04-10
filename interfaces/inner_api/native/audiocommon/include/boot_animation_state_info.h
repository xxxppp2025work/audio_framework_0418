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

#ifndef BOOT_ANIMATION_STATE_INFO_H
#define BOOT_ANIMATION_STATE_INFO_H

#include <parcel.h>

#include <cstdint>

namespace OHOS {
namespace AudioStandard {

constexpr int32_t BOOT_ANIMATION_UID = 1003;

enum class AudioServerBootState : int32_t {
    BEGIN,
    LOAD_LIBXML2,
    PUBLISH_AVAILABLE,
    INIT_PREEAUDIO,
    LOAD_AUDIO_PARAM_CONFIG_XML,
    STAY_RESIDENT,
    END,
};

struct AudioServerBootInfo {
    int64_t begin = 0;
    int64_t loadLibxml2 = 0;
    int64_t publishAvailable = 0;
    int64_t initPreAudio = 0;
    int64_t loadAudioParamConfigXml = 0;
    int64_t stayResident = 0;
    int64_t end = 0;
};

enum class AudioPolicyServerBootState : int32_t {
    BEGIN,
    LOAD_LIBXML2,
    LOAD_AUDIO_INTERRUPT_POLICY_CONFIG,
    LOAD_AUDIO_VOLUME_CONFIG,
    LOAD_POLICY_CONFIG,
    LOAD_AUDIO_EFFECT_CONFIG,
    LOAD_AUDIO_POLICY_GLOBAL_CONFIG,
    LOAD_AUDIO_TONE_DTMF_CONFIG,
    LISTENING_DEVICE_STATUS,
    PUBLISH_AVAILABLE,
    REGISTER_ACCESS_TOKEN_CB,
    REGISTER_VOLUME_KEY_EVENT,
    INIT_VOLUME_DATABASE,
    INIT_DATABASE,
    GET_SCREEN_STATUS,
    END,
};

struct AudioPolicyServerBootInfo {
    int64_t begin = 0;
    int64_t loadLibxml2 = 0;
    int64_t loadAudioInterruptPolicyConfig = 0;
    int64_t loadAudioVolumeConfig = 0;
    int64_t loadPolicyConfig = 0;
    int64_t loadAudioEffectConfig = 0;
    int64_t loadAudioPolicyGlobalConfig = 0;
    int64_t loadAudioToneDtmfConfig = 0;
    int64_t listeningDeviceStatus = 0;
    int64_t publishAvailable = 0;
    int64_t registerAccessTokenCb = 0;
    int64_t registerVolumeKeyEvent = 0;
    int64_t initVolumeDatabase = 0;
    int64_t initDatabase = 0;
    int64_t getScreenStatus = 0;
    int64_t end = 0;
};

enum class BootAnimationState : int32_t {
    CREATE_RENDERER_BEGIN,
    CHECK_POLICY_SERVICE_AVAILABLE,
    GET_BUNDLE_NAME,
    VERIFY_PERMISSION_IN_CREATE,
    PREPARE_AUDIO_STREAM,
    WAIT_FOR_SERVICE_READY,
    INIT_AUDIO_STREAM,
    CREATE_FROM_LOCAL,
    SET_AUDIO_STREAM_INFO,
    CREATE_RENDERER_END,
    START_RENDERER_BEGIN,
    FETCH_OUTPUT_DEVICES,
    VERIFY_PERMISSION_IN_START,
    ACTIVATE_AUDIO_INTERRUPT,
    SET_VOLUME_DB,
    PREE_AUDIO_START,
    WAIT_FOR_DATA_CONNECTION,
    START_AUDIO_STREAM,
    START_RENDERER_END,
};

struct BootAnimationInfo : public Parcelable {
    int64_t createRendererBegin = 0;
    int64_t checkPolicyServiceAvailable = 0;
    int64_t getBundleName = 0;
    int64_t verifyPermissionInCreate = 0;
    int64_t prepareAudioStream = 0;
    int64_t waitForServiceReady = 0; // init in server
    int64_t initAudioStream = 0;
    int64_t createFromLocal = 0;
    int64_t setAudioStreamInfo = 0;
    int64_t createRendererEnd = 0;
    int64_t startRendererBegin = 0;
    int64_t fetchOutputDevices = 0;
    int64_t verifyPermissionInStart = 0; // init in server
    int64_t activateAudioInterrupt = 0; // init in server
    int64_t setVolumeDb = 0; // init in server
    int64_t preAudioStart = 0; // init in server
    int64_t waitForDataConnection = 0; // init in server
    int64_t startAudioStream = 0;
    int64_t startRendererEnd = 0;

    bool Marshalling(Parcel &parcel) const override
    {
        return parcel.WriteInt64(createRendererBegin) &&
            parcel.WriteInt64(checkPolicyServiceAvailable) &&
            parcel.WriteInt64(getBundleName) &&
            parcel.WriteInt64(verifyPermissionInCreate) &&
            parcel.WriteInt64(prepareAudioStream) &&
            parcel.WriteInt64(waitForServiceReady) &&
            parcel.WriteInt64(initAudioStream) &&
            parcel.WriteInt64(createFromLocal) &&
            parcel.WriteInt64(setAudioStreamInfo) &&
            parcel.WriteInt64(createRendererEnd) &&
            parcel.WriteInt64(startRendererBegin) &&
            parcel.WriteInt64(fetchOutputDevices) &&
            parcel.WriteInt64(verifyPermissionInStart) &&
            parcel.WriteInt64(activateAudioInterrupt) &&
            parcel.WriteInt64(setVolumeDb) &&
            parcel.WriteInt64(preAudioStart) &&
            parcel.WriteInt64(waitForDataConnection) &&
            parcel.WriteInt64(startAudioStream) &&
            parcel.WriteInt64(startRendererEnd);
    }

    void unmarshalling(Parcel &parcel)
    {
        parcel.ReadInt64(createRendererBegin);
        parcel.ReadInt64(checkPolicyServiceAvailable);
        parcel.ReadInt64(getBundleName);
        parcel.ReadInt64(verifyPermissionInCreate);
        parcel.ReadInt64(prepareAudioStream);
        parcel.ReadInt64(waitForServiceReady);
        parcel.ReadInt64(initAudioStream);
        parcel.ReadInt64(createFromLocal);
        parcel.ReadInt64(setAudioStreamInfo);
        parcel.ReadInt64(createRendererEnd);
        parcel.ReadInt64(startRendererBegin);
        parcel.ReadInt64(fetchOutputDevices);
        parcel.ReadInt64(verifyPermissionInStart);
        parcel.ReadInt64(activateAudioInterrupt);
        parcel.ReadInt64(setVolumeDb);
        parcel.ReadInt64(preAudioStart);
        parcel.ReadInt64(waitForDataConnection);
        parcel.ReadInt64(startAudioStream);
        parcel.ReadInt64(startRendererEnd);
    }

    static BootAnimationInfo *Unmarshalling(Parcel &parcel)
    {
        auto *info = new (std::nothrow) BootAnimationInfo();
        if (info == nullptr) {
            return nullptr;
        }
        info->unmarshalling(parcel);
        return info;
    }
};

} // namespace AudioStandard
} // namespace OHOS

#endif // BOOT_ANIMATION_STATE_INFO_H