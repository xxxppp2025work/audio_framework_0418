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

#include "audio_router_context_test_base.h"
#include "audio_router_infra.h"
#include "audio_info.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

class AudioRouterInfraExtraTest : public AudioRouterContextTestBase {
};

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_UpdateOutputStreamState_001,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();

    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_1,
        STREAM_USAGE_MEDIA, StreamState::STARTED);
    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_2,
        STREAM_USAGE_ALARM, StreamState::STARTED);
    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_3,
        STREAM_USAGE_VOICE_COMMUNICATION, StreamState::STARTED);

    auto result1 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    auto result2 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10001, TEST_STREAM_ID_2);
    auto result3 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10001, TEST_STREAM_ID_3);

    EXPECT_EQ(result1, STREAM_USAGE_MEDIA);
    EXPECT_EQ(result2, STREAM_USAGE_ALARM);
    EXPECT_EQ(result3, STREAM_USAGE_VOICE_COMMUNICATION);
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_UpdateOutputStreamState_002,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();

    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_1,
        STREAM_USAGE_MEDIA, StreamState::STARTED);
    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_1,
        STREAM_USAGE_MEDIA, StreamState::STOPPED);

    auto result1 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    EXPECT_EQ(result1, STREAM_USAGE_INVALID);
    auto result2 = routerInfra.GetHighestPriorityRunningStreamUsages();
    EXPECT_TRUE(result2.empty());
    auto result3 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10002, TEST_STREAM_ID_1);
    EXPECT_EQ(result3, STREAM_USAGE_INVALID);
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_UpdateOutputStreamState_003,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();

    std::vector<StreamUsage> streamUsages1 = { STREAM_USAGE_MEDIA };
    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_1,
        STREAM_USAGE_MEDIA, StreamState::STARTED);
    auto result1 = routerInfra.GetHighestPriorityRunningStreamUsages();
    ASSERT_EQ(result1.size(), 1);
    EXPECT_EQ(result1[0], STREAM_USAGE_MEDIA);

    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_1,
        STREAM_USAGE_MEDIA, StreamState::PAUSED);
    auto result2 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    EXPECT_EQ(result2, STREAM_USAGE_INVALID);
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_UpdateOutputStreamState_005,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();

    routerInfra.UpdateAppForegroundState(TEST_APP_UID_10001, true);
    routerInfra.UpdateAppForegroundState(TEST_APP_UID_10001, false);

    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10001, TEST_STREAM_ID_1,
        STREAM_USAGE_MEDIA, StreamState::STARTED);
    routerInfra.UpdateOutputStreamState(TEST_APP_UID_10002, TEST_STREAM_ID_2,
        STREAM_USAGE_ALARM, StreamState::STARTED);

    auto result1 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    auto result2 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10002, TEST_STREAM_ID_2);

    EXPECT_EQ(result1, STREAM_USAGE_MEDIA);
    EXPECT_EQ(result2, STREAM_USAGE_ALARM);

    auto result = routerInfra.GetHighestPriorityRunningStreamUsages();
    ASSERT_EQ(result.size(), 1);
    EXPECT_TRUE(std::find(result.begin(), result.end(), STREAM_USAGE_MEDIA) == result.end());
    EXPECT_TRUE(std::find(result.begin(), result.end(), STREAM_USAGE_ALARM) != result.end());
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_ParamAbrnormal_001,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();
    routerInfra.RefreshSelectDevice(SelectDeviceType::INVALID_TYPE, TEST_APP_UID_10001, nullptr);
    routerInfra.RefreshSelectDevice(SelectDeviceType::INVALID_TYPE, SYSTEM_UID, nullptr);
    routerInfra.RefreshSelectDevice(SelectDeviceType::INVALID_TYPE, SYSTEM_UID, nullptr);

    auto result1 = routerInfra.GetSystemSelectDevice(SelectDeviceType::INVALID_TYPE);
    EXPECT_EQ(result1.device_, nullptr);
    auto result2 = routerInfra.GetAppSelectDevice(SelectDeviceType::INVALID_TYPE, TEST_APP_UID_10001);
    EXPECT_EQ(result2.device_, nullptr);

    auto result3 = routerInfra.GetHighestPrioritySelectDevice(SelectDeviceType::MEDIA_INPUT);
    EXPECT_EQ(result3.device_, nullptr);
    auto result4 = routerInfra.GetHighestPrioritySelectDevice(SelectDeviceType::MEDIA_OUTPUT);
    EXPECT_EQ(result4.device_, nullptr);

    routerInfra.UpdatePreferredInputCategory(TEST_APP_UID_10001, PREFERRED_NONE);
    auto result5 = routerInfra.GetHighestPriorityPreferredInputCategory();
    EXPECT_EQ(result5, PREFERRED_NONE);
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_ParamAbrnormal_002,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();

    std::vector<SourceType> sourceTypes = { SourceType::SOURCE_TYPE_MIC };
    auto result1 = routerInfra.HasHighestPriorityRunningSourceType(sourceTypes);
    EXPECT_EQ(result1, false);

    auto result3 = routerInfra.GetHighestPriorityRunningSourceTypes();
    EXPECT_EQ(result3.size(), 0);
    auto result4 = routerInfra.GetHighestPriorityRunningStreamUsages();
    EXPECT_EQ(result4.size(), 0);

    auto result5 = routerInfra.GetStreamSourceType(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    EXPECT_EQ(result5, SourceType::SOURCE_TYPE_INVALID);
    auto result6 = routerInfra.GetStreamStreamUsage(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    EXPECT_EQ(result6, StreamUsage::STREAM_USAGE_INVALID);

    auto result7 = routerInfra.GetStreamSelectDevice(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    EXPECT_EQ(result7, nullptr);
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_ParamAbrnormal_003,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();
    routerInfra.ExcludeDevice(nullptr, MEDIA_OUTPUT_DEVICES);
    routerInfra.UnexcludeDevice(nullptr, MEDIA_OUTPUT_DEVICES);
    auto result1 = routerInfra.IsDeviceExcluded(nullptr, MEDIA_OUTPUT_DEVICES);
    EXPECT_EQ(result1, false);
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_RemoveDeviceByStreamId_001,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();
    constexpr uint32_t sessionId = TEST_STREAM_ID_1;
    auto simpleDesc = std::make_shared<AudioDeviceSimpleDescriptor>(DEVICE_TYPE_MIC,
        INPUT_DEVICE, 100, "00:00:00:00:00:01", "00:00:00:00:00:01");

    routerInfra.UpdateStreamSelectDevice(TEST_APP_UID_10001, sessionId, simpleDesc);
    routerInfra.UpdateStreamDefaultDevice(TEST_APP_UID_10001, sessionId, simpleDesc);

    auto selectDeviceBeforeRemove = routerInfra.GetSelectDevice(sessionId);
    auto defaultDeviceBeforeRemove = routerInfra.GetStreamDefaultDevice(TEST_APP_UID_10001, sessionId);
    ASSERT_NE(selectDeviceBeforeRemove, nullptr);
    ASSERT_NE(defaultDeviceBeforeRemove, nullptr);

    routerInfra.RemoveDeviceByStreamId(sessionId);

    auto selectDeviceAfterRemove = routerInfra.GetSelectDevice(sessionId);
    auto defaultDeviceAfterRemove = routerInfra.GetStreamDefaultDevice(TEST_APP_UID_10001, sessionId);
    EXPECT_EQ(selectDeviceAfterRemove, nullptr);
    EXPECT_EQ(defaultDeviceAfterRemove, nullptr);
}

HWTEST_F(AudioRouterInfraExtraTest, AudioRouterInfraExtraTest_RemoveDeviceByStreamId_002,
    TestSize.Level1)
{
    auto &routerInfra = AudioRouterInfra::GetInstance();
    auto simpleDesc1 = std::make_shared<AudioDeviceSimpleDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO,
        INPUT_DEVICE, 100, "00:00:00:00:00:01", "00:00:00:00:00:01");
    auto simpleDesc2 = std::make_shared<AudioDeviceSimpleDescriptor>(DEVICE_TYPE_MIC,
        INPUT_DEVICE, 101, "00:00:00:00:00:02", "00:00:00:00:00:02");

    routerInfra.UpdateStreamSelectDevice(TEST_APP_UID_10001, TEST_STREAM_ID_1, simpleDesc1);
    routerInfra.UpdateStreamDefaultDevice(TEST_APP_UID_10001, TEST_STREAM_ID_1, simpleDesc1);
    routerInfra.UpdateStreamSelectDevice(TEST_APP_UID_10001, TEST_STREAM_ID_2, simpleDesc2);
    routerInfra.UpdateStreamDefaultDevice(TEST_APP_UID_10001, TEST_STREAM_ID_2, simpleDesc2);

    routerInfra.RemoveDeviceByStreamId(TEST_STREAM_ID_1);

    auto removedSelectDevice = routerInfra.GetSelectDevice(TEST_STREAM_ID_1);
    auto remainingSelectDevice = routerInfra.GetSelectDevice(TEST_STREAM_ID_2);
    auto removedDefaultDevice = routerInfra.GetStreamDefaultDevice(TEST_APP_UID_10001, TEST_STREAM_ID_1);
    auto remainingDefaultDevice = routerInfra.GetStreamDefaultDevice(TEST_APP_UID_10001, TEST_STREAM_ID_2);

    EXPECT_EQ(removedSelectDevice, nullptr);
    EXPECT_EQ(removedDefaultDevice, nullptr);
    ASSERT_NE(remainingSelectDevice, nullptr);
    ASSERT_NE(remainingDefaultDevice, nullptr);
    EXPECT_EQ(remainingSelectDevice->deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(remainingDefaultDevice->deviceType_, DEVICE_TYPE_MIC);
}

}
}
