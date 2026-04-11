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

#include "gtest/gtest.h"

#include "audio_debug_manager.h"
#include "audio_debug_info.h"
#include "audio_debug_callback.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

class MockAudioCapturerDebugCallback : public AudioCapturerDebugCallback {
public:
    explicit MockAudioCapturerDebugCallback(int32_t retCode) : retCode_(retCode) {}
    int32_t GetCapturerDebugInfo(AudioCapturerDebugInfo &debugInfo) override
    {
        if (retCode_ == SUCCESS) {
            debugInfo.sessionId = 1;
            debugInfo.samplingRate = 48000;
            debugInfo.channels = AudioChannel::STEREO;
            debugInfo.format = AudioSampleFormat::SAMPLE_S16LE;
            debugInfo.encoding = AudioEncodingType::ENCODING_PCM;
            debugInfo.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;
            debugInfo.sourceType = SOURCE_TYPE_MIC;
            debugInfo.capturerFlag = 0;
            debugInfo.bufferSize = 4096;
            debugInfo.overflowCount = 0;
            debugInfo.muteWhenInterrupted = false;
            debugInfo.pipeRole = PIPE_ROLE_INPUT;
        }
        return retCode_;
    }

private:
    int32_t retCode_;
};

class AudioCapturerDebugUnitTest : public testing::Test {
public:
    void SetUp() override
    {
        manager_ = &AudioDebugManager::GetInstance();
    }
    void TearDown() override {}
    AudioDebugManager *manager_ = nullptr;
};

/**
 * @tc.name  : AudioCapturerDebugUnitTest_001
 * @tc.number: AudioCapturerDebugUnitTest_001
 * @tc.desc  : Verify invalid key (0) for capturer is rejected.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_001, TestSize.Level1)
{
    EXPECT_NE(manager_->RegisterAudioCapturer(0, nullptr), SUCCESS);
    EXPECT_NE(manager_->UnregisterAudioCapturer(0), SUCCESS);
    EXPECT_NE(manager_->PrintAudioCapturerDebugInfo(0, -1), SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_002
 * @tc.number: AudioCapturerDebugUnitTest_002
 * @tc.desc  : Verify empty capturer set can be traversed safely.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_002, TestSize.Level1)
{
    EXPECT_EQ(manager_->PrintAllAudioCapturersDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_003
 * @tc.number: AudioCapturerDebugUnitTest_003
 * @tc.desc  : Verify register and unregister capturer with valid callback.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_003, TestSize.Level1)
{
    uintptr_t key = 1001;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    ASSERT_NE(callback, nullptr);

    int32_t ret = manager_->RegisterAudioCapturer(key, callback);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->UnregisterAudioCapturer(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_004
 * @tc.number: AudioCapturerDebugUnitTest_004
 * @tc.desc  : Verify register capturer with nullptr callback fails.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_004, TestSize.Level1)
{
    uintptr_t key = 1002;
    int32_t ret = manager_->RegisterAudioCapturer(key, nullptr);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_005
 * @tc.number: AudioCapturerDebugUnitTest_005
 * @tc.desc  : Verify unregister non-existent capturer fails.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_005, TestSize.Level1)
{
    uintptr_t key = 9999;
    int32_t ret = manager_->UnregisterAudioCapturer(key);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_006
 * @tc.number: AudioCapturerDebugUnitTest_006
 * @tc.desc  : Verify PrintAudioCapturerDebugInfo with registered key.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_006, TestSize.Level1)
{
    uintptr_t key = 1003;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    manager_->RegisterAudioCapturer(key, callback);

    int32_t ret = manager_->PrintAudioCapturerDebugInfo(key, -1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioCapturer(key);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_007
 * @tc.number: AudioCapturerDebugUnitTest_007
 * @tc.desc  : Verify PrintAudioCapturerDebugInfo with unregistered key fails.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_007, TestSize.Level1)
{
    uintptr_t key = 1004;
    int32_t ret = manager_->PrintAudioCapturerDebugInfo(key, -1);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_008
 * @tc.number: AudioCapturerDebugUnitTest_008
 * @tc.desc  : Verify PrintAllAudioCapturersDebugInfo with registered capturers.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_008, TestSize.Level1)
{
    uintptr_t key1 = 2001;
    uintptr_t key2 = 2002;
    auto callback1 = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);

    manager_->RegisterAudioCapturer(key1, callback1);
    manager_->RegisterAudioCapturer(key2, callback2);

    int32_t ret = manager_->PrintAllAudioCapturersDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioCapturer(key1);
    manager_->UnregisterAudioCapturer(key2);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_009
 * @tc.number: AudioCapturerDebugUnitTest_009
 * @tc.desc  : Verify capturer debug callback returns error gracefully.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_009, TestSize.Level1)
{
    uintptr_t key = 1005;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioCapturer(key, callback);

    (void)manager_->PrintAudioCapturerDebugInfo(key, -1);
    manager_->UnregisterAudioCapturer(key);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_010
 * @tc.number: AudioCapturerDebugUnitTest_010
 * @tc.desc  : Verify AudioCapturerDebugInfo default values.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_010, TestSize.Level1)
{
    AudioCapturerDebugInfo info;
    EXPECT_EQ(info.sessionId, 0u);
    EXPECT_EQ(info.samplingRate, 0);
    EXPECT_EQ(info.channels, AudioChannel::CHANNEL_UNKNOW);
    EXPECT_EQ(info.format, AudioSampleFormat::INVALID_WIDTH);
    EXPECT_EQ(info.encoding, AudioEncodingType::ENCODING_PCM);
    EXPECT_EQ(info.bufferSize, 0u);
    EXPECT_EQ(info.overflowCount, 0u);
    EXPECT_EQ(info.muteWhenInterrupted, false);
    EXPECT_EQ(info.pipeRole, PIPE_ROLE_INPUT);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_011
 * @tc.number: AudioCapturerDebugUnitTest_011
 * @tc.desc  : Verify multiple register/unregister cycles.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_011, TestSize.Level2)
{
    uintptr_t key = 3000;
    for (int i = 0; i < 10; i++) {
        auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
        int32_t ret = manager_->RegisterAudioCapturer(key, callback);
        EXPECT_EQ(ret, SUCCESS);

        ret = manager_->PrintAudioCapturerDebugInfo(key, -1);
        EXPECT_EQ(ret, SUCCESS);

        ret = manager_->UnregisterAudioCapturer(key);
        EXPECT_EQ(ret, SUCCESS);
    }
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_012
 * @tc.number: AudioCapturerDebugUnitTest_012
 * @tc.desc  : Verify double unregister fails.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_012, TestSize.Level2)
{
    uintptr_t key = 4000;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    manager_->RegisterAudioCapturer(key, callback);
    manager_->UnregisterAudioCapturer(key);

    int32_t ret = manager_->UnregisterAudioCapturer(key);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_013
 * @tc.number: AudioCapturerDebugUnitTest_013
 * @tc.desc  : Verify PrintAllAudioCapturersDebugInfo after unregister all.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_013, TestSize.Level2)
{
    uintptr_t key = 5000;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    manager_->RegisterAudioCapturer(key, callback);
    manager_->UnregisterAudioCapturer(key);

    EXPECT_EQ(manager_->PrintAllAudioCapturersDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_014
 * @tc.number: AudioCapturerDebugUnitTest_014
 * @tc.desc  : Verify PrintAudioCapturerDebugInfo with different fd values.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_014, TestSize.Level2)
{
    uintptr_t key = 6000;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    manager_->RegisterAudioCapturer(key, callback);

    EXPECT_EQ(manager_->PrintAudioCapturerDebugInfo(key, -1), SUCCESS);
    EXPECT_EQ(manager_->PrintAudioCapturerDebugInfo(key, -2), SUCCESS);
    EXPECT_EQ(manager_->PrintAudioCapturerDebugInfo(key, 1), SUCCESS);

    manager_->UnregisterAudioCapturer(key);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_015
 * @tc.number: AudioCapturerDebugUnitTest_015
 * @tc.desc  : Verify AudioCapturerDebugInfo field assignments.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_015, TestSize.Level2)
{
    AudioCapturerDebugInfo info;
    info.sessionId = 42;
    info.samplingRate = 96000;
    info.channels = AudioChannel::CHANNEL_8;
    info.format = AudioSampleFormat::SAMPLE_S32LE;
    info.encoding = AudioEncodingType::ENCODING_PCM;
    info.channelLayout = AudioChannelLayout::CH_LAYOUT_8;
    info.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    info.capturerFlag = 1;
    info.bufferSize = 8192;
    info.overflowCount = 5;
    info.muteWhenInterrupted = true;
    info.pipeRole = PIPE_ROLE_INPUT;

    EXPECT_EQ(info.sessionId, 42u);
    EXPECT_EQ(info.samplingRate, 96000);
    EXPECT_EQ(info.channels, AudioChannel::CHANNEL_8);
    EXPECT_EQ(info.bufferSize, 8192u);
    EXPECT_EQ(info.overflowCount, 5u);
    EXPECT_EQ(info.muteWhenInterrupted, true);
}
} // namespace AudioStandard
} // namespace OHOS
