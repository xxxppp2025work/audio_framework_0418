/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either
 * express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "app_select_router_unit_test.h"
#include "audio_errors.h"
#include "audio_policy_log.h"
#include "audio_policy_server.h"
#include "audio_policy_service.h"

#include <memory>
#include <vector>

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AppSelectRouterUnitTest::SetUpTestCase(void) {}
void AppSelectRouterUnitTest::TearDownTestCase(void) {}
void AppSelectRouterUnitTest::SetUp(void) {}
void AppSelectRouterUnitTest::TearDown(void) {}

HWTEST(AppSelectRouterUnitTest, GetMediaRenderDevice_001, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1001;
    auto result = appSelectRouter.GetMediaRenderDevice(STREAM_USAGE_MEDIA, clientUID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetMediaRenderDevice_002, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1002;
    auto result = appSelectRouter.GetMediaRenderDevice(STREAM_USAGE_RINGTONE, clientUID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetMediaRenderDevice_003, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1003;
    auto result = appSelectRouter.GetMediaRenderDevice(STREAM_USAGE_VOICE_RINGTONE, clientUID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetCallRenderDevice_001, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    StreamUsage streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    int32_t clientUID = 1001;
    auto result = appSelectRouter.GetCallRenderDevice(streamUsage, clientUID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetCallRenderDevice_002, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    StreamUsage streamUsage = STREAM_USAGE_VOICE_MESSAGE;
    int32_t clientUID = 1002;
    auto result = appSelectRouter.GetCallRenderDevice(streamUsage, clientUID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetCallCaptureDevice_001, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    SourceType sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    int32_t clientUID = 1001;
    uint32_t sessionID = 100;
    auto result = appSelectRouter.GetCallCaptureDevice(sourceType, clientUID, sessionID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetCallCaptureDevice_002, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    SourceType sourceType = SOURCE_TYPE_VOICE_RECOGNITION;
    int32_t clientUID = 1002;
    uint32_t sessionID = 200;
    auto result = appSelectRouter.GetCallCaptureDevice(sourceType, clientUID, sessionID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetRingRenderDevices_001, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1001;
    vector<shared_ptr<AudioDeviceDescriptor>> descs = 
        appSelectRouter.GetRingRenderDevices(STREAM_USAGE_RINGTONE, clientUID);
    EXPECT_EQ(descs.size(), 0);
}

HWTEST(AppSelectRouterUnitTest, GetRingRenderDevices_002, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1002;
    vector<shared_ptr<AudioDeviceDescriptor>> descs = 
        appSelectRouter.GetRingRenderDevices(STREAM_USAGE_VOICE_RINGTONE, clientUID);
    EXPECT_EQ(descs.size(), 0);
}

HWTEST(AppSelectRouterUnitTest, GetRingRenderDevices_003, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1003;
    vector<shared_ptr<AudioDeviceDescriptor>> descs = 
        appSelectRouter.GetRingRenderDevices(STREAM_USAGE_ALARM, clientUID);
    EXPECT_EQ(descs.size(), 0);
}

HWTEST(AppSelectRouterUnitTest, GetRecordCaptureDevice_001, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    SourceType sourceType = SOURCE_TYPE_MIC;
    int32_t clientUID = 1001;
    uint32_t sessionID = 100;
    auto result = appSelectRouter.GetRecordCaptureDevice(sourceType, clientUID, sessionID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetRecordCaptureDevice_002, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    SourceType sourceType = SOURCE_TYPE_VOICE_RECOGNITION;
    int32_t clientUID = 1002;
    uint32_t sessionID = 200;
    auto result = appSelectRouter.GetRecordCaptureDevice(sourceType, clientUID, sessionID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetRecordCaptureDevice_003, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    SourceType sourceType = SOURCE_TYPE_VOICE_TRANSCRIPTION;
    int32_t clientUID = 1003;
    uint32_t sessionID = 300;
    auto result = appSelectRouter.GetRecordCaptureDevice(sourceType, clientUID, sessionID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetToneRenderDevice_001, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1001;
    auto result = appSelectRouter.GetToneRenderDevice(STREAM_USAGE_MEDIA, clientUID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetToneRenderDevice_002, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1002;
    auto result = appSelectRouter.GetToneRenderDevice(STREAM_USAGE_RINGTONE, clientUID);
    EXPECT_NE(result, nullptr);
}

HWTEST(AppSelectRouterUnitTest, GetToneRenderDevice_003, TestSize.Level3)
{
    AppSelectRouter appSelectRouter;
    int32_t clientUID = 1003;
    auto result = appSelectRouter.GetToneRenderDevice(STREAM_USAGE_VOICE_RINGTONE, clientUID);
    EXPECT_NE(result, nullptr);
}

} // namespace AudioStandard
} // namespace OHOS
