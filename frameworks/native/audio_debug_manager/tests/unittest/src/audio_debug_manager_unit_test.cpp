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
#include "audio_errors.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
namespace {
class AudioCapturerDebugCallbackMock : public AudioCapturerDebugCallback {
public:
    int32_t GetCapturerDebugInfo(AudioCapturerDebugInfo &debugInfo) override
    {
        (void)debugInfo;
        return SUCCESS;
    }
};

class AudioLoopbackDebugCallbackMock : public AudioLoopbackDebugCallback {
public:
    int32_t GetLoopbackDebugInfo(AudioLoopbackDebugInfo &debugInfo) override
    {
        (void)debugInfo;
        return SUCCESS;
    }
};
} // namespace

class AudioDebugManagerUnitTest : public testing::Test {
public:
    void SetUp() override {}
    void TearDown() override {}
};

/**
 * @tc.name  : AudioDebugManagerUnitTest_001
 * @tc.number: AudioDebugManagerUnitTest_001
 * @tc.desc  : Verify singleton instance is stable.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_001, TestSize.Level1)
{
    auto &inst1 = AudioDebugManager::GetInstance();
    auto &inst2 = AudioDebugManager::GetInstance();
    EXPECT_EQ(&inst1, &inst2);
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_002
 * @tc.number: AudioDebugManagerUnitTest_002
 * @tc.desc  : Verify app debug output does not fail when no object is registered.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_002, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    EXPECT_EQ(manager.PrintAppAudioDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_003
 * @tc.number: AudioDebugManagerUnitTest_003
 * @tc.desc  : Verify invalid key (0) for capturer/loopback is rejected.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_003, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();

    EXPECT_NE(manager.RegisterAudioCapturer(0, nullptr), SUCCESS);
    EXPECT_EQ(manager.UnregisterAudioCapturer(0), SUCCESS);
    EXPECT_NE(manager.PrintAudioCapturerDebugInfo(0, -1), SUCCESS);

    EXPECT_NE(manager.RegisterAudioLoopback(0, nullptr), SUCCESS);
    EXPECT_EQ(manager.UnregisterAudioLoopback(0), SUCCESS);
    EXPECT_NE(manager.PrintAudioLoopbackDebugInfo(0, -1), SUCCESS);
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_004
 * @tc.number: AudioDebugManagerUnitTest_004
 * @tc.desc  : Verify empty capturer/loopback set can be traversed safely.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_004, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    EXPECT_EQ(manager.PrintAllAudioCapturersDebugInfo(-1), SUCCESS);
    EXPECT_EQ(manager.PrintAllAudioLoopbacksDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_005
 * @tc.number: AudioDebugManagerUnitTest_005
 * @tc.desc  : Verify non-zero capturer/loopback register-unregister path is callable.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_005, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    uint32_t capturerKey = manager.GenerateDebugKey();
    uint32_t loopbackKey = manager.GenerateDebugKey();
    auto capturerCallback = std::make_shared<AudioCapturerDebugCallbackMock>();
    auto loopbackCallback = std::make_shared<AudioLoopbackDebugCallbackMock>();

    EXPECT_EQ(manager.RegisterAudioCapturer(capturerKey, capturerCallback), SUCCESS);
    EXPECT_EQ(manager.UnregisterAudioCapturer(capturerKey), SUCCESS);
    EXPECT_EQ(manager.RegisterAudioLoopback(loopbackKey, loopbackCallback), SUCCESS);
    EXPECT_EQ(manager.UnregisterAudioLoopback(loopbackKey), SUCCESS);

    EXPECT_EQ(manager.PrintAllAudioCapturersDebugInfo(-1), SUCCESS);
    EXPECT_EQ(manager.PrintAllAudioLoopbacksDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_006
 * @tc.number: AudioDebugManagerUnitTest_006
 * @tc.desc  : Verify GenerateDebugKey returns unique non-zero values.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_006, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    uint32_t key1 = manager.GenerateDebugKey();
    uint32_t key2 = manager.GenerateDebugKey();
    uint32_t key3 = manager.GenerateDebugKey();

    EXPECT_GE(key1, 1000u);
    EXPECT_GE(key2, 1000u);
    EXPECT_GE(key3, 1000u);
    EXPECT_NE(key1, key2);
    EXPECT_NE(key2, key3);
    EXPECT_NE(key1, key3);
}
} // namespace AudioStandard
} // namespace OHOS
