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

#include "audio_endpoint_unit_test.h"
#include "audio_endpoint.h"
#include "audio_endpoint_private.h"
#include "audio_device_info.h"
#include "audio_errors.h"
#include "audio_process_config.h"
#include "audio_service.h"
#include "audio_stream_info.h"
#include "policy_handler.h"
#include "oh_audio_buffer.h"
#include "audio_utils.h"
#include "manager/hdi_adapter_manager.h"
#include "i_renderer_stream.h"

#include <gtest/gtest.h>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <optional>

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
constexpr uint64_t TEST_ENDPOINT_ID = 123;

static AudioProcessConfig InitServerProcessConfig()
{
    AudioProcessConfig config;
    config.appInfo.appUid = 1000;
    config.appInfo.appPid = 1000;
    config.streamInfo.format = SAMPLE_S32LE;
    config.streamInfo.samplingRate = SAMPLE_RATE_48000;
    config.streamInfo.channels = STEREO;
    config.streamInfo.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;
    config.audioMode = AudioMode::AUDIO_MODE_PLAYBACK;
    config.streamType = AudioStreamType::STREAM_MUSIC;
    config.deviceType = DEVICE_TYPE_SPEAKER;
    return config;
}

static std::shared_ptr<AudioEndpointInner> CreateOutputEndpointInner(AudioEndpoint::EndpointType type)
{
    AudioProcessConfig config = InitServerProcessConfig();
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    AudioStreamInfo audioStreamInfo = { SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, STEREO, CH_LAYOUT_STEREO };
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    std::shared_ptr<AudioEndpointInner> audioEndpointInner =
        std::make_shared<AudioEndpointInner>(type, TEST_ENDPOINT_ID, config.audioMode);
    
    std::string adapterName = "";
    bool isUltraFast = false;
    AudioEndpointConfig endpointConfig = {
        .deviceInfo = deviceInfo,
        .streamInfo = audioStreamInfo,
        .adapterName = adapterName,
        .audioMode = config.audioMode,
        .streamType = config.streamType,
        .isUltraFast = isUltraFast
    };
    
    if (!audioEndpointInner->Config(endpointConfig)) {
        std::shared_ptr<IAudioRenderSink> sink = audioEndpointInner->GetFastSink(deviceInfo, type);
        if (sink != nullptr) {
            sink->DeInit();
        }
        audioEndpointInner->Config(endpointConfig);
    }
    
    return audioEndpointInner;
}

static std::shared_ptr<AudioEndpointInner> CreateInputEndpointInner(AudioEndpoint::EndpointType type)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.audioMode = AudioMode::AUDIO_MODE_RECORD;
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::INPUT_DEVICE;
    AudioStreamInfo audioStreamInfo = { SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, STEREO, CH_LAYOUT_STEREO };
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    std::shared_ptr<AudioEndpointInner> audioEndpointInner =
        std::make_shared<AudioEndpointInner>(type, TEST_ENDPOINT_ID, config.audioMode);
    
    std::string adapterName = "";
    bool isUltraFast = false;
    AudioEndpointConfig endpointConfig = {
        .deviceInfo = deviceInfo,
        .streamInfo = audioStreamInfo,
        .adapterName = adapterName,
        .audioMode = config.audioMode,
        .streamType = config.streamType,
        .isUltraFast = isUltraFast
    };
    
    if (!audioEndpointInner->Config(endpointConfig)) {
        std::shared_ptr<IAudioCaptureSource> source = audioEndpointInner->GetFastSource(deviceInfo.networkId_, type);
        if (source != nullptr) {
            source->DeInit();
        }
        audioEndpointInner->Config(endpointConfig);
    }
    
    return audioEndpointInner;
}

HWTEST_F(AudioEndpointUnitTest, GenerateEndpointKey_001, TestSize.Level1)
{
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    deviceInfo.a2dpOffloadFlag_ = A2DP_NOT_OFFLOAD;
    deviceInfo.networkId_ = "local";
    deviceInfo.deviceRole_ = OUTPUT_DEVICE;
    std::string key = AudioEndpoint::GenerateEndpointKey(deviceInfo, 1);
    EXPECT_FALSE(key.empty());
}

HWTEST_F(AudioEndpointUnitTest, GenerateEndpointKey_002, TestSize.Level1)
{
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    deviceInfo.networkId_ = "local";
    deviceInfo.deviceRole_ = OUTPUT_DEVICE;
    std::string key = AudioEndpoint::GenerateEndpointKey(deviceInfo, 1);
    EXPECT_FALSE(key.empty());
}

HWTEST_F(AudioEndpointUnitTest, GetFastSink_002, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    deviceInfo.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    deviceInfo.a2dpOffloadFlag_ = A2DP_NOT_OFFLOAD;
    
    auto sink = audioEndpointInner->GetFastSink(deviceInfo, AudioEndpoint::TYPE_MMAP);
    EXPECT_NE(sink, nullptr);
}

HWTEST_F(AudioEndpointUnitTest, GetFastSink_003, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    deviceInfo.deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    
    auto sink = audioEndpointInner->GetFastSink(deviceInfo, AudioEndpoint::TYPE_MMAP);
    EXPECT_NE(sink, nullptr);
}

HWTEST_F(AudioEndpointUnitTest, GetFastSink_004, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_VOIP_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    deviceInfo.deviceType_ = DEVICE_TYPE_SPEAKER;
    
    auto sink = audioEndpointInner->GetFastSink(deviceInfo, AudioEndpoint::TYPE_VOIP_MMAP);
    EXPECT_NE(sink, nullptr);
}

HWTEST_F(AudioEndpointUnitTest, GetFastSource_001, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.audioMode = AudioMode::AUDIO_MODE_RECORD;
    auto audioSourceInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::INPUT_DEVICE;
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    deviceInfo.deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    
    auto source = audioSourceInner->GetFastSource(deviceInfo.networkId_, AudioEndpoint::TYPE_MMAP);
    EXPECT_NE(source, nullptr);
}

HWTEST_F(AudioEndpointUnitTest, GetFastSource_002, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.audioMode = AudioMode::AUDIO_MODE_RECORD;
    auto audioSourceInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_VOIP_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::INPUT_DEVICE;
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    deviceInfo.deviceType_ = DEVICE_TYPE_MIC;
    
    auto source = audioSourceInner->GetFastSource(deviceInfo.networkId_, AudioEndpoint::TYPE_VOIP_MMAP);
    EXPECT_NE(source, nullptr);
}

HWTEST_F(AudioEndpointUnitTest, InitSinkAttr_001, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioEndpointConfig endpointConfig;
    endpointConfig.deviceInfo.networkId_ = "remote_network_id";
    endpointConfig.deviceInfo.deviceType_ = DEVICE_TYPE_SPEAKER;
    endpointConfig.adapterName = "";
    endpointConfig.isUltraFast = false;
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_MMAP;
    audioEndpointInner->dstStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    audioEndpointInner->dstStreamInfo_.channels = STEREO;
    audioEndpointInner->dstStreamInfo_.format = SAMPLE_S16LE;
    
    auto attr = audioEndpointInner->InitSinkAttr(endpointConfig);
    EXPECT_EQ(attr.adapterName, "remote");
}

HWTEST_F(AudioEndpointUnitTest, InitSinkAttr_002, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioEndpointConfig endpointConfig;
    endpointConfig.deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    endpointConfig.deviceInfo.deviceType_ = DEVICE_TYPE_SPEAKER;
    endpointConfig.adapterName = "dp";
    endpointConfig.isUltraFast = false;
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_MMAP;
    audioEndpointInner->dstStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    audioEndpointInner->dstStreamInfo_.channels = STEREO;
    audioEndpointInner->dstStreamInfo_.format = SAMPLE_S16LE;
    
    auto attr = audioEndpointInner->InitSinkAttr(endpointConfig);
    EXPECT_EQ(attr.adapterName, "dp");
    EXPECT_EQ(attr.pin, AUDIO_PIN_OUT_DP);
}

HWTEST_F(AudioEndpointUnitTest, InitSinkAttr_003, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioEndpointConfig endpointConfig;
    endpointConfig.deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    endpointConfig.deviceInfo.deviceType_ = DEVICE_TYPE_SPEAKER;
    endpointConfig.adapterName = "";
    endpointConfig.isUltraFast = true;
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_MMAP;
    audioEndpointInner->dstStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    audioEndpointInner->dstStreamInfo_.channels = STEREO;
    audioEndpointInner->dstStreamInfo_.format = SAMPLE_S16LE;
    
    auto attr = audioEndpointInner->InitSinkAttr(endpointConfig);
    EXPECT_GT(attr.period, 0);
}

HWTEST_F(AudioEndpointUnitTest, InitSinkAttr_004, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_VOIP_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioEndpointConfig endpointConfig;
    endpointConfig.deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    endpointConfig.deviceInfo.deviceType_ = DEVICE_TYPE_SPEAKER;
    endpointConfig.adapterName = "";
    endpointConfig.isUltraFast = false;
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_VOIP_MMAP;
    audioEndpointInner->dstStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    audioEndpointInner->dstStreamInfo_.channels = STEREO;
    audioEndpointInner->dstStreamInfo_.format = SAMPLE_S16LE;
    
    auto attr = audioEndpointInner->InitSinkAttr(endpointConfig);
    EXPECT_EQ(attr.audioStreamFlag, AUDIO_FLAG_VOIP_FAST);
}

HWTEST_F(AudioEndpointUnitTest, InitSourceAttr_002, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.audioMode = AudioMode::AUDIO_MODE_RECORD;
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.networkId_ = "remote_network_id";
    deviceInfo.deviceType_ = DEVICE_TYPE_MIC;
    
    auto attr = audioEndpointInner->InitSourceAttr(deviceInfo);
    EXPECT_EQ(attr.adapterName, "remote");
}

HWTEST_F(AudioEndpointUnitTest, InitSourceAttr_003, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.audioMode = AudioMode::AUDIO_MODE_RECORD;
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_VOIP_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    deviceInfo.deviceType_ = DEVICE_TYPE_MIC;
    
    auto attr = audioEndpointInner->InitSourceAttr(deviceInfo);
    EXPECT_EQ(attr.audioStreamFlag, AUDIO_FLAG_VOIP_FAST);
    EXPECT_EQ(attr.sourceType, SOURCE_TYPE_VOICE_COMMUNICATION);
}

HWTEST_F(AudioEndpointUnitTest, InitTransBuffer_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 0;
    audioEndpointInner->dstByteSizePerFrame_ = 4;
    audioEndpointInner->InitTransBuffer();
    EXPECT_NE(audioEndpointInner->transBuffer_, nullptr);
}

HWTEST_F(AudioEndpointUnitTest, InitTransBuffer_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 1000000;
    audioEndpointInner->dstByteSizePerFrame_ = 4;
    audioEndpointInner->InitTransBuffer();
    EXPECT_NE(audioEndpointInner->transBuffer_, nullptr);
}

HWTEST_F(AudioEndpointUnitTest, IsBufferDataInsufficient_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    bool result = audioEndpointInner->IsBufferDataInsufficient(-1, 100);
    EXPECT_FALSE(result);
    
    result = audioEndpointInner->IsBufferDataInsufficient(50, 100);
    EXPECT_TRUE(result);
    
    result = audioEndpointInner->IsBufferDataInsufficient(100, 100);
    EXPECT_FALSE(result);
    
    result = audioEndpointInner->IsBufferDataInsufficient(150, 100);
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, GetPredictNextReadTime_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 100;
    audioEndpointInner->readTimeModel_.isConfiged = true;
    audioEndpointInner->readTimeModel_.sampleRate_ = SAMPLE_RATE_48000;
    audioEndpointInner->posInFrame_.store(100);
    audioEndpointInner->stopUpdateThread_ = true;
    
    int64_t time = audioEndpointInner->GetPredictNextReadTime(100);
    EXPECT_GE(time, 0);
}

HWTEST_F(AudioEndpointUnitTest, GetPredictNextWriteTime_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 100;
    audioEndpointInner->writeTimeModel_.isConfiged = true;
    audioEndpointInner->writeTimeModel_.sampleRate_ = SAMPLE_RATE_48000;
    audioEndpointInner->posInFrame_.store(100);
    
    int64_t time = audioEndpointInner->GetPredictNextWriteTime(100);
    EXPECT_GE(time, 0);
}

HWTEST_F(AudioEndpointUnitTest, RecordPrepareNextLoop_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateInputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 100;
    audioEndpointInner->dstAudioBuffer_ = std::make_shared<OHAudioBuffer>(AUDIO_SERVER_SHARED, 
        1000, 100, 4);
    BasicBufferInfo basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->ohAudioBufferBase_.basicBufferInfo_ = &basicBufferInfo;
    
    int64_t wakeUpTime = 0;
    bool result = audioEndpointInner->RecordPrepareNextLoop(0, wakeUpTime);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, RecordPrepareNextLoop_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateInputEndpointInner(AudioEndpoint::TYPE_VOIP_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 100;
    audioEndpointInner->dstAudioBuffer_ = std::make_shared<OHAudioBuffer>(AUDIO_SERVER_SHARED, 
        1000, 100, 4);
    BasicBufferInfo basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->ohAudioBufferBase_.basicBufferInfo_ = &basicBufferInfo;
    
    int64_t wakeUpTime = 0;
    bool result = audioEndpointInner->RecordPrepareNextLoop(0, wakeUpTime);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, PrepareNextLoop_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 100;
    audioEndpointInner->dstAudioBuffer_ = std::make_shared<OHAudioBuffer>(AUDIO_SERVER_SHARED, 
        1000, 100, 4);
    BasicBufferInfo basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->ohAudioBufferBase_.basicBufferInfo_ = &basicBufferInfo;
    
    int64_t wakeUpTime = 0;
    std::function<void()> moveClientIndex;
    bool result = audioEndpointInner->PrepareNextLoop(0, wakeUpTime, moveClientIndex);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, CheckSyncInfo_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 0;
    audioEndpointInner->dstAudioBuffer_ = std::make_shared<OHAudioBuffer>(AUDIO_SERVER_SHARED, 
        1000, 100, 4);
    BasicBufferInfo basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->ohAudioBufferBase_.basicBufferInfo_ = &basicBufferInfo;
    
    audioEndpointInner->CheckSyncInfo(100);
}

HWTEST_F(AudioEndpointUnitTest, CheckSyncInfo_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 100;
    audioEndpointInner->dstAudioBuffer_ = std::make_shared<OHAudioBuffer>(AUDIO_SERVER_SHARED, 
        1000, 100, 4);
    BasicBufferInfo basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->ohAudioBufferBase_.basicBufferInfo_ = &basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->SetSyncReadFrame(50);
    
    audioEndpointInner->CheckSyncInfo(100);
}

HWTEST_F(AudioEndpointUnitTest, RecordCheckSyncInfo_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateInputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 0;
    audioEndpointInner->dstAudioBuffer_ = std::make_shared<OHAudioBuffer>(AUDIO_SERVER_SHARED, 
        1000, 100, 4);
    BasicBufferInfo basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->ohAudioBufferBase_.basicBufferInfo_ = &basicBufferInfo;
    
    audioEndpointInner->RecordCheckSyncInfo(100);
}

HWTEST_F(AudioEndpointUnitTest, RecordCheckSyncInfo_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateInputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->dstSpanSizeInframe_ = 100;
    audioEndpointInner->dstAudioBuffer_ = std::make_shared<OHAudioBuffer>(AUDIO_SERVER_SHARED, 
        1000, 100, 4);
    BasicBufferInfo basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->ohAudioBufferBase_.basicBufferInfo_ = &basicBufferInfo;
    audioEndpointInner->dstAudioBuffer_->SetSyncWriteFrame(50);
    
    audioEndpointInner->RecordCheckSyncInfo(100);
}

HWTEST_F(AudioEndpointUnitTest, IsDualStream_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    CaptureInfo capInfo;
    capInfo.dualDeviceName = std::optional<std::string>{"dual_device"};
    
    bool result = audioEndpointInner->IsDualStream(capInfo);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, IsDualStream_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    CaptureInfo capInfo;
    capInfo.dualDeviceName = std::nullopt;
    
    bool result = audioEndpointInner->IsDualStream(capInfo);
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, IsDupRenderCallbackMode_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    CaptureInfo capInfo;
    capInfo.dualDeviceName = std::nullopt;
    
    bool result = audioEndpointInner->IsDupRenderCallbackMode(1, false);
    EXPECT_FALSE(result);
    
    result = audioEndpointInner->IsDupRenderCallbackMode(1, true);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, StopByRestore_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->deviceInfo_.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    
    AudioEndpoint::RestoreInfo restoreInfo;
    restoreInfo.deviceChangeReason = static_cast<int32_t>(AudioStreamDeviceChangeReason::OLD_DEVICE_UNAVALIABLE);
    
    audioEndpointInner->StopByRestore(restoreInfo);
}

HWTEST_F(AudioEndpointUnitTest, StopUpdateThread_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::IDEL;
    audioEndpointInner->isStarted_ = true;
    audioEndpointInner->delayStopTime_ = ClockTime::GetCurNano() - 2000000000;
    
    HdiAdapterManager::GetInstance().ReleaseId(audioEndpointInner->fastRenderId_);
}

HWTEST_F(AudioEndpointUnitTest, UpdateVirtualDeviceHandleInfo_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->timeInNano_ = ClockTime::GetCurNano() + 1000000000;
    
    audioEndpointInner->UpdateVirtualDeviceHandleInfo();
}

HWTEST_F(AudioEndpointUnitTest, BindCore_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->coreBinded_ = true;
    
    audioEndpointInner->BindCore();
    EXPECT_TRUE(audioEndpointInner->coreBinded_);
}

HWTEST_F(AudioEndpointUnitTest, CheckTimeAndBufferReady_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    int64_t curWritePos = 0;
    int64_t curTime = ClockTime::GetCurNano();
    int64_t wakeUpTime = curTime - 5000000000;
    
    audioEndpointInner->CheckTimeAndBufferReady(curWritePos, wakeUpTime, curTime);
}

HWTEST_F(AudioEndpointUnitTest, CheckWakeUpTime_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    int64_t wakeUpTime = ClockTime::GetCurNano() + 200000000000;
    
    audioEndpointInner->CheckWakeUpTime(wakeUpTime);
}

HWTEST_F(AudioEndpointUnitTest, ProcessUpdateAppsUidForPlayback_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    HdiAdapterManager::GetInstance().ReleaseId(audioEndpointInner->fastRenderId_);
    
    audioEndpointInner->ProcessUpdateAppsUidForPlayback();
}

HWTEST_F(AudioEndpointUnitTest, ProcessUpdateAppsUidForRecord_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateInputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    HdiAdapterManager::GetInstance().ReleaseId(audioEndpointInner->fastCaptureId_);
    
    audioEndpointInner->ProcessUpdateAppsUidForRecord();
}

HWTEST_F(AudioEndpointUnitTest, GetAudioMode_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    AudioMode mode = audioEndpointInner->GetAudioMode();
    EXPECT_EQ(mode, AudioMode::AUDIO_MODE_PLAYBACK);
}

HWTEST_F(AudioEndpointUnitTest, GetEndpointType_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    AudioEndpoint::EndpointType type = audioEndpointInner->GetEndpointType();
    EXPECT_EQ(type, AudioEndpoint::TYPE_MMAP);
}

HWTEST_F(AudioEndpointUnitTest, Config_001, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.audioMode = AudioMode::AUDIO_MODE_RECORD;
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::INPUT_DEVICE;
    AudioStreamInfo audioStreamInfo = { SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, STEREO, CH_LAYOUT_STEREO };
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    std::string adapterName = "";
    bool isUltraFast = false;
    AudioEndpointConfig endpointConfig = {
        .deviceInfo = deviceInfo,
        .streamInfo = audioStreamInfo,
        .adapterName = adapterName,
        .audioMode = config.audioMode,
        .streamType = config.streamType,
        .isUltraFast = isUltraFast
    };
    
    bool result = audioEndpointInner->Config(endpointConfig);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, Config_002, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.streamType = AudioStreamType::STREAM_VOICE_COMMUNICATION;
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    AudioStreamInfo audioStreamInfo = { SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, STEREO, CH_LAYOUT_STEREO };
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_VOIP_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    std::string adapterName = "";
    bool isUltraFast = false;
    AudioEndpointConfig endpointConfig = {
        .deviceInfo = deviceInfo,
        .streamInfo = audioStreamInfo,
        .adapterName = adapterName,
        .audioMode = config.audioMode,
        .streamType = config.streamType,
        .isUltraFast = isUltraFast
    };
    
    bool result = audioEndpointInner->Config(endpointConfig);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, Config_003, TestSize.Level1)
{
    AudioProcessConfig config = InitServerProcessConfig();
    config.streamType = AudioStreamType::STREAM_VOICE_CALL;
    
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    AudioStreamInfo audioStreamInfo = { SAMPLE_RATE_48000, ENCODING_PCM, SAMPLE_S16LE, STEREO, CH_LAYOUT_STEREO };
    deviceInfo.networkId_ = LOCAL_NETWORK_ID;
    
    auto audioEndpointInner = std::make_shared<AudioEndpointInner>(AudioEndpoint::TYPE_VOIP_MMAP, 
        TEST_ENDPOINT_ID, config.audioMode);
    
    std::string adapterName = "";
    bool isUltraFast = false;
    AudioEndpointConfig endpointConfig = {
        .deviceInfo = deviceInfo,
        .streamInfo = audioStreamInfo,
        .adapterName = adapterName,
        .audioMode = config.audioMode,
        .streamType = config.streamType,
        .isUltraFast = isUltraFast
    };
    
    bool result = audioEndpointInner->Config(endpointConfig);
    EXPECT_TRUE(result);
}

HWTEST_F(AudioEndpointUnitTest, StartDevice_001, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::RUNNING;
    
    bool result = audioEndpointInner->StartDevice(AudioEndpoint::INVALID, 0);
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, StartDevice_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::IDEL;
    
    HdiAdapterManager::GetInstance().ReleaseId(audioEndpointInner->fastRenderId_);
    
    bool result = audioEndpointInner->StartDevice(AudioEndpoint::RUNNING, 0);
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, DelayStopDevice_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateInputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::IDEL;
    
    HdiAdapterManager::GetInstance().ReleaseId(audioEndpointInner->fastCaptureId_);
    
    bool result = audioEndpointInner->DelayStopDevice();
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, StopDevice_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateInputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::RUNNING;
    
    HdiAdapterManager::GetInstance().ReleaseId(audioEndpointInner->fastCaptureId_);
    
    bool result = audioEndpointInner->StopDevice();
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, OnStart_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::RUNNING;
    
    int32_t result = audioEndpointInner->OnStart(nullptr);
    EXPECT_EQ(result, SUCCESS);
}

HWTEST_F(AudioEndpointUnitTest, OnPause_003, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::RUNNING;
    
    int32_t result = audioEndpointInner->OnPause(nullptr);
    EXPECT_EQ(result, SUCCESS);
}

HWTEST_F(AudioEndpointUnitTest, OnPause_004, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointStatus_ = AudioEndpoint::IDEL;
    
    int32_t result = audioEndpointInner->OnPause(nullptr);
    EXPECT_EQ(result, SUCCESS);
}

HWTEST_F(AudioEndpointUnitTest, UnlinkProcessStream_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    int32_t result = audioEndpointInner->UnlinkProcessStream(nullptr);
    EXPECT_EQ(result, ERR_INVALID_PARAM);
}

HWTEST_F(AudioEndpointUnitTest, CheckJank_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->isStarted_ = false;
    
    audioEndpointInner->CheckJank(100);
}

HWTEST_F(AudioEndpointUnitTest, CheckJank_003, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->isStarted_ = true;
    audioEndpointInner->syncInfoSize_ = 0;
    
    audioEndpointInner->CheckJank(100);
}

HWTEST_F(AudioEndpointUnitTest, CheckJank_004, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->isStarted_ = true;
    audioEndpointInner->syncInfoSize_ = 8;
    audioEndpointInner->dstSpanSizeInframe_ = 0;
    
    audioEndpointInner->CheckJank(100);
}

HWTEST_F(AudioEndpointUnitTest, CheckUpdateState_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->startUpdate_ = false;
    
    char frame[100] = {0};
    audioEndpointInner->CheckUpdateState(frame, 100);
}

HWTEST_F(AudioEndpointUnitTest, CheckUpdateState_003, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->startUpdate_ = true;
    audioEndpointInner->renderFrameNum_ = 0;
    audioEndpointInner->last10FrameStartTime_ = 100;
    audioEndpointInner->lastGetMaxAmplitudeTime_ = 50;
    
    char frame[100] = {0};
    audioEndpointInner->CheckUpdateState(frame, 100);
    EXPECT_EQ(audioEndpointInner->startUpdate_, false);
}

HWTEST_F(AudioEndpointUnitTest, CheckUpdateState_004, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->startUpdate_ = true;
    audioEndpointInner->renderFrameNum_ = 39;
    audioEndpointInner->last10FrameStartTime_ = 100;
    audioEndpointInner->lastGetMaxAmplitudeTime_ = 50;
    
    char frame[100] = {0};
    audioEndpointInner->CheckUpdateState(frame, 100);
    EXPECT_EQ(audioEndpointInner->renderFrameNum_, 0);
}

HWTEST_F(AudioEndpointUnitTest, WaitAllProcessReady_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->readTimeModel_.ConfigSampleRate(SAMPLE_RATE_48000);
    audioEndpointInner->readTimeModel_.ResetFrameStamp(100, ClockTime::GetCurNano());
    
    uint64_t curWritePos = 100;
    audioEndpointInner->WaitAllProcessReady(curWritePos);
}

HWTEST_F(AudioEndpointUnitTest, WaitAllProcessReady_003, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->readTimeModel_.ConfigSampleRate(SAMPLE_RATE_48000);
    audioEndpointInner->readTimeModel_.ResetFrameStamp(100, ClockTime::GetCurNano());
    
    uint64_t curWritePos = 100;
    int64_t sleepTime = 100000000000;
    audioEndpointInner->timeInNano_.store(ClockTime::GetCurNano() + sleepTime);
    
    audioEndpointInner->WaitAllProcessReady(curWritePos);
}

HWTEST_F(AudioEndpointUnitTest, MixToDupStream_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_VOIP_MMAP;
    audioEndpointInner->dupBuffer_ = std::make_unique<uint8_t[]>(100);
    audioEndpointInner->dupBufferSize_ = 100;
    
    std::vector<AudioStreamData> srcDataList;
    AudioStreamData streamData;
    streamData.isInnerCapeds[1] = true;
    srcDataList.push_back(streamData);
    
    audioEndpointInner->MixToDupStream(srcDataList, 1);
}

HWTEST_F(AudioEndpointUnitTest, MixToDupStream_003, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_MMAP;
    audioEndpointInner->dupBuffer_ = std::make_unique<uint8_t[]>(100);
    audioEndpointInner->dupBufferSize_ = 100;
    
    std::vector<AudioStreamData> srcDataList;
    AudioStreamData streamData;
    streamData.isInnerCapeds[1] = false;
    srcDataList.push_back(streamData);
    
    audioEndpointInner->MixToDupStream(srcDataList, 1);
}

HWTEST_F(AudioEndpointUnitTest, ProcessData_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_VOIP_MMAP;
    
    std::vector<AudioStreamData> srcDataList;
    AudioStreamData dstData;
    dstData.bufferDesc.buffer = new uint8_t[100];
    dstData.bufferDesc.bufLength = 100;
    dstData.bufferDesc.dataLength = 100;
    
    audioEndpointInner->ProcessData(srcDataList, dstData);
    delete[] dstData.bufferDesc.buffer;
}

HWTEST_F(AudioEndpointUnitTest, ProcessData_003, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    audioEndpointInner->endpointType_ = AudioEndpoint::TYPE_MMAP;
    audioEndpointInner->isExistLoopback_ = true;
    
    std::vector<AudioStreamData> srcDataList;
    AudioStreamData dstData;
    dstData.bufferDesc.buffer = new uint8_t[100];
    dstData.bufferDesc.bufLength = 100;
    dstData.bufferDesc.dataLength = 100;
    
    audioEndpointInner->ProcessData(srcDataList, dstData);
    delete[] dstData.bufferDesc.buffer;
}

HWTEST_F(AudioEndpointUnitTest, ProcessToDupStream_002, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    std::vector<AudioStreamData> audioDataList;
    AudioStreamData dstStreamData;
    
    audioEndpointInner->ProcessToDupStream(audioDataList, dstStreamData, 999);
}

HWTEST_F(AudioEndpointUnitTest, IsInvalidBuffer_006, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    uint8_t buffer[1] = {1};
    bool result = audioEndpointInner->IsInvalidBuffer(buffer, 0, SAMPLE_U8);
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, IsInvalidBuffer_007, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    int16_t buffer[1] = {1};
    bool result = audioEndpointInner->IsInvalidBuffer(reinterpret_cast<uint8_t*>(buffer), 1, SAMPLE_S16LE);
    EXPECT_FALSE(result);
}

HWTEST_F(AudioEndpointUnitTest, IsInvalidBuffer_008, TestSize.Level1)
{
    auto audioEndpointInner = CreateOutputEndpointInner(AudioEndpoint::TYPE_MMAP);
    
    uint8_t buffer[1] = {1};
    bool result = audioEndpointInner->IsInvalidBuffer(buffer, 1, static_cast<AudioSampleFormat>(100));
    EXPECT_FALSE(result);
}

}  // namespace AudioStandard
}  // namespace OHOS
