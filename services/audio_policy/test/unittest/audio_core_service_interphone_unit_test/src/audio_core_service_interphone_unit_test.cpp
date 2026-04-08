/*
 * Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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

#include "audio_core_service.h"
#include "audio_policy_server.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_stream_info.h"
#include "audio_errors.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioCoreServiceInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name   : AudioCoreServiceInterphone_IsStreamSupportOutputInterPhone_001
 * @tc.number : IsStreamSupportOutputInterPhone_001
 * @tc.desc   : Test IsStreamSupportOutputInterPhone with STREAM_USAGE_INTERPHONE
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, IsStreamSupportOutputInterPhone_001, TestSize.Level1)
{
    AudioCoreService coreService;
    
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_INTERPHONE;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    
    bool result = coreService.IsStreamSupportOutputInterPhone(streamDesc);
    
    EXPECT_TRUE(result);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_IsStreamSupportOutputInterPhone_002
 * @tc.number : IsStreamSupportOutputInterPhone_002
 * @tc.desc   : Test IsStreamSupportOutputInterPhone with other stream usages
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, IsStreamSupportOutputInterPhone_002, TestSize.Level1)
{
    AudioCoreService coreService;
    
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    streamDesc->audioModePlayback;
    
    bool result = coreService.IsStreamSupportOutputInterPhone(streamDesc);
    
    EXPECT_FALSE(result);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_ForceStopInterphoneRenderer_001
 * @tc.number : ForceStopInterphoneRenderer_001
 * @tc.desc   : Test ForceStopInterphoneRenderer when interphone stream is active
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, ForceStopInterphoneRenderer_001, TestSize.Level1)
{
    AudioCoreService coreService;
    
    int32_t result = coreService.ForceStopInterphoneRenderer();
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_SetFlagForSpecialStream_001
 * @tc.number : SetFlagForSpecialStream_001
 * @tc.desc   : Test SetFlagForSpecialStream with STREAM_USAGE_INTERPHONE
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, SetFlagForSpecialStream_001, TestSize.Level1)
{
    AudioCoreService coreService;
    
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_INTERPHONE;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    
    uint32_t audioFlag = 0;
    int32_t result = coreService.SetFlagForSpecialStream(streamDesc, audioFlag);
    
    EXPECT_EQ(result, SUCCESS);
    EXPECT_NE(audioFlag & AUDIO_OUTPUT_FLAG_INTERPHONE, 0);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_SetFlagForSpecialStream_002
 * @tc.number : SetFlagForSpecialStream_002
 * @tc.desc   : Test SetFlagForSpecialStream with SOURCE_TYPE_INTERPHONE
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, SetFlagForSpecialStream_002, TestSize.Level1)
{
    AudioCoreService coreService;
    
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_INTERPHONE;
    streamDesc->audioMode_ = AUDIO_MODE_RECORD;
    
    uint32_t audioFlag = 0;
    int32_t result = coreService.SetFlagForSpecialStream(streamDesc, audioFlag);
    
    EXPECT_EQ(result, SUCCESS);
    EXPECT_NE(audioFlag & AUDIO_INPUT_FLAG_INTERPHONE, 0);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_SetFlagForSpecialStream_003
 * @tc.number : SetFlagForSpecialStream_003
 * @tc.desc   : Test SetFlagForSpecialStream with normal stream usage
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, SetFlagForSpecialStream_003, TestSize.Level1)
{
    AudioCoreService coreService;
    
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MUSIC;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    
    uint32_t audioFlag = 0;
    int32_t result = coreService.SetFlagForSpecialStream(streamDesc, audioFlag);
    
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(audioFlag & AUDIO_OUTPUT_FLAG_INTERPHONE, 0);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_CreateRendererClient_001
 * @tc.number : CreateRendererClient_001
 * @tc.desc   : Test CreateRendererClient with STREAM_USAGE_INTERPHONE flag check
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, CreateRendererClient_001, TestSize.Level1)
{
    AudioCoreService coreService;
    
    AudioRendererInfo rendererInfo;
    rendererInfo.streamUsage = STREAM_USAGE_INTERPHONE;
    rendererInfo.rendererFlags = AUDIO_FLAG_INTERPHONE_VOIP;
    
    uint32_t sessionId = 0;
    int32_t result = coreService.CreateRendererClient(rendererInfo, sessionId);
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_CreateCapturerClient_001
 * @tc.number : CreateCapturerClient_001
 * @tc.desc   : Test CreateCapturerClient with SOURCE_TYPE_INTERPHONE flag check
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, CreateCapturerClient_001, TestSize.Level1)
{
    AudioCoreService coreService;
    
    AudioCapturerInfo capturerInfo;
    capturerInfo.sourceType = SOURCE_TYPE_INTERPHONE;
    
    uint32_t sessionId = 0;
    int32_t result = coreService.CreateCapturerClient(capturerInfo, sessionId);
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_StartClient_001
 * @tc.number : StartClient_001
 * @tc.desc   : Test StartClient with INTERPHONE stream forced stop logic
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, StartClient_001, TestSize.Level1)
{
    AudioCoreService coreService;
    
    uint32_t sessionId = 1;
    int32_t result = coreService.StartClient(sessionId);
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioCoreServiceInterphone_StopClient_001
 * @tc.number : StopClient_001
 * @tc.desc   : Test StopClient with INTERPHONE stream
 */
HWTEST_F(AudioCoreServiceInterphoneUnitTest, StopClient_001, TestSize.Level1)
{
    AudioCoreService coreService;
    
    uint32_t sessionId = 1;
    int32_t result = coreService.StopClient(sessionId);
    
    EXPECT_EQ(result, SUCCESS);
}

} // namespace AudioStandard
} // namespace OHOS