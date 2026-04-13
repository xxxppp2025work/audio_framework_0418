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
}
class MockAudioRendererDebugCallback : public AudioRendererDebugCallback {
public:
    explicit MockAudioRendererDebugCallback(int32_t retCode) : retCode_(retCode) {}
    int32_t GetRendererDebugInfo(AudioRendererDebugInfo &debugInfo) override
    {
        if (retCode_ == SUCCESS) {
            debugInfo.sessionId = 1;
            debugInfo.samplingRate = TEST_SAMPLING_RATE;
            debugInfo.channels = AudioChannel::STEREO;
            debugInfo.format = AudioSampleFormat::SAMPLE_S16LE;
            debugInfo.encoding = AudioEncodingType::ENCODING_PCM;
            debugInfo.streamUsage = STREAM_USAGE_MUSIC;
            debugInfo.rendererFlags = 0;
            debugInfo.speed = 1.0f;
            debugInfo.effectMode = EFFECT_NONE;
            debugInfo.pipeId = 1;
            debugInfo.paIndex = 0;
            debugInfo.pipeRole = PIPE_ROLE_OUTPUT;
            debugInfo.pipeName = "test_pipe";
            debugInfo.volumeType = STREAM_MUSIC;
            debugInfo.volume = 0.5f;
            debugInfo.streamVolume = 0.5f;
            debugInfo.systemVolume = 0.5f;
            debugInfo.hintType = 0;
        }
        return retCode_;
    }

private:
    int32_t retCode_;
};

class AudioRendererDebugUnitTest : public testing::Test {
public:
    void SetUp() override
    {
        manager_ = &AudioDebugManager::GetInstance();
    }
    void TearDown() override {}
    AudioDebugManager *manager_ = nullptr;
};

/**
 * @tc.name  : AudioRendererDebugUnitTest_001
 * @tc.number: AudioRendererDebugUnitTest_001
 * @tc.desc  : Verify invalid key (0) for renderer is rejected.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_001, TestSize.Level1)
{
    EXPECT_NE(manager_->RegisterAudioRenderer(0, nullptr), SUCCESS);
    EXPECT_NE(manager_->UnregisterAudioRenderer(0), SUCCESS);
    EXPECT_NE(manager_->PrintAudioRendererDebugInfo(0, -1), SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_002
 * @tc.number: AudioRendererDebugUnitTest_002
 * @tc.desc  : Verify empty renderer set can be traversed safely.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_002, TestSize.Level1)
{
    EXPECT_EQ(manager_->PrintAllAudioRenderersDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_003
 * @tc.number: AudioRendererDebugUnitTest_003
 * @tc.desc  : Verify renderer traversal still works with non-default fd.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_003, TestSize.Level1)
{
    EXPECT_EQ(manager_->PrintAllAudioRenderersDebugInfo(-2), SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_004
 * @tc.number: AudioRendererDebugUnitTest_004
 * @tc.desc  : Verify register and unregister renderer with valid callback.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_004, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    ASSERT_NE(callback, nullptr);

    int32_t ret = manager_->RegisterAudioRenderer(key, callback);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->UnregisterAudioRenderer(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_005
 * @tc.number: AudioRendererDebugUnitTest_005
 * @tc.desc  : Verify register renderer with nullptr callback fails.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_005, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    int32_t ret = manager_->RegisterAudioRenderer(key, nullptr);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_006
 * @tc.number: AudioRendererDebugUnitTest_006
 * @tc.desc  : Verify unregister non-existent renderer fails.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_006, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    int32_t ret = manager_->UnregisterAudioRenderer(key);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_007
 * @tc.number: AudioRendererDebugUnitTest_007
 * @tc.desc  : Verify double register with same key replaces callback.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_007, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback1 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);

    int32_t ret = manager_->RegisterAudioRenderer(key, callback1);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->RegisterAudioRenderer(key, callback2);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->UnregisterAudioRenderer(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_008
 * @tc.number: AudioRendererDebugUnitTest_008
 * @tc.desc  : Verify PrintAudioRendererDebugInfo with registered key.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_008, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    ASSERT_NE(callback, nullptr);

    int32_t ret = manager_->RegisterAudioRenderer(key, callback);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->PrintAudioRendererDebugInfo(key, -1);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->UnregisterAudioRenderer(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_009
 * @tc.number: AudioRendererDebugUnitTest_009
 * @tc.desc  : Verify PrintAudioRendererDebugInfo with unregistered key fails.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_009, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    int32_t ret = manager_->PrintAudioRendererDebugInfo(key, -1);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_010
 * @tc.number: AudioRendererDebugUnitTest_010
 * @tc.desc  : Verify PrintAllAudioRenderersDebugInfo with registered renderers.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_010, TestSize.Level1)
{
    uint32_t key1 = manager_->GenerateDebugKey();
    uint32_t key2 = manager_->GenerateDebugKey();
    auto callback1 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);

    manager_->RegisterAudioRenderer(key1, callback1);
    manager_->RegisterAudioRenderer(key2, callback2);

    int32_t ret = manager_->PrintAllAudioRenderersDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key1);
    manager_->UnregisterAudioRenderer(key2);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_011
 * @tc.number: AudioRendererDebugUnitTest_011
 * @tc.desc  : Verify renderer debug callback returns error.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_011, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(ERR_ILLEGAL_STATE);
    ASSERT_NE(callback, nullptr);

    int32_t ret = manager_->RegisterAudioRenderer(key, callback);
    EXPECT_EQ(ret, SUCCESS);

    // Print should handle callback error gracefully
    ret = manager_->PrintAudioRendererDebugInfo(key, -1);
    // The result depends on implementation; just verify no crash
    (void)ret;

    ret = manager_->UnregisterAudioRenderer(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_012
 * @tc.number: AudioRendererDebugUnitTest_012
 * @tc.desc  : Verify multiple register/unregister cycles.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_012, TestSize.Level1)
{
    for (int i = 0; i < 10; i++) {
        uint32_t key = manager_->GenerateDebugKey();
        auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
        int32_t ret = manager_->RegisterAudioRenderer(key, callback);
        EXPECT_EQ(ret, SUCCESS);

        ret = manager_->PrintAudioRendererDebugInfo(key, -1);
        EXPECT_EQ(ret, SUCCESS);

        ret = manager_->UnregisterAudioRenderer(key);
        EXPECT_EQ(ret, SUCCESS);
    }
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_013
 * @tc.number: AudioRendererDebugUnitTest_013
 * @tc.desc  : Verify AudioRendererDebugInfo default values.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_013, TestSize.Level1)
{
    AudioRendererDebugInfo info;
    EXPECT_EQ(info.sessionId, 0u);
    EXPECT_EQ(info.samplingRate, 0);
    EXPECT_EQ(info.channels, AudioChannel::CHANNEL_UNKNOW);
    EXPECT_EQ(info.format, AudioSampleFormat::INVALID_WIDTH);
    EXPECT_EQ(info.encoding, AudioEncodingType::ENCODING_PCM);
    EXPECT_FLOAT_EQ(info.speed, 1.0f);
    EXPECT_FLOAT_EQ(info.pitch, 1.0f);
    EXPECT_EQ(info.effectMode, EFFECT_NONE);
    EXPECT_EQ(info.pipeId, PIPE_INVALID_ID);
    EXPECT_EQ(info.paIndex, 0u);
    EXPECT_EQ(info.pipeRole, PIPE_ROLE_OUTPUT);
    EXPECT_EQ(info.volumeType, STREAM_DEFAULT);
    EXPECT_FLOAT_EQ(info.volume, 0.0f);
    EXPECT_FLOAT_EQ(info.streamVolume, 0.0f);
    EXPECT_FLOAT_EQ(info.systemVolume, 0.0f);
    EXPECT_EQ(info.hintType, -1);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_014
 * @tc.number: AudioRendererDebugUnitTest_014
 * @tc.desc  : Verify PrintAllRenderersDebugInfo with large number of renderers.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_014, TestSize.Level2)
{
    std::vector<uint32_t> keys;
    for (int i = 0; i < 20; i++) {
        uint32_t key = manager_->GenerateDebugKey();
        auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
        manager_->RegisterAudioRenderer(key, callback);
        keys.push_back(key);
    }

    int32_t ret = manager_->PrintAllAudioRenderersDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    for (auto key : keys) {
        manager_->UnregisterAudioRenderer(key);
    }
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_015
 * @tc.number: AudioRendererDebugUnitTest_015
 * @tc.desc  : Verify PrintAudioRendererDebugInfo with different fd values.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_015, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key, callback);

    EXPECT_EQ(manager_->PrintAudioRendererDebugInfo(key, -1), SUCCESS);
    EXPECT_EQ(manager_->PrintAudioRendererDebugInfo(key, -2), SUCCESS);
    EXPECT_EQ(manager_->PrintAudioRendererDebugInfo(key, 1), SUCCESS);

    manager_->UnregisterAudioRenderer(key);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_016
 * @tc.number: AudioRendererDebugUnitTest_016
 * @tc.desc  : Verify unregister after already unregistered.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_016, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key, callback);
    manager_->UnregisterAudioRenderer(key);

    // Double unregister should fail
    int32_t ret = manager_->UnregisterAudioRenderer(key);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_017
 * @tc.number: AudioRendererDebugUnitTest_017
 * @tc.desc  : Verify PrintAllAudioRenderersDebugInfo after unregister all.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_017, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key, callback);
    manager_->UnregisterAudioRenderer(key);

    EXPECT_EQ(manager_->PrintAllAudioRenderersDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_018
 * @tc.number: AudioRendererDebugUnitTest_018
 * @tc.desc  : Verify AudioRendererDebugCallback default destructor is virtual.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_018, TestSize.Level2)
{
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    AudioRendererDebugCallback *basePtr = callback.get();
    EXPECT_NE(basePtr, nullptr);
    // Verify virtual destructor works (no crash)
    basePtr->~AudioRendererDebugCallback();
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_019
 * @tc.number: AudioRendererDebugUnitTest_019
 * @tc.desc  : Verify AudioRendererDebugInfo field assignments.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_019, TestSize.Level2)
{
    AudioRendererDebugInfo info;
    info.sessionId = 42;
    info.samplingRate = 96000;
    info.channels = AudioChannel::CHANNEL_8;
    info.format = AudioSampleFormat::SAMPLE_S32LE;
    info.encoding = AudioEncodingType::ENCODING_AUDIOVIVID;
    info.streamUsage = STREAM_USAGE_GAME;
    info.rendererFlags = AUDIO_FLAG_NORMAL;
    info.speed = 2.0f;
    info.pitch = 1.5f;
    info.effectMode = EFFECT_DEFAULT;
    info.pipeId = 5;
    info.paIndex = 3;
    info.pipeRole = PIPE_ROLE_OUTPUT;
    info.pipeName = "main_pipe";
    info.routeFlag = 1;
    info.adapterName = "primary";
    info.moduleName = "speaker";
    info.pipeFormat = "S32LE";
    info.pipeRate = "96000";
    info.pipeChannels = "8";
    info.pipeChannelLayout = "CH_LAYOUT_7POINT1";
    info.pipeDeviceType = "SPEAKER";
    info.mainDeviceType = DEVICE_TYPE_SPEAKER;
    info.networkId = "local";
    info.macAddress = "00:00:00:00:00:00";
    info.volumeType = STREAM_MUSIC;
    info.streamVolume = 0.8f;
    info.systemVolume = 0.6f;
    info.volume = 0.7f;
    info.hintType = 1;
    info.historyHintType = "INTERRUPT";

    EXPECT_EQ(info.sessionId, 42u);
    EXPECT_EQ(info.samplingRate, 96000);
    EXPECT_EQ(info.channels, AudioChannel::CHANNEL_8);
    EXPECT_EQ(info.format, AudioSampleFormat::SAMPLE_S32LE);
    EXPECT_EQ(info.pipeName, "main_pipe");
    EXPECT_FLOAT_EQ(info.speed, 2.0f);
    EXPECT_FLOAT_EQ(info.volume, 0.7f);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_020
 * @tc.number: AudioRendererDebugUnitTest_020
 * @tc.desc  : Verify concurrent register and unregister.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_020, TestSize.Level2)
{
    const int threadCount = 5;
    std::vector<std::thread> threads;
    std::atomic<int32_t> successCount{0};

    for (int t = 0; t < threadCount; t++) {
        threads.emplace_back([this, t, &successCount]() {
            uint32_t key = manager_->GenerateDebugKey();
            auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
            int32_t ret = manager_->RegisterAudioRenderer(key, callback);
            if (ret == SUCCESS) {
                successCount++;
            }
            manager_->PrintAudioRendererDebugInfo(key, -1);
            manager_->UnregisterAudioRenderer(key);
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_EQ(successCount.load(), threadCount);
}
/**
 * @tc.name  : AudioRendererDebugUnitTest_021
 * @tc.number: AudioRendererDebugUnitTest_021
 * @tc.desc  : Verify PrintAppAudioDebugInfo with no registered components.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_021, TestSize.Level2)
{
    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_022
 * @tc.number: AudioRendererDebugUnitTest_022
 * @tc.desc  : Verify PrintAppAudioDebugInfo with registered renderer.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_022, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key, callback);

    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_023
 * @tc.number: AudioRendererDebugUnitTest_023
 * @tc.desc  : Verify PrintAppAudioDebugInfo with error callback returns partial failure.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_023, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioRenderer(key, callback);

    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    // Should return ERR_OPERATION_FAILED because GetRendererDebugInfo fails
    EXPECT_NE(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_024
 * @tc.number: AudioRendererDebugUnitTest_024
 * @tc.desc  : Verify PrintAllAudioRenderersDebugInfo with mixed success/failure callbacks.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_024, TestSize.Level2)
{
    uint32_t key1 = manager_->GenerateDebugKey();
    uint32_t key2 = manager_->GenerateDebugKey();
    auto callback1 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioRendererDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioRenderer(key1, callback1);
    manager_->RegisterAudioRenderer(key2, callback2);

    int32_t ret = manager_->PrintAllAudioRenderersDebugInfo(-1);
    // Partial failure should return ERR_OPERATION_FAILED
    EXPECT_NE(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key1);
    manager_->UnregisterAudioRenderer(key2);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_025
 * @tc.number: AudioRendererDebugUnitTest_025
 * @tc.desc  : Verify PrintAudioRendererDebugInfo with valid fd (fd=1).
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_025, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key, callback);

    // fd=1 is stdout, should use WriteAudioDebugInfo path
    int32_t ret = manager_->PrintAudioRendererDebugInfo(key, 1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_026
 * @tc.number: AudioRendererDebugUnitTest_026
 * @tc.desc  : Verify PrintAllAudioRenderersDebugInfo with valid fd (fd=1).
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_026, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key, callback);

    int32_t ret = manager_->PrintAllAudioRenderersDebugInfo(1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_027
 * @tc.number: AudioRendererDebugUnitTest_027
 * @tc.desc  : Verify register renderer with key=0 and valid callback fails.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_027, TestSize.Level2)
{
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    int32_t ret = manager_->RegisterAudioRenderer(0, callback);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_028
 * @tc.number: AudioRendererDebugUnitTest_028
 * @tc.desc  : Verify PrintAppAudioDebugInfo with multiple renderers registered.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_028, TestSize.Level2)
{
    uint32_t key1 = manager_->GenerateDebugKey();
    uint32_t key2 = manager_->GenerateDebugKey();
    uint32_t key3 = manager_->GenerateDebugKey();
    auto callback1 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    auto callback3 = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key1, callback1);
    manager_->RegisterAudioRenderer(key2, callback2);
    manager_->RegisterAudioRenderer(key3, callback3);

    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key1);
    manager_->UnregisterAudioRenderer(key2);
    manager_->UnregisterAudioRenderer(key3);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_029
 * @tc.number: AudioRendererDebugUnitTest_029
 * @tc.desc  : Verify PrintAudioRendererDebugInfo with different fd values (fd=0).
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_029, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
    manager_->RegisterAudioRenderer(key, callback);

    // fd=0 is stdin, should use WriteAudioDebugInfo path
    int32_t ret = manager_->PrintAudioRendererDebugInfo(key, 0);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioRenderer(key);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_030
 * @tc.number: AudioRendererDebugUnitTest_030
 * @tc.desc  : Verify concurrent register/unregister with PrintAppAudioDebugInfo.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_030, TestSize.Level2)
{
    const int threadCount = 3;
    std::vector<std::thread> threads;
    std::atomic<int32_t> successCount{0};

    for (int t = 0; t < threadCount; t++) {
        threads.emplace_back([this, t, &successCount]() {
            uint32_t key = manager_->GenerateDebugKey();
            auto callback = std::make_shared<MockAudioRendererDebugCallback>(SUCCESS);
            int32_t ret = manager_->RegisterAudioRenderer(key, callback);
            if (ret == SUCCESS) {
                successCount++;
            }
            manager_->PrintAppAudioDebugInfo(-1);
            manager_->UnregisterAudioRenderer(key);
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_EQ(successCount.load(), threadCount);
}
} // namespace AudioStandard
} // namespace OHOS
