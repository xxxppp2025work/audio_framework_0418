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

#include "renderer_in_server_third_unit_test.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
const uint32_t TEST_STREAMINDEX = 64;
const uint64_t TEST_LATENCY = 123456;
const uint64_t TEST_FRAMEPOS = 123456;
const uint64_t TEST_TIMESTAMP = 111111;
const float IN_VOLUME_RANGE = 0.5f;
const uint32_t TEST_BUFLENGTH = 10;
const int32_t TEST_DUP_OFFLOAD_LEN = 7000; // 7000 -> 7000ms
const int32_t TEST_DUP_COMMON_LEN = 440; // 400 -> 440ms
const int32_t TEST_DUP_DEFAULT_LEN = 20; // 20 -> 20ms
static const size_t TEST_MAX_INNERCAP_BUFFER_SIZE = 16 * 1024 * 1024;

static std::shared_ptr<IStreamListener> stateListener;
static std::shared_ptr<StreamListenerHolder> streamListenerHolder = std::make_shared<StreamListenerHolder>();
static std::shared_ptr<RendererInServer> g_rendererInServer;
static std::shared_ptr<OHAudioBuffer> buffer;
static std::weak_ptr<IStreamListener> streamListener;

static AudioProcessConfig processConfig;
static BufferDesc bufferDesc;

static AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
    AudioChannelLayout::CH_LAYOUT_UNKNOWN);

void RendererInServerThirdUnitTest::SetUpTestCase(void) {}

void RendererInServerThirdUnitTest::TearDownTestCase(void)
{
    stateListener.reset();
    streamListenerHolder.reset();
    g_rendererInServer.reset();
    buffer.reset();
    streamListener.reset();
}

void RendererInServerThirdUnitTest::SetUp(void)
{
    // input testcase setup step，setup invoked before each testcases
    processConfig.deviceType = DEVICE_TYPE_WIRED_HEADSET;
    processConfig.streamInfo = testStreamInfo;
    processConfig.streamType = STREAM_MUSIC;
    processConfig.rendererInfo.pipeType = PIPE_TYPE_OUT_DIRECT_NORMAL;
    processConfig.rendererInfo.rendererFlags = AUDIO_FLAG_VOIP_DIRECT;
    streamListener = streamListenerHolder;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    if (g_rendererInServer == nullptr) {
        AUDIO_ERR_LOG("g_rendererInServer is null");
    }
}

void RendererInServerThirdUnitTest::TearDown(void) {}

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
 * @tc.name  : Test OnStatusUpdate API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnStatusUpdate_001
 * @tc.desc  : Test OnStatusUpdate when operation is OPERATION_SET_OFFLOAD_ENABLE.
 *             latestForWorkgroupInited_ is 0, status is I_STATUS_IDLE.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnStatusUpdate_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->latestForWorkgroupInited_ = 0;
    g_rendererInServer->latestForWorkgroup_.status = I_STATUS_IDLE;
    g_rendererInServer->status_ = I_STATUS_IDLE;
    g_rendererInServer->OnStatusUpdate(OPERATION_SET_OFFLOAD_ENABLE);
    EXPECT_TRUE(g_rendererInServer->offloadEnable_);
}

/**
 * @tc.name  : Test OnStatusUpdate API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnStatusUpdate_002
 * @tc.desc  : Test OnStatusUpdate when operation is OPERATION_DRAINED.
 *             latestForWorkgroupInited_ is 0, status is I_STATUS_IDLE.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnStatusUpdate_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->latestForWorkgroupInited_ = 0;
    g_rendererInServer->latestForWorkgroup_.status = I_STATUS_IDLE;
    g_rendererInServer->status_ = I_STATUS_IDLE;
    g_rendererInServer->OnStatusUpdate(OPERATION_DRAINED);
    EXPECT_FALSE(g_rendererInServer->offloadEnable_);
}

/**
 * @tc.name  : Test OnStatusUpdate API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnStatusUpdate_003
 * @tc.desc  : Test OnStatusUpdate when operation is OPERATION_SET_OFFLOAD_ENABLE.
 *             latestForWorkgroupInited_ is 0, status is I_STATUS_STARTING.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnStatusUpdate_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->latestForWorkgroupInited_ = 0;
    g_rendererInServer->latestForWorkgroup_.status = I_STATUS_STARTING;
    g_rendererInServer->status_ = I_STATUS_IDLE;
    g_rendererInServer->OnStatusUpdate(OPERATION_SET_OFFLOAD_ENABLE);
    EXPECT_TRUE(g_rendererInServer->offloadEnable_);
}

/**
 * @tc.name  : Test OnStatusUpdate API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnStatusUpdate_004
 * @tc.desc  : Test OnStatusUpdate when operation is OPERATION_SET_OFFLOAD_ENABLE.
 *             and latestForWorkgroupInited_ is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnStatusUpdate_004, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->latestForWorkgroupInited_ = 1;
    g_rendererInServer->latestForWorkgroup_.status = I_STATUS_STARTING;
    g_rendererInServer->status_ = I_STATUS_IDLE;
    g_rendererInServer->OnStatusUpdate(OPERATION_SET_OFFLOAD_ENABLE);
    EXPECT_TRUE(g_rendererInServer->offloadEnable_);
}

/**
 * @tc.name  : Test OnStatusUpdate API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnStatusUpdate_005
 * @tc.desc  : Test OnStatusUpdate when operation is OPERATION_SET_OFFLOAD_ENABLE.
 *             and status_ is I_STATUS_IDLE.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnStatusUpdate_005, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->latestForWorkgroup_.status = I_STATUS_IDLE;
    g_rendererInServer->status_ = I_STATUS_IDLE;
    g_rendererInServer->OnStatusUpdate(OPERATION_SET_OFFLOAD_ENABLE);
    EXPECT_TRUE(g_rendererInServer->offloadEnable_);
}

/**
 * @tc.name  : Test OnStatusUpdate API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnStatusUpdate_006
 * @tc.desc  : Test RendererInServerOnStatusUpdate.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnStatusUpdate_006, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    RendererInServer g_rendererInServer(processConfig, stateListener);
    g_rendererInServer.OnCheckActiveMusicTime("Started");
    EXPECT_EQ(processConfig.rendererInfo.pipeType, PIPE_TYPE_UNKNOWN);
    processConfig.rendererInfo.pipeType = PIPE_TYPE_OUT_OFFLOAD;
    RendererInServer rendererInServer1(processConfig, stateListener);
    rendererInServer1.OnCheckActiveMusicTime("Started");
    EXPECT_EQ(processConfig.rendererInfo.pipeType, PIPE_TYPE_OUT_OFFLOAD);
}

/**
 * @tc.name  : Test WriteMuteDataSysEvent API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerWriteMuteDataSysEvent_001
 * @tc.desc  : Test WriteMuteDataSysEvent when isInSilentState_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerWriteMuteDataSysEvent_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->isInSilentState_ = 1;
    uint8_t buffer[TEST_BUFLENGTH] = {0};
    size_t bufferSize = TEST_BUFLENGTH;
    bufferDesc.buffer = buffer;
    bufferDesc.bufLength = bufferSize;
    g_rendererInServer->WriteMuteDataSysEvent(bufferDesc);
    EXPECT_EQ(false, g_rendererInServer->isInSilentState_);
}

/**
 * @tc.name  : Test VolumeHandle API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerVolumeHandle_001
 * @tc.desc  : Test VolumeHandle when silentModeAndMixWithOthers_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerVolumeHandle_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->lowPowerVolume_ = 0.0f;
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->duckFactor.store(0.0f);
    g_rendererInServer->silentModeAndMixWithOthers_ = true;

    g_rendererInServer->VolumeHandle(bufferDesc);
    EXPECT_EQ(0.0f, g_rendererInServer->oldAppliedVolume_);
}

/**
 * @tc.name  : Test VolumeHandle API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerVolumeHandle_002
 * @tc.desc  : Test VolumeHandle when muteFlag_ and silentModeAndMixWithOthers_ are true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerVolumeHandle_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->lowPowerVolume_ = 0.0f;
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->duckFactor.store(0.0f);
    g_rendererInServer->silentModeAndMixWithOthers_ = true;
    g_rendererInServer->muteFlag_ = true;

    g_rendererInServer->VolumeHandle(bufferDesc);
    EXPECT_EQ(0.0f, g_rendererInServer->oldAppliedVolume_);
}

/**
 * @tc.name  : Test GetAudioTime API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetAudioTime_001
 * @tc.desc  : Test GetAudioTime interface, set resetTime_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetAudioTime_001, TestSize.Level1)
{
    processConfig.rendererInfo.rendererFlags = AUDIO_FLAG_NORMAL;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->Init();
    g_rendererInServer->Start();
    g_rendererInServer->resetTime_ = true;
    uint64_t framePos = TEST_FRAMEPOS;
    uint64_t timestamp = TEST_TIMESTAMP;
    int32_t ret = g_rendererInServer->GetAudioTime(framePos, timestamp);

    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetLowPowerVolume API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetLowPowerVolume_001
 * @tc.desc  : Test SetLowPowerVolume interface, Set isDualToneEnabled_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetLowPowerVolume_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->isDualToneEnabled_ = true;
    float volume = IN_VOLUME_RANGE;
    int32_t ret = g_rendererInServer->SetLowPowerVolume(volume);

    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test EnableDualTone API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerEnableDualTone_001
 * @tc.desc  : Test EnableDualTone interface, Set status_ is I_STATUS_STARTED.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerEnableDualTone_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->status_ = I_STATUS_STARTED;
    
    g_rendererInServer->Init();
    int32_t ret = g_rendererInServer->EnableDualTone("Speaker");

    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test EnableDualTone API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerEnableDualTone_002
 * @tc.desc  : Test EnableDualTone interface, Set dualToneStream_ is nullptr.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerEnableDualTone_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->status_ = I_STATUS_STARTED;
    g_rendererInServer->dualToneStream_ = nullptr;
    g_rendererInServer->Init();
    int32_t ret = g_rendererInServer->EnableDualTone("Speaker");

    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Dump API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDump_001
 * @tc.desc  : Test Dump interface. Set dumpString is "", managerType_ is PLAYBACK,
 *             status_ is I_STATUS_FLUSHING_WHEN_STOPPED.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerDump_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    std::string dump="";
    g_rendererInServer->managerType_ = PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_FLUSHING_WHEN_STOPPED;

    EXPECT_TRUE(g_rendererInServer->Dump(dump));
}

/**
 * @tc.name  : Test Dump API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDump_002
 * @tc.desc  : Test Dump interface. Set dumpString is "", managerType_ is DUP_PLAYBACK,
 *             status_ is I_STATUS_FLUSHING_WHEN_STOPPED.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerDump_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    std::string dump="";
    g_rendererInServer->managerType_ = DUP_PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_FLUSHING_WHEN_STOPPED;

    EXPECT_FALSE(g_rendererInServer->Dump(dump));
}

/**
 * @tc.name  : Test Dump API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDump_003
 * @tc.desc  : Test Dump interface. Set dumpString is "", managerType_ is DUAL_PLAYBACK,
 *             status_ is I_STATUS_FLUSHING_WHEN_STOPPED.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerDump_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    std::string dump="";
    g_rendererInServer->managerType_ = DUAL_PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_FLUSHING_WHEN_STOPPED;

    EXPECT_FALSE(g_rendererInServer->Dump(dump));
}

/**
 * @tc.name  : Test Dump API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDump_004
 * @tc.desc  : Test Dump interface. Set dumpString is "", managerType_ is RECORDER,
 *             status_ is I_STATUS_FLUSHING_WHEN_STOPPED.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerDump_004, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    std::string dump="";
    g_rendererInServer->managerType_ = RECORDER;
    g_rendererInServer->status_ = I_STATUS_FLUSHING_WHEN_STOPPED;

    EXPECT_FALSE(g_rendererInServer->Dump(dump));
}

/**
 * @tc.name  : Test Dump API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDump_005
 * @tc.desc  : Test Dump interface. Set dumpString is "", managerType_ is EAC3_PLAYBACK,
 *             status_ is I_STATUS_FLUSHING_WHEN_STOPPED.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerDump_005, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    std::string dump="";
    g_rendererInServer->managerType_ = EAC3_PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_FLUSHING_WHEN_STOPPED;

    EXPECT_FALSE(g_rendererInServer->Dump(dump));
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: GetStandbyStatus_001
 * @tc.desc  : Test OnWriteData API when standByEnable_ is false.
 */
HWTEST_F(RendererInServerThirdUnitTest, GetStandbyStatus_001, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    RendererInServer g_rendererInServer(processConfig, stateListener);
    g_rendererInServer.standByEnable_ = false;
    bool isStandby = true;
    int64_t enterStandbyTime = 0;
    int ret = g_rendererInServer.GetStandbyStatus(isStandby, enterStandbyTime);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test GetLatency API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetLatency_001
 * @tc.desc  : Test GetLatency interface, set managerType_ is DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetLatency_001, TestSize.Level1)
{
    processConfig.deviceType = DEVICE_TYPE_INVALID;
    processConfig.rendererInfo.rendererFlags = AUDIO_FLAG_MMAP;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->managerType_ = DIRECT_PLAYBACK;
    g_rendererInServer->Init();
    uint64_t latency = TEST_LATENCY;
    int32_t ret = g_rendererInServer->GetLatency(latency);

    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test GetLatency API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetLatency_002
 * @tc.desc  : Test GetLatency interface, set managerType_ is VOIP_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetLatency_002, TestSize.Level1)
{
    processConfig.deviceType = DEVICE_TYPE_INVALID;
    processConfig.rendererInfo.rendererFlags = AUDIO_FLAG_MMAP;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->managerType_ = VOIP_PLAYBACK;
    g_rendererInServer->Init();
    uint64_t latency = TEST_LATENCY;
    int32_t ret = g_rendererInServer->GetLatency(latency);

    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test CreateDupBufferInner API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerCreateDupBufferInner_001
 * @tc.desc  : Test CreateDupBufferInner interface, set innerCapId is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerCreateDupBufferInner_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t innerCapId = 0;
    g_rendererInServer->dupTotalSizeInFrame_ = TEST_MAX_INNERCAP_BUFFER_SIZE;
    int32_t ret = g_rendererInServer->CreateDupBufferInner(innerCapId);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test CreateDupBufferInner API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerCreateDupBufferInner_002
 * @tc.desc  : Test CreateDupBufferInner interface, set innerCapId is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerCreateDupBufferInner_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t innerCapId = 1;
    int32_t ret = g_rendererInServer->CreateDupBufferInner(innerCapId);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test WriteDupBufferInner API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerWriteDupBufferInner_001
 * @tc.desc  : Test WriteDupBufferInner interface, set innerCapId is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerWriteDupBufferInner_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t innerCapId = 0;
    uint8_t bufferTest = 0;
    bufferDesc.buffer = &bufferTest;
    bufferDesc.metaBuffer = &bufferTest;
    int32_t ret = g_rendererInServer->WriteDupBufferInner(bufferDesc, innerCapId);
    EXPECT_EQ(ERROR, ret);
}

/**
 * @tc.name  : Test WriteDupBufferInner API

 * @tc.type  : FUNC
 * @tc.number: RendererInServerWriteDupBufferInner_002
 * @tc.desc  : Test WriteDupBufferInner interface, set innerCapId is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerWriteDupBufferInner_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t innerCapId = 1;
    uint8_t bufferTest = 0;
    bufferDesc.buffer = &bufferTest;
    bufferDesc.metaBuffer = &bufferTest;
    int32_t ret = g_rendererInServer->WriteDupBufferInner(bufferDesc, innerCapId);
    EXPECT_EQ(ERROR, ret);
}

/**
 * @tc.name  : Test SetSpeed API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSpeed_001
 * @tc.desc  : Test SetSpeed interface, set speed is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSpeed_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    float speed = 0;
    g_rendererInServer->SetSpeed(speed);
    EXPECT_EQ(nullptr, g_rendererInServer->stream_);
}

/**
 * @tc.name  : Test SetSpeed API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSpeed_002
 * @tc.desc  : Test SetSpeed interface, set speed is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSpeed_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    float speed = 1;
    g_rendererInServer->SetSpeed(speed);
    EXPECT_EQ(nullptr, g_rendererInServer->stream_);
}

/**
 * @tc.name  : Test StopSession API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStopSession_001
 * @tc.desc  : Test StopSession interface, set speed is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStopSession_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->StopSession();
    EXPECT_EQ(nullptr, g_rendererInServer->audioServerBuffer_);
}

/**
 * @tc.name  : Test GetDupRingBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetDupRingBuffer_001
 * @tc.desc  : Test GetDupRingBuffer interface, set dupRingBuffer_ is nullptr.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetDupRingBuffer_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->dupRingBuffer_ = nullptr;
    EXPECT_EQ(g_rendererInServer->GetDupRingBuffer(), nullptr);
}

/**
 * @tc.name  : Test SetSourceDuration API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSourceDuration_001
 * @tc.desc  : Test SetSourceDuration interface, set duration is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSourceDuration_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int64_t duration = 1;
    int32_t ret = g_rendererInServer->SetSourceDuration(duration);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetSourceDuration API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSourceDuration_002
 * @tc.desc  : Test SetSourceDuration interface, set duration is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSourceDuration_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int64_t duration = 0;
    int32_t ret = g_rendererInServer->SetSourceDuration(duration);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test GetActualStreamManagerType API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetActualStreamManagerType_001
 * @tc.desc  : Test GetActualStreamManagerType interface, set managerType_ is DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetActualStreamManagerType_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->GetActualStreamManagerType();

    EXPECT_EQ(g_rendererInServer->managerType_, PLAYBACK);
}

/**
 * @tc.name  : Test SetAudioHapticsSyncId API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetAudioHapticsSyncId_001
 * @tc.desc  : Test SetAudioHapticsSyncId interface, set managerType_ is DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetAudioHapticsSyncId_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t audioHapticsSyncId = 0;
    int32_t ret = g_rendererInServer->SetAudioHapticsSyncId(audioHapticsSyncId);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test InitDupBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupBuffer_001
 * @tc.desc  : Test InitDupBuffer interface, set innerCapId is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInitDupBuffer_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t innerCapId = 0;
    g_rendererInServer->InitDupBuffer(innerCapId);
    EXPECT_EQ(g_rendererInServer->offloadEnable_, false);
}

/**
 * @tc.name  : Test InitDupBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupBuffer_002
 * @tc.desc  : Test InitDupBuffer interface, set innerCapId is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInitDupBuffer_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t innerCapId = 1;
    g_rendererInServer->InitDupBuffer(innerCapId);
    EXPECT_EQ(g_rendererInServer->offloadEnable_, false);
}

/**
 * @tc.name  : Test CopyDataToInputBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerCopyDataToInputBuffer_001
 * @tc.desc  : Test CopyDataToInputBuffer interface, set buffer is nullptr.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerCopyDataToInputBuffer_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int8_t inputData[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    size_t requestDataLen = 10;
    RingBufferWrapper ringBufferDesc;
    ringBufferDesc.basicBufferDescs[0].buffer = nullptr;
    ringBufferDesc.basicBufferDescs[0].bufLength = 10;
    ringBufferDesc.dataLength = 10;

    g_rendererInServer->CopyDataToInputBuffer(inputData, requestDataLen, ringBufferDesc);
    EXPECT_EQ(ringBufferDesc.basicBufferDescs[0].buffer, nullptr);
}

/**
 * @tc.name  : Test ProcessFadeOutIfNeeded API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerProcessFadeOutIfNeeded_001
 * @tc.desc  : Test ProcessFadeOutIfNeeded interface, set currentReadFrame + requestDataInFrameis != currentWriteFrame.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerProcessFadeOutIfNeeded_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    RingBufferWrapper ringBufferDesc;
    uint64_t currentReadFrame = 10;
    uint64_t currentWriteFrame = 30;
    size_t requestDataInFrame = 10;

    g_rendererInServer->ProcessFadeOutIfNeeded(ringBufferDesc, currentReadFrame, currentWriteFrame, requestDataInFrame);
    EXPECT_EQ(ringBufferDesc.basicBufferDescs[0].buffer, nullptr);
}

/**
 * @tc.name  : Test ProcessFadeOutIfNeeded API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerProcessFadeOutIfNeeded_002
 * @tc.desc  : Test ProcessFadeOutIfNeeded interface, set currentReadFrame + requestDataInFrameis == currentWriteFrame.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerProcessFadeOutIfNeeded_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    RingBufferWrapper ringBufferDesc;
    uint64_t currentReadFrame = 10;
    uint64_t currentWriteFrame = 20;
    size_t requestDataInFrame = 10;

    g_rendererInServer->ProcessFadeOutIfNeeded(ringBufferDesc, currentReadFrame, currentWriteFrame, requestDataInFrame);
    EXPECT_EQ(ringBufferDesc.basicBufferDescs[0].buffer, nullptr);
}

/**
 * @tc.name  : Test GetAvailableSize API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetAvailableSize_001
 * @tc.desc  : Test GetAvailableSize when curWriteFrame > curReadFrame.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetAvailableSize_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curWriteFrame.store(8);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curReadFrame.store(4);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->totalSizeInFrame = 16;
    g_rendererInServer->spanSizeInFrame_ = 4;
    g_rendererInServer->byteSizePerFrame_ = 1;
    size_t length = 0;
    ret = g_rendererInServer->GetAvailableSize(length);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test GetAvailableSize API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetAvailableSize_002
 * @tc.desc  : Test GetAvailableSize when when curWriteFrame < curReadFrame.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetAvailableSize_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curWriteFrame.store(8);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curReadFrame.store(12);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->totalSizeInFrame = 16;
    g_rendererInServer->spanSizeInFrame_ = 4;
    g_rendererInServer->byteSizePerFrame_ = 1;
    size_t length = 0;
    ret = g_rendererInServer->GetAvailableSize(length);
    EXPECT_EQ(ERROR, ret);
}

/**
 * @tc.name  : Test WriteData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerWriteData_001
 * @tc.desc  : Test WriteData when currentReadFrame >= currentWriteFram.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerWriteData_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curWriteFrame.store(8);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curReadFrame.store(4);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->totalSizeInFrame = 16;
    g_rendererInServer->spanSizeInFrame_ = 4;
    g_rendererInServer->silentModeAndMixWithOthers_ = true;
    
    RingBufferWrapper ringBufferDesc;
    ringBufferDesc.dataLength = 0;
    ret = g_rendererInServer->WriteData();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnWriteData_001
 * @tc.desc  : Test OnWriteData when currentReadFrame + requestDataLen > currentWriteFram.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnWriteData_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curWriteFrame.store(8);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curReadFrame.store(4);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->totalSizeInFrame = 16;
    g_rendererInServer->spanSizeInFrame_ = 4;
    
    int8_t inputData[10] = {0};
    size_t requestDataLen = 10;
    ret = g_rendererInServer->OnWriteData(inputData, requestDataLen);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnWriteData_002
 * @tc.desc  : Test OnWriteData when currentReadFrame + requestDataLen > currentWriteFram.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnWriteData_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curWriteFrame.store(8);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curReadFrame.store(12);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->totalSizeInFrame = 16;
    g_rendererInServer->spanSizeInFrame_ = 4;
    
    int8_t inputData[10] = {0};
    size_t requestDataLen = 0;
    ret = g_rendererInServer->OnWriteData(inputData, requestDataLen);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnWriteData_003
 * @tc.desc  : Test OnWriteData when currentReadFrame + requestDataLen > currentWriteFram.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnWriteData_003, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curWriteFrame.store(8);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curReadFrame.store(4);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->totalSizeInFrame = 16;
    g_rendererInServer->spanSizeInFrame_ = 4;
    g_rendererInServer->offloadEnable_ = 1;
    
    int8_t inputData[10] = {0};
    size_t requestDataLen = 10;
    ret = g_rendererInServer->OnWriteData(inputData, requestDataLen);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnWriteData_004
 * @tc.desc  : Test OnWriteData when currentReadFrame + requestDataLen < currentWriteFram.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnWriteData_004, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curWriteFrame.store(12);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->curReadFrame.store(4);
    g_rendererInServer->audioServerBuffer_->basicBufferInfo_->totalSizeInFrame = 16;
    g_rendererInServer->spanSizeInFrame_ = 4;
    
    int8_t inputData[10] = {0};
    size_t requestDataLen = 10;
    ret = g_rendererInServer->OnWriteData(inputData, requestDataLen);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test InnerCaptureEnqueueBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInnerCaptureEnqueueBuffer_001
 * @tc.desc  : Test InnerCaptureEnqueueBuffer when when renderEmptyCountForInnerCap_ is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInnerCaptureEnqueueBuffer_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    BufferDesc bufferDesc;
    CaptureInfo captureInfo;
    int32_t innerCapId = 1;
    
    g_rendererInServer->renderEmptyCountForInnerCapToInnerCapIdMap_[innerCapId] = 1;
    g_rendererInServer->spanSizeInByte_ = 10;
    g_rendererInServer->InnerCaptureEnqueueBuffer(bufferDesc, captureInfo, innerCapId);
    g_rendererInServer->InnerCaptureEnqueueBuffer(bufferDesc, captureInfo, innerCapId);
    g_rendererInServer->InnerCaptureEnqueueBuffer(bufferDesc, captureInfo, innerCapId);
    EXPECT_EQ(g_rendererInServer->renderEmptyCountForInnerCapToInnerCapIdMap_[innerCapId], 0);
}

/**
 * @tc.name  : Test InnerCaptureEnqueueBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInnerCaptureEnqueueBuffer_002
 * @tc.desc  : Test InnerCaptureEnqueueBuffer when renderEmptyCountForInnerCap_ is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInnerCaptureEnqueueBuffer_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    BufferDesc bufferDesc;
    CaptureInfo captureInfo;
    int32_t innerCapId = 1;
    
    g_rendererInServer->renderEmptyCountForInnerCapToInnerCapIdMap_[innerCapId] = 0;
    g_rendererInServer->spanSizeInByte_ = 10;
    g_rendererInServer->InnerCaptureEnqueueBuffer(bufferDesc, captureInfo, innerCapId);
    EXPECT_EQ(g_rendererInServer->renderEmptyCountForInnerCapToInnerCapIdMap_[innerCapId], 0);
}

/**
 * @tc.name  : Test InnerCaptureOtherStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInnerCaptureOtherStream_001
 * @tc.desc  : Test InnerCaptureOtherStream when dupStream is nullptr.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInnerCaptureOtherStream_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    BufferDesc bufferDesc;
    CaptureInfo captureInfo;
    captureInfo.isInnerCapEnabled = true;
    captureInfo.dupStream = nullptr;
    int32_t innerCapId = 1;

    g_rendererInServer->InnerCaptureOtherStream(bufferDesc, captureInfo, innerCapId);
    EXPECT_EQ(g_rendererInServer->renderEmptyCountForInnerCapToInnerCapIdMap_[innerCapId], 0);
}

/**
 * @tc.name  : Test InnerCaptureOtherStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInnerCaptureOtherStream_002
 * @tc.desc  : Test InnerCaptureOtherStream when isInnerCapEnabled is false.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInnerCaptureOtherStream_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    BufferDesc bufferDesc;
    CaptureInfo captureInfo;
    captureInfo.isInnerCapEnabled = false;
    int32_t innerCapId = 1;

    g_rendererInServer->InnerCaptureOtherStream(bufferDesc, captureInfo, innerCapId);
    EXPECT_EQ(g_rendererInServer->renderEmptyCountForInnerCapToInnerCapIdMap_[innerCapId], 0);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnWriteData_005
 * @tc.desc  : Test OnWriteData when length is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnWriteData_005, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    size_t length = 0;
    int32_t ret = g_rendererInServer->OnWriteData(length);
    EXPECT_EQ(ERR_WRITE_FAILED, ret);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerOnWriteData_006
 * @tc.desc  : Test OnWriteData when length is 10.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerOnWriteData_006, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->spanSizeInFrame_ = 0;
    size_t length = 10;
    int32_t ret = g_rendererInServer->OnWriteData(length);
    EXPECT_EQ(ERR_WRITE_FAILED, ret);
}

/**
 * @tc.name  : Test GetSessionId API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetSessionId_001
 * @tc.desc  : Test GetSessionId when sessionId > INT32_MAX.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetSessionId_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    uint32_t sessionId = 2147483648;
    int32_t ret = g_rendererInServer->GetSessionId(sessionId);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
 * @tc.name  : Test ResolveBufferBaseAndGetServerSpanSize API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerResolveBufferBaseAndGetServerSpanSize_001
 * @tc.desc  : Test ResolveBufferBaseAndGetServerSpanSize when length is 10.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerResolveBufferBaseAndGetServerSpanSize_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    std::shared_ptr<OHAudioBufferBase> buffer;
    uint32_t sizeInFrame = 0;
    uint64_t engineTotal = 0;
    int32_t ret = g_rendererInServer->ResolveBufferBaseAndGetServerSpanSize(buffer, sizeInFrame, engineTotal);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_001
 * @tc.desc  : Test Start when standByEnable_ is true and managerType_ is DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = DIRECT_PLAYBACK;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_002
 * @tc.desc  : Test Start when standByEnable_ is false and managerType_ is DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = false;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = DIRECT_PLAYBACK;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_003
 * @tc.desc  : Test Start when standByEnable_ is true and managerType_ is VOIP_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_003, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = VOIP_PLAYBACK;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_004
 * @tc.desc  : Test Start when standByEnable_ is true and managerType_ is EAC3_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_004, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = EAC3_PLAYBACK;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_005
 * @tc.desc  : Test Start when standByEnable_ is true and managerType_ is RECORDER.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_005, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = RECORDER;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_006
 * @tc.desc  : Test Start when standByEnable_ is false and managerType_ is VOIP_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_006, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = false;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = VOIP_PLAYBACK;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_007
 * @tc.desc  : Test Start when standByEnable_ is false and managerType_ is EAC3_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_007, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = false;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = EAC3_PLAYBACK;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test Start API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStart_008
 * @tc.desc  : Test Start when standByEnable_ is false and managerType_ is RECORDER.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStart_008, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = false;
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->playerDfx_ = 0;
    g_rendererInServer->managerType_ = RECORDER;
    
    ret = g_rendererInServer->Start();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test dualToneStreamInStart API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerdualToneStreamInStart_001
 * @tc.desc  : Test dualToneStreamInStart when isDualToneEnabled_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerdualToneStreamInStart_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->isDualToneEnabled_ = true;
    
    g_rendererInServer->dualToneStreamInStart();
    EXPECT_EQ(g_rendererInServer->dualToneStream_, nullptr);
}

/**
 * @tc.name  : Test dualToneStreamInStart API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerdualToneStreamInStart_002
 * @tc.desc  : Test dualToneStreamInStart when isDualToneEnabled_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerdualToneStreamInStart_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->isDualToneEnabled_ = false;
    
    g_rendererInServer->dualToneStreamInStart();
    EXPECT_EQ(g_rendererInServer->dualToneStream_, nullptr);
}

/**
 * @tc.name  : Test dualToneStreamInStart API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerdualToneStreamInStart_003
 * @tc.desc  : Test dualToneStreamInStart when isDualToneEnabled_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerdualToneStreamInStart_003, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_PAUSED);
    g_rendererInServer->isDualToneEnabled_ = false;
    g_rendererInServer->dualToneStream_ = nullptr;
    
    g_rendererInServer->dualToneStreamInStart();
    EXPECT_EQ(g_rendererInServer->dualToneStream_, nullptr);
}

/**
 * @tc.name  : Test RecordStandbyTime API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerRecordStandbyTime_001
 * @tc.desc  : Test RecordStandbyTime when isStandby is false and isStandbyStart is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerRecordStandbyTime_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    bool isStandby = false;
    bool isStandbyStart = true;
    
    g_rendererInServer->RecordStandbyTime(isStandby, isStandbyStart);
    EXPECT_EQ(g_rendererInServer->managerType_, PLAYBACK);
}

/**
 * @tc.name  : Test RecordStandbyTime API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerRecordStandbyTime_002
 * @tc.desc  : Test RecordStandbyTime when isStandby and isStandbyStart are true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerRecordStandbyTime_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    bool isStandby = true;
    bool isStandbyStart = true;
    
    g_rendererInServer->RecordStandbyTime(isStandby, isStandbyStart);
    EXPECT_EQ(g_rendererInServer->managerType_, PLAYBACK);
}

/**
 * @tc.name  : Test Pause API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPause_001
 * @tc.desc  : Test Pause when managerType_ is DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerPause_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_STARTED);
    g_rendererInServer->standByEnable_ = true;
    AppInfo appInfo;
    uint32_t index = 0;
    g_rendererInServer->playerDfx_ = std::make_unique<PlayerDfxWriter>(appInfo, index);
    g_rendererInServer->managerType_ = DIRECT_PLAYBACK;
    
    ret = g_rendererInServer->Pause();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Pause API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPause_002
 * @tc.desc  : Test Pause when managerType_ is VOIP_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerPause_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_STARTED);
    g_rendererInServer->standByEnable_ = true;
    AppInfo appInfo;
    uint32_t index = 0;
    g_rendererInServer->playerDfx_ = std::make_unique<PlayerDfxWriter>(appInfo, index);
    g_rendererInServer->managerType_ = VOIP_PLAYBACK;
    
    ret = g_rendererInServer->Pause();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Pause API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPause_003
 * @tc.desc  : Test Pause when managerType_ is EAC3_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerPause_003, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_STARTED);
    g_rendererInServer->standByEnable_ = true;
    AppInfo appInfo;
    uint32_t index = 0;
    g_rendererInServer->playerDfx_ = std::make_unique<PlayerDfxWriter>(appInfo, index);
    g_rendererInServer->managerType_ = EAC3_PLAYBACK;
    
    ret = g_rendererInServer->Pause();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Pause API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerPause_004
 * @tc.desc  : Test Pause when managerType_ is RECORDER.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerPause_004, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_STARTED);
    g_rendererInServer->standByEnable_ = true;
    AppInfo appInfo;
    uint32_t index = 0;
    g_rendererInServer->playerDfx_ = std::make_unique<PlayerDfxWriter>(appInfo, index);
    g_rendererInServer->managerType_ = RECORDER;
    
    ret = g_rendererInServer->Pause();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Stop API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStop_001
 * @tc.desc  : Test Stop when playerDfx_ is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStop_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->status_ = I_STATUS_PAUSED;
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->InitDupStream(1);
    g_rendererInServer->EnableDualTone("Speaker");
    g_rendererInServer->playerDfx_ = 0;

    ret = g_rendererInServer->Stop();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Stop API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStop_002
 * @tc.desc  : Test Stop when managerType_ is DIRECT_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStop_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->status_ = I_STATUS_PAUSED;
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->InitDupStream(1);
    g_rendererInServer->EnableDualTone("Speaker");
    g_rendererInServer->managerType_ = DIRECT_PLAYBACK;

    ret = g_rendererInServer->Stop();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Stop API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStop_003
 * @tc.desc  : Test Stop when managerType_ is EAC3_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStop_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->status_ = I_STATUS_PAUSED;
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->InitDupStream(1);
    g_rendererInServer->EnableDualTone("Speaker");
    g_rendererInServer->managerType_ = EAC3_PLAYBACK;

    ret = g_rendererInServer->Stop();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test Stop API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerStop_004
 * @tc.desc  : Test Stop when managerType_ is RECORDER.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerStop_004, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->status_ = I_STATUS_PAUSED;
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->InitDupStream(1);
    g_rendererInServer->EnableDualTone("Speaker");
    g_rendererInServer->managerType_ = RECORDER;

    ret = g_rendererInServer->Stop();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test DisableAllInnerCap API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerDisableAllInnerCap_001
 * @tc.desc  : Test DisableAllInnerCap.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerDisableAllInnerCap_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->DisableAllInnerCap();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test EnableInnerCap API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerEnableInnerCap_001
 * @tc.desc  : Test EnableInnerCap when innerCapId is 0.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerEnableInnerCap_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->InitDupStream(1);
    int32_t ret = g_rendererInServer->EnableInnerCap(0);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test InitDupStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupStream_001
 * @tc.desc  : Test InitDupStream interface, Set offloadEnable_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInitDupStream_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->offloadEnable_ = true;
    g_rendererInServer->status_ = I_STATUS_STARTED;
    int32_t ret = g_rendererInServer->InitDupStream(1);

    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test InitDupStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupStream_002
 * @tc.desc  : Test InitDupStream when silentModeAndMixWithOthers_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInitDupStream_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->offloadEnable_ = 1;
    g_rendererInServer->status_ = I_STATUS_STARTED;
    g_rendererInServer->silentModeAndMixWithOthers_ = true;
    int32_t ret = g_rendererInServer->InitDupStream(1);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test InitDupStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupStream_003
 * @tc.desc  : Test InitDupStream when isMuted_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInitDupStream_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->offloadEnable_ = 1;
    g_rendererInServer->status_ = I_STATUS_STARTED;
    g_rendererInServer->isMuted_ = true;
    int32_t ret = g_rendererInServer->InitDupStream(1);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test InitDupStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupStream_004
 * @tc.desc  : Test InitDupStream when muteFlag_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInitDupStream_004, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->offloadEnable_ = 1;
    g_rendererInServer->status_ = I_STATUS_STARTED;
    g_rendererInServer->muteFlag_ = true;
    int32_t ret = g_rendererInServer->InitDupStream(1);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test InitDupStream API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInitDupStream_005
 * @tc.desc  : Test InitDupStream when muteFlag_ and isMuted_ and silentModeAndMixWithOthers_ are false.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerInitDupStream_005, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->offloadEnable_ = 1;
    g_rendererInServer->status_ = I_STATUS_STARTED;
    g_rendererInServer->muteFlag_ = false;
    g_rendererInServer->isMuted_ = false;
    g_rendererInServer->silentModeAndMixWithOthers_ = false;
    int32_t ret = g_rendererInServer->InitDupStream(1);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test OnStatusUpdate API
 * @tc.type  : FUNC
 * @tc.number: OnStatusUpdate_001
 * @tc.desc  : Test OnStatusUpdate when IOperation is OPERATION_STARTED.
 */
HWTEST_F(RendererInServerThirdUnitTest, OnStatusUpdate_001, TestSize.Level1)
{
    std::shared_ptr<StreamCallbacks> streamCallbacks;
    streamCallbacks = std::make_shared<StreamCallbacks>(TEST_STREAMINDEX, g_rendererInServer);
    EXPECT_NE(nullptr, streamCallbacks);

    streamCallbacks->OnStatusUpdate(IOperation::OPERATION_STARTED);

    EXPECT_EQ(64, streamCallbacks->streamIndex_);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: OnWriteData_001
 * @tc.desc  : Test OnWriteData when IOperation is OPERATION_STARTED.
 */
HWTEST_F(RendererInServerThirdUnitTest, OnWriteData_001, TestSize.Level1)
{
    std::shared_ptr<StreamCallbacks> streamCallbacks;
    streamCallbacks = std::make_shared<StreamCallbacks>(TEST_STREAMINDEX, g_rendererInServer);
    EXPECT_NE(nullptr, streamCallbacks);

    streamCallbacks->OnStatusUpdate(IOperation::OPERATION_STARTED);
    int8_t inputData[10] = {0};
    size_t requestDataLen = 10;
    streamCallbacks->isFirstWriteDataFlag_ = false;
    EXPECT_EQ(streamCallbacks->OnWriteData(inputData, requestDataLen), SUCCESS);

    streamCallbacks->isFirstWriteDataFlag_ = true;
    EXPECT_EQ(streamCallbacks->OnWriteData(inputData, requestDataLen), ERROR);
}

/**
 * @tc.name  : Test OnWriteData API
 * @tc.type  : FUNC
 * @tc.number: OnWriteData_002
 * @tc.desc  : Test OnWriteData when recoveryAntiShakeBufferCount_ is 1.
 */
HWTEST_F(RendererInServerThirdUnitTest, OnWriteData_002, TestSize.Level1)
{
    std::shared_ptr<StreamCallbacks> streamCallbacks;
    streamCallbacks = std::make_shared<StreamCallbacks>(TEST_STREAMINDEX, g_rendererInServer);
    EXPECT_NE(nullptr, streamCallbacks);

    streamCallbacks->OnStatusUpdate(IOperation::OPERATION_STARTED);
    int8_t inputData[10] = {0};
    size_t requestDataLen = 10;
    streamCallbacks->recoveryAntiShakeBufferCount_ = 1;
    streamCallbacks->isFirstWriteDataFlag_ = false;
    EXPECT_EQ(streamCallbacks->OnWriteData(inputData, requestDataLen), SUCCESS);

    streamCallbacks->isFirstWriteDataFlag_ = true;
    EXPECT_EQ(streamCallbacks->OnWriteData(inputData, requestDataLen), ERROR);
}

/**
 * @tc.name  : Test GetAvailableSize API
 * @tc.type  : FUNC
 * @tc.number: GetAvailableSize_001
 * @tc.desc  : Test GetAvailableSize when length is 10.
 */
HWTEST_F(RendererInServerThirdUnitTest, GetAvailableSize_001, TestSize.Level1)
{
    std::shared_ptr<StreamCallbacks> streamCallbacks;
    streamCallbacks = std::make_shared<StreamCallbacks>(TEST_STREAMINDEX, g_rendererInServer);
    EXPECT_NE(nullptr, streamCallbacks);
    
    size_t length = 0;
    int32_t ret = streamCallbacks->GetAvailableSize(length);
    EXPECT_EQ(ret, ERROR);
}


/**
 * @tc.name  : Test IsHighResolution API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerIsHighResolution_001
 * @tc.desc  : Test IsHighResolution.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerIsHighResolution_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);
    
    int32_t ret = g_rendererInServer->IsHighResolution();
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name  : Test SetSilentModeAndMixWithOthers API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSilentModeAndMixWithOthers_001
 * @tc.desc  : Test SetSilentModeAndMixWithOthers, set isMuted_ and on are true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSilentModeAndMixWithOthers_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool on = true;
    g_rendererInServer->isMuted_ = true;
    int32_t ret = g_rendererInServer->SetSilentModeAndMixWithOthers(on);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetSilentModeAndMixWithOthers API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSilentModeAndMixWithOthers_002
 * @tc.desc  : Test SetSilentModeAndMixWithOthers, set isMuted_ and on and muteFlag_ are true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSilentModeAndMixWithOthers_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool on = true;
    g_rendererInServer->isMuted_ = true;
    g_rendererInServer->muteFlag_ = true;
    int32_t ret = g_rendererInServer->SetSilentModeAndMixWithOthers(on);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetSilentModeAndMixWithOthers API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSilentModeAndMixWithOthers_003
 * @tc.desc  : Test SetSilentModeAndMixWithOthers, set on is false.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSilentModeAndMixWithOthers_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool on = false;
    int32_t ret = g_rendererInServer->SetSilentModeAndMixWithOthers(on);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetSilentModeAndMixWithOthers API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetSilentModeAndMixWithOthers_004
 * @tc.desc  : Test SetSilentModeAndMixWithOthers, set on is true and isDualToneEnabled_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetSilentModeAndMixWithOthers_004, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool on = true;
    g_rendererInServer->isDualToneEnabled_ = true;
    int32_t ret = g_rendererInServer->SetSilentModeAndMixWithOthers(on);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetClientVolume API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetClientVolume_001
 * @tc.desc  : Test SetClientVolume, set isDualToneEnabled_ is true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetClientVolume_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->managerType_ = DIRECT_PLAYBACK;
    g_rendererInServer->Init();
    g_rendererInServer->isDualToneEnabled_ = true;
    int32_t ret = g_rendererInServer->SetClientVolume();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetMute API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetMute_001
 * @tc.desc  : Test SetMute, set isMute and muteFlag_ are true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetMute_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool isMute = true;
    g_rendererInServer->muteFlag_ = true;
    int32_t ret = g_rendererInServer->SetMute(isMute);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetMute API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetMute_002
 * @tc.desc  : Test SetMute, set isMute and silentModeAndMixWithOthers_ and muteFlag_ are true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetMute_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool isMute = true;
    g_rendererInServer->silentModeAndMixWithOthers_ = true;
    g_rendererInServer->muteFlag_ = true;
    int32_t ret = g_rendererInServer->SetMute(isMute);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetMute API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetMute_003
 * @tc.desc  : Test SetMute, set isMute and silentModeAndMixWithOthers_ and muteFlag_ are false.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetMute_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool isMute = false;
    g_rendererInServer->silentModeAndMixWithOthers_ = false;
    g_rendererInServer->muteFlag_ = false;
    int32_t ret = g_rendererInServer->SetMute(isMute);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetMute API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetMute_004
 * @tc.desc  : Test SetMute, set isMute and isDualToneEnabled_ are true.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetMute_004, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    bool isMute = true;
    g_rendererInServer->isDualToneEnabled_ = true;
    int32_t ret = g_rendererInServer->SetMute(isMute);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetDuckFactor API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetDuckFactor_001
 * @tc.desc  : Test SetDuckFactor, set duckFactor < MIN_FLOAT_VOLUME and duckFactor > MAX_FLOAT_VOLUME.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetDuckFactor_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    float duckFactor = 0.2f;
    g_rendererInServer->isDualToneEnabled_ = true;
    int32_t ret = g_rendererInServer->SetDuckFactor(duckFactor, 0);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetDuckFactor API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetDuckFactor_002
 * @tc.desc  : Test SetDuckFactor, set duckFactor < MIN_FLOAT_VOLUME.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetDuckFactor_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    float duckFactor = -0.2f;
    int32_t ret = g_rendererInServer->SetDuckFactor(duckFactor, 0);
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetDuckFactor API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetDuckFactor_003
 * @tc.desc  : Test SetDuckFactor, set duckFactor > MAX_FLOAT_VOLUME.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetDuckFactor_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    float duckFactor = 2.0f;
    int32_t ret = g_rendererInServer->SetDuckFactor(duckFactor, 0);
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetTarget API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetTarget_001
 * @tc.desc  : wzwzwz
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetTarget_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->lastTarget_ = NORMAL_PLAYBACK;
    g_rendererInServer->SetTarget(NORMAL_PLAYBACK, ret);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetTarget API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetTarget_002
 * @tc.desc  : wzwzwz
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetTarget_002, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->lastTarget_ = NORMAL_PLAYBACK;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetTarget API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetTarget_003
 * @tc.desc  : wzwzwz
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetTarget_003, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->lastTarget_ = NORMAL_PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_IDLE;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);

    g_rendererInServer->status_ = I_STATUS_INVALID;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetTarget API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetTarget_004
 * @tc.desc  : wzwzwz
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetTarget_004, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->lastTarget_ = NORMAL_PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_PAUSED;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);

    g_rendererInServer->status_ = I_STATUS_INVALID;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetTarget API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetTarget_005
 * @tc.desc  : wzwzwz
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetTarget_005, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->lastTarget_ = NORMAL_PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_STOPPED;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);

    g_rendererInServer->status_ = I_STATUS_INVALID;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SetTarget API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerSetTarget_006
 * @tc.desc  : wzwzwz
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerSetTarget_006, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);
    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->lastTarget_ = NORMAL_PLAYBACK;
    g_rendererInServer->status_ = I_STATUS_INVALID;
    g_rendererInServer->SetTarget(INJECT_TO_VOICE_COMMUNICATION_CAPTURE, ret);
    EXPECT_EQ(SUCCESS, ret);

    g_rendererInServer->lastTarget_ = INJECT_TO_VOICE_COMMUNICATION_CAPTURE;
    g_rendererInServer->status_ = I_STATUS_INVALID;
    g_rendererInServer->SetTarget(NORMAL_PLAYBACK, ret);
    EXPECT_EQ(ERR_ILLEGAL_STATE, ret);
}

/**
 * @tc.name  : Test WriteDupBufferInner API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerWriteDupBufferInner_003
 * @tc.desc  : test writeDupBufferInner interface in injector mode
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerWriteDupBufferInner_003, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    processConfig.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_GAME;
    auto server = std::make_shared<RendererInServer>(processConfig, stateListener);
    ASSERT_TRUE(server != nullptr);

    CaptureInfo captureInfo;
    captureInfo.isInnerCapEnabled = true;
    captureInfo.dupStream = nullptr;
    int32_t innerCapId = 1;
    uint32_t streamIndex = 0;
    auto streamCallbacks = std::make_shared<StreamCallbacks>(streamIndex, server);
    server->lastTarget_ = INJECT_TO_VOICE_COMMUNICATION_CAPTURE;
    server->innerCapIdToDupStreamCallbackMap_.insert({innerCapId, streamCallbacks});
    int32_t length = 10000;
    server->innerCapIdToDupStreamCallbackMap_[innerCapId]->GetDupRingBuffer() = AudioRingCache::Create(length);
    
    auto buffer = std::make_unique<uint8_t []>(length);
    BufferDesc emptyBufferDesc = {buffer.get(), length, length};
    memset_s(emptyBufferDesc.buffer, emptyBufferDesc.bufLength, 1, emptyBufferDesc.bufLength);
    EXPECT_EQ(uint8_t(buffer[0]), 1);
    EXPECT_EQ(server->WriteDupBufferInner(emptyBufferDesc, innerCapId), SUCCESS);

    BufferWrap bufferWrap = {buffer.get(), length};
    server->innerCapIdToDupStreamCallbackMap_[innerCapId]->GetDupRingBuffer()->Dequeue(bufferWrap);
    EXPECT_EQ(uint8_t(buffer[0]), 0);
}

/**
 * @tc.name  : Test WaitForDataConnection API
 * @tc.type  : FUNC
 * @tc.number: WaitForDataConnection
 * @tc.desc  : Test WaitForDataConnection
 */
HWTEST_F(RendererInServerThirdUnitTest, WaitForDataConnection_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->WaitForDataConnection();
    g_rendererInServer->OnDataLinkConnectionUpdate(IOperation::OPERATION_DATA_LINK_CONNECTING);
    EXPECT_EQ(g_rendererInServer->isDataLinkConnected_, false);

    g_rendererInServer->WaitForDataConnection();
    g_rendererInServer->OnDataLinkConnectionUpdate(IOperation::OPERATION_DATA_LINK_CONNECTED);
    EXPECT_EQ(g_rendererInServer->isDataLinkConnected_, true);
}

/**
 * @tc.name  : Test UpdateStreamInfo API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerUpdateStreamInfo_001
 * @tc.desc  : test UpdateStreamInfo
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerUpdateStreamInfo_001, TestSize.Level1)
{
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->UpdateStreamInfo();
    EXPECT_GT(g_rendererInServer->checkCount_, 0);

    uint32_t checkCount = g_rendererInServer->checkCount_;
    g_rendererInServer->UpdateStreamInfo();

    EXPECT_EQ(checkCount + 1, g_rendererInServer->checkCount_);
}

/**
 * @tc.name  : Test Init API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerInit_001
 * @tc.desc  : Test Init API when managerType_ is VOIP_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServer_Voip_StandbyCheck_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_VOIP_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    g_rendererInServer->managerType_ = VOIP_PLAYBACK;
    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->PauseDirectStream();
    EXPECT_EQ(true, g_rendererInServer->standByEnable_);
}

/**
 * @tc.name  : Test standbycheck API
 * @tc.type  : FUNC
 * @tc.number: RendererInServer_Direct_StandbyCheck_001
 * @tc.desc  : Test standbycheck API when managerType_ is Direct_PLAYBACK.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServer_Direct_StandbyCheck_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_FLAG_DIRECT);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ASSERT_EQ(SUCCESS, ret);
    g_rendererInServer->standByEnable_ = true;
    g_rendererInServer->managerType_ = DIRECT_PLAYBACK;
    g_rendererInServer->PauseDirectStream();
    EXPECT_EQ(true, g_rendererInServer->standByEnable_);

    g_rendererInServer->managerType_ = EAC3_PLAYBACK;
    g_rendererInServer->PauseDirectStream();
    EXPECT_EQ(true, g_rendererInServer->standByEnable_);

    g_rendererInServer->managerType_ = VOIP_PLAYBACK;
    g_rendererInServer->PauseDirectStream();
    EXPECT_EQ(true, g_rendererInServer->standByEnable_);

    g_rendererInServer->managerType_ = PLAYBACK;
    g_rendererInServer->PauseDirectStream();
    EXPECT_EQ(true, g_rendererInServer->standByEnable_);
}

/**
 * @tc.name  : Test AudioStaticBufferProcessor API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProcessor_001
 * @tc.desc  : Test AudioStaticBufferProcessor createInstance
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProcessor_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    std::shared_ptr<AudioStaticBufferProcessor> bufferProcessorTest =
        AudioStaticBufferProcessor::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(bufferProcessorTest != nullptr);
    bufferProcessorTest = AudioStaticBufferProcessor::CreateInstance(testStreamInfo, nullptr);
    ASSERT_TRUE(bufferProcessorTest == nullptr);
}

/**
 * @tc.name  : Test AudioStaticBufferProcessor API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProcessor_002
 * @tc.desc  : Test AudioStaticBufferProcessor processBuffer
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProcessor_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    std::shared_ptr<AudioStaticBufferProcessor> bufferProcessorTest =
        AudioStaticBufferProcessor::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(bufferProcessorTest != nullptr);
    bufferProcessorTest->ProcessBuffer(RENDER_RATE_HALF);
    EXPECT_EQ(bufferProcessorTest->ProcessBuffer(RENDER_RATE_NORMAL), SUCCESS);
}

/**
 * @tc.name  : Test AudioStaticBufferProcessor API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProcessor_003
 * @tc.desc  : Test AudioStaticBufferProcessor processBuffer
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProcessor_003, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    std::shared_ptr<AudioStaticBufferProcessor> bufferProcessorTest =
        AudioStaticBufferProcessor::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(bufferProcessorTest != nullptr);
    bufferProcessorTest->ProcessBuffer(RENDER_RATE_HALF);
    EXPECT_EQ(bufferProcessorTest->ProcessBuffer(RENDER_RATE_HALF), SUCCESS);
    EXPECT_EQ(bufferProcessorTest->ProcessBuffer(RENDER_RATE_NORMAL), SUCCESS);
}

/**
 * @tc.name  : Test AudioStaticBufferProcessor API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProcessor_004
 * @tc.desc  : Test AudioStaticBufferProcessor processBuffer
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProcessor_004, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    std::shared_ptr<AudioStaticBufferProcessor> bufferProcessorTest =
        AudioStaticBufferProcessor::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(bufferProcessorTest != nullptr);
    uint8_t *dataBase = nullptr;
    size_t dataSize = 0;

    bufferProcessorTest->speedBuffer_ = nullptr;
    bufferProcessorTest->speedBufferSize_ = 0;
    bufferProcessorTest->GetProcessedBuffer(&dataBase, dataSize);

    bufferProcessorTest->speedBuffer_ = nullptr;
    bufferProcessorTest->speedBufferSize_ = 100;
    bufferProcessorTest->GetProcessedBuffer(&dataBase, dataSize);

    bufferProcessorTest->speedBuffer_ = std::make_unique<uint8_t[]>(100);
    bufferProcessorTest->speedBufferSize_ = 0;
    bufferProcessorTest->GetProcessedBuffer(&dataBase, dataSize);

    bufferProcessorTest->speedBuffer_ = std::make_unique<uint8_t[]>(100);
    bufferProcessorTest->speedBufferSize_ = 100;
    bufferProcessorTest->GetProcessedBuffer(&dataBase, dataSize);
    EXPECT_TRUE(dataBase != nullptr && dataSize != 0);
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_001
 * @tc.desc  : Test AudioStaticBufferProvider GetDataFromStaticBuffer
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_001, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(100, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);

    int8_t *inputData = new int8_t[10];
    uint8_t *processedData = new uint8_t[10];
    size_t dataSize = 10;

    staticBufferProviderTest->processedBuffer_ = processedData;
    staticBufferProviderTest->processedBufferSize_ = dataSize;

    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    EXPECT_EQ(staticBufferProviderTest->GetDataFromStaticBuffer(inputData, dataSize), ERR_OPERATION_FAILED);

    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 2;
    EXPECT_EQ(staticBufferProviderTest->GetDataFromStaticBuffer(inputData, dataSize), ERR_OPERATION_FAILED);

    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 2;
    buffer->CheckFrozenAndSetLastProcessTime(BUFFER_IN_CLIENT);
    buffer->basicBufferInfo_->streamStatus.store(StreamStatus::STREAM_PAUSED);
    EXPECT_EQ(staticBufferProviderTest->GetDataFromStaticBuffer(inputData, dataSize), ERR_OPERATION_FAILED);

    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 2;
    buffer->CheckFrozenAndSetLastProcessTime(BUFFER_IN_CLIENT);
    buffer->basicBufferInfo_->streamStatus.store(StreamStatus::STREAM_RUNNING);
    EXPECT_EQ(staticBufferProviderTest->GetDataFromStaticBuffer(inputData, dataSize), ERR_OPERATION_FAILED);

    delete[] inputData;
    delete[] processedData;
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_002
 * @tc.desc  : Test AudioStaticBufferProvider GetDataFromStaticBuffer
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_002, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);

    int8_t *inputData = new int8_t[10];
    uint8_t *processedData = new uint8_t[10];
    size_t dataSize = 10;

    staticBufferProviderTest->processedBuffer_ = processedData;
    staticBufferProviderTest->processedBufferSize_ = dataSize;

    buffer->CheckFrozenAndSetLastProcessTime(BUFFER_IN_CLIENT);
    staticBufferProviderTest->currentLoopTimes_ = 0;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    buffer->basicBufferInfo_->streamStatus.store(StreamStatus::STREAM_RUNNING);
    EXPECT_NE(staticBufferProviderTest->GetDataFromStaticBuffer(inputData, dataSize), SUCCESS);

    delete[] inputData;
    delete[] processedData;
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_004
 * @tc.desc  : Test AudioStaticBufferProvider CheckIsValid
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_004, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);
    int8_t *inputData = nullptr;

    size_t offset = 10;
    size_t requestDataLen = 10;
    size_t remainSize = 0;
    EXPECT_EQ(staticBufferProviderTest->CheckIsValid(inputData, offset, requestDataLen, remainSize), SUCCESS);

    offset = 10;
    requestDataLen = 99;
    remainSize = 0;
    EXPECT_EQ(
        staticBufferProviderTest->CheckIsValid(inputData, offset, requestDataLen, remainSize), ERR_OPERATION_FAILED);
    
    offset = 10;
    requestDataLen = 10;
    remainSize = 99;
    EXPECT_EQ(
        staticBufferProviderTest->CheckIsValid(inputData, offset, requestDataLen, remainSize), ERR_OPERATION_FAILED);

    offset = 10;
    requestDataLen = 99;
    remainSize = 99;
    EXPECT_EQ(
        staticBufferProviderTest->CheckIsValid(inputData, offset, requestDataLen, remainSize), ERR_OPERATION_FAILED);
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_005
 * @tc.desc  : Test AudioStaticBufferProvider IncreaseCurrentLoopTimes
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_005, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);

    staticBufferProviderTest->currentLoopTimes_ = LLONG_MAX;
    EXPECT_NE(staticBufferProviderTest->IncreaseCurrentLoopTimes(), SUCCESS);

    staticBufferProviderTest->currentLoopTimes_ = 10;
    staticBufferProviderTest->totalLoopTimes_ = -1;
    EXPECT_EQ(staticBufferProviderTest->IncreaseCurrentLoopTimes(), SUCCESS);

    staticBufferProviderTest->currentLoopTimes_ = 10;
    staticBufferProviderTest->totalLoopTimes_ = 9;
    EXPECT_NE(staticBufferProviderTest->IncreaseCurrentLoopTimes(), SUCCESS);

    staticBufferProviderTest->currentLoopTimes_ = 10;
    staticBufferProviderTest->totalLoopTimes_ = 99;
    EXPECT_EQ(staticBufferProviderTest->IncreaseCurrentLoopTimes(), SUCCESS);
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_006
 * @tc.desc  : Test AudioStaticBufferProvider ProcessFadeInOutIfNeed
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_006, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);

    int8_t *inputData = new int8_t[10];
    size_t dataSize = 10;
    staticBufferProviderTest->processedBufferSize_ = dataSize;

    staticBufferProviderTest->delayRefreshBufferStatus_ = true;
    staticBufferProviderTest->needFadeOut_ = true;
    staticBufferProviderTest->needFadeIn_ = false;
    staticBufferProviderTest->ProcessFadeInOutIfNeed(inputData, dataSize);
    EXPECT_FALSE(staticBufferProviderTest->needFadeOut_);

    staticBufferProviderTest->delayRefreshBufferStatus_ = false;
    staticBufferProviderTest->needFadeOut_ = false;
    staticBufferProviderTest->needFadeIn_ = true;
    staticBufferProviderTest->ProcessFadeInOutIfNeed(inputData, dataSize);
    EXPECT_FALSE(staticBufferProviderTest->needFadeIn_);

    delete[] inputData;
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_007
 * @tc.desc  : Test AudioStaticBufferProvider RefreshBufferStatus
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_007, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);

    staticBufferProviderTest->delayRefreshBufferStatus_ = false;
    staticBufferProviderTest->needFadeOut_ = true;
    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->RefreshBufferStatus();
    EXPECT_FALSE(staticBufferProviderTest->delayRefreshBufferStatus_);

    staticBufferProviderTest->delayRefreshBufferStatus_ = true;
    staticBufferProviderTest->needFadeOut_ = false;
    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->RefreshBufferStatus();
    EXPECT_FALSE(staticBufferProviderTest->delayRefreshBufferStatus_);

    staticBufferProviderTest->delayRefreshBufferStatus_ = true;
    staticBufferProviderTest->needFadeOut_ = true;
    staticBufferProviderTest->currentLoopTimes_ = 0;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->RefreshBufferStatus();
    EXPECT_TRUE(staticBufferProviderTest->delayRefreshBufferStatus_);

    staticBufferProviderTest->delayRefreshBufferStatus_ = true;
    staticBufferProviderTest->needFadeOut_ = false;
    staticBufferProviderTest->currentLoopTimes_ = 0;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->RefreshBufferStatus();
    EXPECT_FALSE(staticBufferProviderTest->delayRefreshBufferStatus_);
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_008
 * @tc.desc  : Test AudioStaticBufferProvider needProvideData
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_008, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);

    staticBufferProviderTest->currentLoopTimes_ = 0;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->playFinished_ = false;
    EXPECT_FALSE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->currentLoopTimes_ = 0;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->playFinished_ = true;
    EXPECT_FALSE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->playFinished_ = false;
    EXPECT_FALSE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->currentLoopTimes_ = 1;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->playFinished_ = true;
    EXPECT_FALSE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->currentLoopTimes_ = 0;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->playFinished_ = false;
    staticBufferProviderTest->sharedBuffer_->GetStreamStatus()->store(STREAM_IDEL);
    staticBufferProviderTest->sharedBuffer_->CheckFrozenAndSetLastProcessTime(BUFFER_IN_CLIENT);
    EXPECT_FALSE(staticBufferProviderTest->NeedProvideData());
}

/**
 * @tc.name  : Test AudioStaticBufferProvider API
 * @tc.type  : FUNC
 * @tc.number: AudioStaticBufferProvider_009
 * @tc.desc  : Test AudioStaticBufferProvider needProvideData
 */
HWTEST_F(RendererInServerThirdUnitTest, AudioStaticBufferProvider_009, TestSize.Level1)
{
    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    std::shared_ptr<AudioStaticBufferProvider> staticBufferProviderTest =
        AudioStaticBufferProvider::CreateInstance(testStreamInfo, buffer);
    ASSERT_TRUE(staticBufferProviderTest != nullptr);

    staticBufferProviderTest->currentLoopTimes_ = 0;
    staticBufferProviderTest->totalLoopTimes_ = 1;
    staticBufferProviderTest->playFinished_ = false;
    staticBufferProviderTest->sharedBuffer_->CheckFrozenAndSetLastProcessTime(BUFFER_IN_CLIENT);

    staticBufferProviderTest->sharedBuffer_->GetStreamStatus()->store(STREAM_RUNNING);
    staticBufferProviderTest->needFadeOut_ = false;
    EXPECT_TRUE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->sharedBuffer_->GetStreamStatus()->store(STREAM_RUNNING);
    staticBufferProviderTest->needFadeOut_ = true;
    EXPECT_TRUE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->sharedBuffer_->GetStreamStatus()->store(STREAM_IDEL);
    staticBufferProviderTest->needFadeOut_ = false;
    EXPECT_FALSE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->sharedBuffer_->GetStreamStatus()->store(STREAM_IDEL);
    staticBufferProviderTest->needFadeOut_ = true;
    EXPECT_TRUE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->needFadeOut_ = false;
    staticBufferProviderTest->sharedBuffer_->GetStreamStatus()->store(STREAM_PAUSING);
    EXPECT_TRUE(staticBufferProviderTest->NeedProvideData());

    staticBufferProviderTest->needFadeOut_ = false;
    staticBufferProviderTest->sharedBuffer_->GetStreamStatus()->store(STREAM_STOPPING);
    EXPECT_TRUE(staticBufferProviderTest->NeedProvideData());
}

/**
 * @tc.name  : Test Stop API
 * @tc.type  : FUNC
 * @tc.number: RendererInServer_MarkStaticFadeOut_001
 * @tc.desc  : Test RendererInServer_MarkStaticFadeOut_001.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServer_MarkStaticFadeOut_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    processConfig.rendererInfo.isStatic = true;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo1(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    g_rendererInServer->staticBufferProvider_ = AudioStaticBufferProvider::CreateInstance(testStreamInfo1, buffer);
    ASSERT_TRUE(g_rendererInServer->staticBufferProvider_ != nullptr);

    g_rendererInServer->staticBufferProvider_->needFadeOut_ = false;
    g_rendererInServer->staticBufferProvider_->currentLoopTimes_ = 0;
    g_rendererInServer->staticBufferProvider_->totalLoopTimes_ = 1;
    g_rendererInServer->MarkStaticFadeOut(false);
    EXPECT_TRUE(g_rendererInServer->staticBufferProvider_->needFadeOut_);

    g_rendererInServer->staticBufferProvider_->needFadeOut_ = false;
    g_rendererInServer->staticBufferProvider_->currentLoopTimes_ = 1;
    g_rendererInServer->staticBufferProvider_->totalLoopTimes_ = 1;
    g_rendererInServer->MarkStaticFadeOut(false);
    EXPECT_FALSE(g_rendererInServer->staticBufferProvider_->needFadeOut_);
}

/**
 * @tc.name  : Test Stop API
 * @tc.type  : FUNC
 * @tc.number: RendererInServer_MarkStaticFadeOut_002
 * @tc.desc  : Test RendererInServer_MarkStaticFadeOut_002.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServer_MarkStaticFadeOut_002, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    processConfig.rendererInfo.isStatic = true;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    std::shared_ptr<OHAudioBufferBase> buffer = OHAudioBufferBase::CreateFromLocal(10, 10);
    buffer->SetStaticMode(true);
    AudioStreamInfo testStreamInfo1(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    g_rendererInServer->staticBufferProvider_ = AudioStaticBufferProvider::CreateInstance(testStreamInfo1, buffer);
    ASSERT_TRUE(g_rendererInServer->staticBufferProvider_ != nullptr);

    g_rendererInServer->staticBufferProvider_->needFadeOut_ = false;
    g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_ = true;
    g_rendererInServer->staticBufferProvider_->currentLoopTimes_ = 0;
    g_rendererInServer->staticBufferProvider_->totalLoopTimes_ = 1;
    g_rendererInServer->MarkStaticFadeOut(false);
    EXPECT_TRUE(g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_);

    g_rendererInServer->staticBufferProvider_->needFadeOut_ = false;
    g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_ = true;
    g_rendererInServer->staticBufferProvider_->currentLoopTimes_ = 0;
    g_rendererInServer->staticBufferProvider_->totalLoopTimes_ = 1;
    g_rendererInServer->MarkStaticFadeOut(true);
    EXPECT_TRUE(g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_);

    g_rendererInServer->staticBufferProvider_->needFadeOut_ = false;
    g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_ = true;
    g_rendererInServer->staticBufferProvider_->currentLoopTimes_ = 1;
    g_rendererInServer->staticBufferProvider_->totalLoopTimes_ = 1;
    g_rendererInServer->MarkStaticFadeOut(false);
    EXPECT_FALSE(g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_);

    g_rendererInServer->staticBufferProvider_->needFadeOut_ = false;
    g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_ = true;
    g_rendererInServer->staticBufferProvider_->currentLoopTimes_ = 1;
    g_rendererInServer->staticBufferProvider_->totalLoopTimes_ = 1;
    g_rendererInServer->MarkStaticFadeOut(true);
    EXPECT_FALSE(g_rendererInServer->staticBufferProvider_->delayRefreshBufferStatus_);
}

/**
 * @tc.name  : Test GetAvailableSize API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerGetAvailableSize_static
 * @tc.desc  : Test GetAvailableSize in static.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerGetAvailableSize_static_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, MONO,
        AudioChannelLayout::CH_LAYOUT_MONO);
    InitAudioProcessConfig(testStreamInfo, DEVICE_TYPE_USB_HEADSET, AUDIO_USAGE_NORMAL);
    processConfig.rendererInfo.isStatic = true;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    size_t length = 0;
    EXPECT_EQ(g_rendererInServer->GetAvailableSize(length), SUCCESS);
}

/**
 * @tc.name  : Test Stop API
 * @tc.type  : FUNC
 * @tc.number: RendererInServer_static_Stop_001
 * @tc.desc  : Test RendererInServer_static_Stop_001.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServer_static_Stop_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    processConfig.rendererInfo.isStatic = true;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    g_rendererInServer->OnStatusUpdate(OPERATION_STARTED);
    g_rendererInServer->standByEnable_ = false;

    ret = g_rendererInServer->Stop();
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test ConfigServerBuffer API
 * @tc.type  : FUNC
 * @tc.number: RendererInServerConfigServerBuffer_001
 * @tc.desc  : Test ConfigServerBuffer when audioServerBuffer_ is not nullptr.
 */
HWTEST_F(RendererInServerThirdUnitTest, RendererInServerConfigServerBuffer_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    processConfig.staticBufferInfo.sharedMemory_ = AudioSharedMemory::CreateFromLocal(10, "test");
    processConfig.rendererInfo.isStatic = true;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ret = g_rendererInServer->ConfigServerBuffer();
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test SelectModeAndWriteData API
 * @tc.type  : FUNC
 * @tc.number: SelectModeAndWriteData_001
 * @tc.desc  : Test SelectModeAndWriteData_001
 */
HWTEST_F(RendererInServerThirdUnitTest, SelectModeAndWriteData_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    processConfig.staticBufferInfo.sharedMemory_ = AudioSharedMemory::CreateFromLocal(10, "test");
    processConfig.rendererInfo.isStatic = true;
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ret = g_rendererInServer->ConfigServerBuffer();
    EXPECT_EQ(SUCCESS, ret);

    int8_t *inputData = nullptr;
    size_t requestDataLen = 0;
    ret = g_rendererInServer->SelectModeAndWriteData(inputData, requestDataLen);
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test ReConfigDupStreamCallback API
 * @tc.type  : FUNC
 * @tc.number: ReConfigDupStreamCallback_001
 * @tc.desc  : Test ReConfigDupStreamCallback_001
 */
HWTEST_F(RendererInServerThirdUnitTest, ReConfigDupStreamCallback_001, TestSize.Level1)
{
    AudioStreamInfo testStreamInfo(SAMPLE_RATE_48000, ENCODING_INVALID, SAMPLE_S24LE, MONO,
        AudioChannelLayout::CH_LAYOUT_UNKNOWN);
    InitAudioProcessConfig(testStreamInfo);
    g_rendererInServer = std::make_shared<RendererInServer>(processConfig, streamListener);
    ASSERT_NE(nullptr, g_rendererInServer);

    int32_t ret = g_rendererInServer->Init();
    ret = g_rendererInServer->ConfigServerBuffer();
    EXPECT_EQ(SUCCESS, ret);

    int32_t innerCapId = 1;
    uint32_t dupStreamIndex = 1;
    size_t dupTotalSizeInFrameTest = 1;
    size_t dupSpanSizeInFrameTest = 1;
    size_t dupByteSizePerFrameTest = 1;
    g_rendererInServer->innerCapIdToDupStreamCallbackMap_[innerCapId] =
        std::make_shared<StreamCallbacks>(dupStreamIndex, g_rendererInServer);
    g_rendererInServer->innerCapIdToDupStreamCallbackMap_[innerCapId]->GetDupRingBuffer() =
        AudioRingCache::Create(dupTotalSizeInFrameTest * dupByteSizePerFrameTest);
    g_rendererInServer->offloadEnable_ = true;
    g_rendererInServer->dupTotalSizeInFrame_ = dupTotalSizeInFrameTest;
    g_rendererInServer->dupSpanSizeInFrame_ = dupSpanSizeInFrameTest;
    g_rendererInServer->dupByteSizePerFrame_ = dupByteSizePerFrameTest;

    g_rendererInServer->ReConfigDupStreamCallback();
    EXPECT_EQ(g_rendererInServer->dupTotalSizeInFrame_, dupSpanSizeInFrameTest *
        (TEST_DUP_OFFLOAD_LEN / TEST_DUP_DEFAULT_LEN));

    g_rendererInServer->offloadEnable_ = false;
    g_rendererInServer->dupSpanSizeInFrame_ = dupSpanSizeInFrameTest;
    g_rendererInServer->ReConfigDupStreamCallback();
    EXPECT_EQ(g_rendererInServer->dupTotalSizeInFrame_, dupSpanSizeInFrameTest *
        (TEST_DUP_COMMON_LEN / TEST_DUP_DEFAULT_LEN));
    g_rendererInServer->ReConfigDupStreamCallback();
    EXPECT_EQ(g_rendererInServer->dupTotalSizeInFrame_, dupSpanSizeInFrameTest *
        (TEST_DUP_COMMON_LEN / TEST_DUP_DEFAULT_LEN));
    
    g_rendererInServer->dupSpanSizeInFrame_ = TEST_MAX_INNERCAP_BUFFER_SIZE;
    g_rendererInServer->ReConfigDupStreamCallback();
    EXPECT_EQ(g_rendererInServer->dupTotalSizeInFrame_, TEST_MAX_INNERCAP_BUFFER_SIZE / dupByteSizePerFrameTest);
}
} // namespace AudioStandard
} // namespace OHOS