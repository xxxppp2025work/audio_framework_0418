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
#include "audio_core_config_manager.h"
#include "audio_policy_log.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
class AudioCoreConfigManagerUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void AudioCoreConfigManagerUnitTest::SetUpTestCase(void) {}
void AudioCoreConfigManagerUnitTest::TearDownTestCase(void) {}
void AudioCoreConfigManagerUnitTest::SetUp() {}
void AudioCoreConfigManagerUnitTest::TearDown() {}

/**
 * @tc.name: UpdateHasEarpieceForChipProp_001
 * @tc.desc: Test UpdateHasEarpieceForChipProp when isChipGeneralConfig is false
 * @tc.type: FUNC
 * @tc.require: PR14459
 */
HWTEST_F(AudioCoreConfigManagerUnitTest, UpdateHasEarpieceForChipProp_001, TestSize.Level1)
{
    auto& configManager = AudioCoreConfigManager::GetInstance();
    
    // Set isChipGeneralConfig to false to allow UpdateHasEarpieceForChipProp execution
    configManager.OnIsChipGenneralConfig(false);
    
    // Call UpdateHasEarpieceForChipProp - it will check adapter configs
    // Since we're not setting up actual adapter configs, this tests the method exists and can be called
    configManager.UpdateHasEarpieceForChipProp();
    
    // The hasEarpiece_ should be determined from chip prop config
    // In test environment without actual config, it should be false
    bool hasEarpiece = configManager.GetHasEarpiece();
    EXPECT_EQ(hasEarpiece, false);
}

/**
 * @tc.name: UpdateHasEarpieceForChipProp_002
 * @tc.desc: Test UpdateHasEarpieceForChipProp when isChipGeneralConfig is true
 * @tc.type: FUNC
 * @tc.require: PR14459
 */
HWTEST_F(AudioCoreConfigManagerUnitTest, UpdateHasEarpieceForChipProp_002, TestSize.Level1)
{
    auto& configManager = AudioCoreConfigManager::GetInstance();
    
    // Set isChipGeneralConfig to true, which should skip the update logic
    configManager.OnIsChipGenneralConfig(true);
    
    // Call UpdateHasEarpieceForChipProp - it should return early due to isChipGeneralConfig being true
    configManager.UpdateHasEarpieceForChipProp();
    
    // hasEarpiece_ should remain false as the update was skipped
    bool hasEarpiece = configManager.GetHasEarpiece();
    EXPECT_EQ(hasEarpiece, false);
}

/**
 * @tc.name: OnIsChipGenneralConfig_001
 * @tc.desc: Test OnIsChipGenneralConfig sets isChipGeneralConfig correctly
 * @tc.type: FUNC
 * @tc.require: PR14459
 */
HWTEST_F(AudioCoreConfigManagerUnitTest, OnIsChipGenneralConfig_001, TestSize.Level1)
{
    auto& configManager = AudioCoreConfigManager::GetInstance();
    
    // Test setting isChipGeneralConfig to true
    configManager.OnIsChipGenneralConfig(true);
    // Note: We can't directly access isChipGeneralConfig_ as it's private
    // The effect will be tested in UpdateHasEarpieceForChipProp_002
    
    // Test setting isChipGeneralConfig to false
    configManager.OnIsChipGenneralConfig(false);
}

/**
 * @tc.name: GetHasEarpiece_001
 * @tc.desc: Test GetHasEarpiece returns the configured value
 * @tc.type: FUNC
 * @tc.require: PR14459
 */
HWTEST_F(AudioCoreConfigManagerUnitTest, GetHasEarpiece_001, TestSize.Level1)
{
    auto& configManager = AudioCoreConfigManager::GetInstance();
    
    // Default value should be false
    bool hasEarpiece = configManager.GetHasEarpiece();
    EXPECT_EQ(hasEarpiece, false);
}

/**
 * @tc.name: OnHasEarpiece_001
 * @tc.desc: Test OnHasEarpiece triggers UpdateHasEarpieceForChipProp
 * @tc.type: FUNC
 * @tc.require: PR14459
 */
HWTEST_F(AudioCoreConfigManagerUnitTest, OnHasEarpiece_001, TestSize.Level1)
{
    auto& configManager = AudioCoreConfigManager::GetInstance();
    
    // Set to use chip prop config
    configManager.OnIsChipGenneralConfig(false);
    
    // Call OnHasEarpiece which internally calls UpdateHasEarpieceForChipProp
    configManager.OnHasEarpiece();
    
    // Verify the method executes without errors
    bool hasEarpiece = configManager.GetHasEarpiece();
    EXPECT_EQ(hasEarpiece, false);
}

} // namespace AudioStandard
} // namespace OHOS
