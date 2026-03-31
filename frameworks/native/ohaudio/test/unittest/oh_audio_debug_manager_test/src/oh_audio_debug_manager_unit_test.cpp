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

#include "oh_audio_debug_manager_unit_test.h"

#include "native_audio_debug_manager.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
void OHAudioDebugManagerUnitTest::SetUpTestCase(void) {}

void OHAudioDebugManagerUnitTest::TearDownTestCase(void) {}

void OHAudioDebugManagerUnitTest::SetUp(void) {}

void OHAudioDebugManagerUnitTest::TearDown(void) {}

HWTEST_F(OHAudioDebugManagerUnitTest, OH_AudioManager_GetAudioDebugManager_001, TestSize.Level1)
{
    OH_AudioDebugManager *debugManager = nullptr;
    auto result = OH_AudioManager_GetAudioDebugManager(&debugManager);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(debugManager, nullptr);
}

HWTEST_F(OHAudioDebugManagerUnitTest, OH_AudioManager_GetAudioDebugManager_002, TestSize.Level1)
{
    auto result = OH_AudioManager_GetAudioDebugManager(nullptr);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

HWTEST_F(OHAudioDebugManagerUnitTest, OH_AudioDebugManager_Show_001, TestSize.Level1)
{
    OH_AudioDebugManager *debugManager = nullptr;
    auto result = OH_AudioManager_GetAudioDebugManager(&debugManager);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(debugManager, nullptr);

    result = OH_AudioDebugManager_Show(debugManager, -1);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
}

HWTEST_F(OHAudioDebugManagerUnitTest, OH_AudioDebugManager_Show_002, TestSize.Level1)
{
    auto result = OH_AudioDebugManager_Show(nullptr, -1);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}
} // namespace AudioStandard
} // namespace OHOS
