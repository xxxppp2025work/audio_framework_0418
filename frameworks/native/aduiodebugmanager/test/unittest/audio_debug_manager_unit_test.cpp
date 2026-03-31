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

#include <gtest/gtest.h>

#include "audio_debug_manager.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
class AudioDebugManagerUnitTest : public testing::Test {
public:
    static void SetUpTestCase() {}
    static void TearDownTestCase() {}
    void SetUp() override {}
    void TearDown() override {}
};

HWTEST_F(AudioDebugManagerUnitTest, GetInstance_001, TestSize.Level1)
{
    auto &instanceA = AudioDebugManager::GetInstance();
    auto &instanceB = AudioDebugManager::GetInstance();
    EXPECT_EQ(&instanceA, &instanceB);
}

HWTEST_F(AudioDebugManagerUnitTest, NullInput_001, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    EXPECT_FALSE(manager.RegisterAudioRenderer(nullptr));
    EXPECT_FALSE(manager.UnregisterAudioRenderer(nullptr));
    EXPECT_FALSE(manager.ShowAudioRendererDebugInfo(nullptr, -1));

    EXPECT_FALSE(manager.RegisterAudioCapturer(nullptr));
    EXPECT_FALSE(manager.UnregisterAudioCapturer(nullptr));
    EXPECT_FALSE(manager.ShowAudioCapturerDebugInfo(nullptr, -1));

    EXPECT_FALSE(manager.RegisterAudioLoopback(nullptr));
    EXPECT_FALSE(manager.UnregisterAudioLoopback(nullptr));
    EXPECT_FALSE(manager.ShowAudioLoopbackDebugInfo(nullptr, -1));
}

HWTEST_F(AudioDebugManagerUnitTest, EmptySetShowAll_001, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    EXPECT_TRUE(manager.ShowAllAudioRenderersDebugInfo(-1));
    EXPECT_TRUE(manager.ShowAllAudioCapturersDebugInfo(-1));
    EXPECT_TRUE(manager.ShowAllAudioLoopbacksDebugInfo(-1));
    EXPECT_TRUE(manager.ShowAppAudioDebugInfo(-1));
}
} // namespace AudioStandard
} // namespace OHOS
