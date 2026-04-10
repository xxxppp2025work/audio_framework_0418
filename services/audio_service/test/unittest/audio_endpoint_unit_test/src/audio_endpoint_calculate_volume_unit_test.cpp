/*
 * Copyright (c) 2024-2026 Huawei Device Co., Ltd.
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

#include "audio_endpoint_calculate_volume_unit_test.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "audio_device_info.h"
#include "audio_endpoint.h"
#include "audio_errors.h"
#include "audio_info.h"
#include "audio_process_config.h"
#include "audio_stream_info.h"
#include "audio_volume.h"
#include "audio_common_utils.h"
#include "audio_endpoint.cpp"
#include "audio_endpoint_sink_adapter.cpp"

using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {

namespace {
    // 测试常量
    constexpr int32_t VOLUME_SHIFT_NUMBER = 16; // 1 << 16 = 65536
    constexpr int32_t SHARED_VOLUME_MAX = 65536;
    constexpr float VOLUME_EPSILON = 1e-6f;
    constexpr uint32_t TEST_SESSION_ID = 12345;
    constexpr uint32_t TEST_FRAME_LEN = 960; // 20ms at 48kHz
    constexpr uint32_t TEST_SAMPLING_RATE = 48000;
    constexpr uint32_t TEST_DURATION_MS = 200; // 200ms 渐变时间
    constexpr float TEST_VOLUME_FULL = 1.0f;
    constexpr float TEST_VOLUME_HALF = 0.5f;
    constexpr float TEST_VOLUME_ZERO = 0.0f;
    constexpr float TEST_VOLUME_LOW = 0.1f;
    constexpr float TEST_VOLUME_HIGH = 0.9f;
    constexpr uint64_t TEST_ENDPOINT_ID = 123;
} // namespace

// Mock AudioVolume 类
class MockAudioVolume : public AudioVolume {
public:
    MOCK_METHOD(float, GetVolume, (uint32_t sessionId, int32_t streamType, 
        const std::string &deviceClass, VolumeValues *volumes), (override));
    MOCK_METHOD(void, SetHistoryVolume, (uint32_t sessionId, float volume, uint32_t durationMs), (override));
    MOCK_METHOD(void, Monitor, (uint32_t sessionId, bool isOutput), (override));
    MOCK_METHOD(float, GetHistoryVolume, (uint32_t sessionId), (override));
    
    static MockAudioVolume* instance_;
    
    static MockAudioVolume* GetMockInstance() {
        if (instance_ == nullptr) {
            instance_ = new MockAudioVolume();
        }
        return instance_;
    }
    
    static void DestroyMockInstance() {
        if (instance_ != nullptr) {
            delete instance_;
            instance_ = nullptr;
        }
    }
};

MockAudioVolume* MockAudioVolume::instance_ = nullptr;

// Mock AudioProcessStream 类
class MockAudioProcessStream : public IAudioProcessStream {
public:
    MOCK_METHOD(std::shared_ptr<OHAudioBufferBase>, GetStreamBuffer, (), (override));
    MOCK_METHOD(AudioStreamInfo, GetStreamInfo, (), (override));
    MOCK_METHOD(uint32_t, GetAudioSessionId, (), (override));
    MOCK_METHOD(AudioStreamType, GetAudioStreamType, (), (override));
    MOCK_METHOD(StreamUsage, GetUsage, (), (override));
    MOCK_METHOD(SourceType, GetSource, (), (override));
    MOCK_METHOD(void, SetInnerCapState, (bool isInnerCapped, int32_t innerCapId), (override));
    MOCK_METHOD(bool, GetInnerCapState, (int32_t innerCapId), (override));
    MOCK_METHOD((std::unordered_map<int32_t, bool>), GetInnerCapState, (), (override));
    MOCK_METHOD(AppInfo, GetAppInfo, (), (override));
    MOCK_METHOD(BufferDesc&, GetConvertedBuffer, (), (override));
    MOCK_METHOD(bool, GetMuteState, (), (override));
    MOCK_METHOD(AudioProcessConfig, GetAudioProcessConfig, (), (override));
    MOCK_METHOD(void, WriteDumpFile, (void* buffer, size_t bufferSize), (override));
    MOCK_METHOD(int32_t, SetDefaultOutputDevice, (int32_t defaultOutputDevice, bool skipForce), (override));
    MOCK_METHOD(int32_t, SetSilentModeAndMixWithOthers, (bool on), (override));
    MOCK_METHOD(uint32_t, GetSpanSizeInFrame, (), (override));
    MOCK_METHOD(uint32_t, GetByteSizePerFrame, (), (override));
    MOCK_METHOD(StreamStatus, GetStreamInServerStatus, (), (override));
    MOCK_METHOD(void, EnableStandby, (), (override));
    MOCK_METHOD(std::time_t, GetStartMuteTime, (), (override));
    MOCK_METHOD(void, SetStartMuteTime, (std::time_t time), (override));
    MOCK_METHOD(bool, GetSilentState, (), (override));
    MOCK_METHOD(void, SetSilentState, (bool state), (override));
    MOCK_METHOD(void, AddMuteFrameSize, (int64_t muteFrameCnt), (override));
    MOCK_METHOD(void, AddNormalFrameSize, (), (override));
    MOCK_METHOD(void, AddNoDataFrameSize, (), (override));
    MOCK_METHOD(StreamStatus, GetStreamStatus, (), (override));
    MOCK_METHOD(int32_t, SetAudioHapticsSyncId, (int32_t audioHapticsSyncId), (override));
    MOCK_METHOD(bool, PrepareRingBuffer, (uint64_t curRead, RingBufferWrapper& ringBuffer,
        int32_t &audioHapticsSyncId), (override));
    MOCK_METHOD(void, PrepareStreamDataBuffer,
        (size_t spanSizeInByte, RingBufferWrapper &ringBuffer, AudioStreamData &streamData), (override));
    MOCK_METHOD(void, DfxOperationAndCalcMuteFrame, (BufferDesc &bufferDesc), (override));
};

void AudioEndpointCalculateVolumeUnitTest::SetUpTestCase(void)
{
    // 测试套件初始化
}

void AudioEndpointCalculateVolumeUnitTest::TearDownTestCase(void)
{
    // 测试套件清理
    MockAudioVolume::DestroyMockInstance();
}

void AudioEndpointCalculateVolumeUnitTest::SetUp(void)
{
    // 每个测试用例前的初始化
    mockVolume_ = MockAudioVolume::GetMockInstance();
    mockProcessStream_ = std::make_shared<MockAudioProcessStream>();
    
    // 创建 AudioEndpointInner 实例
    AudioEndpoint::EndpointType type = AudioEndpoint::TYPE_MMAP;
    AudioProcessConfig clientConfig = {};
    audioEndpointInner_ = std::make_shared<AudioEndpointInner>(type, TEST_ENDPOINT_ID, clientConfig.audioMode);
    ASSERT_NE(audioEndpointInner_, nullptr);
    
    // 初始化 endpoint 配置
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    deviceInfo.deviceType_ = DEVICE_TYPE_SPEAKER;
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    deviceInfo.deviceClass_ = "Speaker";
    
    AudioStreamInfo streamInfo = { 
        TEST_SAMPLING_RATE, 
        ENCODING_PCM, 
        SAMPLE_S16LE, 
        STEREO, 
        CH_LAYOUT_STEREO 
    };
    
    audioEndpointInner_->deviceInfo_ = deviceInfo;
    audioEndpointInner_->dstStreamInfo_ = streamInfo;
    
    // 添加 mock process stream 到 processList_
    audioEndpointInner_->processList_.push_back(mockProcessStream_.get());
    
    // 创建 process buffer
    AudioBufferHolder bufferHolder = AudioBufferHolder::AUDIO_CLIENT;
    uint32_t totalSizeInFrame = 0;
    uint32_t byteSizePerFrame = 0;
    auto processBuffer = std::make_shared<OHAudioBufferBase>(bufferHolder, totalSizeInFrame, byteSizePerFrame);
    audioEndpointInner_->processBufferList_.push_back(processBuffer);
}

void AudioEndpointCalculateVolumeUnitTest::TearDown(void)
{
    // 每个测试用例后的清理
    audioEndpointInner_->processList_.clear();
    audioEndpointInner_->processBufferList_.clear();
    audioEndpointInner_.reset();
    mockProcessStream_.reset();
}

// 辅助函数：设置基本 mock 期望
void AudioEndpointCalculateVolumeUnitTest::SetupBasicMockExpectations(
    AudioStreamType streamType, uint32_t sessionId, float finalVolume, const VolumeValues& volumes)
{
    EXPECT_CALL(*mockProcessStream_, GetAudioStreamType())
        .WillOnce(Return(streamType));
    EXPECT_CALL(*mockProcessStream_, GetAudioSessionId())
        .WillOnce(Return(sessionId));
    EXPECT_CALL(*mockProcessStream_, GetAudioProcessConfig())
        .WillOnce(Return(AudioProcessConfig{}));
    EXPECT_CALL(*mockProcessStream_, GetMuteState())
        .WillOnce(Return(false));
    EXPECT_CALL(*mockProcessStream_, GetSpanSizeInFrame())
        .WillOnce(Return(TEST_FRAME_LEN));
}

// 辅助函数：设置 AudioVolume mock 期望
void AudioEndpointCalculateVolumeUnitTest::SetupAudioVolumeMockExpectations(
    uint32_t sessionId, int32_t streamType, const std::string& deviceClass,
    float returnVolume, const VolumeValues& volumes)
{
    EXPECT_CALL(*mockVolume_, GetVolume(sessionId, streamType, deviceClass, _))
        .WillOnce(DoAll(SetArgPointee<3>(volumes), Return(returnVolume)));
}

/**
 * @tc.name  : CalculateVolume_BasicVolume_001
 * @tc.number: CalculateVolume_BasicVolume_001
 * @tc.desc  : 测试基本音量获取，验证 AudioVolume::GetVolume 返回的音量被正确转换为 volumeStart
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_BasicVolume_001, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = 0;
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证音量转换：finalVolume * 65536
    int32_t expectedVolumeStart = static_cast<int32_t>(finalVolume * SHARED_VOLUME_MAX);
    EXPECT_EQ(result.volumeStart, expectedVolumeStart);
    
    // 验证其他字段
    EXPECT_FALSE(result.muteFlag);
    int32_t expectedVolumeEnd = static_cast<int32_t>(volumes.volumeStream * SHARED_VOLUME_MAX);
    EXPECT_EQ(static_cast<int32_t>(result.volumeEnd), expectedVolumeEnd);
}

/**
 * @tc.name  : CalculateVolume_FullVolume_002
 * @tc.number: CalculateVolume_FullVolume_002
 * @tc.desc  : 测试满音量（1.0）的正确转换
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_FullVolume_002, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_FULL;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_FULL;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_FULL;
    volumes.durationMs = 0;
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 满音量应该转换为 65536
    EXPECT_EQ(result.volumeStart, SHARED_VOLUME_MAX);
    EXPECT_FALSE(result.needVolumeRamp); // 音量相同，不需要渐变
}

/**
 * @tc.name  : CalculateVolume_ZeroVolume_003
 * @tc.number: CalculateVolume_ZeroVolume_003
 * @tc.desc  : 测试零音量（静音）的正确转换
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_ZeroVolume_003, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_ZERO;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_ZERO;
    volumes.volumeStream = TEST_VOLUME_ZERO;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = 0;
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 零音量应该转换为 0
    EXPECT_EQ(result.volumeStart, 0);
    EXPECT_FALSE(result.needVolumeRamp);
}

/**
 * @tc.name  : CalculateVolume_EnforcedTone_004
 * @tc.number: CalculateVolume_EnforcedTone_004
 * @tc.desc  : 测试 STREAM_SYSTEM_ENFORCED 流使用固定音量（强制音调）
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_EnforcedTone_004, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_SYSTEM_ENFORCED;
    uint32_t sessionId = TEST_SESSION_ID;
    
    // 设置强制音调音量
    VolumeUtils::InitEnforcedToneVolume();
    float enforcedVolume = VolumeUtils::GetEnforcedToneVolumeFixed();
    
    EXPECT_CALL(*mockProcessStream_, GetAudioStreamType())
        .WillOnce(Return(streamType));
    EXPECT_CALL(*mockProcessStream_, GetAudioSessionId())
        .WillOnce(Return(sessionId));
    EXPECT_CALL(*mockProcessStream_, GetAudioProcessConfig())
        .WillOnce(Return(AudioProcessConfig{}));
    
    // 当 VolumeUtils::IsEnforcedToneVolumeFixed() 返回 true 时，应该使用固定音量
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证使用固定音量
    int32_t expectedVolume = static_cast<int32_t>(enforcedVolume * SHARED_VOLUME_MAX);
    EXPECT_EQ(result.volumeStart, expectedVolume);
    EXPECT_FALSE(result.needVolumeRamp);
    EXPECT_EQ(result.volumeStepGain, 0.0f);
}

/**
 * @tc.name  : CalculateVolume_VolumeRamp_005
 * @tc.number: CalculateVolume_VolumeRamp_005
 * @tc.desc  : 测试音量渐变逻辑，验证从低音量到高音量的渐变计算
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_VolumeRamp_005, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HIGH; // 目标音量 0.9
    float preVolume = TEST_VOLUME_LOW;    // 前一个音量 0.1
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HIGH;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = preVolume;
    volumes.durationMs = TEST_DURATION_MS; // 200ms 渐变时间
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    // 设置渐变状态更新的期望
    uint32_t spanInFrameMs = (TEST_FRAME_LEN * 1000) / TEST_SAMPLING_RATE; // 20ms
    uint32_t times = TEST_DURATION_MS / spanInFrameMs; // 10 次
    float curVolume = (finalVolume - preVolume) / times + preVolume;
    uint32_t remainDurationMs = TEST_DURATION_MS - spanInFrameMs;
    
    EXPECT_CALL(*mockVolume_, SetHistoryVolume(sessionId, curVolume, remainDurationMs))
        .Times(1);
    EXPECT_CALL(*mockVolume_, Monitor(sessionId, true))
        .Times(1);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证渐变参数
    EXPECT_TRUE(result.needVolumeRamp);
    EXPECT_EQ(result.preVolume, preVolume);
    
    // 验证 volumeStepGain 计算
    float expectedStepGain = (curVolume - preVolume) / TEST_FRAME_LEN;
    EXPECT_NEAR(result.volumeStepGain, expectedStepGain, VOLUME_EPSILON);
}

/**
 * @tc.name  : CalculateVolume_VolumeRampReverse_006
 * @tc.number: CalculateVolume_VolumeRampReverse_006
 * @tc.desc  : 测试音量反向渐变（从高音量到低音量）
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_VolumeRampReverse_006, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_LOW;  // 目标音量 0.1
    float preVolume = TEST_VOLUME_HIGH;   // 前一个音量 0.9
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_LOW;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = preVolume;
    volumes.durationMs = TEST_DURATION_MS;
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    uint32_t spanInFrameMs = (TEST_FRAME_LEN * 1000) / TEST_SAMPLING_RATE;
    uint32_t times = TEST_DURATION_MS / spanInFrameMs;
    float curVolume = (finalVolume - preVolume) / times + preVolume;
    uint32_t remainDurationMs = TEST_DURATION_MS - spanInFrameMs;
    
    EXPECT_CALL(*mockVolume_, SetHistoryVolume(sessionId, curVolume, remainDurationMs))
        .Times(1);
    EXPECT_CALL(*mockVolume_, Monitor(sessionId, true))
        .Times(1);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    EXPECT_TRUE(result.needVolumeRamp);
    EXPECT_LT(result.volumeStepGain, 0.0f); // 反向渐变，stepGain 应为负值
}

/**
 * @tc.name  : CalculateVolume_MuteState_007
 * @tc.number: CalculateVolume_MuteState_007
 * @tc.desc  : 测试静音状态下的音量处理
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_MuteState_007, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = 0;
    
    EXPECT_CALL(*mockProcessStream_, GetAudioStreamType())
        .WillOnce(Return(streamType));
    EXPECT_CALL(*mockProcessStream_, GetAudioSessionId())
        .WillOnce(Return(sessionId));
    EXPECT_CALL(*mockProcessStream_, GetAudioProcessConfig())
        .WillOnce(Return(AudioProcessConfig{}));
    EXPECT_CALL(*mockProcessStream_, GetMuteState())
        .WillOnce(Return(true)); // 静音状态
    EXPECT_CALL(*mockProcessStream_, GetSpanSizeInFrame())
        .WillOnce(Return(TEST_FRAME_LEN));
    
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证静音标志
    EXPECT_TRUE(result.muteFlag);
    
    // 验证 volumeHap 在静音时为 0
    EXPECT_EQ(result.volumeHap, 0);
}

/**
 * @tc.name  : CalculateVolume_FrameLenZero_008
 * @tc.number: CalculateVolume_FrameLenZero_008
 * @tc.desc  : 测试边界条件：frameLen 为 0 时的错误处理
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_FrameLenZero_008, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = TEST_DURATION_MS;
    
    EXPECT_CALL(*mockProcessStream_, GetAudioStreamType())
        .WillOnce(Return(streamType));
    EXPECT_CALL(*mockProcessStream_, GetAudioSessionId())
        .WillOnce(Return(sessionId));
    EXPECT_CALL(*mockProcessStream_, GetAudioProcessConfig())
        .WillOnce(Return(AudioProcessConfig{}));
    EXPECT_CALL(*mockProcessStream_, GetMuteState())
        .WillOnce(Return(false));
    EXPECT_CALL(*mockProcessStream_, GetSpanSizeInFrame())
        .WillOnce(Return(0)); // frameLen = 0
    
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证错误处理：volumeStepGain 应为 0，不需要渐变
    EXPECT_EQ(result.volumeStepGain, 0.0f);
    EXPECT_FALSE(result.needVolumeRamp);
}

/**
 * @tc.name  : CalculateVolume_SamplingRateZero_009
 * @tc.number: CalculateVolume_SamplingRateZero_009
 * @tc.desc  : 测试边界条件：samplingRate 为 0 时的错误处理
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_SamplingRateZero_009, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = TEST_DURATION_MS;
    
    // 设置 samplingRate 为 0
    audioEndpointInner_->dstStreamInfo_.samplingRate = 0;
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证错误处理
    EXPECT_EQ(result.volumeStepGain, 0.0f);
    EXPECT_FALSE(result.needVolumeRamp);
    
    // 恢复 samplingRate
    audioEndpointInner_->dstStreamInfo_.samplingRate = TEST_SAMPLING_RATE;
}

/**
 * @tc.name  : CalculateVolume_SpanInFrameMsZero_010
 * @tc.number: CalculateVolume_SpanInFrameMsZero_010
 * @tc.desc  : 测试边界条件：spanInFrameMs 为 0 时的错误处理
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_SpanInFrameMsZero_010, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = TEST_DURATION_MS;
    
    // 设置极小的 frameLen，导致 spanInFrameMs 为 0
    uint32_t smallFrameLen = 1;
    
    EXPECT_CALL(*mockProcessStream_, GetAudioStreamType())
        .WillOnce(Return(streamType));
    EXPECT_CALL(*mockProcessStream_, GetAudioSessionId())
        .WillOnce(Return(sessionId));
    EXPECT_CALL(*mockProcessStream_, GetAudioProcessConfig())
        .WillOnce(Return(AudioProcessConfig{}));
    EXPECT_CALL(*mockProcessStream_, GetMuteState())
        .WillOnce(Return(false));
    EXPECT_CALL(*mockProcessStream_, GetSpanSizeInFrame())
        .WillOnce(Return(smallFrameLen));
    
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证错误处理
    EXPECT_EQ(result.volumeStepGain, 0.0f);
    EXPECT_FALSE(result.needVolumeRamp);
}

/**
 * @tc.name  : CalculateVolume_VolumePrecision_011
 * @tc.number: CalculateVolume_VolumePrecision_011
 * @tc.desc  : 测试音量精度转换，验证浮点音量到整数音量的转换精度
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_VolumePrecision_011, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    
    // 测试多个精度值
    std::vector<float> testVolumes = {
        0.0f, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1.0f,
        0.123456f, 0.987654f, 0.000001f
    };
    
    for (float testVolume : testVolumes) {
        VolumeValues volumes;
        volumes.volumeSystem = TEST_VOLUME_FULL;
        volumes.volumeStream = testVolume;
        volumes.volumeApp = TEST_VOLUME_FULL;
        volumes.volume = testVolume;
        volumes.volumeHistory = testVolume;
        volumes.durationMs = 0;
        
        SetupBasicMockExpectations(streamType, sessionId, testVolume, volumes);
        SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", testVolume, volumes);
        
        AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
        
        // 验证转换精度
        int32_t expectedVolumeStart = static_cast<int32_t>(testVolume * SHARED_VOLUME_MAX);
        EXPECT_EQ(result.volumeStart, expectedVolumeStart);
        
        // 验证反向转换的精度损失在可接受范围内
        float reconstructedVolume = static_cast<float>(result.volumeStart) / SHARED_VOLUME_MAX;
        EXPECT_NEAR(reconstructedVolume, testVolume, 1.0f / SHARED_VOLUME_MAX);
    }
}

/**
 * @tc.name  : CalculateVolume_MultiVolumeFactors_012
 * @tc.number: CalculateVolume_MultiVolumeFactors_012
 * @tc.desc  : 测试多音量因子组合，验证系统音量、流音量、应用音量组合后的最终音量
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_MultiVolumeFactors_012, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    
    // 测试不同的音量因子组合
    struct TestCase {
        float systemVolume;
        float streamVolume;
        float appVolume;
        float expectedFinal;
    };
    
    std::vector<TestCase> testCases = {
        {1.0f, 1.0f, 1.0f, 1.0f},      // 全满音量
        {0.5f, 1.0f, 1.0f, 0.5f},      // 系统音量减半
        {1.0f, 0.5f, 1.0f, 0.5f},      // 流音量减半
        {1.0f, 1.0f, 0.5f, 0.5f},      // 应用音量减半
        {0.5f, 0.5f, 1.0f, 0.25f},     // 系统和流音量都减半
        {0.5f, 0.5f, 0.5f, 0.125f},    // 所有音量都减半
        {0.8f, 0.6f, 0.7f, 0.336f},    // 复杂组合
    };
    
    for (const auto& testCase : testCases) {
        VolumeValues volumes;
        volumes.volumeSystem = testCase.systemVolume;
        volumes.volumeStream = testCase.streamVolume;
        volumes.volumeApp = testCase.appVolume;
        volumes.volume = testCase.expectedFinal;
        volumes.volumeHistory = testCase.expectedFinal;
        volumes.durationMs = 0;
        
        SetupBasicMockExpectations(streamType, sessionId, testCase.expectedFinal, volumes);
        SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", 
            testCase.expectedFinal, volumes);
        
        AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
        
        // 验证最终音量
        int32_t expectedVolumeStart = static_cast<int32_t>(testCase.expectedFinal * SHARED_VOLUME_MAX);
        EXPECT_EQ(result.volumeStart, expectedVolumeStart);
    }
}

/**
 * @tc.name  : CalculateVolume_NoRampNeeded_013
 * @tc.number: CalculateVolume_NoRampNeeded_013
 * @tc.desc  : 测试音量相同（差异小于 epsilon）时不需要渐变
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_NoRampNeeded_013, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = finalVolume; // 历史音量与当前音量相同
    volumes.durationMs = TEST_DURATION_MS;
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    // 不应该调用 SetHistoryVolume 和 Monitor
    EXPECT_CALL(*mockVolume_, SetHistoryVolume(_, _, _))
        .Times(0);
    EXPECT_CALL(*mockVolume_, Monitor(_, _))
        .Times(0);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证不需要渐变
    EXPECT_FALSE(result.needVolumeRamp);
    EXPECT_EQ(result.volumeStepGain, 0.0f);
}

/**
 * @tc.name  : CalculateVolume_SmallVolumeDifference_014
 * @tc.number: CalculateVolume_SmallVolumeDifference_014
 * @tc.desc  : 测试音量差异小于 epsilon 时不需要渐变
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_SmallVolumeDifference_014, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    float preVolume = TEST_VOLUME_HALF + VOLUME_EPSILON / 2; // 差异小于 epsilon
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = preVolume;
    volumes.durationMs = TEST_DURATION_MS;
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证不需要渐变（差异太小）
    EXPECT_FALSE(result.needVolumeRamp);
}

/**
 * @tc.name  : CalculateVolume_DurationMsZero_015
 * @tc.number: CalculateVolume_DurationMsZero_015
 * @tc.desc  : 测试 durationMs 为 0 时不需要渐变
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_DurationMsZero_015, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HIGH;
    float preVolume = TEST_VOLUME_LOW;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HIGH;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = preVolume;
    volumes.durationMs = 0; // 渐变时间为 0
    
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证不需要渐变（times = 0）
    EXPECT_FALSE(result.needVolumeRamp);
    EXPECT_EQ(result.volumeStepGain, 0.0f);
}

/**
 * @tc.name  : CalculateVolume_DifferentStreamTypes_016
 * @tc.number: CalculateVolume_DifferentStreamTypes_016
 * @tc.desc  : 测试不同流类型的音量计算
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_DifferentStreamTypes_016, TestSize.Level0)
{
    std::vector<AudioStreamType> streamTypes = {
        STREAM_MUSIC,
        STREAM_VOICE_CALL,
        STREAM_SYSTEM,
        STREAM_RING,
        STREAM_ALARM,
        STREAM_NOTIFICATION,
        STREAM_BLUETOOTH_SCO,
        STREAM_DTMF,
        STREAM_TTS,
        STREAM_ACCESSIBILITY
    };
    
    for (AudioStreamType streamType : streamTypes) {
        uint32_t sessionId = TEST_SESSION_ID + static_cast<uint32_t>(streamType);
        float finalVolume = TEST_VOLUME_HALF;
        
        VolumeValues volumes;
        volumes.volumeSystem = TEST_VOLUME_FULL;
        volumes.volumeStream = TEST_VOLUME_HALF;
        volumes.volumeApp = TEST_VOLUME_FULL;
        volumes.volume = finalVolume;
        volumes.volumeHistory = TEST_VOLUME_ZERO;
        volumes.durationMs = 0;
        
        SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
        SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
        
        AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
        
        // 验证所有流类型都能正确计算音量
        int32_t expectedVolumeStart = static_cast<int32_t>(finalVolume * SHARED_VOLUME_MAX);
        EXPECT_EQ(result.volumeStart, expectedVolumeStart);
    }
}

/**
 * @tc.name  : CalculateVolume_DifferentDeviceClasses_017
 * @tc.number: CalculateVolume_DifferentDeviceClasses_017
 * @tc.desc  : 测试不同设备类型的音量计算
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_DifferentDeviceClasses_017, TestSize.Level0)
{
    std::vector<std::string> deviceClasses = {
        "Speaker",
        "Headset",
        "BluetoothA2dp",
        "BluetoothSco",
        "Usb",
        "Hdmi",
        "Remote"
    };
    
    for (const std::string& deviceClass : deviceClasses) {
        audioEndpointInner_->deviceInfo_.deviceClass_ = deviceClass;
        
        AudioStreamType streamType = STREAM_MUSIC;
        uint32_t sessionId = TEST_SESSION_ID;
        float finalVolume = TEST_VOLUME_HALF;
        
        VolumeValues volumes;
        volumes.volumeSystem = TEST_VOLUME_FULL;
        volumes.volumeStream = TEST_VOLUME_HALF;
        volumes.volumeApp = TEST_VOLUME_FULL;
        volumes.volume = finalVolume;
        volumes.volumeHistory = TEST_VOLUME_ZERO;
        volumes.durationMs = 0;
        
        SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
        SetupAudioVolumeMockExpectations(sessionId, streamType, deviceClass, finalVolume, volumes);
        
        AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
        
        // 验证所有设备类型都能正确计算音量
        int32_t expectedVolumeStart = static_cast<int32_t>(finalVolume * SHARED_VOLUME_MAX);
        EXPECT_EQ(result.volumeStart, expectedVolumeStart);
    }
}

/**
 * @tc.name  : CalculateVolume_VolumeEndAndVolumeHap_018
 * @tc.number: CalculateVolume_VolumeEndAndVolumeHap_018
 * @tc.desc  : 测试 volumeEnd 和 volumeHap 的正确计算
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_VolumeEndAndVolumeHap_018, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    float streamVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = streamVolume;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = 0;
    
    // 测试非静音状态
    SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证 volumeEnd
    int32_t expectedVolumeEnd = static_cast<int32_t>(streamVolume * SHARED_VOLUME_MAX);
    EXPECT_EQ(static_cast<int32_t>(result.volumeEnd), expectedVolumeEnd);
    
    // 验证 volumeHap（非静音时等于 volumeEnd）
    EXPECT_EQ(result.volumeHap, result.volumeEnd);
}

/**
 * @tc.name  : CalculateVolume_VolumeHapMuted_019
 * @tc.number: CalculateVolume_VolumeHapMuted_019
 * @tc.desc  : 测试静音时 volumeHap 为 0
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_VolumeHapMuted_019, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = 0;
    
    EXPECT_CALL(*mockProcessStream_, GetAudioStreamType())
        .WillOnce(Return(streamType));
    EXPECT_CALL(*mockProcessStream_, GetAudioSessionId())
        .WillOnce(Return(sessionId));
    EXPECT_CALL(*mockProcessStream_, GetAudioProcessConfig())
        .WillOnce(Return(AudioProcessConfig{}));
    EXPECT_CALL(*mockProcessStream_, GetMuteState())
        .WillOnce(Return(true)); // 静音
    EXPECT_CALL(*mockProcessStream_, GetSpanSizeInFrame())
        .WillOnce(Return(TEST_FRAME_LEN));
    
    SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
    
    AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
    
    // 验证静音时 volumeHap 为 0
    EXPECT_TRUE(result.muteFlag);
    EXPECT_EQ(result.volumeHap, 0);
}

/**
 * @tc.name  : CalculateVolume_ComplexRampScenario_020
 * @tc.number: CalculateVolume_ComplexRampScenario_020
 * @tc.desc  : 测试复杂的音量渐变场景（多次渐变）
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_ComplexRampScenario_020, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    
    // 模拟多次音量变化
    std::vector<std::pair<float, float>> volumeChanges = {
        {0.0f, 0.5f},   // 从静音到半音量
        {0.5f, 1.0f},   // 从半音量到满音量
        {1.0f, 0.3f},   // 从满音量到低音量
        {0.3f, 0.0f},   // 从低音量到静音
    };
    
    for (const auto& change : volumeChanges) {
        float preVolume = change.first;
        float finalVolume = change.second;
        
        VolumeValues volumes;
        volumes.volumeSystem = TEST_VOLUME_FULL;
        volumes.volumeStream = finalVolume;
        volumes.volumeApp = TEST_VOLUME_FULL;
        volumes.volume = finalVolume;
        volumes.volumeHistory = preVolume;
        volumes.durationMs = TEST_DURATION_MS;
        
        SetupBasicMockExpectations(streamType, sessionId, finalVolume, volumes);
        SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", finalVolume, volumes);
        
        uint32_t spanInFrameMs = (TEST_FRAME_LEN * 1000) / TEST_SAMPLING_RATE;
        uint32_t times = TEST_DURATION_MS / spanInFrameMs;
        float curVolume = (finalVolume - preVolume) / times + preVolume;
        uint32_t remainDurationMs = TEST_DURATION_MS - spanInFrameMs;
        
        if (fabs(finalVolume - preVolume) > VOLUME_EPSILON) {
            EXPECT_CALL(*mockVolume_, SetHistoryVolume(sessionId, curVolume, remainDurationMs))
                .Times(1);
            EXPECT_CALL(*mockVolume_, Monitor(sessionId, true))
                .Times(1);
        }
        
        AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
        
        // 验证渐变状态
        bool shouldRamp = fabs(finalVolume - preVolume) > VOLUME_EPSILON;
        EXPECT_EQ(result.needVolumeRamp, shouldRamp);
        
        if (shouldRamp) {
            EXPECT_EQ(result.preVolume, preVolume);
        }
    }
}

/**
 * @tc.name  : CalculateVolume_VolumeClamping_021
 * @tc.number: CalculateVolume_VolumeClamping_021
 * @tc.desc  : 测试音量值在有效范围内（0.0-1.0）
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_VolumeClamping_021, TestSize.Level0)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    
    // 测试边界值和超出范围的值（假设 AudioVolume 会处理）
    std::vector<float> testVolumes = {
        0.0f,   // 最小值
        1.0f,   // 最大值
        -0.1f,  // 负值（应该被 clamp 到 0）
        1.1f,   // 超过最大值（应该被 clamp 到 1）
    };
    
    for (float testVolume : testVolumes) {
        // AudioVolume 应该返回 clamp 后的值
        float clampedVolume = std::max(0.0f, std::min(1.0f, testVolume));
        
        VolumeValues volumes;
        volumes.volumeSystem = TEST_VOLUME_FULL;
        volumes.volumeStream = clampedVolume;
        volumes.volumeApp = TEST_VOLUME_FULL;
        volumes.volume = clampedVolume;
        volumes.volumeHistory = clampedVolume;
        volumes.durationMs = 0;
        
        SetupBasicMockExpectations(streamType, sessionId, clampedVolume, volumes);
        SetupAudioVolumeMockExpectations(sessionId, streamType, "Speaker", clampedVolume, volumes);
        
        AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
        
        // 验证音量在有效范围内
        int32_t expectedVolumeStart = static_cast<int32_t>(clampedVolume * SHARED_VOLUME_MAX);
        EXPECT_EQ(result.volumeStart, expectedVolumeStart);
        EXPECT_GE(result.volumeStart, 0);
        EXPECT_LE(result.volumeStart, SHARED_VOLUME_MAX);
    }
}

/**
 * @tc.name  : CalculateVolume_Performance_022
 * @tc.number: CalculateVolume_Performance_022
 * @tc.desc  : 测试 CalculateVolume 的性能（多次调用）
 */
HWTEST_F(AudioEndpointCalculateVolumeUnitTest, CalculateVolume_Performance_022, TestSize.Level2)
{
    AudioStreamType streamType = STREAM_MUSIC;
    uint32_t sessionId = TEST_SESSION_ID;
    float finalVolume = TEST_VOLUME_HALF;
    
    VolumeValues volumes;
    volumes.volumeSystem = TEST_VOLUME_FULL;
    volumes.volumeStream = TEST_VOLUME_HALF;
    volumes.volumeApp = TEST_VOLUME_FULL;
    volumes.volume = finalVolume;
    volumes.volumeHistory = TEST_VOLUME_ZERO;
    volumes.durationMs = 0;
    
    // 设置多次调用的期望
    EXPECT_CALL(*mockProcessStream_, GetAudioStreamType())
        .WillRepeated(Return(streamType));
    EXPECT_CALL(*mockProcessStream_, GetAudioSessionId())
        .WillRepeated(Return(sessionId));
    EXPECT_CALL(*mockProcessStream_, GetAudioProcessConfig())
        .WillRepeated(Return(AudioProcessConfig{}));
    EXPECT_CALL(*mockProcessStream_, GetMuteState())
        .WillRepeated(Return(false));
    EXPECT_CALL(*mockProcessStream_, GetSpanSizeInFrame())
        .WillRepeated(Return(TEST_FRAME_LEN));
    
    EXPECT_CALL(*mockVolume_, GetVolume(sessionId, streamType, "Speaker", _))
        .WillRepeated(DoAll(SetArgPointee<3>(volumes), Return(finalVolume)));
    
    // 执行多次调用测试性能
    const int32_t iterations = 1000;
    for (int32_t i = 0; i < iterations; i++) {
        AudioEndpointInner::VolumeResult result = audioEndpointInner_->CalculateVolume(0);
        EXPECT_EQ(result.volumeStart, static_cast<int32_t>(finalVolume * SHARED_VOLUME_MAX));
    }
}

} // namespace AudioStandard
} // namespace OHOS