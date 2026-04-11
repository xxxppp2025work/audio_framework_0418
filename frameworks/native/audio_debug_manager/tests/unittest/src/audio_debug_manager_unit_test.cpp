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
    EXPECT_TRUE(manager.PrintAppAudioDebugInfo(-1));
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_003
 * @tc.number: AudioDebugManagerUnitTest_003
 * @tc.desc  : Verify null capturer/loopback are rejected.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_003, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();

    EXPECT_FALSE(manager.RegisterAudioCapturer(nullptr, nullptr));
    EXPECT_FALSE(manager.UnregisterAudioCapturer(nullptr));
    EXPECT_FALSE(manager.PrintAudioCapturerDebugInfo(nullptr, -1));

    EXPECT_FALSE(manager.RegisterAudioLoopback(nullptr, nullptr));
    EXPECT_FALSE(manager.UnregisterAudioLoopback(nullptr));
    EXPECT_FALSE(manager.PrintAudioLoopbackDebugInfo(nullptr, -1));
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_004
 * @tc.number: AudioDebugManagerUnitTest_004
 * @tc.desc  : Verify empty capturer/loopback set can be traversed safely.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_004, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    EXPECT_TRUE(manager.PrintAllAudioCapturersDebugInfo(-1));
    EXPECT_TRUE(manager.PrintAllAudioLoopbacksDebugInfo(-1));
}

/**
 * @tc.name  : AudioDebugManagerUnitTest_005
 * @tc.number: AudioDebugManagerUnitTest_005
 * @tc.desc  : Verify non-null capturer/loopback register-unregister path is callable.
 */
HWTEST_F(AudioDebugManagerUnitTest, AudioDebugManagerUnitTest_005, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    auto *capturer = reinterpret_cast<const AudioCapturer *>(static_cast<uintptr_t>(0x1000));
    auto *loopback = reinterpret_cast<const AudioLoopback *>(static_cast<uintptr_t>(0x2000));
    auto capturerCallback = std::make_shared<AudioCapturerDebugCallbackMock>();
    auto loopbackCallback = std::make_shared<AudioLoopbackDebugCallbackMock>();

    EXPECT_TRUE(manager.RegisterAudioCapturer(capturer, capturerCallback));
    EXPECT_TRUE(manager.UnregisterAudioCapturer(capturer));
    EXPECT_TRUE(manager.RegisterAudioLoopback(loopback, loopbackCallback));
    EXPECT_TRUE(manager.UnregisterAudioLoopback(loopback));

    EXPECT_TRUE(manager.PrintAllAudioCapturersDebugInfo(-1));
    EXPECT_TRUE(manager.PrintAllAudioLoopbacksDebugInfo(-1));
}
} // namespace AudioStandard
} // namespace OHOS
