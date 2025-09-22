/*
* Copyright (c) 2024-2025 Huawei Device Co., Ltd.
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

#include "audio_log.h"
#include "audio_server_proxy.h"
#include <fuzzer/FuzzedDataProvider.h>
using namespace std;

namespace OHOS {
namespace AudioStandard {

static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
const size_t THRESHOLD = 10;
const size_t MAX_BUNDLE_NAME_LENGTH = 64;
typedef void (*TestPtr)();

const vector<DeviceType> g_testDeviceTypes = {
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
    DEVICE_TYPE_MAX
};

const std::vector<SourceType> validSourceTypes = {
    SOURCE_TYPE_INVALID,
    SOURCE_TYPE_MIC,
    SOURCE_TYPE_VOICE_RECOGNITION,
    SOURCE_TYPE_PLAYBACK_CAPTURE,
    SOURCE_TYPE_WAKEUP,
    SOURCE_TYPE_VOICE_CALL,
    SOURCE_TYPE_VOICE_COMMUNICATION,
    SOURCE_TYPE_ULTRASONIC,
    SOURCE_TYPE_VIRTUAL_CAPTURE,
    SOURCE_TYPE_VOICE_MESSAGE,
    SOURCE_TYPE_REMOTE_CAST,
    SOURCE_TYPE_VOICE_TRANSCRIPTION,
    SOURCE_TYPE_CAMCORDER,
    SOURCE_TYPE_UNPROCESSED,
    SOURCE_TYPE_EC,
    SOURCE_TYPE_MIC_REF,
    SOURCE_TYPE_LIVE,
    SOURCE_TYPE_OFFLOAD_CAPTURE
};

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

void AudioServerProxyMultipleNoArgMethodsFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();

    audioServerProxy.ResetAudioEndpointProxy();
    audioServerProxy.GetEffectOffloadEnabledProxy();
    audioServerProxy.CreatePlaybackCapturerManagerProxy();
    audioServerProxy.NotifyAccountsChanged();
    audioServerProxy.NotifySettingsDataReady();
}

void AudioServerProxyUpdateDualToneStateProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool enable = provider.ConsumeBool();
    int32_t sessionId = provider.ConsumeIntegral<int32_t>();
    audioServerProxy.UpdateDualToneStateProxy(enable, sessionId);
}

void AudioServerProxyUpdateSessionConnectionStateProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t sessionID = provider.ConsumeIntegral<int32_t>();
    int32_t state = provider.ConsumeIntegral<int32_t>();
    audioServerProxy.UpdateSessionConnectionStateProxy(sessionID, state);
}

void AudioServerProxyCheckRemoteDeviceStateProxyFuzzTest()
{
    static const vector<DeviceRole> testDeviceRoles = {
        DEVICE_ROLE_NONE,
        INPUT_DEVICE,
        OUTPUT_DEVICE,
        DEVICE_ROLE_MAX,
    };
    if (testDeviceRoles.size() == 0) {
        return;
    }
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    bool isStartDevice = provider.ConsumeBool();
    DeviceRole deviceRole = testDeviceRoles[provider.ConsumeIntegral<uint32_t>() % testDeviceRoles.size()];
    audioServerProxy.CheckRemoteDeviceStateProxy(networkId, deviceRole, isStartDevice);
}

void AudioServerProxyOffloadSetVolumeProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    float volume = provider.ConsumeFloatingPoint<float>();
    std::string deviceClass = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    audioServerProxy.OffloadSetVolumeProxy(volume, deviceClass, networkId);
}

void AudioServerProxyUnsetOffloadModeProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    audioServerProxy.UnsetOffloadModeProxy(sessionId);
}

void AudioServerProxySetOffloadModeProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    int32_t state = provider.ConsumeIntegral<int32_t>();
    bool isAppBack = provider.ConsumeBool();
    audioServerProxy.SetOffloadModeProxy(sessionId, state, isAppBack);
}

void AudioServerProxyCheckHibernateStateProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool hibernate = provider.ConsumeBool();
    audioServerProxy.CheckHibernateStateProxy(hibernate);
}

void AudioServerProxySetAudioEnhancePropertyProxyFuzzTest()
{
    if (g_testDeviceTypes.size() == 0) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    DeviceType deviceType = g_testDeviceTypes[provider.ConsumeIntegral<uint32_t>() % g_testDeviceTypes.size()];
    AudioEnhancePropertyArray propertyArray;
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    audioServerProxy.SetAudioEnhancePropertyProxy(propertyArray, deviceType);
}

void AudioServerProxySetSinkMuteForSwitchDeviceProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string devceClass = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    int32_t durationUs = provider.ConsumeIntegral<int32_t>();
    bool mute = provider.ConsumeBool();
    audioServerProxy.SetSinkMuteForSwitchDeviceProxy(devceClass, durationUs, mute);
}

void AudioServerProxySuspendRenderSinkProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string sinkName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    audioServerProxy.SuspendRenderSinkProxy(sinkName);
}

void AudioServerProxyNotifyDeviceInfoProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    bool connected = provider.ConsumeBool();
    audioServerProxy.NotifyDeviceInfoProxy(networkId, connected);
}

void AudioServerProxySetAudioEffectPropertyProxyFuzzTest()
{
    if (g_testDeviceTypes.size() == 0) {
        return;
    }
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    DeviceType deviceType = g_testDeviceTypes[provider.ConsumeIntegral<uint32_t>() % g_testDeviceTypes.size()];
    AudioEffectPropertyArrayV3 propertyArrayV3;
    audioServerProxy.SetAudioEffectPropertyProxy(propertyArrayV3, deviceType);
    AudioEffectPropertyArray propertyArray;
    audioServerProxy.SetAudioEffectPropertyProxy(propertyArray);
}

void AudioServerProxySetRotationToEffectProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t rotate = provider.ConsumeIntegral<uint32_t>();
    audioServerProxy.SetRotationToEffectProxy(rotate);
}

void AudioServerProxySetAudioMonoStateProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool audioMono = provider.ConsumeBool();
    audioServerProxy.SetAudioMonoStateProxy(audioMono);
}

void AudioServerProxySetAudioBalanceValueProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    float audioBalance = provider.ConsumeFloatingPoint<float>();
    audioServerProxy.SetAudioBalanceValueProxy(audioBalance);
}

void AudioServerProxyCreateHdiSinkPortProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string deviceClass = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string idInfo = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    IAudioSinkAttr attr;
    audioServerProxy.CreateHdiSinkPortProxy(deviceClass, idInfo, attr);
}

void AudioServerProxyCreateHdiSourcePortProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string deviceClass = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string idInfo = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    IAudioSourceAttr attr;
    audioServerProxy.CreateHdiSourcePortProxy(deviceClass, idInfo, attr);
}

void AudioServerProxyDestroyHdiPortProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t id = provider.ConsumeIntegral<uint32_t>();
    audioServerProxy.DestroyHdiPortProxy(id);
}

void AudioServerProxySetDeviceConnectedFlagFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool flag = provider.ConsumeBool();
    audioServerProxy.SetDeviceConnectedFlag(flag);
}

void AudioServerProxySetLatestMuteStateFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    bool muteFlag = provider.ConsumeBool();
    audioServerProxy.SetLatestMuteState(sessionId, muteFlag);
}

void AudioServerProxyGetAudioEnhancePropertyProxyFuzzTest()
{
    if (g_testDeviceTypes.size() == 0) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    DeviceType deviceType = g_testDeviceTypes[provider.ConsumeIntegral<uint32_t>() % g_testDeviceTypes.size()];
    AudioEnhancePropertyArray propertyArray = {};
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    audioServerProxy.GetAudioEnhancePropertyProxy(propertyArray, deviceType);
}

void AudioServerProxyGetAudioEffectPropertyProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    AudioEffectPropertyArrayV3 propertyArrayV3 = {};
    audioServerProxy.GetAudioEffectPropertyProxy(propertyArrayV3);
}

void AudioServerProxyIsAcousticEchoCancelerSupportedFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    SourceType sourceType = validSourceTypes[provider.ConsumeIntegral<uint32_t>() % validSourceTypes.size()];
    audioServerProxy.IsAcousticEchoCancelerSupported(sourceType);
}

void AudioServerProxySetKaraokeParametersFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string parameters = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    audioServerProxy.SetKaraokeParameters(parameters);
}

void AudioServerProxyIsAudioLoopbackSupportedFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    AudioLoopbackMode mode = static_cast<AudioLoopbackMode>(provider.ConsumeIntegral<uint8_t>());
    audioServerProxy.IsAudioLoopbackSupported(mode);
}

void AudioServerProxySetSessionMuteStateFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    bool insert = provider.ConsumeBool();
    bool muteFlag = provider.ConsumeBool();
    audioServerProxy.SetSessionMuteState(sessionId, insert, muteFlag);
}

void AudioServerProxySetActiveOutputDeviceProxyFuzzTest()
{
    if (g_testDeviceTypes.size() == 0) {
        return;
    }
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    DeviceType deviceType = g_testDeviceTypes[provider.ConsumeIntegral<uint32_t>() % g_testDeviceTypes.size()];
    audioServerProxy.SetActiveOutputDeviceProxy(deviceType);
}

void AudioServerProxyForceStopAudioStreamProxyFuzzTest()
{
    AudioServerProxy &audioServerProxy = AudioServerProxy::GetInstance();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    StopAudioType audioType = static_cast<StopAudioType>(provider.ConsumeIntegral<uint8_t>() % (STOP_RECORD + 1));
    audioServerProxy.ForceStopAudioStreamProxy(audioType);
}

TestPtr g_testPtrs[] = {
    AudioServerProxyUpdateDualToneStateProxyFuzzTest,
    AudioServerProxyUpdateSessionConnectionStateProxyFuzzTest,
    AudioServerProxyCheckRemoteDeviceStateProxyFuzzTest,
    AudioServerProxyOffloadSetVolumeProxyFuzzTest,
    AudioServerProxyUnsetOffloadModeProxyFuzzTest,
    AudioServerProxySetOffloadModeProxyFuzzTest,
    AudioServerProxyCheckHibernateStateProxyFuzzTest,
    AudioServerProxySetAudioEnhancePropertyProxyFuzzTest,
    AudioServerProxySetSinkMuteForSwitchDeviceProxyFuzzTest,
    AudioServerProxySuspendRenderSinkProxyFuzzTest,
    AudioServerProxyNotifyDeviceInfoProxyFuzzTest,
    AudioServerProxySetAudioEffectPropertyProxyFuzzTest,
    AudioServerProxySetRotationToEffectProxyFuzzTest,
    AudioServerProxySetAudioMonoStateProxyFuzzTest,
    AudioServerProxySetAudioBalanceValueProxyFuzzTest,
    AudioServerProxyCreateHdiSinkPortProxyFuzzTest,
    AudioServerProxyCreateHdiSourcePortProxyFuzzTest,
    AudioServerProxyDestroyHdiPortProxyFuzzTest,
    AudioServerProxySetDeviceConnectedFlagFuzzTest,
    AudioServerProxySetLatestMuteStateFuzzTest,
    AudioServerProxyGetAudioEnhancePropertyProxyFuzzTest,
    AudioServerProxyGetAudioEffectPropertyProxyFuzzTest,
    AudioServerProxyIsAcousticEchoCancelerSupportedFuzzTest,
    AudioServerProxySetKaraokeParametersFuzzTest,
    AudioServerProxyIsAudioLoopbackSupportedFuzzTest,
    AudioServerProxySetSessionMuteStateFuzzTest,
    AudioServerProxySetActiveOutputDeviceProxyFuzzTest,
    AudioServerProxyForceStopAudioStreamProxyFuzzTest,
};

void FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return;
    }

    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t code = provider.ConsumeIntegral<uint32_t>();
    uint32_t len = GetArrLength(g_testPtrs);
    if (len > 0) {
        g_testPtrs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }
    return;
}

} // namespace AudioStandard
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    OHOS::AudioStandard::FuzzTest(data, size);
    OHOS::AudioStandard::AudioServerProxyMultipleNoArgMethodsFuzzTest;
    return 0;
}