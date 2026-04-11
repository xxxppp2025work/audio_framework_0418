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
class AudioRendererDebugUnitTest : public testing::Test {
public:
    void SetUp() override {}
    void TearDown() override {}
};

/**
 * @tc.name  : AudioRendererDebugUnitTest_001
 * @tc.number: AudioRendererDebugUnitTest_001
 * @tc.desc  : Verify invalid key (0) for renderer is rejected.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_001, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();

    EXPECT_NE(manager.RegisterAudioRenderer(0, nullptr), SUCCESS);
    EXPECT_NE(manager.UnregisterAudioRenderer(0), SUCCESS);
    EXPECT_NE(manager.PrintAudioRendererDebugInfo(0, -1), SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_002
 * @tc.number: AudioRendererDebugUnitTest_002
 * @tc.desc  : Verify empty renderer set can be traversed safely.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_002, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    EXPECT_EQ(manager.PrintAllAudioRenderersDebugInfo(-1), SUCCESS);
}

/**
 * @tc.name  : AudioRendererDebugUnitTest_003
 * @tc.number: AudioRendererDebugUnitTest_003
 * @tc.desc  : Verify renderer traversal still works with non-default fd.
 */
HWTEST_F(AudioRendererDebugUnitTest, AudioRendererDebugUnitTest_003, TestSize.Level1)
{
    auto &manager = AudioDebugManager::GetInstance();
    EXPECT_EQ(manager.PrintAllAudioRenderersDebugInfo(-2), SUCCESS);
}
} // namespace AudioStandard
} // namespace OHOS
