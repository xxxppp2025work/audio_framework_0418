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

class MockAudioLoopbackDebugCallback : public AudioLoopbackDebugCallback {
public:
    explicit MockAudioLoopbackDebugCallback(int32_t retCode) : retCode_(retCode) {}
    int32_t GetLoopbackDebugInfo(AudioLoopbackDebugInfo &debugInfo) override
    {
        if (retCode_ == SUCCESS) {
            debugInfo.sessionId = 1;
            debugInfo.status = LOOPBACK_AVAILABLE_RUNNING;
            debugInfo.mode = LOOPBACK_HARDWARE;
            debugInfo.outputDeviceType = DEVICE_TYPE_SPEAKER;
            debugInfo.inputDeviceType = DEVICE_TYPE_MIC;
        }
        return retCode_;
    }

private:
    int32_t retCode_;
};

class AudioLoopbackDebugUnitTest : public testing::Test {
public:
    void SetUp() override
    {
        manager_ = &AudioDebugManager::GetInstance();
    }
    void TearDown() override {}
    AudioDebugManager *manager_ = nullptr;
};

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_001
 * @tc.number: AudioLoopbackDebugUnitTest_001
 * @tc.desc  : Verify invalid key (0) for loopback is rejected.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_001, TestSize.Level1)
{
    EXPECT_NE(manager_->RegisterAudioLoopback(0, nullptr), SUCCESS);
    EXPECT_NE(manager_->UnregisterAudioLoopback(0), SUCCESS);
    EXPECT_NE(manager_->PrintAudioLoopbackDebugInfo(0, -1), SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_002
 * @tc.number: AudioLoopbackDebugUnitTest_002
 * @tc.desc  : Verify empty loopback set can be traversed safely.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_002, TestSize.Level1)
{
    EXPECT_EQ(manager_->PrintAllAudioLoopbacksDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_003
 * @tc.number: AudioLoopbackDebugUnitTest_003
 * @tc.desc  : Verify register and unregister loopback with valid callback.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_003, TestSize.Level1)
{
    uint32_t key = 1001;
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    ASSERT_NE(callback, nullptr);

    int32_t ret = manager_->RegisterAudioLoopback(key, callback);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->UnregisterAudioLoopback(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_004
 * @tc.number: AudioLoopbackDebugUnitTest_004
 * @tc.desc  : Verify register loopback with nullptr callback fails.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_004, TestSize.Level1)
{
    uint32_t key = 1002;
    int32_t ret = manager_->RegisterAudioLoopback(key, nullptr);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_005
 * @tc.number: AudioLoopbackDebugUnitTest_005
 * @tc.desc  : Verify unregister non-existent loopback fails.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_005, TestSize.Level1)
{
    uint32_t key = 9999;
    int32_t ret = manager_->UnregisterAudioLoopback(key);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_006
 * @tc.number: AudioLoopbackDebugUnitTest_006
 * @tc.desc  : Verify PrintAudioLoopbackDebugInfo with registered key.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_006, TestSize.Level1)
{
    uint32_t key = 1003;
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    manager_->RegisterAudioLoopback(key, callback);

    int32_t ret = manager_->PrintAudioLoopbackDebugInfo(key, -1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioLoopback(key);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_007
 * @tc.number: AudioLoopbackDebugUnitTest_007
 * @tc.desc  : Verify PrintAudioLoopbackDebugInfo with unregistered key fails.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_007, TestSize.Level1)
{
    uint32_t key = 1004;
    int32_t ret = manager_->PrintAudioLoopbackDebugInfo(key, -1);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_008
 * @tc.number: AudioLoopbackDebugUnitTest_008
 * @tc.desc  : Verify PrintAllAudioLoopbacksDebugInfo with registered loopbacks.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_008, TestSize.Level1)
{
    uint32_t key1 = manager_->GenerateDebugKey();
    uint32_t key2 = manager_->GenerateDebugKey();
    auto callback1 = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);

    manager_->RegisterAudioLoopback(key1, callback1);
    manager_->RegisterAudioLoopback(key2, callback2);

    int32_t ret = manager_->PrintAllAudioLoopbacksDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioLoopback(key1);
    manager_->UnregisterAudioLoopback(key2);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_009
 * @tc.number: AudioLoopbackDebugUnitTest_009
 * @tc.desc  : Verify loopback debug callback returns error gracefully.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_009, TestSize.Level1)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioLoopback(key, callback);

    (void)manager_->PrintAudioLoopbackDebugInfo(key, -1);
    manager_->UnregisterAudioLoopback(key);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_010
 * @tc.number: AudioLoopbackDebugUnitTest_010
 * @tc.desc  : Verify AudioLoopbackDebugInfo default values.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_010, TestSize.Level1)
{
    AudioLoopbackDebugInfo info;
    EXPECT_EQ(info.sessionId, 0u);
    EXPECT_EQ(info.status, LOOPBACK_UNAVAILABLE_DEVICE);
    EXPECT_EQ(info.mode, LOOPBACK_HARDWARE);
    EXPECT_EQ(info.outputDeviceType, DEVICE_TYPE_NONE);
    EXPECT_EQ(info.inputDeviceType, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_011
 * @tc.number: AudioLoopbackDebugUnitTest_011
 * @tc.desc  : Verify multiple register/unregister cycles.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_011, TestSize.Level2)
{
    uint32_t key = 3000;
    for (int i = 0; i < 10; i++) {
        auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
        int32_t ret = manager_->RegisterAudioLoopback(key, callback);
        EXPECT_EQ(ret, SUCCESS);

        ret = manager_->PrintAudioLoopbackDebugInfo(key, -1);
        EXPECT_EQ(ret, SUCCESS);

        ret = manager_->UnregisterAudioLoopback(key);
        EXPECT_EQ(ret, SUCCESS);
    }
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_012
 * @tc.number: AudioLoopbackDebugUnitTest_012
 * @tc.desc  : Verify double unregister fails.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_012, TestSize.Level2)
{
    uint32_t key = 4000;
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    manager_->RegisterAudioLoopback(key, callback);
    manager_->UnregisterAudioLoopback(key);

    int32_t ret = manager_->UnregisterAudioLoopback(key);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_013
 * @tc.number: AudioLoopbackDebugUnitTest_013
 * @tc.desc  : Verify PrintAllAudioLoopbacksDebugInfo after unregister all.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_013, TestSize.Level2)
{
    uint32_t key = 5000;
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    manager_->RegisterAudioLoopback(key, callback);
    manager_->UnregisterAudioLoopback(key);

    EXPECT_EQ(manager_->PrintAllAudioLoopbacksDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_014
 * @tc.number: AudioLoopbackDebugUnitTest_014
 * @tc.desc  : Verify AudioLoopbackDebugInfo field assignments.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_014, TestSize.Level2)
{
    AudioLoopbackDebugInfo info;
    info.sessionId = 42;
    info.status = LOOPBACK_AVAILABLE_RUNNING;
    info.mode = LOOPBACK_HARDWARE;
    info.outputDeviceType = DEVICE_TYPE_BLUETOOTH_A2DP;
    info.inputDeviceType = DEVICE_TYPE_MIC;

    EXPECT_EQ(info.sessionId, 42u);
    EXPECT_EQ(info.status, LOOPBACK_AVAILABLE_RUNNING);
    EXPECT_EQ(info.mode, LOOPBACK_HARDWARE);
    EXPECT_EQ(info.outputDeviceType, DEVICE_TYPE_BLUETOOTH_A2DP);
    EXPECT_EQ(info.inputDeviceType, DEVICE_TYPE_MIC);
}
/**
 * @tc.name  : AudioLoopbackDebugUnitTest_015
 * @tc.number: AudioLoopbackDebugUnitTest_015
 * @tc.desc  : Verify PrintAppAudioDebugInfo with registered loopback.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_015, TestSize.Level2)
{
    uint32_t key = 7001;
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    manager_->RegisterAudioLoopback(key, callback);

    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioLoopback(key);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_016
 * @tc.number: AudioLoopbackDebugUnitTest_016
 * @tc.desc  : Verify PrintAppAudioDebugInfo with error callback returns partial failure.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_016, TestSize.Level2)
{
    uint32_t key = manager_->GenerateDebugKey();
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioLoopback(key, callback);

    int32_t ret = manager_->PrintAppAudioDebugInfo(-1);
    EXPECT_NE(ret, SUCCESS);

    manager_->UnregisterAudioLoopback(key);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_017
 * @tc.number: AudioLoopbackDebugUnitTest_017
 * @tc.desc  : Verify PrintAllAudioLoopbacksDebugInfo with mixed success/failure callbacks.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_017, TestSize.Level2)
{
    uint32_t key1 = 7101;
    uint32_t key2 = 7102;
    auto callback1 = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioLoopbackDebugCallback>(ERR_ILLEGAL_STATE);
    manager_->RegisterAudioLoopback(key1, callback1);
    manager_->RegisterAudioLoopback(key2, callback2);

    int32_t ret = manager_->PrintAllAudioLoopbacksDebugInfo(-1);
    EXPECT_NE(ret, SUCCESS);

    manager_->UnregisterAudioLoopback(key1);
    manager_->UnregisterAudioLoopback(key2);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_018
 * @tc.number: AudioLoopbackDebugUnitTest_018
 * @tc.desc  : Verify PrintAudioLoopbackDebugInfo with valid fd (fd=1).
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_018, TestSize.Level2)
{
    uint32_t key = 7200;
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    manager_->RegisterAudioLoopback(key, callback);

    int32_t ret = manager_->PrintAudioLoopbackDebugInfo(key, 1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioLoopback(key);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_019
 * @tc.number: AudioLoopbackDebugUnitTest_019
 * @tc.desc  : Verify PrintAllAudioLoopbacksDebugInfo with valid fd (fd=1).
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_019, TestSize.Level2)
{
    uint32_t key = 7300;
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    manager_->RegisterAudioLoopback(key, callback);

    int32_t ret = manager_->PrintAllAudioLoopbacksDebugInfo(1);
    EXPECT_EQ(ret, SUCCESS);

    manager_->UnregisterAudioLoopback(key);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_020
 * @tc.number: AudioLoopbackDebugUnitTest_020
 * @tc.desc  : Verify register loopback with key=0 and valid callback fails.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_020, TestSize.Level2)
{
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    int32_t ret = manager_->RegisterAudioLoopback(0, callback);
    EXPECT_NE(ret, SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_021
 * @tc.number: AudioLoopbackDebugUnitTest_021
 * @tc.desc  : Verify double register with same key replaces callback.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_021, TestSize.Level2)
{
    uint32_t key = 7401;
    auto callback1 = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    auto callback2 = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);

    int32_t ret = manager_->RegisterAudioLoopback(key, callback1);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->RegisterAudioLoopback(key, callback2);
    EXPECT_EQ(ret, SUCCESS);

    ret = manager_->UnregisterAudioLoopback(key);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_022
 * @tc.number: AudioLoopbackDebugUnitTest_022
 * @tc.desc  : Verify PrintAllAudioLoopbacksDebugInfo with large number of loopbacks.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_022, TestSize.Level2)
{
    std::vector<uint32_t> keys;
    for (int i = 0; i < 20; i++) {
        uint32_t key = 8000 + i;
        auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
        manager_->RegisterAudioLoopback(key, callback);
        keys.push_back(key);
    }

    int32_t ret = manager_->PrintAllAudioLoopbacksDebugInfo(-1);
    EXPECT_EQ(ret, SUCCESS);

    for (auto key : keys) {
        manager_->UnregisterAudioLoopback(key);
    }
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_023
 * @tc.number: AudioLoopbackDebugUnitTest_023
 * @tc.desc  : Verify AudioLoopbackDebugCallback default destructor is virtual.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_023, TestSize.Level2)
{
    auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
    AudioLoopbackDebugCallback *basePtr = callback.get();
    EXPECT_NE(basePtr, nullptr);
    basePtr->~AudioLoopbackDebugCallback();
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_024
 * @tc.number: AudioLoopbackDebugUnitTest_024
 * @tc.desc  : Verify concurrent register/unregister with PrintAppAudioDebugInfo.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_024, TestSize.Level2)
{
    const int threadCount = 3;
    std::vector<std::thread> threads;
    std::atomic<int32_t> successCount{0};

    for (int t = 0; t < threadCount; t++) {
        threads.emplace_back([this, t, &successCount]() {
            uint32_t key = manager_->GenerateDebugKey();
            auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
            int32_t ret = manager_->RegisterAudioLoopback(key, callback);
            if (ret == SUCCESS) {
                successCount++;
            }
            manager_->PrintAppAudioDebugInfo(-1);
            manager_->UnregisterAudioLoopback(key);
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_EQ(successCount.load(), threadCount);
}

/**
 * @tc.name  : AudioLoopbackDebugUnitTest_025
 * @tc.number: AudioLoopbackDebugUnitTest_025
 * @tc.desc  : Verify PrintAllAudioLoopbacksDebugInfo after unregister all.
 */
HWTEST_F(AudioLoopbackDebugUnitTest, AudioLoopbackDebugUnitTest_025, TestSize.Level2)
{
    std::vector<uint32_t> keys;
    for (int i = 0; i < 5; i++) {
        uint32_t key = manager_->GenerateDebugKey();
        auto callback = std::make_shared<MockAudioLoopbackDebugCallback>(SUCCESS);
        manager_->RegisterAudioLoopback(key, callback);
        keys.push_back(key);
    }

    for (auto key : keys) {
        manager_->UnregisterAudioLoopback(key);
    }

    EXPECT_EQ(manager_->PrintAllAudioLoopbacksDebugInfo(-1), SUCCESS);
}
} // namespace AudioStandard
} // namespace OHOS
