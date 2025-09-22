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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fuzzer/FuzzedDataProvider.h>
#include "audio_info.h"
#include "audio_policy_server.h"
#include "audio_policy_service.h"
#include "audio_device_info.h"
#include "audio_utils.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include "access_token.h"
#include "audio_channel_blend.h"
#include "volume_ramp.h"
#include "audio_speed.h"

#include "audio_policy_utils.h"
#include "audio_stream_descriptor.h"
#include "audio_limiter_manager.h"
#include "dfx_msg_manager.h"

#include "audio_source_clock.h"
#include "capturer_clock_manager.h"
#include "hpae_policy_manager.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
static int32_t NUM_2 = 2;

constexpr size_t MAX_KEY_LEN = 32;
constexpr size_t MAX_NAME_LEN = 64;
constexpr size_t MAX_DEVICE_NAME_LEN = 64;
constexpr size_t MAX_SCENE_LEN = 32;
constexpr const char* DEFAULT_SESSION_ID = "123456";
constexpr const char* DEFAULT_SINK_NAME = "abc";
constexpr const char* DEFAULT_ADAPTER_NAME = "abc";
constexpr const char* DEFAULT_DEVICE_NAME_BUILTIN_MIC = "Built_in_mic";
constexpr const char* DEFAULT_MAINKEY_DEVICE_STATUS = "device_status";
constexpr const char* DEFAULT_SUBKEY_UPDATE_EFFECT_TYPE = "update_audio_effect_type";
constexpr const char* DEFAULT_VALUE_GENERIC = "test";
constexpr const char* DEFAULT_MAINKEY_OTHER = "other_mainkey";
constexpr const char* DEFAULT_SUBKEY_OTHER = "other_subkey";
constexpr const char* DEFAULT_EXTRA_SCENE = "extra_scene";
constexpr const char* DEFAULT_CHAIN_SPK_MUSIC = "EFFECTCHAIN_SPK_MUSIC";
constexpr const char* DEFAULT_CHAIN_BT_MUSIC = "EFFECTCHAIN_BT_MUSIC";

using TestFuncs = void(*)(FuzzedDataProvider&);

vector<AudioSpatializationSceneType> AudioSpatializationSceneTypeVec {
    SPATIALIZATION_SCENE_TYPE_DEFAULT,
    SPATIALIZATION_SCENE_TYPE_MUSIC,
    SPATIALIZATION_SCENE_TYPE_MOVIE,
    SPATIALIZATION_SCENE_TYPE_AUDIOBOOK,
    SPATIALIZATION_SCENE_TYPE_MAX,
};

vector<DeviceType> DeviceTypeVec = {
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_INVALID,
    DEVICE_TYPE_EARPIECE,
    DEVICE_TYPE_SPEAKER,
    DEVICE_TYPE_WIRED_HEADSET,
    DEVICE_TYPE_WIRED_HEADPHONES,
    DEVICE_TYPE_BLUETOOTH_SCO,
    DEVICE_TYPE_BLUETOOTH_A2DP,
    DEVICE_TYPE_BLUETOOTH_A2DP_IN,
    DEVICE_TYPE_MIC,
    DEVICE_TYPE_WAKEUP,
    DEVICE_TYPE_USB_HEADSET,
    DEVICE_TYPE_DP,
    DEVICE_TYPE_REMOTE_CAST,
    DEVICE_TYPE_USB_DEVICE,
    DEVICE_TYPE_ACCESSORY,
    DEVICE_TYPE_REMOTE_DAUDIO,
    DEVICE_TYPE_HDMI,
    DEVICE_TYPE_LINE_DIGITAL,
    DEVICE_TYPE_NEARLINK,
    DEVICE_TYPE_NEARLINK_IN,
    DEVICE_TYPE_FILE_SINK,
    DEVICE_TYPE_FILE_SOURCE,
    DEVICE_TYPE_EXTERN_CABLE,
    DEVICE_TYPE_DEFAULT,
    DEVICE_TYPE_USB_ARM_HEADSET,
    DEVICE_TYPE_MAX,
};

void UpdateSpatializationStateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioSpatializationState spatializationState;
    spatializationState.spatializationEnabled = fdp.ConsumeBool();
    spatializationState.headTrackingEnabled = fdp.ConsumeBool();

    HPAE::HpaePolicyManager hpaePolicyManager;
    hpaePolicyManager.GetInstance().UpdateSpatializationState(spatializationState);
}

void UpdateSpatialDeviceTypeFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    const int minV = static_cast<int>(EARPHONE_TYPE_NONE);
    const int maxV = static_cast<int>(EARPHONE_TYPE_OTHERS);
    AudioSpatialDeviceType spatialDeviceType =
        static_cast<AudioSpatialDeviceType>(fdp.ConsumeIntegralInRange<int>(minV, maxV));
    hpaePolicyManager.GetInstance().UpdateSpatialDeviceType(spatialDeviceType);
}

void SetSpatializationSceneTypeFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    size_t audioSpatializationSceneTypeCount =
        fdp.ConsumeIntegralInRange<size_t>(0, AudioSpatializationSceneTypeVec.size() - 1);
    AudioSpatializationSceneType spatializationSceneType =
        AudioSpatializationSceneTypeVec[audioSpatializationSceneTypeCount];
    hpaePolicyManager.GetInstance().SetSpatializationSceneType(spatializationSceneType);
}

void EffectRotationUpdateFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    uint32_t rotationState = fdp.ConsumeIntegral<uint32_t>();
    hpaePolicyManager.GetInstance().EffectRotationUpdate(rotationState);
}

void SetEffectSystemVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    int32_t systemVolumeType = fdp.ConsumeIntegral<int32_t>();
    float systemVolume = fdp.ConsumeFloatingPoint<float>();
    hpaePolicyManager.GetInstance().SetEffectSystemVolume(systemVolumeType, systemVolume);
}

void SetAudioEffectPropertyFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    AudioEffectPropertyArrayV3 propertyArray;
    int32_t maxCnt = AUDIO_EFFECT_COUNT_UPPER_LIMIT;
    int32_t cnt = fdp.ConsumeIntegralInRange<int32_t>(0, maxCnt);
    propertyArray.property.clear();
    propertyArray.property.reserve(cnt);
    for (int32_t i = 0; i < cnt; ++i) {
        AudioEffectPropertyV3 p;
        p.name = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
        p.category = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
        p.flag = fdp.ConsumeBool() ? CAPTURE_EFFECT_FLAG : RENDER_EFFECT_FLAG;
        propertyArray.property.push_back(std::move(p));
    }
    hpaePolicyManager.GetInstance().SetAudioEffectProperty(propertyArray);
}

void CombinedOutOnlyQueriesFuzzTest()
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    hpaePolicyManager.GetInstance().InitHdiState();
    AudioEffectPropertyArray propertyArray1;
    hpaePolicyManager.GetInstance().GetAudioEffectProperty(propertyArray1);
}

void SetInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    uint32_t deviceTypeCount = fdp.ConsumeIntegralInRange<size_t>(0, DeviceTypeVec.size() - 1);
    DeviceType inputDevice = DeviceTypeVec[deviceTypeCount];
    std::string deviceName = fdp.ConsumeRandomLengthString(MAX_DEVICE_NAME_LEN);
    if (deviceName.empty()) {
        deviceName = DEFAULT_DEVICE_NAME_BUILTIN_MIC;
    }

    hpaePolicyManager.GetInstance().SetInputDevice(captureId, inputDevice, deviceName);
}

void SetOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    uint32_t deviceTypeCount = fdp.ConsumeIntegralInRange<size_t>(0, DeviceTypeVec.size() - 1);
    DeviceType outputDevice = DeviceTypeVec[deviceTypeCount];
    hpaePolicyManager.GetInstance().SetOutputDevice(renderId, outputDevice);
}

void SetVolumeInfoFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    float systemVolume = fdp.ConsumeFloatingPoint<float>();
    hpaePolicyManager.GetInstance().SetVolumeInfo(volumeType, systemVolume);
}

void SetMicrophoneMuteInfoFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    bool isMute = fdp.ConsumeBool();
    hpaePolicyManager.GetInstance().SetMicrophoneMuteInfo(isMute);
}

void SetStreamVolumeInfoFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    float streamVol = fdp.ConsumeFloatingPoint<float>();
    hpaePolicyManager.GetInstance().SetStreamVolumeInfo(sessionId, streamVol);
}

void SetAudioEnhancePropertyFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    AudioEffectPropertyArrayV3 propertyArray2;
    int32_t maxCnt = AUDIO_EFFECT_COUNT_UPPER_LIMIT;
    int32_t cnt = fdp.ConsumeIntegralInRange<int32_t>(0, maxCnt);
    propertyArray2.property.clear();
    propertyArray2.property.reserve(cnt);
    for (int32_t i = 0; i < cnt; ++i) {
        AudioEffectPropertyV3 p;
        p.name = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
        p.category = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
        p.flag = fdp.ConsumeBool() ? CAPTURE_EFFECT_FLAG : RENDER_EFFECT_FLAG;
        propertyArray2.property.push_back(std::move(p));
    }
    uint32_t deviceTypeCount = fdp.ConsumeIntegralInRange<size_t>(0, DeviceTypeVec.size() - 1);
    DeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    hpaePolicyManager.GetInstance().SetAudioEnhanceProperty(propertyArray2, deviceType);
}

void GetAudioEnhancePropertyFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    AudioEffectPropertyArrayV3 propertyArray3;
    uint32_t deviceTypeCount = fdp.ConsumeIntegralInRange<size_t>(0, DeviceTypeVec.size() - 1);
    DeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    hpaePolicyManager.GetInstance().GetAudioEnhanceProperty(propertyArray3, deviceType);
}

void UpdateExtraSceneTypeFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    std::string mainkey = fdp.ConsumeRandomLengthString(MAX_KEY_LEN);
    if (mainkey.empty()) {
        mainkey = DEFAULT_MAINKEY_OTHER;
    }
    std::string subkey = fdp.ConsumeRandomLengthString(MAX_KEY_LEN);
    if (subkey.empty()) {
        subkey = DEFAULT_SUBKEY_OTHER;
    }
    std::string extraSceneType = fdp.ConsumeRandomLengthString(MAX_SCENE_LEN);
    if (extraSceneType.empty()) {
        extraSceneType = DEFAULT_EXTRA_SCENE;
    }
    hpaePolicyManager.GetInstance().UpdateExtraSceneType(mainkey, subkey, extraSceneType);
}

void InitAudioEffectChainManagerFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;

    EffectChain chain1;
    EffectChain chain2;
    chain1.name = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
    if (chain1.name.empty()) {
        chain1.name = DEFAULT_CHAIN_SPK_MUSIC;
    }
    chain1.label = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
    chain2.name = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
    if (chain2.name.empty()) {
        chain2.name = DEFAULT_CHAIN_BT_MUSIC;
    }
    chain2.label = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);

    std::vector<EffectChain> effectChains = { chain1, chain2 };
    EffectChainManagerParam effectChainManagerParam;
    std::vector<std::shared_ptr<AudioEffectLibEntry>> effectLibraryList;
    hpaePolicyManager.GetInstance().InitAudioEffectChainManager(effectChains,
        effectChainManagerParam, effectLibraryList);
}

void SetOutputDeviceSinkFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    int32_t device = fdp.ConsumeIntegral<int32_t>();
    std::string sinkName = fdp.ConsumeRandomLengthString(MAX_DEVICE_NAME_LEN);
    if (sinkName.empty()) {
        sinkName = DEFAULT_SINK_NAME;
    }
    hpaePolicyManager.GetInstance().SetOutputDeviceSink(device, sinkName);
}

void SetAbsVolumeStateToEffectFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    bool absVolumeState = fdp.ConsumeBool();
    hpaePolicyManager.GetInstance().SetAbsVolumeStateToEffect(absVolumeState);
}

void UpdateParamExtraFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    std::string mainkey = fdp.ConsumeRandomLengthString(MAX_KEY_LEN);
    if (mainkey.empty()) {
        mainkey = DEFAULT_MAINKEY_DEVICE_STATUS;
    }
    std::string subkey = fdp.ConsumeRandomLengthString(MAX_KEY_LEN);
    if (subkey.empty()) {
        subkey = DEFAULT_SUBKEY_UPDATE_EFFECT_TYPE;
    }
    std::string value = fdp.ConsumeRandomLengthString(MAX_KEY_LEN);
    if (value.empty()) {
        value = DEFAULT_VALUE_GENERIC;
    }
    hpaePolicyManager.GetInstance().UpdateParamExtra(mainkey, subkey, value);
}

void InitAudioEnhanceChainManagerFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    EffectChain chain1;
    EffectChain chain2;
    chain1.name = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
    if (chain1.name.empty()) {
        chain1.name = DEFAULT_CHAIN_SPK_MUSIC;
    }
    chain2.name = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
    if (chain2.name.empty()) {
        chain2.name = DEFAULT_CHAIN_BT_MUSIC;
    }
    std::vector<EffectChain> enhanceChains = { chain1, chain2 };
    EffectChainManagerParam managerParam;
    std::vector<std::shared_ptr<AudioEffectLibEntry>> enhanceLibraryList;
    hpaePolicyManager.GetInstance().InitAudioEnhanceChainManager(enhanceChains, managerParam, enhanceLibraryList);
}

void SetAudioParameterFuzzTest(FuzzedDataProvider& fdp)
{
    HPAE::HpaePolicyManager hpaePolicyManager;
    std::string adapterName = fdp.ConsumeRandomLengthString(MAX_NAME_LEN);
    if (adapterName.empty()) {
        adapterName = DEFAULT_ADAPTER_NAME;
    }
    AudioParamKey key = static_cast<AudioParamKey>(fdp.ConsumeIntegral<int32_t>());
    std::string condition = fdp.ConsumeRandomLengthString(MAX_KEY_LEN);
    if (condition.empty()) {
        condition = DEFAULT_SESSION_ID;
    }
    std::string value = fdp.ConsumeRandomLengthString(MAX_KEY_LEN);
    if (value.empty()) {
        value = DEFAULT_SESSION_ID;
    }
    hpaePolicyManager.GetInstance().SetAudioParameter(adapterName, key, condition, value);
}

TestFuncs g_testFuncs[] = {
    UpdateSpatializationStateFuzzTest,
    UpdateSpatialDeviceTypeFuzzTest,
    SetSpatializationSceneTypeFuzzTest,
    EffectRotationUpdateFuzzTest,
    SetEffectSystemVolumeFuzzTest,
    SetAudioEffectPropertyFuzzTest,
    SetInputDeviceFuzzTest,
    SetOutputDeviceFuzzTest,
    SetVolumeInfoFuzzTest,
    SetMicrophoneMuteInfoFuzzTest,
    SetStreamVolumeInfoFuzzTest,
    SetAudioEnhancePropertyFuzzTest,
    GetAudioEnhancePropertyFuzzTest,
    UpdateExtraSceneTypeFuzzTest,
    InitAudioEffectChainManagerFuzzTest,
    SetOutputDeviceSinkFuzzTest,
    SetAbsVolumeStateToEffectFuzzTest,
    UpdateParamExtraFuzzTest,
    InitAudioEnhanceChainManagerFuzzTest,
    SetAudioParameterFuzzTest,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }
    FuzzedDataProvider fdp(rawData, size);

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    uint32_t len  = std::size(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return true;
}
} // namespace AudioStandard
} // namesapce OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::CombinedOutOnlyQueriesFuzzTest();
    return 0;
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
