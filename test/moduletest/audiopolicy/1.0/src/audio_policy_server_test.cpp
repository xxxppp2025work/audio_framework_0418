/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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

#include "audio_errors.h"
#include "audio_unit_test.h"
#include "audio_system_manager.h"

using namespace std;
using namespace OHOS::AudioStandard;
using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
namespace V1_0 {

/**
 * @tc.name: SetSingleStreamVolume_001
 * @tc.desc: Test setting single stream volume for MUSIC stream type
 * @tc.type: FUNC
 */
HWTEST_F(AudioPolicySetVolumeTest, SetSingleStreamVolume_001, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();

    AudioVolumeType volumeType = AudioVolumeType::STREAM_MUSIC;
    int32_t volumeLevel = 5;

    // Set volume and verify it succeeds
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));

    // Get volume and verify it matches the set value
    float getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, volumeLevel);

    MockNative::Resume();
}

/**
 * @tc.name: SetSingleStreamVolume_002
 * @tc.desc: Test setting single stream volume for RING stream type with different volume levels
 * @tc.type: FUNC
 */
HWTEST_F(AudioPolicySetVolumeTest, SetSingleStreamVolume_002, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();

    AudioVolumeType volumeType = AudioVolumeType::STREAM_RING;
    int32_t volumeLevel = 8;

    // Set ringtone volume
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));

    // Verify volume is set correctly
    float getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, volumeLevel);

    // Set volume to 0 (should update ringer mode)
    int32_t zeroVolume = 0;
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, zeroVolume));

    getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, zeroVolume);

    MockNative::Resume();
}

/**
 * @tc.name: SetSingleStreamVolume_003
 * @tc.desc: Test setting single stream volume with boundary values
 * @tc.type: FUNC
 */
HWTEST_F(AudioPolicySetVolumeTest, SetSingleStreamVolume_003, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();

    AudioVolumeType volumeType = AudioVolumeType::STREAM_MUSIC;

    // Test minimum volume (0)
    int32_t minVolume = 0;
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, minVolume));
    float getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, minVolume);

    // Test maximum volume (15)
    int32_t maxVolume = 15;
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, maxVolume));
    getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, maxVolume);

    // Test mid volume (7)
    int32_t midVolume = 7;
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, midVolume));
    getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, midVolume);

    MockNative::Resume();
}

/**
 * @tc.name: SetSingleStreamVolume_004
 * @tc.desc: Test setting single stream volume for different stream types
 * @tc.type: FUNC
 */
HWTEST_P(AudioPolicySetVolumeTest, SetSingleStreamVolume_004, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();
    PolicyParam params = GetParam();

    AudioVolumeType volumeType = static_cast<AudioVolumeType>(params.streamType);
    int32_t volumeLevel = params.volume;

    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));
    float getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, volumeLevel);

    MockNative::Resume();
}

INSTANTIATE_TEST_SUITE_P(
    SetSingleStreamVolume_004,
    AudioPolicySetVolumeTest,
    ValuesIn(VOLUME_PARAMS));

/**
 * @tc.name: SetSingleStreamVolume_005
 * @tc.desc: Test setting single stream volume and mute interaction
 * @tc.type: FUNC
 */
HWTEST_F(AudioPolicySetVolumeTest, SetSingleStreamVolume_005, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();

    AudioVolumeType volumeType = AudioVolumeType::STREAM_MUSIC;

    // Set volume to a non-zero value
    int32_t volumeLevel = 8;
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));

    // Set mute to true
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetMute(volumeType, true));
    bool isMuted = false;
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::IsStreamMute(volumeType, isMuted));
    EXPECT_TRUE(isMuted);

    // Set volume again (should unmute)
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));
    isMuted = false;
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->IsStreamMute(volumeType, isMuted));
    EXPECT_FALSE(isMuted);

    MockNative::Resume();
}

/**
 * @tc.name: SetSingleStreamVolume_006
 * @tc.desc: Test setting single stream volume multiple times
 * @tc.type: FUNC
 */
HWTEST_F(AudioPolicySetVolumeTest, SetSingleStreamVolume_006, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();

    AudioVolumeType volumeType = AudioVolumeType::STREAM_MUSIC;

    // Set volume multiple times with different values
    std::vector<int32_t> volumeLevels = {3, 6, 9, 12, 5, 0, 10};

    for (int32_t volumeLevel : volumeLevels) {
        EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));
        float getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
        EXPECT_FLOAT_EQ(getVolume, volumeLevel);
    }

    MockNative::Resume();
}

/**
 * @tc.name: SetSingleStreamVolume_007
 * @tc.desc: Test setting single stream volume for VOICE_CALL stream type
 * @tc.type: FUNC
 */
HWTEST_F(AudioPolicySetVolumeTest, SetSingleStreamVolume_007, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();

    AudioVolumeType volumeType = AudioVolumeType::STREAM_VOICE_CALL;
    int32_t volumeLevel = 5;

    // Set voice call volume
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));

    // Verify volume is set correctly
    float getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, volumeLevel);

    MockNative::Resume();
}

/**
 * @tc.name: SetSingleStreamVolume_008
 * @tc.desc: Test setting single stream volume for VOICE_RING stream type
 * @tc.type: FUNC
 */
HWTEST_F(AudioPolicySetVolumeTest, SetSingleStreamVolume_008, TestSize.Level1)
{
    MockNative::GenerateNativeTokenID("multimodalinput");
    MockNative::Mock();

    AudioVolumeType volumeType = AudioVolumeType::STREAM_VOICE_RING;
    int32_t volumeLevel = 10;

    // Set voice ring volume
    EXPECT_EQ(AUDIO_OK, AudioSystemManager::GetInstance()->SetVolume(volumeType, volumeLevel));

    // Verify volume is set correctly
    float getVolume = AudioSystemManager::GetInstance()->GetVolume(volumeType);
    EXPECT_FLOAT_EQ(getVolume, volumeLevel);

    MockNative::Resume();
}

} // namespace V1_0
} // namespace AudioStandard
} // namespace OHOS
