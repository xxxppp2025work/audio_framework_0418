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
#include <thread>
#include <atomic>
#include <vector>

#include "audio_debug_manager.h"
#include "audio_debug_info.h"
#include "audio_debug_callback.h"
#include "audio_errors.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int32_t TEST_SAMPLING_RATE = 48000;
constexpr int32_t TEST_BUFFER_SIZE = 4096;
}
class MockAudioCapturerDebugCallback : public AudioCapturerDebugCallback {
public:
    explicit MockAudioCapturerDebugCallback(int32_t retCode) : retCode_(retCode) {}
    int32_t GetCapturerDebugInfo(AudioCapturerDebugInfo &debugInfo) override
    {
        if (retCode_ == SUCCESS) {
            debugInfo.sessionId = 1;
            debugInfo.samplingRate = TEST_SAMPLING_RATE;
            debugInfo.channels = AudioChannel::STEREO;
            debugInfo.format = AudioSampleFormat::SAMPLE_S16LE;
            debugInfo.encoding = AudioEncodingType::ENCODING_PCM;
            debugInfo.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;
            debugInfo.sourceType = SOURCE_TYPE_MIC;
            debugInfo.capturerFlag = 0;
            debugInfo.bufferSize = static_cast<uint64_t>(TEST_BUFFER_SIZE);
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key1 = manager_->GenerateDebugKey();
    uint32_t key2 = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    uint32_t key = manager_->GenerateDebugKey();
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
    info.channelLayout = AudioChannelLayout::CH_LAYOUT_7POINT1;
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
/**
 * @tc.name  : AudioCapturerDebugUnitTest_016
 * @tc.number: AudioCapturerDebugUnitTest_016
 * @tc.desc  : Verify PrintAppAudioDebugInfo with registered capturer.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_016, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    manager_->RegisterAudioCapturer(key, callback);

    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioCapturer(key);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_017
 * @tc.number: AudioCapturerDebugUnitTest_017
 * @tc.desc  : Verify PrintAppAudioDebugInfo with error callback returns partial failure.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_017, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioCapturer(key, callback);

    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    EXPECT_NE(ret, SUCCESS);

    manager_->UnregisterAudioCapturer(key);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_018
 * @tc.number: AudioCapturerDebugUnitTest_018
 * @tc.desc  : Verify PrintAllAudioCapturersDebugInfo with mixed success/failure callbacks.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_018, TestSize.Level2)
{
    uint32_t key1 = 7101;
    uint32_t key2 = 7102;
    auto callback1 = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioCapturerDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioCapturer(key1, callback1);
    manager_->RegisterAudioCapturer(key2, callback2);

    int32_t ret = manager_->PrintAllAudioCapturersDebugInfo(-1);
    EXPECT_NE(ret, SUCCESS);

    manager_->UnregisterAudioCapturer(key1);
    manager_->UnregisterAudioCapturer(key2);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_019
 * @tc.number: AudioCapturerDebugUnitTest_019
 * @tc.desc  : Verify PrintAudioCapturerDebugInfo with valid fd (fd=1).
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_019, TestSize.Level2)
{
    uint32_t key = 7200;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    manager_->RegisterAudioCapturer(key, callback);

    int32_t ret = manager_->PrintAudioCapturerDebugInfo(key, 1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioCapturer(key);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_020
 * @tc.number: AudioCapturerDebugUnitTest_020
 * @tc.desc  : Verify PrintAllAudioCapturersDebugInfo with valid fd (fd=1).
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_020, TestSize.Level2)
{
    uint32_t key = 7300;
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    manager_->RegisterAudioCapturer(key, callback);

    int32_t ret = manager_->PrintAllAudioCapturersDebugInfo(1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioCapturer(key);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_021
 * @tc.number: AudioCapturerDebugUnitTest_021
 * @tc.desc  : Verify register capturer with key=0 and valid callback fails.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_021, TestSize.Level2)
{
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    int32_t ret = manager_->RegisterAudioCapturer(0, callback);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_022
 * @tc.number: AudioCapturerDebugUnitTest_022
 * @tc.desc  : Verify double register with same key replaces callback.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_022, TestSize.Level2)
{
    uint32_t key = 7401;
    auto callback1 = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);

    int32_t ret = manager_->RegisterAudioCapturer(key, callback1);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->RegisterAudioCapturer(key, callback2);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->UnregisterAudioCapturer(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_023
 * @tc.number: AudioCapturerDebugUnitTest_023
 * @tc.desc  : Verify PrintAllAudioCapturersDebugInfo with large number of capturers.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_023, TestSize.Level2)
{
    std::vector<uint32_t> keys;
    for (int i = 0; i < 20; i++) {
        uint32_t key = manager_->GenerateDebugKey();
        auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
        manager_->RegisterAudioCapturer(key, callback);
        keys.push_back(key);
    }

    int32_t ret = manager_->PrintAllAudioCapturersDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    for (auto key : keys) {
        manager_->UnregisterAudioCapturer(key);
    }
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_024
 * @tc.number: AudioCapturerDebugUnitTest_024
 * @tc.desc  : Verify AudioCapturerDebugCallback default destructor is virtual.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_024, TestSize.Level2)
{
    auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
    AudioCapturerDebugCallback *basePtr = callback.get();
    EXPECT_NE(basePtr, nullptr);
    basePtr->~AudioCapturerDebugCallback();
}

/**
 * @tc.name  : AudioCapturerDebugUnitTest_025
 * @tc.number: AudioCapturerDebugUnitTest_025
 * @tc.desc  : Verify concurrent register/unregister with PrintAppAudioDebugInfo.
 */
HWTEST_F(AudioCapturerDebugUnitTest, AudioCapturerDebugUnitTest_025, TestSize.Level2)
{
    const int threadCount = 3;
    std::vector<std::thread> threads;
    std::atomic<int32_t> successCount{0};

    for (int t = 0; t < threadCount; t++) {
        threads.emplace_back([this, t, &successCount]() {
            uint32_t key = manager_->GenerateDebugKey();
            auto callback = std::make_shared<MockAudioCapturerDebugCallback>(SUCCESS);
            int32_t ret = manager_->RegisterAudioCapturer(key, callback);
            if (ret == SUCCESS) {
                successCount++;
            }
            manager_->PrintAppAudioDebugInfo(-1);
            manager_->UnregisterAudioCapturer(key);
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_EQ(successCount.load(), threadCount);
}
} // namespace AudioStandard
} // namespace OHOS
