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

#include "audio_adapter_manager.h"
#include "audio_server_proxy.h"
#include "../fuzz_utils.h"
using namespace std;

namespace OHOS {
namespace AudioStandard {
FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();

const int32_t NUM_2 = 2;
typedef void (*TestPtr)();

const vector<AudioStreamType> g_testAudioStreamTypes = {
    STREAM_DEFAULT,
    STREAM_VOICE_CALL,
    STREAM_MUSIC,
    STREAM_RING,
    STREAM_MEDIA,
    STREAM_VOICE_ASSISTANT,
    STREAM_SYSTEM,
    STREAM_ALARM,
    STREAM_NOTIFICATION,
    STREAM_BLUETOOTH_SCO,
    STREAM_ENFORCED_AUDIBLE,
    STREAM_DTMF,
    STREAM_TTS,
    STREAM_ACCESSIBILITY,
    STREAM_RECORDING,
    STREAM_MOVIE,
    STREAM_GAME,
    STREAM_SPEECH,
    STREAM_SYSTEM_ENFORCED,
    STREAM_ULTRASONIC,
    STREAM_WAKEUP,
    STREAM_VOICE_MESSAGE,
    STREAM_NAVIGATION,
    STREAM_INTERNAL_FORCE_STOP,
    STREAM_SOURCE_VOICE_CALL,
    STREAM_VOICE_COMMUNICATION,
    STREAM_VOICE_RING,
    STREAM_VOICE_CALL_ASSISTANT,
    STREAM_CAMCORDER,
    STREAM_APP,
    STREAM_TYPE_MAX,
    STREAM_ALL,
};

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
    DEVICE_TYPE_MAX,
};

const vector<StreamUsage> g_testStreamUsages = {
    STREAM_USAGE_INVALID,
    STREAM_USAGE_UNKNOWN,
    STREAM_USAGE_MEDIA,
    STREAM_USAGE_MUSIC,
    STREAM_USAGE_VOICE_COMMUNICATION,
    STREAM_USAGE_VOICE_ASSISTANT,
    STREAM_USAGE_ALARM,
    STREAM_USAGE_VOICE_MESSAGE,
    STREAM_USAGE_NOTIFICATION_RINGTONE,
    STREAM_USAGE_RINGTONE,
    STREAM_USAGE_NOTIFICATION,
    STREAM_USAGE_ACCESSIBILITY,
    STREAM_USAGE_SYSTEM,
    STREAM_USAGE_MOVIE,
    STREAM_USAGE_GAME,
    STREAM_USAGE_AUDIOBOOK,
    STREAM_USAGE_NAVIGATION,
    STREAM_USAGE_DTMF,
    STREAM_USAGE_ENFORCED_TONE,
    STREAM_USAGE_ULTRASONIC,
    STREAM_USAGE_VIDEO_COMMUNICATION,
    STREAM_USAGE_RANGING,
    STREAM_USAGE_VOICE_MODEM_COMMUNICATION,
    STREAM_USAGE_VOICE_RINGTONE,
    STREAM_USAGE_VOICE_CALL_ASSISTANT,
    STREAM_USAGE_MAX,
};

void AudioVolumeManagerGetSinkIdInfoAndIdTypeFuzzTest()
{
    vector<string> testAdapterNames = {
        "primary",
        "a2dp",
        "testAdapter",
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    std::shared_ptr<AudioPipeInfo> pipeInfo = std::make_shared<AudioPipeInfo>();
    CHECK_AND_RETURN(pipeInfo != nullptr);
    pipeInfo->adapterName_ = testAdapterNames[index % testAdapterNames.size()];
    pipeInfo->routeFlag_ = g_fuzzUtils.GetData<uint32_t>();
    std::string idInfo;
    HdiIdType idType;

    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetSinkIdInfoAndIdType(pipeInfo, idInfo, idType);
}

void AudioVolumeManagerGetModuleArgsFuzzTest()
{
    vector<std::string_view> testLib = {
        AudioAdapterManager::HDI_SINK,
        AudioAdapterManager::SPLIT_STREAM_SINK,
        AudioAdapterManager::HDI_SOURCE,
        AudioAdapterManager::PIPE_SINK,
        AudioAdapterManager::PIPE_SOURCE,
        AudioAdapterManager::CLUSTER_SINK,
        AudioAdapterManager::EFFECT_SINK,
        AudioAdapterManager::INNER_CAPTURER_SINK,
        AudioAdapterManager::RECEIVER_SINK,
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioModuleInfo info;
    info.name = "hello";
    info.adapterName = "world";
    info.className = "CALSS";
    info.fileName = "sink.so";
    info.sinkLatency = "300ms";
    info.networkId = "ASD**G124";
    info.deviceType = "AE00";
    info.extra = "1:13:2";
    info.lib = testLib[index % testLib.size()];
    info.needEmptyChunk = g_fuzzUtils.GetData<bool>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetModuleArgs(info);
}

void AudioVolumeManagerGetHdiSinkIdInfoFuzzTest()
{
    vector<string> testClassName = {
        "CALSS",
        "remote",
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioModuleInfo info;
    info.name = "hello";
    info.adapterName = "world";
    info.className = testClassName[index % testClassName.size()];
    info.fileName = "sink.so";
    info.sinkLatency = "300ms";
    info.networkId = "ASD**G124";
    info.deviceType = "AE00";
    info.extra = "1:13:2";
    info.needEmptyChunk = g_fuzzUtils.GetData<bool>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetHdiSinkIdInfo(info);
}

void AudioVolumeManagerGetHdiSourceIdInfoFuzzTest()
{
    vector<string> testClassName = {
        "primary",
        "CALSS",
        "remote",
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioModuleInfo info;
    info.name = "hello";
    info.adapterName = "world";
    info.className = testClassName[index % testClassName.size()];
    info.fileName = "sink.so";
    info.sinkLatency = "300ms";
    info.networkId = "ASD**G124";
    info.deviceType = "AE00";
    info.extra = "1:13:2";
    info.sourceType = "SOURCE_TYPE_WAKEUP";
    info.needEmptyChunk = g_fuzzUtils.GetData<bool>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetHdiSourceIdInfo(info);
}

void AudioVolumeManagerGetStreamIDByTypeFuzzTest()
{
    vector<string> testStreamTypes = {
        "music",
        "ring",
        "voice_call",
        "system",
        "notification",
        "alarm",
        "voice_assistant",
        "accessibility",
        "ultrasonic",
        "camcorder",
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    std::string streamType = testStreamTypes[index % testStreamTypes.size()];
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetStreamIDByType(streamType);
}

void AudioVolumeManagerGetDeviceCategoryFuzzTest()
{
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    DeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetDeviceCategory(deviceType);
}

void AudioVolumeManagerGetDefaultVolumeLevelFuzzTest()
{
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    std::unordered_map<AudioStreamType, int32_t> volumeLevelMapTemp;
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    int32_t volumeLevel = g_fuzzUtils.GetData<int32_t>();
    volumeLevelMapTemp.insert({streamType, volumeLevel});
    DeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    AudioVolumeType volumeType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetDefaultVolumeLevel(volumeLevelMapTemp, volumeType, deviceType);
}

void AudioVolumeManagerGetSystemVolumeInDbFuzzTest()
{
    int32_t volumeLevel = g_fuzzUtils.GetData<int32_t>();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioVolumeType volumeType =  g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    DeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->useNonlinearAlgo_ = g_fuzzUtils.GetData<bool>();
    audioAdapterManager->GetSystemVolumeInDb(volumeType, volumeLevel, deviceType);
}

void AudioVolumeManagerGetPositionInVolumePointsFuzzTest()
{
    VolumePoint volumePoint1;
    volumePoint1.index = g_fuzzUtils.GetData<uint32_t>() / NUM_2;
    VolumePoint volumePoint2;
    volumePoint2.index = g_fuzzUtils.GetData<uint32_t>() / NUM_2;
    std::vector<VolumePoint> volumePoints;
    volumePoints.push_back(volumePoint1);
    volumePoints.push_back(volumePoint2);
    uint8_t index = g_fuzzUtils.GetData<uint8_t>();
    int32_t idx = static_cast<int32_t>(index);
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->GetPositionInVolumePoints(volumePoints, idx);
}

void AudioVolumeManagerGetDeviceVolumeFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    DeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    audioAdapterManager->GetDeviceVolume(deviceType, streamType);
}

void AudioVolumeManagerSetOffloadVolumeFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    float volumeDb = g_fuzzUtils.GetData<float>();
    audioAdapterManager->currentActiveDevice_.deviceType_ = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    uint32_t sessionId = g_fuzzUtils.GetData<uint32_t>();
    audioAdapterManager->SetOffloadSessionId(sessionId);
    audioAdapterManager->SetOffloadVolume(streamType, volumeDb, "offload");
}

void AudioVolumeManagerSetAppVolumeMutedFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    int32_t randIntValue = g_fuzzUtils.GetData<int32_t>();
    bool muted = g_fuzzUtils.GetData<bool>();
    audioAdapterManager->SetAppVolumeLevel(randIntValue, randIntValue / NUM_2);
    audioAdapterManager->SetAppVolumeMuted(randIntValue, muted);
}

void AudioVolumeManagerSetSystemVolumeLevelFuzzTest()
{
    vector<string> testNetworkIds = {
        "LocalDevice",
        "RemoteDevice",
        "NetworkDevice1",
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioDeviceDescriptor deviceDescriptor;
    deviceDescriptor.deviceType_ = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    deviceDescriptor.networkId_ = testNetworkIds[index % testNetworkIds.size()];
    int32_t testVolumeLevel = g_fuzzUtils.GetData<int32_t>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->SetActiveDeviceDescriptor(deviceDescriptor);
    audioAdapterManager->SetSystemVolumeLevel(STREAM_MUSIC, testVolumeLevel);
}

void AudioVolumeManagerSetDoubleRingVolumeDbFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    audioAdapterManager->currentActiveDevice_.deviceType_ = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    int32_t volumeLevel = g_fuzzUtils.GetData<int32_t>();
    audioAdapterManager->useNonlinearAlgo_ = g_fuzzUtils.GetData<bool>();
    audioAdapterManager->SetDoubleRingVolumeDb(streamType, volumeLevel);
}

void AudioVolumeManagerSetStreamMuteFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    StreamUsage streamUsage = g_testStreamUsages[index % g_testStreamUsages.size()];
    DeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    bool mute = g_fuzzUtils.GetData<bool>();
    audioAdapterManager->SetStreamMute(streamType, mute, streamUsage, deviceType);
    audioAdapterManager->SetInnerStreamMute(streamType, mute, streamUsage);
    int32_t uid = g_fuzzUtils.GetData<int32_t>();
    audioAdapterManager->SetSourceOutputStreamMute(uid, mute);
    audioAdapterManager->GetStreamMute(streamType);
}

void AudioVolumeManagerSetSinkMuteFuzzTest()
{
    vector<string> sinkNames = {
        "Speaker",
        "Offload_Speaker",
        "Bt_Speaker",
        "MCH_Speaker",
        "Usb_arm_speaker",
        "DP_speaker",
        "file_sink",
        "RemoteCastInnerCapturer",
        "test",
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    string sinkName = sinkNames[index % sinkNames.size()];
    bool isMute = g_fuzzUtils.GetData<bool>();
    bool isSync = g_fuzzUtils.GetData<bool>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->SetSinkMute(sinkName, isMute, isSync);
}

void AudioVolumeManagerSetDeviceActiveFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    vector<DeviceFlag> testDeviceFlags = {
        NONE_DEVICES_FLAG,
        OUTPUT_DEVICES_FLAG,
        INPUT_DEVICES_FLAG,
        ALL_DEVICES_FLAG,
        DISTRIBUTED_OUTPUT_DEVICES_FLAG,
        DISTRIBUTED_INPUT_DEVICES_FLAG,
        ALL_DISTRIBUTED_DEVICES_FLAG,
        ALL_L_D_DEVICES_FLAG,
        DEVICE_FLAG_MAX,
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    InternalDeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    bool active = g_fuzzUtils.GetData<bool>();
    DeviceFlag flag = testDeviceFlags[index % testDeviceFlags.size()];
    audioAdapterManager->SetDeviceActive(deviceType, "test", active, flag);
}

void AudioVolumeManagerSetVolumeForSwitchDeviceFuzzTest()
{
    vector<string> testNetworkIds = {
        "LocalDevice",
        "RemoteDevice",
        "NetworkDevice1",
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioDeviceDescriptor deviceDescriptor;
    deviceDescriptor.deviceType_ = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    deviceDescriptor.networkId_ = testNetworkIds[index % testNetworkIds.size()];

    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->SetVolumeForSwitchDevice(deviceDescriptor);
}

void AudioVolumeManagerSetRestoreVolumeLevelFuzzTest()
{
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    DeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    int32_t volume = g_fuzzUtils.GetData<int32_t>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->SetRestoreVolumeLevel(deviceType, volume);
    audioAdapterManager->GetRestoreVolumeLevel(deviceType);
}

void AudioVolumeManagerSetSystemSoundUriFuzzTest()
{
    static const std::vector<std::string> testSystemSoundKey = {
        "ringtone_for_sim_card_0",
        "ringtone_for_sim_card_1",
        "system_tone_for_sim_card_0",
        "system_tone_for_sim_card_1",
        "system_tone_for_notification"
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    std::string key = testSystemSoundKey[index % testSystemSoundKey.size()];
    std::string uri = "test";
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->SetSystemSoundUri(key, uri);
    audioAdapterManager->GetSystemSoundUri(key);
}

void AudioVolumeManagerSetAbsVolumeFuzzTest()
{
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    bool isAbsVolumeScene = g_fuzzUtils.GetData<bool>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->currentActiveDevice_.deviceType_ = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    audioAdapterManager->SetAbsVolumeScene(isAbsVolumeScene);
    bool mute = g_fuzzUtils.GetData<bool>();
    audioAdapterManager->SetAbsVolumeMute(mute);
}

void AudioVolumeManagerSetAudioVolumeFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    float volumeDb = static_cast<float>(g_fuzzUtils.GetData<uint32_t>());
    audioAdapterManager->SetAudioVolume(streamType, volumeDb);
}

void AudioVolumeManagerSetFirstBootFuzzTest()
{
    bool isFirst = g_fuzzUtils.GetData<bool>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->SetFirstBoot(isFirst);
}

void AudioVolumeManagerSetVgsVolumeSupportedFuzzTest()
{
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    bool isVgsSupported = g_fuzzUtils.GetData<bool>();
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->currentActiveDevice_.deviceType_ = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    audioAdapterManager->SetVgsVolumeSupported(isVgsSupported);
    audioAdapterManager->IsVgsVolumeSupported();
}

void AudioVolumeManagerSetAppVolumeLevelFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    audioAdapterManager->currentActiveDevice_.deviceType_ = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    int32_t appUid = g_fuzzUtils.GetData<int32_t>();
    int32_t volumeLevel = g_fuzzUtils.GetData<int32_t>();
    audioAdapterManager->SetAppVolumeLevel(appUid, volumeLevel);
    audioAdapterManager->GetAppVolumeLevel(appUid, volumeLevel);
}

void AudioVolumeManagerSetZoneMuteFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    int32_t zoneId = g_fuzzUtils.GetData<int32_t>();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    StreamUsage streamUsage = g_testStreamUsages[index % g_testStreamUsages.size()];
    DeviceType deviceType = g_testDeviceTypes[index % g_testDeviceTypes.size()];
    bool mute = g_fuzzUtils.GetData<bool>();
    audioAdapterManager->SetZoneMute(zoneId, streamType, mute, streamUsage, deviceType);
    audioAdapterManager->GetZoneMute(zoneId, streamType);
}

void AudioVolumeManagerSetZoneVolumeLevelFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    int32_t zoneId = g_fuzzUtils.GetData<int32_t>();
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioStreamType streamType = g_testAudioStreamTypes[index % g_testAudioStreamTypes.size()];
    int32_t volumeLevel = g_fuzzUtils.GetData<int32_t>();
    audioAdapterManager->SetZoneVolumeLevel(zoneId, streamType, volumeLevel);
    audioAdapterManager->SetAdjustVolumeForZone(zoneId);
    audioAdapterManager->GetZoneVolumeLevel(zoneId, streamType);
}

void AudioVolumeManagerSetAppVolumeFuzzTest()
{
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->Init();
    int32_t appUid = g_fuzzUtils.GetData<int32_t>();
    audioAdapterManager->SetAppVolumeDb(appUid);
    bool mute = g_fuzzUtils.GetData<bool>();
    audioAdapterManager->SetAppVolumeMutedDB(appUid, mute);
    audioAdapterManager->SetPersistMicMuteState(mute);
    audioAdapterManager->GetAppMute(appUid);
}
 
void AudioVolumeManagerSetRingerModeFuzzTest()
{
    vector<AudioRingerMode> testAudioRingerModers = {
        RINGER_MODE_SILENT,
        RINGER_MODE_VIBRATE,
        RINGER_MODE_NORMAL,
    };
    uint32_t index = g_fuzzUtils.GetData<uint32_t>();
    AudioRingerMode ringMode = testAudioRingerModers[index % testAudioRingerModers.size()];
    auto audioAdapterManager = std::make_shared<AudioAdapterManager>();
    CHECK_AND_RETURN(audioAdapterManager != nullptr);
    audioAdapterManager->SetRingerMode(ringMode);
}
} // namespace AudioStandard
} // namespace OHOS

std::vector<OHOS::AudioStandard::TestPtr> g_testPtrs = {
    OHOS::AudioStandard::AudioVolumeManagerGetSinkIdInfoAndIdTypeFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetModuleArgsFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetHdiSinkIdInfoFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetHdiSourceIdInfoFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetStreamIDByTypeFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetDeviceCategoryFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetDefaultVolumeLevelFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetSystemVolumeInDbFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetPositionInVolumePointsFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerGetDeviceVolumeFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetOffloadVolumeFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetAppVolumeMutedFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetSystemVolumeLevelFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetDoubleRingVolumeDbFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetStreamMuteFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetSinkMuteFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetDeviceActiveFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetVolumeForSwitchDeviceFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetRestoreVolumeLevelFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetSystemSoundUriFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetAbsVolumeFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetAudioVolumeFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetFirstBootFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetVgsVolumeSupportedFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetAppVolumeLevelFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetZoneMuteFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetZoneVolumeLevelFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetAppVolumeFuzzTest,
    OHOS::AudioStandard::AudioVolumeManagerSetRingerModeFuzzTest,
};

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::g_fuzzUtils.fuzzTest(data, size, g_testPtrs);
    return 0;
}