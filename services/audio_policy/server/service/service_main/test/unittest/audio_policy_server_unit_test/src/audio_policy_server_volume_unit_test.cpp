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

#include "audio_policy_server_extended_test.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

/**
 * @tc.name  : Test SetSystemVolumeLevel for Music stream.
 * @tc.number: VOL_001
 * @tc.desc  : Test setting system volume level for STREAM_MUSIC with valid volume.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_001_SetSystemVolumeLevel_Music, TestSize.Level1)
{
    InitCoreService();
    InitAudioPolicyManager();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = 5;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, volumeLevel, volumeFlag, uid);
    EXPECT_EQ(result, SUCCESS);

    // Verify the volume was actually set by reading it back
    int32_t retrievedVolume = 0;
    result = audioPolicyServer_->GetSystemVolumeLevel(streamType, uid, retrievedVolume);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(retrievedVolume, volumeLevel);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel for Ring stream.
 * @tc.number: VOL_002
 * @tc.desc  : Test setting system volume level for STREAM_RING with valid volume.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_002_SetSystemVolumeLevel_Ring, TestSize.Level1)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_RING);
    int32_t volumeLevel = 3;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, volumeLevel, volumeFlag, uid);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel with invalid volume type.
 * @tc.number: VOL_003
 * @tc.desc  : Test setting system volume level with invalid stream type.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_003_SetSystemVolumeLevel_InvalidType, TestSize.Level1)
{
    int32_t streamType = -1;
    int32_t volumeLevel = 5;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, volumeLevel, volumeFlag, uid);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel with volume out of range.
 * @tc.number: VOL_004
 * @tc.desc  : Test setting system volume level with negative volume.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_004_SetSystemVolumeLevel_NegativeVolume, TestSize.Level1)
{
    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = -1;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, volumeLevel, volumeFlag, uid);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test GetSystemVolumeLevel for Music stream.
 * @tc.number: VOL_005
 * @tc.desc  : Test getting system volume level for STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_005_GetSystemVolumeLevel_Music, TestSize.Level1)
{
    InitCoreService();
    InitAudioPolicyManager();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t uid = 0;
    int32_t volumeLevel = 0;

    int32_t result = audioPolicyServer_->GetSystemVolumeLevel(streamType, uid, volumeLevel);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_GE(volumeLevel, 0);
}

/**
 * @tc.name  : Test GetSystemVolumeLevel for Voice Call stream.
 * @tc.number: VOL_006
 * @tc.desc  : Test getting system volume level for STREAM_VOICE_CALL.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_006_GetSystemVolumeLevel_VoiceCall, TestSize.Level1)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_VOICE_CALL);
    int32_t uid = 0;
    int32_t volumeLevel = 0;

    int32_t result = audioPolicyServer_->GetSystemVolumeLevel(streamType, uid, volumeLevel);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetStreamMute for Music stream.
 * @tc.number: MUTE_001
 * @tc.desc  : Test setting stream mute for STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_001_SetStreamMute_Music, TestSize.Level1)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    bool mute = true;
    int32_t deviceType = 0;

    int32_t result = audioPolicyServer_->SetStreamMute(streamType, mute, deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetStreamMute unmute for Music stream.
 * @tc.number: MUTE_002
 * @tc.desc  : Test unmuting STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_002_SetStreamMute_Music_Unmute, TestSize.Level1)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    bool mute = false;
    int32_t deviceType = 0;

    int32_t result = audioPolicyServer_->SetStreamMute(streamType, mute, deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetStreamMute for Ring stream.
 * @tc.number: MUTE_003
 * @tc.desc  : Test setting stream mute for STREAM_RING.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_003_SetStreamMute_Ring, TestSize.Level1)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_RING);
    bool mute = true;
    int32_t deviceType = 0;

    int32_t result = audioPolicyServer_->SetStreamMute(streamType, mute, deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetStreamMute for Music stream.
 * @tc.number: MUTE_004
 * @tc.desc  : Test getting stream mute status for STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_004_GetStreamMute_Music, TestSize.Level1)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    bool mute = false;

    int32_t result = audioPolicyServer_->GetStreamMute(streamType, mute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetStreamMute for Voice Call stream.
 * @tc.number: MUTE_005
 * @tc.desc  : Test getting stream mute status for STREAM_VOICE_CALL.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_005_GetStreamMute_VoiceCall, TestSize.Level1)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_VOICE_CALL);
    bool mute = false;

    int32_t result = audioPolicyServer_->GetStreamMute(streamType, mute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetStreamMute for all stream types.
 * @tc.number: MUTE_006
 * @tc.desc  : Test setting stream mute for various stream types.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_006_SetStreamMute_AllTypes, TestSize.Level2)
{
    InitCoreService();

    std::vector<AudioStreamType> streamTypes = {
        AudioStreamType::STREAM_MUSIC,
        AudioStreamType::STREAM_RING,
        AudioStreamType::STREAM_VOICE_CALL,
        AudioStreamType::STREAM_ALARM,
        AudioStreamType::STREAM_NOTIFICATION
    };

    for (auto streamType : streamTypes) {
        bool mute = true;
        int32_t deviceType = 0;
        int32_t result = audioPolicyServer_->SetStreamMute(static_cast<int32_t>(streamType), mute, deviceType);
        EXPECT_EQ(result, SUCCESS);
    }
}

/**
 * @tc.name  : Test AdjustVolumeByStep Volume Up.
 * @tc.number: VOL_007
 * @tc.desc  : Test adjusting volume up by step.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_007_AdjustVolumeByStep_Up, TestSize.Level1)
{
    InitCoreService();
    InitAudioPolicyManager();

    int32_t adjustType = 1;

    int32_t result = audioPolicyServer_->AdjustVolumeByStep(adjustType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test AdjustVolumeByStep Volume Down.
 * @tc.number: VOL_008
 * @tc.desc  : Test adjusting volume down by step.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_008_AdjustVolumeByStep_Down, TestSize.Level1)
{
    InitCoreService();
    InitAudioPolicyManager();

    int32_t adjustType = -1;

    int32_t result = audioPolicyServer_->AdjustVolumeByStep(adjustType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test AdjustSystemVolumeByStep for Music stream.
 * @tc.number: VOL_009
 * @tc.desc  : Test adjusting system volume by step for STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_009_AdjustSystemVolumeByStep_Music, TestSize.Level1)
{
    InitCoreService();
    InitAudioPolicyManager();

    int32_t volumeType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t adjustType = 1;

    int32_t result = audioPolicyServer_->AdjustSystemVolumeByStep(volumeType, adjustType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetMaxVolumeLevel for Music stream.
 * @tc.number: VOL_010
 * @tc.desc  : Test getting maximum volume level for STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_010_GetMaxVolumeLevel_Music, TestSize.Level1)
{
    int32_t volumeType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = 0;
    int32_t deviceType = -1;

    int32_t result = audioPolicyServer_->GetMaxVolumeLevel(volumeType, volumeLevel, deviceType);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_GT(volumeLevel, 0);
}

/**
 * @tc.name  : Test GetMinVolumeLevel for Music stream.
 * @tc.number: VOL_011
 * @tc.desc  : Test getting minimum volume level for STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_011_GetMinVolumeLevel_Music, TestSize.Level1)
{
    int32_t volumeType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = 0;
    int32_t deviceType = -1;

    int32_t result = audioPolicyServer_->GetMinVolumeLevel(volumeType, volumeLevel, deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetSystemVolumeInDb for Music stream.
 * @tc.number: VOL_012
 * @tc.desc  : Test getting system volume in decibels for STREAM_MUSIC.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_012_GetSystemVolumeInDb_Music, TestSize.Level2)
{
    InitCoreService();

    int32_t volumeType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = 5;
    int32_t deviceType = 0;
    float volume = 0.0f;

    int32_t result = audioPolicyServer_->GetSystemVolumeInDb(volumeType, volumeLevel, deviceType, volume);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevelWithDevice for Bluetooth device.
 * @tc.number: VOL_013
 * @tc.desc  : Test setting system volume level with specific device.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_013_SetSystemVolumeLevelWithDevice_Bluetooth, TestSize.Level2)
{
    InitCoreService();
    InitAudioPolicyManager();

    int32_t volumeType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = 5;
    int32_t deviceType = static_cast<int32_t>(DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP);

    int32_t result = audioPolicyServer_->SetSystemVolumeLevelWithDevice(volumeType, volumeLevel, deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevelLegacy.
 * @tc.number: VOL_014
 * @tc.desc  : Test setting system volume level using legacy API.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_014_SetSystemVolumeLevelLegacy, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = 5;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevelLegacy(streamType, volumeLevel);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetStreamMuteLegacy.
 * @tc.number: MUTE_007
 * @tc.desc  : Test setting stream mute using legacy API.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_007_SetStreamMuteLegacy, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    bool mute = true;
    int32_t deviceType = 0;

    int32_t result = audioPolicyServer_->SetStreamMuteLegacy(streamType, mute, deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsVolumeUnadjustable.
 * @tc.number: VOL_015
 * @tc.desc  : Test checking if volume is unadjustable.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_015_IsVolumeUnadjustable, TestSize.Level2)
{
    bool unadjustable = false;

    int32_t result = audioPolicyServer_->IsVolumeUnadjustable(unadjustable);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetMicrophoneMute true.
 * @tc.number: MIC_001
 * @tc.desc  : Test setting microphone mute to true.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_001_SetMicrophoneMute_True, TestSize.Level1)
{
    InitCoreService();

    bool isMute = true;

    int32_t result = audioPolicyServer_->SetMicrophoneMute(isMute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetMicrophoneMute false.
 * @tc.number: MIC_002
 * @tc.desc  : Test setting microphone mute to false.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_002_SetMicrophoneMute_False, TestSize.Level1)
{
    InitCoreService();

    bool isMute = false;

    int32_t result = audioPolicyServer_->SetMicrophoneMute(isMute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsMicrophoneMute.
 * @tc.number: MIC_003
 * @tc.desc  : Test getting microphone mute status.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_003_IsMicrophoneMute, TestSize.Level1)
{
    InitCoreService();

    bool mute = false;

    int32_t result = audioPolicyServer_->IsMicrophoneMute(mute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetMicrophoneMuteAudioConfig.
 * @tc.number: MIC_004
 * @tc.desc  : Test setting microphone mute with audio config permission.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_004_SetMicrophoneMuteAudioConfig, TestSize.Level2)
{
    InitCoreService();

    bool isMute = true;

    int32_t result = audioPolicyServer_->SetMicrophoneMuteAudioConfig(isMute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetAvailableMicrophones.
 * @tc.number: MIC_005
 * @tc.desc  : Test getting available microphones.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_005_GetAvailableMicrophones, TestSize.Level2)
{
    InitCoreService();

    std::vector<sptr<MicrophoneDescriptor>> retMicList;

    int32_t result = audioPolicyServer_->GetAvailableMicrophones(retMicList);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAudioScene.
 * @tc.number: SCENE_001
 * @tc.desc  : Test setting audio scene to MEDIA.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_001_SetAudioScene_Media, TestSize.Level1)
{
    InitCoreService();

    int32_t audioScene = static_cast<int32_t>(AUDIO_SCENE_DEFAULT);

    int32_t result = audioPolicyServer_->SetAudioScene(audioScene);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAudioScene to PHONE_CALL.
 * @tc.number: SCENE_002
 * @tc.desc  : Test setting audio scene to PHONE_CALL.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_002_SetAudioScene_PhoneCall, TestSize.Level1)
{
    InitCoreService();

    int32_t audioScene = static_cast<int32_t>(AUDIO_SCENE_PHONE_CALL);

    int32_t result = audioPolicyServer_->SetAudioScene(audioScene);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetAudioScene.
 * @tc.number: SCENE_003
 * @tc.desc  : Test getting current audio scene.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_003_GetAudioScene, TestSize.Level1)
{
    InitCoreService();

    int32_t scene = 0;

    int32_t result = audioPolicyServer_->GetAudioScene(scene);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_GE(scene, 0);
}

/**
 * @tc.name  : Test SetRingerMode.
 * @tc.number: SCENE_004
 * @tc.desc  : Test setting ringer mode to NORMAL.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_004_SetRingerMode_Normal, TestSize.Level1)
{
    InitCoreService();

    int32_t ringMode = static_cast<int32_t>(AudioRingerMode::RINGER_MODE_NORMAL);

    int32_t result = audioPolicyServer_->SetRingerMode(ringMode);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetRingerMode to SILENT.
 * @tc.number: SCENE_005
 * @tc.desc  : Test setting ringer mode to SILENT.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_005_SetRingerMode_Silent, TestSize.Level1)
{
    InitCoreService();

    int32_t ringMode = static_cast<int32_t>(AudioRingerMode::RINGER_MODE_SILENT);

    int32_t result = audioPolicyServer_->SetRingerMode(ringMode);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetRingerMode.
 * @tc.number: SCENE_006
 * @tc.desc  : Test getting current ringer mode.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_006_GetRingerMode, TestSize.Level1)
{
    InitCoreService();

    int32_t ringMode = 0;

    int32_t result = audioPolicyServer_->GetRingerMode(ringMode);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_GE(ringMode, 0);
}

/**
 * @tc.name  : Test SetRingerModeLegacy.
 * @tc.number: SCENE_007
 * @tc.desc  : Test setting ringer mode using legacy API.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_007_SetRingerModeLegacy, TestSize.Level2)
{
    InitCoreService();

    int32_t ringMode = static_cast<int32_t>(AudioRingerMode::RINGER_MODE_VIBRATE);

    int32_t result = audioPolicyServer_->SetRingerModeLegacy(ringMode);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetDevices with output devices flag.
 * @tc.number: DEV_001
 * @tc.desc  : Test getting output devices.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_001_GetDevices_Output, TestSize.Level1)
{
    InitCoreService();

    int32_t deviceFlag = static_cast<int32_t>(DeviceFlag::OUTPUT_DEVICES_FLAG);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescs;

    int32_t result = audioPolicyServer_->GetDevices(deviceFlag, deviceDescs);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetDevices with input devices flag.
 * @tc.number: DEV_002
 * @tc.desc  : Test getting input devices.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_002_GetDevices_Input, TestSize.Level1)
{
    InitCoreService();

    int32_t deviceFlag = static_cast<int32_t>(DeviceFlag::INPUT_DEVICES_FLAG);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescs;

    int32_t result = audioPolicyServer_->GetDevices(deviceFlag, deviceDescs);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetDevices with all devices flag.
 * @tc.number: DEV_003
 * @tc.desc  : Test getting all devices.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_003_GetDevices_All, TestSize.Level1)
{
    InitCoreService();

    int32_t deviceFlag = static_cast<int32_t>(DeviceFlag::ALL_DEVICES_FLAG);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescs;

    int32_t result = audioPolicyServer_->GetDevices(deviceFlag, deviceDescs);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetDeviceActive for Speaker.
 * @tc.number: DEV_004
 * @tc.desc  : Test setting speaker device active.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_004_SetDeviceActive_Speaker, TestSize.Level1)
{
    InitCoreService();

    int32_t deviceType = static_cast<int32_t>(DeviceType::DEVICE_TYPE_SPEAKER);
    bool active = true;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetDeviceActive(deviceType, active, uid);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsDeviceActive.
 * @tc.number: DEV_005
 * @tc.desc  : Test checking if device is active.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_005_IsDeviceActive, TestSize.Level1)
{
    InitCoreService();

    int32_t deviceType = static_cast<int32_t>(DeviceType::DEVICE_TYPE_SPEAKER);
    bool active = false;

    int32_t result = audioPolicyServer_->IsDeviceActive(deviceType, active);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetActiveOutputDevice.
 * @tc.number: DEV_006
 * @tc.desc  : Test getting active output device type.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_006_GetActiveOutputDevice, TestSize.Level1)
{
    InitCoreService();

    int32_t deviceType = 0;

    int32_t result = audioPolicyServer_->GetActiveOutputDevice(deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetActiveInputDevice.
 * @tc.number: DEV_007
 * @tc.desc  : Test getting active input device type.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_007_GetActiveInputDevice, TestSize.Level1)
{
    InitCoreService();

    int32_t deviceType = 0;

    int32_t result = audioPolicyServer_->GetActiveInputDevice(deviceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAudioInterruptCallback.
 * @tc.number: FOCUS_001
 * @tc.desc  : Test setting audio interrupt callback.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_001_SetAudioInterruptCallback, TestSize.Level2)
{
    sptr<IRemoteObject> object = nullptr;
    uint32_t sessionID = 1;
    uint32_t clientUid = 1000;
    int32_t zoneId = 0;

    int32_t result = audioPolicyServer_->SetAudioInterruptCallback(sessionID, object, clientUid, zoneId);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test UnsetAudioInterruptCallback.
 * @tc.number: FOCUS_002
 * @tc.desc  : Test unsetting audio interrupt callback.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_002_UnsetAudioInterruptCallback, TestSize.Level2)
{
    uint32_t sessionID = 1;
    int32_t zoneId = 0;

    int32_t result = audioPolicyServer_->UnsetAudioInterruptCallback(sessionID, zoneId);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test ActivateAudioInterrupt.
 * @tc.number: FOCUS_003
 * @tc.desc  : Test activating audio interrupt.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_003_ActivateAudioInterrupt, TestSize.Level2)
{
    InitCoreService();

    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    audioInterrupt.contentType = ContentType::CONTENT_TYPE_MUSIC;
    int32_t zoneId = 0;

    int32_t result = audioPolicyServer_->ActivateAudioInterrupt(audioInterrupt, zoneId, false);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test DeactivateAudioInterrupt.
 * @tc.number: FOCUS_004
 * @tc.desc  : Test deactivating audio interrupt.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_004_DeactivateAudioInterrupt, TestSize.Level2)
{
    InitCoreService();

    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    audioInterrupt.contentType = ContentType::CONTENT_TYPE_MUSIC;
    int32_t zoneId = 0;

    int32_t result = audioPolicyServer_->DeactivateAudioInterrupt(audioInterrupt, zoneId);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test RequestAudioFocus.
 * @tc.number: FOCUS_005
 * @tc.desc  : Test requesting audio focus.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_005_RequestAudioFocus, TestSize.Level2)
{
    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    int32_t clientId = 1;
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    audioInterrupt.contentType = ContentType::CONTENT_TYPE_MUSIC;

    int32_t result = audioPolicyServer_->RequestAudioFocus(clientId, audioInterrupt);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test AbandonAudioFocus.
 * @tc.number: FOCUS_006
 * @tc.desc  : Test abandoning audio focus.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_006_AbandonAudioFocus, TestSize.Level2)
{
    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    int32_t clientId = 1;
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    audioInterrupt.contentType = ContentType::CONTENT_TYPE_MUSIC;

    int32_t result = audioPolicyServer_->AbandonAudioFocus(clientId, audioInterrupt);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetStreamInFocus.
 * @tc.number: FOCUS_007
 * @tc.desc  : Test getting stream type in focus.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_007_GetStreamInFocus, TestSize.Level2)
{
    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    int32_t zoneId = 0;
    int32_t streamType = 0;

    int32_t result = audioPolicyServer_->GetStreamInFocus(zoneId, streamType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsStreamActive.
 * @tc.number: FOCUS_008
 * @tc.desc  : Test checking if stream is active.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_008_IsStreamActive, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    bool active = false;

    int32_t result = audioPolicyServer_->IsStreamActive(streamType, active);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test CreateRendererClient.
 * @tc.number: SESS_001
 * @tc.desc  : Test creating renderer client.
 */
HWTEST_F(AudioPolicyServerUnitTest, SESS_001_CreateRendererClient, TestSize.Level2)
{
    InitCoreService();

    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    uint32_t flag = 0;
    uint32_t sessionId = 1;
    std::string networkId = "";

    int32_t result = audioPolicyServer_->CreateRendererClient(streamDesc, flag, sessionId, networkId);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test CreateCapturerClient.
 * @tc.number: SESS_002
 * @tc.desc  : Test creating capturer client.
 */
HWTEST_F(AudioPolicyServerUnitTest, SESS_002_CreateCapturerClient, TestSize.Level2)
{
    InitCoreService();

    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    uint32_t flag = 0;
    uint32_t sessionId = 1;

    int32_t result = audioPolicyServer_->CreateCapturerClient(streamDesc, flag, sessionId);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test RegisterTracker.
 * @tc.number: SESS_003
 * @tc.desc  : Test registering tracker for stream changes.
 */
HWTEST_F(AudioPolicyServerUnitTest, SESS_003_RegisterTracker, TestSize.Level2)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();

    int32_t mode = static_cast<int32_t>(AudioMode::AUDIO_MODE_PLAYBACK);
    AudioStreamChangeInfo streamChangeInfo = {};
    sptr<IRemoteObject> object = nullptr;

    int32_t result = audioPolicyServer_->RegisterTracker(mode, streamChangeInfo, object);
    EXPECT_EQ(result, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test UpdateTracker.
 * @tc.number: SESS_004
 * @tc.desc  : Test updating tracker for stream changes.
 */
HWTEST_F(AudioPolicyServerUnitTest, SESS_004_UpdateTracker, TestSize.Level2)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();

    int32_t mode = static_cast<int32_t>(AudioMode::AUDIO_MODE_PLAYBACK);
    AudioStreamChangeInfo streamChangeInfo = {};

    int32_t result = audioPolicyServer_->UpdateTracker(mode, streamChangeInfo);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel with invalid stream type indirectly.
 * @tc.number: PERM_001_SetSystemVolumeLevel_InvalidStreamType
 * @tc.desc  : Test setting system volume with invalid stream type returns error.
 */
HWTEST_F(AudioPolicyServerUnitTest, PERM_001_SetSystemVolumeLevel_InvalidStreamType, TestSize.Level2)
{
    int32_t streamType = -1;
    int32_t volumeLevel = 5;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, volumeLevel, volumeFlag, uid);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel with invalid volume level indirectly.
 * @tc.number: PERM_002_SetSystemVolumeLevel_InvalidVolumeLevel
 * @tc.desc  : Test setting system volume with out-of-range volume returns error.
 */
HWTEST_F(AudioPolicyServerUnitTest, PERM_002_SetSystemVolumeLevel_InvalidVolumeLevel, TestSize.Level2)
{
    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = 100;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, volumeLevel, volumeFlag, uid);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel with negative volume.
 * @tc.number: PERM_003_SetSystemVolumeLevel_NegativeVolume
 * @tc.desc  : Test setting system volume with negative volume returns error.
 */
HWTEST_F(AudioPolicyServerUnitTest, PERM_003_SetSystemVolumeLevel_NegativeVolume, TestSize.Level2)
{
    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeLevel = -10;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, volumeLevel, volumeFlag, uid);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test SelectOutputDevice.
 * @tc.number: DEV_008
 * @tc.desc  : Test selecting output device for renderer.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_008_SelectOutputDevice, TestSize.Level2)
{
    InitCoreService();

    sptr<AudioRendererFilter> audioRendererFilter = new AudioRendererFilter();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;

    int32_t result = audioPolicyServer_->SelectOutputDevice(audioRendererFilter, audioDeviceDescriptors);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SelectInputDevice.
 * @tc.number: DEV_009
 * @tc.desc  : Test selecting input device for capturer.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_009_SelectInputDevice, TestSize.Level2)
{
    InitCoreService();

    sptr<AudioCapturerFilter> audioCapturerFilter = new AudioCapturerFilter();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;

    int32_t result = audioPolicyServer_->SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAppVolumeLevel.
 * @tc.number: VOL_016
 * @tc.desc  : Test setting app volume level.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_016_SetAppVolumeLevel, TestSize.Level2)
{
    InitCoreService();

    int32_t appUid = 1000;
    int32_t volumeLevel = 5;
    int32_t volumeFlag = 0;

    int32_t result = audioPolicyServer_->SetAppVolumeLevel(appUid, volumeLevel, volumeFlag);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetAppVolumeLevel.
 * @tc.number: VOL_017
 * @tc.desc  : Test getting app volume level.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_017_GetAppVolumeLevel, TestSize.Level2)
{
    InitCoreService();

    int32_t appUid = 1000;
    int32_t volumeLevel = 0;

    int32_t result = audioPolicyServer_->GetAppVolumeLevel(appUid, volumeLevel);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAppVolumeMuted.
 * @tc.number: VOL_018
 * @tc.desc  : Test setting app volume muted.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_018_SetAppVolumeMuted, TestSize.Level2)
{
    InitCoreService();

    int32_t appUid = 1000;
    bool muted = true;
    int32_t volumeFlag = 0;

    int32_t result = audioPolicyServer_->SetAppVolumeMuted(appUid, muted, volumeFlag);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsAppVolumeMute.
 * @tc.number: VOL_019
 * @tc.desc  : Test checking if app volume is muted.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_019_IsAppVolumeMute, TestSize.Level2)
{
    InitCoreService();

    int32_t appUid = 1000;
    bool owned = true;
    bool isMute = false;

    int32_t result = audioPolicyServer_->IsAppVolumeMute(appUid, owned, isMute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSelfAppVolumeLevel.
 * @tc.number: VOL_020
 * @tc.desc  : Test setting self app volume level.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_020_SetSelfAppVolumeLevel, TestSize.Level2)
{
    InitCoreService();

    int32_t volumeLevel = 5;
    int32_t volumeFlag = 0;

    int32_t result = audioPolicyServer_->SetSelfAppVolumeLevel(volumeLevel, volumeFlag);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetSelfAppVolumeLevel.
 * @tc.number: VOL_021
 * @tc.desc  : Test getting self app volume level.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_021_GetSelfAppVolumeLevel, TestSize.Level2)
{
    InitCoreService();

    int32_t volumeLevel = 0;

    int32_t result = audioPolicyServer_->GetSelfAppVolumeLevel(volumeLevel);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetSystemActiveVolumeType.
 * @tc.number: VOL_022
 * @tc.desc  : Test getting system active volume type.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_022_GetSystemActiveVolumeType, TestSize.Level2)
{
    InitCoreService();

    int32_t clientUid = 1000;
    int32_t streamType = 0;

    int32_t result = audioPolicyServer_->GetSystemActiveVolumeType(clientUid, streamType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetMaxAmplitude.
 * @tc.number: VOL_023
 * @tc.desc  : Test getting max amplitude for device.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_023_GetMaxAmplitude, TestSize.Level2)
{
    int32_t deviceId = 0;
    float ret = 0.0f;

    int32_t result = audioPolicyServer_->GetMaxAmplitude(deviceId, ret);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetMinStreamVolume.
 * @tc.number: VOL_024
 * @tc.desc  : Test getting minimum stream volume.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_024_GetMinStreamVolume, TestSize.Level2)
{
    float volume = 0.0f;

    int32_t result = audioPolicyServer_->GetMinStreamVolume(volume);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetMaxStreamVolume.
 * @tc.number: VOL_025
 * @tc.desc  : Test getting maximum stream volume.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_025_GetMaxStreamVolume, TestSize.Level2)
{
    float volume = 0.0f;

    int32_t result = audioPolicyServer_->GetMaxStreamVolume(volume);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsStreamActiveByStreamUsage.
 * @tc.number: FOCUS_009
 * @tc.desc  : Test checking if stream is active by usage.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_009_IsStreamActiveByStreamUsage, TestSize.Level2)
{
    InitCoreService();

    int32_t streamUsage = static_cast<int32_t>(StreamUsage::STREAM_USAGE_MEDIA);
    bool active = false;

    int32_t result = audioPolicyServer_->IsStreamActiveByStreamUsage(streamUsage, active);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetA2dpDeviceVolume.
 * @tc.number: VOL_026
 * @tc.desc  : Test setting A2DP device volume.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_026_SetA2dpDeviceVolume, TestSize.Level2)
{
    std::string macAddress = "00:11:22:33:44:55";
    int32_t volume = 5;
    bool updateUi = false;

    int32_t result = audioPolicyServer_->SetA2dpDeviceVolume(macAddress, volume, updateUi);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeDegree.
 * @tc.number: VOL_027
 * @tc.desc  : Test setting system volume degree.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_027_SetSystemVolumeDegree, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeDegree = 50;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    int32_t result = audioPolicyServer_->SetSystemVolumeDegree(streamType, volumeDegree, volumeFlag, uid);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetSystemVolumeDegree.
 * @tc.number: VOL_028
 * @tc.desc  : Test getting system volume degree.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_028_GetSystemVolumeDegree, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t uid = 0;
    int32_t volumeDegree = 0;

    int32_t result = audioPolicyServer_->GetSystemVolumeDegree(streamType, uid, volumeDegree);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetMinVolumeDegree.
 * @tc.number: VOL_029
 * @tc.desc  : Test getting minimum volume degree.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_029_GetMinVolumeDegree, TestSize.Level2)
{
    int32_t volumeType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t deviceType = -1;
    int32_t volumeDegree = 0;

    int32_t result = audioPolicyServer_->GetMinVolumeDegree(volumeType, deviceType, volumeDegree);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsMicrophoneMuteLegacy.
 * @tc.number: MIC_006
 * @tc.desc  : Test getting microphone mute status using legacy API.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_006_IsMicrophoneMuteLegacy, TestSize.Level2)
{
    InitCoreService();

    bool mute = false;

    int32_t result = audioPolicyServer_->IsMicrophoneMuteLegacy(mute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetMicrophoneMutePersistent.
 * @tc.number: MIC_007
 * @tc.desc  : Test setting microphone mute persistent state.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_007_SetMicrophoneMutePersistent, TestSize.Level2)
{
    InitCoreService();

    bool isMute = true;
    int32_t type = 0;

    int32_t result = audioPolicyServer_->SetMicrophoneMutePersistent(isMute, type);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetPersistentMicMuteState.
 * @tc.number: MIC_008
 * @tc.desc  : Test getting persistent microphone mute state.
 */
HWTEST_F(AudioPolicyServerUnitTest, MIC_008_GetPersistentMicMuteState, TestSize.Level2)
{
    InitCoreService();

    bool mute = false;

    int32_t result = audioPolicyServer_->GetPersistentMicMuteState(mute);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAppRingMuted.
 * @tc.number: VOL_030
 * @tc.desc  : Test setting app ring muted.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_030_SetAppRingMuted, TestSize.Level2)
{
    InitCoreService();

    int32_t appUid = 1000;
    bool muted = true;

    int32_t result = audioPolicyServer_->SetAppRingMuted(appUid, muted);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test RestoreOutputDevice.
 * @tc.number: DEV_010
 * @tc.desc  : Test restoring output device.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_010_RestoreOutputDevice, TestSize.Level2)
{
    InitCoreService();

    sptr<AudioRendererFilter> audioRendererFilter = new AudioRendererFilter();

    int32_t result = audioPolicyServer_->RestoreOutputDevice(audioRendererFilter);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetSelectedDeviceInfo.
 * @tc.number: DEV_011
 * @tc.desc  : Test getting selected device info.
 */
HWTEST_F(AudioPolicyServerUnitTest, DEV_011_GetSelectedDeviceInfo, TestSize.Level2)
{
    int32_t uid = 1000;
    int32_t pid = 1000;
    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    std::string info = "";

    int32_t result = audioPolicyServer_->GetSelectedDeviceInfo(uid, pid, streamType, info);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAudioScene with invalid scene.
 * @tc.number: SCENE_008
 * @tc.desc  : Test setting audio scene with invalid value.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_008_SetAudioScene_Invalid, TestSize.Level2)
{
    InitCoreService();

    int32_t audioScene = -1;

    int32_t result = audioPolicyServer_->SetAudioScene(audioScene);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test GetAudioFocusInfoList.
 * @tc.number: FOCUS_010
 * @tc.desc  : Test getting audio focus info list.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_010_GetAudioFocusInfoList, TestSize.Level2)
{
    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    std::vector<std::map<AudioInterrupt, int32_t>> focusInfoList;
    int32_t zoneId = 0;

    int32_t result = audioPolicyServer_->GetAudioFocusInfoList(focusInfoList, zoneId);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetAudioManagerInterruptCallback.
 * @tc.number: FOCUS_011
 * @tc.desc  : Test setting audio manager interrupt callback.
 */
HWTEST_F(AudioPolicyServerUnitTest, FOCUS_011_SetAudioManagerInterruptCallback, TestSize.Level2)
{
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    int32_t clientId = 1;
    sptr<IRemoteObject> object = nullptr;

    int32_t result = audioPolicyServer_->SetAudioManagerInterruptCallback(clientId, object);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test GetStreamMute verifies mute state.
 * @tc.number: MUTE_008_GetStreamMute_VerifyState
 * @tc.desc  : Test getting stream mute and verify actual mute state.
 */
HWTEST_F(AudioPolicyServerUnitTest, MUTE_008_GetStreamMute_VerifyState, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    bool mute = false;

    // Get initial mute state
    int32_t result = audioPolicyServer_->GetStreamMute(streamType, mute);
    EXPECT_EQ(result, SUCCESS);

    // Set mute to true
    result = audioPolicyServer_->SetStreamMute(streamType, true, 0);
    EXPECT_EQ(result, SUCCESS);

    // Verify mute state changed
    result = audioPolicyServer_->GetStreamMute(streamType, mute);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_TRUE(mute);

    // Set mute to false
    result = audioPolicyServer_->SetStreamMute(streamType, false, 0);
    EXPECT_EQ(result, SUCCESS);

    // Verify mute state changed back
    result = audioPolicyServer_->GetStreamMute(streamType, mute);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_FALSE(mute);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel at boundary values.
 * @tc.number: VOL_031_SetSystemVolumeLevel_BoundaryValues
 * @tc.desc  : Test setting volume at minimum (0) and maximum values.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_031_SetSystemVolumeLevel_BoundaryValues, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    // Test minimum volume (0)
    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, 0, volumeFlag, uid);
    EXPECT_EQ(result, SUCCESS);

    int32_t retrievedVolume = 0;
    result = audioPolicyServer_->GetSystemVolumeLevel(streamType, uid, retrievedVolume);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(retrievedVolume, 0);

    // Test maximum volume level (get max first)
    int32_t maxVolume = 0;
    result = audioPolicyServer_->GetMaxVolumeLevel(streamType, maxVolume, -1);
    EXPECT_EQ(result, SUCCESS);

    result = audioPolicyServer_->SetSystemVolumeLevel(streamType, maxVolume, volumeFlag, uid);
    EXPECT_EQ(result, SUCCESS);

    result = audioPolicyServer_->GetSystemVolumeLevel(streamType, uid, retrievedVolume);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(retrievedVolume, maxVolume);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel just above max.
 * @tc.number: VOL_032_SetSystemVolumeLevel_AboveMax
 * @tc.desc  : Test setting volume just above maximum returns error.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_032_SetSystemVolumeLevel_AboveMax, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    // Get max volume
    int32_t maxVolume = 0;
    int32_t result = audioPolicyServer_->GetMaxVolumeLevel(streamType, maxVolume, -1);
    EXPECT_EQ(result, SUCCESS);

    // Try to set max + 1
    result = audioPolicyServer_->SetSystemVolumeLevel(streamType, maxVolume + 1, volumeFlag, uid);
    EXPECT_NE(result, SUCCESS);
}

/**
 * @tc.name  : Test SetSystemVolumeLevel for all stream types.
 * @tc.number: VOL_033_SetSystemVolumeLevel_AllStreamTypes
 * @tc.desc  : Test setting volume for all standard stream types.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_033_SetSystemVolumeLevel_AllStreamTypes, TestSize.Level2)
{
    InitCoreService();

    std::vector<AudioStreamType> streamTypes = {
        AudioStreamType::STREAM_MUSIC,
        AudioStreamType::STREAM_RING,
        AudioStreamType::STREAM_VOICE_CALL,
        AudioStreamType::STREAM_ALARM,
        AudioStreamType::STREAM_NOTIFICATION,
        AudioStreamType::STREAM_SYSTEM,
        AudioStreamType::STREAM_BLUETOOTH_SCO
    };

    int32_t volumeLevel = 5;
    int32_t volumeFlag = 0;
    int32_t uid = 0;

    for (auto streamType : streamTypes) {
        int32_t result = audioPolicyServer_->SetSystemVolumeLevel(
            static_cast<int32_t>(streamType), volumeLevel, volumeFlag, uid);
        EXPECT_EQ(result, SUCCESS);

        // Verify the volume was set
        int32_t retrievedVolume = 0;
        result = audioPolicyServer_->GetSystemVolumeLevel(
            static_cast<int32_t>(streamType), uid, retrievedVolume);
        EXPECT_EQ(result, SUCCESS);
    }
}

/**
 * @tc.name  : Test AdjustVolumeByStep at minimum volume.
 * @tc.number: VOL_034_AdjustVolumeByStep_AtMinimum
 * @tc.desc  : Test adjusting volume down from minimum.
 */
HWTEST_F(AudioPolicyServerUnitTest, VOL_034_AdjustVolumeByStep_AtMinimum, TestSize.Level2)
{
    InitCoreService();

    int32_t streamType = static_cast<int32_t>(AudioStreamType::STREAM_MUSIC);

    // Set to minimum
    int32_t result = audioPolicyServer_->SetSystemVolumeLevel(streamType, 0, 0, 0);
    EXPECT_EQ(result, SUCCESS);

    // Try to decrease further
    result = audioPolicyServer_->AdjustSystemVolumeByStep(streamType, -1);
    EXPECT_EQ(result, SUCCESS);

    // Verify still at minimum
    int32_t volumeLevel = 0;
    result = audioPolicyServer_->GetSystemVolumeLevel(streamType, 0, volumeLevel);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(volumeLevel, 0);
}

/**
 * @tc.name  : Test SetAudioScene with all valid scenes.
 * @tc.number: SCENE_009_SetAudioScene_AllValidScenes
 * @tc.desc  : Test setting all valid audio scenes.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_009_SetAudioScene_AllValidScenes, TestSize.Level2)
{
    InitCoreService();

    std::vector<AudioScene> scenes = {
        AUDIO_SCENE_DEFAULT,
        AUDIO_SCENE_PHONE_CALL,
        AUDIO_SCENE_RINGING
    };

    for (auto scene : scenes) {
        int32_t result = audioPolicyServer_->SetAudioScene(static_cast<int32_t>(scene));
        EXPECT_EQ(result, SUCCESS);

        // Verify scene was set
        int32_t retrievedScene = 0;
        result = audioPolicyServer_->GetAudioScene(retrievedScene);
        EXPECT_EQ(result, SUCCESS);
        EXPECT_EQ(retrievedScene, static_cast<int32_t>(scene));
    }
}

/**
 * @tc.name  : Test SetRingerMode with all valid modes.
 * @tc.number: SCENE_010_SetRingerMode_AllValidModes
 * @tc.desc  : Test setting all valid ringer modes.
 */
HWTEST_F(AudioPolicyServerUnitTest, SCENE_010_SetRingerMode_AllValidModes, TestSize.Level2)
{
    InitCoreService();

    std::vector<AudioRingerMode> modes = {
        AudioRingerMode::RINGER_MODE_NORMAL,
        AudioRingerMode::RINGER_MODE_SILENT,
        AudioRingerMode::RINGER_MODE_VIBRATE
    };

    for (auto mode : modes) {
        int32_t result = audioPolicyServer_->SetRingerMode(static_cast<int32_t>(mode));
        EXPECT_EQ(result, SUCCESS);

        // Verify ringer mode was set
        int32_t retrievedMode = 0;
        result = audioPolicyServer_->GetRingerMode(retrievedMode);
        EXPECT_EQ(result, SUCCESS);
        EXPECT_EQ(retrievedMode, static_cast<int32_t>(mode));
    }
}

} // AudioStandard
} // OHOS
