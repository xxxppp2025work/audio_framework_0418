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

#ifndef LOG_TAG
#define LOG_TAG "WalkieTalkieManagerUnitTest"
#endif

#include "walkie_talkie_manager_unit_test.h"

#include "audio_errors.h"
#include "walkie_talkie_manager.h"
#include "audio_server_log.h"

using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {

constexpr uint32_t TEST_SESSION_ID_1 = 1001;
constexpr uint32_t TEST_SESSION_ID_2 = 1002;

void WalkieTalkieManagerUnitTest::SetUpTestCase(void)
{
    AUDIO_INFO_LOG("WalkieTalkieManagerUnitTest::SetUpTestCase");
}

void WalkieTalkieManagerUnitTest::TearDownTestCase(void)
{
    AUDIO_INFO_LOG("WalkieTalkieManagerUnitTest::TearDownTestCase");
}

void WalkieTalkieManagerUnitTest::SetUp(void)
{
    AUDIO_INFO_LOG("WalkieTalkieManagerUnitTest::SetUp");
}

void WalkieTalkieManagerUnitTest::TearDown(void)
{
    AUDIO_INFO_LOG("WalkieTalkieManagerUnitTest::TearDown");
}

static WalkieTalkieStreamConfig GetDefaultUplinkConfig()
{
    WalkieTalkieStreamConfig config;
    config.streamType = WALKIE_TALKIE_STREAM_UPLINK;
    config.streamParams.samplingRate = SAMPLE_RATE_16000;
    config.streamParams.encoding = ENCODING_PCM;
    config.streamParams.format = SAMPLE_S16LE;
    config.streamParams.channels = MONO;
    config.streamParams.channelLayout = CH_LAYOUT_MONO;
    config.capturerInfo.sourceType = SOURCE_TYPE_WALKIE_TALKIE;
    config.capturerInfo.capturerFlags = 0;
    config.sessionId = 0;
    return config;
}

static WalkieTalkieStreamConfig GetDefaultDownlinkConfig()
{
    WalkieTalkieStreamConfig config;
    config.streamType = WALKIE_TALKIE_STREAM_DOWNLINK;
    config.streamParams.samplingRate = SAMPLE_RATE_16000;
    config.streamParams.encoding = ENCODING_PCM;
    config.streamParams.format = SAMPLE_S16LE;
    config.streamParams.channels = MONO;
    config.streamParams.channelLayout = CH_LAYOUT_MONO;
    config.rendererInfo.contentType = CONTENT_TYPE_SPEECH;
    config.rendererInfo.streamUsage = STREAM_USAGE_WALKIE_TALKIE;
    config.rendererInfo.rendererFlags = 0;
    config.sessionId = 0;
    return config;
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_001_CreateUplinkStream, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultUplinkConfig();
    
    int32_t sessionId = manager.CreateUplinkStream(config);
    EXPECT_GT(sessionId, 0);
    
    WalkieTalkieState state = manager.GetStreamState(sessionId);
    EXPECT_EQ(state, WALKIE_TALKIE_STATE_CREATED);
    
    manager.ReleaseStream(sessionId);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_002_CreateDownlinkStream, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultDownlinkConfig();
    
    int32_t sessionId = manager.CreateDownlinkStream(config);
    EXPECT_GT(sessionId, 0);
    
    WalkieTalkieState state = manager.GetStreamState(sessionId);
    EXPECT_EQ(state, WALKIE_TALKIE_STATE_CREATED);
    
    manager.ReleaseStream(sessionId);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_003_StartUplinkStream, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultUplinkConfig();
    int32_t sessionId = manager.CreateUplinkStream(config);
    ASSERT_GT(sessionId, 0);
    
    int32_t ret = manager.StartStream(sessionId);
    EXPECT_EQ(ret, SUCCESS);
    
    WalkieTalkieState state = manager.GetStreamState(sessionId);
    EXPECT_EQ(state, WALKIE_TALKIE_STATE_STARTED);
    
    manager.StopStream(sessionId);
    manager.ReleaseStream(sessionId);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_004_StartDownlinkStream, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultDownlinkConfig();
    int32_t sessionId = manager.CreateDownlinkStream(config);
    ASSERT_GT(sessionId, 0);
    
    int32_t ret = manager.StartStream(sessionId);
    EXPECT_EQ(ret, SUCCESS);
    
    WalkieTalkieState state = manager.GetStreamState(sessionId);
    EXPECT_EQ(state, WALKIE_TALKIE_STATE_STARTED);
    
    manager.StopStream(sessionId);
    manager.ReleaseStream(sessionId);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_005_StopStream, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultUplinkConfig();
    int32_t sessionId = manager.CreateUplinkStream(config);
    ASSERT_GT(sessionId, 0);
    
    manager.StartStream(sessionId);
    
    int32_t ret = manager.StopStream(sessionId);
    EXPECT_EQ(ret, SUCCESS);
    
    WalkieTalkieState state = manager.GetStreamState(sessionId);
    EXPECT_EQ(state, WALKIE_TALKIE_STATE_STOPPED);
    
    manager.ReleaseStream(sessionId);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_006_ReleaseStream, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultUplinkConfig();
    int32_t sessionId = manager.CreateUplinkStream(config);
    ASSERT_GT(sessionId, 0);
    
    int32_t ret = manager.ReleaseStream(sessionId);
    EXPECT_EQ(ret, SUCCESS);
    
    WalkieTalkieState state = manager.GetStreamState(sessionId);
    EXPECT_EQ(state, WALKIE_TALKIE_STATE_IDLE);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_007_SelectPath, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultDownlinkConfig();
    int32_t sessionId = manager.CreateDownlinkStream(config);
    ASSERT_GT(sessionId, 0);
    
    std::string deviceName = "Speaker";
    int32_t ret = manager.SelectPath(sessionId, deviceName);
    EXPECT_EQ(ret, SUCCESS);
    
    manager.ReleaseStream(sessionId);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_008_GetStreamState_InvalidSession, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieState state = manager.GetStreamState(99999);
    EXPECT_EQ(state, WALKIE_TALKIE_STATE_IDLE);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_009_StartStream_InvalidSession, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    int32_t ret = manager.StartStream(99999);
    EXPECT_NE(ret, SUCCESS);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_010_StopStream_InvalidSession, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    int32_t ret = manager.StopStream(99999);
    EXPECT_NE(ret, SUCCESS);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_011_ReleaseStream_InvalidSession, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    int32_t ret = manager.ReleaseStream(99999);
    EXPECT_NE(ret, SUCCESS);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_012_MultipleStreams, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig uplinkConfig = GetDefaultUplinkConfig();
    int32_t uplinkSessionId = manager.CreateUplinkStream(uplinkConfig);
    ASSERT_GT(uplinkSessionId, 0);
    
    WalkieTalkieStreamConfig downlinkConfig = GetDefaultDownlinkConfig();
    int32_t downlinkSessionId = manager.CreateDownlinkStream(downlinkConfig);
    ASSERT_GT(downlinkSessionId, 0);
    
    EXPECT_NE(uplinkSessionId, downlinkSessionId);
    
    int32_t ret1 = manager.StartStream(uplinkSessionId);
    EXPECT_EQ(ret1, SUCCESS);
    
    int32_t ret2 = manager.StartStream(downlinkSessionId);
    EXPECT_EQ(ret2, SUCCESS);
    
    WalkieTalkieState state1 = manager.GetStreamState(uplinkSessionId);
    EXPECT_EQ(state1, WALKIE_TALKIE_STATE_STARTED);
    
    WalkieTalkieState state2 = manager.GetStreamState(downlinkSessionId);
    EXPECT_EQ(state2, WALKIE_TALKIE_STATE_STARTED);
    
    manager.StopStream(uplinkSessionId);
    manager.StopStream(downlinkSessionId);
    manager.ReleaseStream(uplinkSessionId);
    manager.ReleaseStream(downlinkSessionId);
}

HWTEST(WalkieTalkieManagerUnitTest, WalkieTalkieManager_013_StreamLifecycle, TestSize.Level1)
{
    WalkieTalkieManager &manager = WalkieTalkieManager::GetInstance();
    
    WalkieTalkieStreamConfig config = GetDefaultDownlinkConfig();
    
    int32_t sessionId = manager.CreateDownlinkStream(config);
    ASSERT_GT(sessionId, 0);
    EXPECT_EQ(manager.GetStreamState(sessionId), WALKIE_TALKIE_STATE_CREATED);
    
    EXPECT_EQ(manager.StartStream(sessionId), SUCCESS);
    EXPECT_EQ(manager.GetStreamState(sessionId), WALKIE_TALKIE_STATE_STARTED);
    
    EXPECT_EQ(manager.StopStream(sessionId), SUCCESS);
    EXPECT_EQ(manager.GetStreamState(sessionId), WALKIE_TALKIE_STATE_STOPPED);
    
    EXPECT_EQ(manager.ReleaseStream(sessionId), SUCCESS);
    EXPECT_EQ(manager.GetStreamState(sessionId), WALKIE_TALKIE_STATE_IDLE);
}

} 
} 
