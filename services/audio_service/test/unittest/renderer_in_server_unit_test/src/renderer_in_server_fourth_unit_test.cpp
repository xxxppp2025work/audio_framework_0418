/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include "renderer_in_server_fourth_unit_test.h"
#include "audio_static_buffer_provider.h"
#include "audio_static_buffer_processor.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

static std::shared_ptr<IStreamListener> stateListener;
static std::shared_ptr<StreamListenerHolder> streamListenerHolder = std::make_shared<StreamListenerHolder>();
static std::shared_ptr<RendererInServer> rendererInServer;
static std::weak_ptr<IStreamListener> streamListener;

static AudioProcessConfig processConfig;
static BufferDesc bufferDesc;

static AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
    AudioChannelLayout::CH_LAYOUT_UNKNOWN);

void RendererInServerFourthUnitTest::SetUpTestCase(void) {}

void RendererInServerFourthUnitTest::TearDownTestCase(void)
{
    stateListener.reset();
    streamListenerHolder.reset();
    rendererInServer.reset();
    streamListener.reset();
}

void RendererInServerFourthUnitTest::SetUp(void)
{
    processConfig.deviceType = DEVICE_TYPE_WIRED_HEADSET;
    processConfig.streamInfo = testStreamInfo;
    processConfig.streamType = STREAM_MUSIC;
    processConfig.rendererInfo.pipeType = PIPE_TYPE_OUT_DIRECT_NORMAL;
    processConfig.rendererInfo.rendererFlags = AUDIO_FLAG_VOIP_DIRECT;
    streamListener = streamListenerHolder;
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
}

void RendererInServerFourthUnitTest::TearDown(void) {}

void InitAudioProcessConfig(AudioStreamInfo streamInfo, DeviceType deviceType = DEVICE_TYPE_WIRED_HEADSET,
    int32_t rendererFlags = AUDIO_FLAG_NORMAL, AudioStreamType streamType = STREAM_DEFAULT)
{
    processConfig = {};
    processConfig.streamInfo = streamInfo;
    processConfig.deviceType = deviceType;
    processConfig.rendererInfo = {};
    processConfig.capturerInfo = {};
    processConfig.rendererInfo.rendererFlags = rendererFlags;
    processConfig.streamType = streamType;
}

/**
 * @tc.name  : Test UpdateStreamInfo API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerUpdateStreamInfo_001
 * @tc.desc  : Test UpdateStreamInfo when checkCount_ is 0.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerUpdateStreamInfo_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->checkCount_ = 0;
    rendererInServer->UpdateStreamInfo();
    EXPECT_EQ(1, rendererInServer->checkCount_);
}

/**
 * @tc.name  : Test UpdateStreamInfo API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerUpdateStreamInfo_002
 * @tc.desc  : Test UpdateStreamInfo when checkCount_ equals audioCheckFreq_.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerUpdateStreamInfo_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->checkCount_ = 100;
    rendererInServer->audioCheckFreq_ = 100;
    rendererInServer->UpdateStreamInfo();
    EXPECT_EQ(101, rendererInServer->checkCount_);
}

/**
 * @tc.name  : Test RemoveStreamInfo API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerRemoveStreamInfo_001
 * @tc.desc  : Test RemoveStreamInfo interface.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerRemoveStreamInfo_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->checkCount_ = 10;
    rendererInServer->RemoveStreamInfo();
    EXPECT_EQ(0, rendererInServer->checkCount_);
}

/**
 * @tc.name  : Test ConfigFixedSizeBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerConfigFixedSizeBuffer_001
 * @tc.desc  : Test ConfigFixedSizeBuffer when byteSizePerFrame_ is 0.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerConfigFixedSizeBuffer_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, AUDIO_CHANNEL_ERROR_0,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->stream_ = std::make_shared<ProRendererStreamImpl>(processConfig, true);
    int32_t ret = rendererInServer->ConfigFixedSizeBuffer();
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test ConfigServerBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerConfigServerBuffer_003
 * @tc.desc  : Test ConfigServerBuffer when audioServerBuffer_ is already configured.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerConfigServerBuffer_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    ret = rendererInServer->ConfigServerBuffer();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test ConfigServerBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerConfigServerBuffer_004
 * @tc.desc  : Test ConfigServerBuffer when engineTotalSizeInFrame_ is 0.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerConfigServerBuffer_004, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLING_RATE_ERROR_0, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->stream_ = std::make_shared<ProRendererStreamImpl>(processConfig, true);
    int32_t ret = rendererInServer->ConfigServerBuffer();
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
 * @tc.name  : Test ConfigServerBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerConfigServerBuffer_005
 * @tc.desc  : Test ConfigServerBuffer with AUDIO_FLAG_3DA_DIRECT and ENCODING_AUDIOVIVID.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerConfigServerBuffer_005, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_AUDIOVIVID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_3DA_DIRECT);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->stream_ = std::make_shared<ProRendererStreamImpl>(processConfig, true);
    int32_t ret = rendererInServer->ConfigServerBuffer();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test ProcessManagerType API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerProcessManagerType_001
 * @tc.desc  : Test ProcessManagerType with AUDIO_OUTPUT_FLAG_HD|AUDIO_OUTPUT_FLAG_DIRECT.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerProcessManagerType_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->processConfig_.rendererInfo.audioFlag = AUDIO_OUTPUT_FLAG_HD | AUDIO_OUTPUT_FLAG_DIRECT;
    rendererInServer->ProcessManagerType();
    EXPECT_EQ(DIRECT_PLAYBACK, rendererInServer->managerType_);
}

/**
 * @tc.name  : Test ProcessManagerType API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerProcessManagerType_002
 * @tc.desc  : Test ProcessManagerType with HWDecodingType.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerProcessManagerType_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_AAC, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->ProcessManagerType();
    EXPECT_EQ(HWDECODING_PLAYBACK, rendererInServer->managerType_);
}

/**
 * @tc.name  : Test ProcessManagerType API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerProcessManagerType_003
 * @tc.desc  : Test ProcessManagerType with AUDIO_FLAG_3DA_DIRECT and ENCODING_AUDIOVIVID.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerProcessManagerType_003, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_AUDIOVIVID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_3DA_DIRECT);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->ProcessManagerType();
    EXPECT_EQ(AUDIO_VIVID_3DA_DIRECT_PLAYBACK, rendererInServer->managerType_);
}

/**
 * @tc.name  : Test OnStatusUpdateExt API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnStatusUpdateExt_001
 * @tc.desc  : Test OnStatusUpdateExt when status_ is not I_STATUS_DRAINING.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerOnStatusUpdateExt_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->status_ = I_STATUS_STARTED;
    rendererInServer->OnStatusUpdateExt(OPERATION_DRAINED, streamListenerHolder);
    EXPECT_EQ(I_STATUS_STARTED, rendererInServer->status_);
}

/**
 * @tc.name  : Test HandleOperationStarted API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerHandleOperationStarted_001
 * @tc.desc  : Test HandleOperationStarted when standByEnable_ is true.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerHandleOperationStarted_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->standByEnable_ = true;
    rendererInServer->HandleOperationStarted();
    EXPECT_FALSE(rendererInServer->standByEnable_);
}

/**
 * @tc.name  : Test ReConfigDupStreamCallback API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerReConfigDupStreamCallback_001
 * @tc.desc  : Test ReConfigDupStreamCallback when offloadEnable_ is true.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerReConfigDupStreamCallback_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->offloadEnable_ = true;
    rendererInServer->dupSpanSizeInFrame_ = 100;
    rendererInServer->dupByteSizePerFrame_ = 4;
    rendererInServer->ReConfigDupStreamCallback();
    EXPECT_TRUE(rendererInServer->offloadEnable_);
}

/**
 * @tc.name  : Test ReConfigDupStreamCallback API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerReConfigDupStreamCallback_002
 * @tc.desc  : Test ReConfigDupStreamCallback when dupTotalSizeInFrame_ is same.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerReConfigDupStreamCallback_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->offloadEnable_ = true;
    rendererInServer->dupSpanSizeInFrame_ = 100;
    rendererInServer->dupByteSizePerFrame_ = 4;
    rendererInServer->dupTotalSizeInFrame_ = 35000;
    rendererInServer->ReConfigDupStreamCallback();
    EXPECT_EQ(35000, rendererInServer->dupTotalSizeInFrame_);
}

/**
 * @tc.name  : Test ReConfigDupStreamCallback API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerReConfigDupStreamCallback_003
 * @tc.desc  : Test ReConfigDupStreamCallback when buffer size exceeds MAX_INNERCAP_BUFFER_SIZE.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerReConfigDupStreamCallback_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->offloadEnable_ = true;
    rendererInServer->dupSpanSizeInFrame_ = 1000000;
    rendererInServer->dupByteSizePerFrame_ = 4;
    rendererInServer->ReConfigDupStreamCallback();
    EXPECT_GT(1000000, rendererInServer->dupTotalSizeInFrame_);
}

/**
 * @tc.name  : Test PauseDirectStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPauseDirectStream_001
 * @tc.desc  : Test PauseDirectStream with DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerPauseDirectStream_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->managerType_ = DIRECT_PLAYBACK;
    rendererInServer->PauseDirectStream();
}

/**
 * @tc.name  : Test PauseDirectStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPauseDirectStream_002
 * @tc.desc  : Test PauseDirectStream with VOIP_PLAYBACK.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerPauseDirectStream_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->managerType_ = VOIP_PLAYBACK;
    rendererInServer->PauseDirectStream();
}

/**
 * @tc.name  : Test PauseDirectStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPauseDirectStream_003
 * @tc.desc  : Test PauseDirectStream with EAC3_PLAYBACK.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerPauseDirectStream_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->managerType_ = EAC3_PLAYBACK;
    rendererInServer->PauseDirectStream();
}

/**
 * @tc.name  : Test ShouldEnableStandBy API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerShouldEnableStandBy_001
 * @tc.desc  : Test ShouldEnableStandBy when conditions are met.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerShouldEnableStandBy_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->standByCounter_ = 50;
    rendererInServer->lastWriteTime_ = ClockTime::GetCurCurNano() - 2000000000;
    rendererInServer->offloadEnable_ = false;
    bool result = rendererInServer->ShouldEnableStandBy();
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : Test ShouldEnableStandBy API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerShouldEnableStandBy_002
 * @tc.desc  : Test ShouldEnableStandBy with offloadEnable_ true.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerShouldEnableStandBy_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->standByCounter_ = 400;
    rendererInServer->lastWriteTime_ = ClockTime::GetCurNano() - 9000000000;
    rendererInServer->offloadEnable_ = true;
    bool result = rendererInServer->ShouldEnableStandBy();
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : Test ShouldEnableStandBy API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerShouldEnableStandBy_003
 * @tc.desc  : Test ShouldEnableStandBy when conditions are not met.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerShouldEnableStandBy_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->standByCounter_ = 10;
    rendererInServer->lastWriteTime_ = ClockTime::GetCurNano() - 500000000;
    rendererInServer->offloadEnable_ = false;
    bool result = rendererInServer->ShouldEnableStandBy();
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test GetStandbyStatus API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetStandbyStatus_002
 * @tc.desc  : Test GetStandbyStatus when standByEnable_ is true.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerGetStandbyStatus_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->standByEnable_ = true;
    rendererInServer->enterStandbyTime_ = 123456;
    bool isStandby = false;
    int64_t enterStandbyTime = 0;
    int ret = rendererInServer->GetStandbyStatus(isStandby, enterStandbyTime);
    EXPECT_EQ(SUCCESS, ret);
    EXPECT_TRUE(isStandby);
    EXPECT_EQ(123456, enterStandbyTime);
}

/**
 * @tc.name  : Test HandleOperationStopped API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerHandleOperationStopped_001
 * @tc.desc  1 : Test HandleOperationStopped interface.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerHandleOperationStopped_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->HandleOperationStopped(RENDERER_STAGE_STOP_OK);
}

/**
 * @tc.name  : Test IsInvalidBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerIsInvalidBuffer_001
 * @tc.desc  : Test IsInvalidBuffer with SAMPLE_U8 and zero value.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerIsInvalidBuffer_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_U8, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    uint8_t buffer = 0;
    bool result = rendererInServer->IsInvalidBuffer(&buffer, 1);
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : Test IsInvalidBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerIsInvalidBuffer_002
 * @tc.desc  : Test IsInvalidBuffer with SAMPLE_U8 and non-zero value.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerIsInvalidBuffer_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_U8, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    uint8_t buffer = 1;
    bool result = rendererInServer->IsInvalidBuffer(&buffer, 1);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test IsInvalidBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerIsInvalidBuffer_003
 * @tc.desc  : Test IsInvalidBuffer with SAMPLE_S16LE and zero value.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerIsInvalidBuffer_003, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    int16_t buffer = 0;
    bool result = rendererInServer->IsInvalidBuffer(reinterpret_cast<uint8_t*>(&buffer), 2);
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : Test IsInvalidBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerIsInvalidBuffer_004
 * @tc.desc  : Test IsInvalidBuffer with SAMPLE_S16LE and non-zero value.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerIsInvalidBuffer_004, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    int16_t buffer = 1;
    bool result = rendererInServer->IsInvalidBuffer(reinterpret_cast<uint8_t*>(&buffer), 2);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test IsInvalidBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerIsInvalidBuffer_005
 * @tc.desc  : Test IsInvalidBuffer with unsupported format.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerIsInvalidBuffer_005, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    uint8_t buffer = 0;
    bool result = rendererInServer->IsInvalidBuffer(&buffer, 1);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test PrepareOutputBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPrepareOutputBuffer_001
 * @tc.desc  : Test PrepareOutputBuffer when buffer length is sufficient.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerPrepareOutputBuffer_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    uint8_t buffer[100] = {0};
    RingBufferWrapper ringBufferDesc = {
        .basicBufferDescs = {{
            {buffer, 100},
            {}
        }},
        .dataLength = 50
    };

    BufferDesc result = rendererInServer->PrepareOutputBuffer(ringBufferDesc);
    EXPECT_EQ(buffer, result.buffer);
    EXPECT_EQ(50, result.dataLength);
}

/**
 * @tc.name  : Test PrepareOutputBuffer API
 * @tc.type   FUNC
 * @tc.number: RendererInServerPrepareOutputBuffer_002
 * @tc.desc  : Test PrepareOutputBuffer when buffer length is insufficient.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerPrepareOutputBuffer_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    uint8_t buffer[50] = {0};
    RingBufferWrapper ringBufferDesc = {
        .basicBufferDescs = {{
            {buffer, 50},
            {}
        }},
        .dataLength = 100
    };

    BufferDesc result = rendererInServer->PrepareOutputBuffer(ringBufferDesc);
    EXPECT_NE(buffer, result.buffer);
    EXPECT_EQ(100, result.dataLength);
}

/**
 * @tc.name  : Test OnWriteDataFinish API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnWriteDataFinish_001
 * @tc.desc  : Test OnWriteDataFinish interface.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerOnWriteDataFinish_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->standByCounter_ = 10;
    rendererInServer->OnWriteDataFinish();
    EXPECT_EQ(0, rendererInServer->standByCounter_);
}

/**
 * @tc.name  : Test WriteDataInStaticMode API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerWriteDataInStaticMode_001
 * @tc.desc  : Test WriteDataInStaticMode when requestDataLen is 0.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerWriteDataInStaticMode_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->byteSizePerFrame_ = 4;
    rendererInServer->staticBufferProvider_ = std::make_shared<AudioStaticBufferProvider>();
    int8_t buffer[100] = {0};
    int32_t ret = rendererInServer->WriteDataInStaticMode(buffer, 0);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test WriteDataInStaticMode API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerWriteDataInStaticMode_002
 * @tc.desc  : Test WriteDataInStaticMode when GetDataFromStaticBuffer fails.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerWriteDataInStaticMode_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->byteSizePerFrame_ = 4;
    rendererInServer->staticBufferProvider_ = std::make_shared<AudioStaticBufferProvider>();
    int8_t buffer[100] = {0};
    int32_t ret = rendererInServer->WriteDataInStaticMode(buffer, 100);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test RequestHandleData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerRequestHandleData_001
 * @tc.desc  : Test RequestHandleData when managerType_ is not HWDECODING_PLAYBACK.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerRequestHandleData_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->managerType_ = PLAYBACK;
    ret = rendererInServer->RequestHandleData(0, 100);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test RequestHandleData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerRequestHandleData_002
 * @tc.desc  : Test RequestHandleData when size exceeds FIXED_BUFFER_SIZE.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerRequestHandleData_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->managerType_ = HWDECODING_PLAYBACK;
    ret = rendererInServer->RequestHandleData(0, 5000000);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
 * @tc.name  : Test UpdateWriteIndex API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerUpdateWriteIndex_003
 * @tc.desc  : Test UpdateWriteIndex with managerType_ not PLAYBACK.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerUpdateWriteIndex_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->managerType_ = DIRECT_PLAYBACK;
    rendererInServer->stream_ = std::make_shared<ProRendererStreamImpl>(processConfig, true);
    int32_t ret = rendererInServer->UpdateWriteIndex();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test GetAudioPosition API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetAudioPosition_001
 * @tc.desc  : Test GetAudioPosition when lastTarget_ is INJECT_TO_VOICE_COMMUNICATION_CAPTURE.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerGetAudioPosition_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->lastTarget_ = INJECT_TO_VOICE_COMMUNICATION_CAPTURE;
    uint64_t framePos = 0;
    uint64_t timestamp = 0;
    uint64_t latency = 0;
    int32_t ret = rendererInServer->GetAudioPosition(framePos, timestamp, latency, 0);
    EXPECT_EQ(ERR_ILLEGAL_STATE, ret);
}

/**
 * @tc.name  : Test GetAudioPosition API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetAudioPosition_002
 * @tc.desc  : Test GetAudioPosition when status_ is I_STATUS_STOPPED.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerGetAudioPosition_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->status_ = I_STATUS_STOPPED;
    uint64_t framePos = 0;
    uint64_t timestamp = 0;
    uint64_t latency = 0;
    ret = rendererInServer->GetAudioPosition(framePos, timestamp, latency, 0);
    EXPECT_EQ(ERR_ILLEGAL_STATE, ret);
}

/**
 * @tc.name  : Test GetSpeedPosition API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetSpeedPosition_001
 * @tc.desc  : Test GetSpeedPosition when status_ is I_STATUS_STOPPED.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerGetSpeedPosition_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    rendererInServer->status_ = I_STATUS_STOPPED;
    uint64_t framePos = 0;
    uint64_t timestamp = 0;
    uint64_t latency = 0;
    ret = rendererInServer->GetSpeedPosition(framePos, timestamp, latency, 0);
    EXPECT_EQ(ERR_ILLEGAL_STATE, ret);
}

/**
 * @tc.name  : Test SetRate API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetRate_001
 * @tc.desc  : Test SetRate with isStatic true and same rate.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerSetRate_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    processConfig.rendererInfo.isStatic = true;
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->audioRenderRate_ = AUDIO_RENDERER_RATE_10000;
    int32_t ret = rendererInServer->SetRate(AUDIO_RENDERER_RATE_10000);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetRate API
 * @tc.type   FUNC
 * @tc.number: RendererInServerSetRate_002
 * @tc.desc  : Test SetRate with isStatic true and different rate.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerSetRate_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    processConfig.rendererInfo.isStatic = true;
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->audioRenderRate_ = AUDIO_RENDERER_RATE_10000;
    rendererInServer->staticBufferProvider_ = std::make_shared<AudioStaticBufferProvider>();
    int32_t ret = rendererInServer->SetRate(AUDIO_RENDERER_RATE_12500);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test SetLowPowerVolume API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetLowPowerVolume_002
 * @tc.desc  : Test SetLowPowerVolume with invalid volume.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerSetLowPowerVolume_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    float volume = -0.5f;
    int32_t ret = rendererInServer->SetLowPowerVolume(volume);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
 * @tc.name  : Test SetLowPowerVolume API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetLowPowerVolume_003
 * @tc.desc  : Test SetLowPowerVolume with volume exceeding MAX_FLOAT_VOLUME.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerSetLowPowerVolume_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    float volume = 2.0f;
    int32_t ret = rendererInServer->SetLowPowerVolume(volume);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
 * @tc.name  : Test SetAudioEffectMode API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetAudioEffectMode_001
 * @tc.desc  : Test SetAudioEffectMode when isDualToneEnabled_ is true.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerSetAudioEffectMode_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->isDualToneEnabled_ = true;
    int32_t ret = rendererInServer->SetAudioEffectMode(EFFECT_NONE);
    EXPECT_EQ(SUCCESS, ret);
    EXPECT_EQ(EFFECT_NONE, rendererInServer->effectModeWhenDual_);
}

/**
 * @tc.name  : Test EnableInnerCap API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerEnableInnerCap_001
 * @tc.desc  : Test EnableInnerCap with AUDIO_FLAG_3DA_DIRECT.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerEnableInnerCap_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_3DA_DIRECT);
    rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->EnableInnerCap(1);
    EXPECT_EQ(ERR_NOT_SUPPORTED, ret);
}

/**
 * @tc.name  : Test DisableInnerCapHandle API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDisableInnerCapHandle_001
 * @tc.desc  : Test DisableInnerCapHandle when captureInfos_ does not contain innerCapId.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerDisableInnerCapHandle_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    int32_t ret = rendererInServer->DisableInnerCapHandle(1);
    EXPECT_EQ(ERR_INVALID_OPERATION, ret);
}

/**
 * @tc.name  : Test DisableInnerCapHandle API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDisableInnerCapHandle_002
 * @tc.desc  : Test DisableInnerCapHandle when isInnerCapEnabled is false.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerDisableInnerCapHandle_002, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->captureInfos_[1].isInnerCapEnabled = false;
    int32_t ret = rendererInServer->DisableInnerCapHandle(1);
    EXPECT_EQ(ERR_INVALID_OPERATION, ret);
}

/**
 * @tc.name  : Test InitDupStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupStream_003
 * @tc.desc  : Test InitDupStream when already enabled.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerInitDupStream_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->captureInfos_[1].isInnerCapEnabled = true;
    int32_t ret = rendererInServer->InitDupStream(1);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test DisableDualToneInner API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDisableDualToneInner_001
 * @tc.desc  : Test DisableDualToneInner interface.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerDisableDualToneInner_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->isDualToneEnabled_ = true;
    rendererInServer->dualToneStreamIndex_ = 100;
    int32_t ret = rendererInServer->DisableDualToneInner();
    EXPECT_EQ(ERROR, ret);
}

/**
 * @tc.name  : Test DisableDualTone API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDisableDualTone_001
 * @tc.desc  : Test DisableDualTone when isDualToneEnabled_ is false.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerDisableDualTone_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->isDualToneEnabled_ = false;
    int32_t ret = rendererInServer->DisableDualTone();
    EXPECT_EQ(ERR_INVALID_OPERATION, ret);
}

/**
 * @tc.name  : Test PreDualToneBufferSilenceForOffload API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPreDualToneBufferSilenceForOffload_001
 * @tc.desc  : Test PreDualToneBufferSilenceForOffload when offloadEnable_ is false.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerPreDualToneBufferSilenceForOffload_001, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->offloadEnable_ = false;
    rendererInServer->PreDualToneBufferSilenceForOffload();
}

/**
 * @tc.name  : Test EnableDualTone API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerEnableDualTone_003
 * @tc.desc  : Test EnableDualTone when already enabled with same sink.
 */
HWTEST_F(RendererInServerFourthUnitTest, RendererInServerEnableDualTone_003, TestSize.Level1)
{
    EXPECT_NE(nullptr, rendererInServer);

    rendererInServer->isDualToneEnabled_ = true;
    rendererInServer->dupSinkName_ = "Speaker";
    int32_t ret = rendererInServer->EnableDualTone("Speaker");
    EXPECT_EQ(SUCCESS, ret);
}

}

} // namespace AudioStandard
} // namespace OHOS
