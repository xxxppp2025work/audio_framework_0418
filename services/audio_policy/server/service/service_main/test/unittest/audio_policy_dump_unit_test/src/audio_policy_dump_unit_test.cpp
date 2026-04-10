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
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "audio_policy_dump_unit_test.h"
#include "audio_errors.h"
#include "audio_policy_log.h"

#include <thread>
#include <memory>
#include <vector>
using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudioPolicyDumpUnitTest::SetUpTestCase(void) {}
void AudioPolicyDumpUnitTest::TearDownTestCase(void) {}
void AudioPolicyDumpUnitTest::SetUp(void) {}
void AudioPolicyDumpUnitTest::TearDown(void) {}

/**
 * @tc.name  : Test AllDeviceVolumeInfoDump.
 * @tc.number: AudioPolicyDumpUnitTest_001
 * @tc.desc  : Test AllDeviceVolumeInfoDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_001, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();
    audioPolicyDumpTest->AllDeviceVolumeInfoDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "nothing Info to hidumper\n";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test AllDeviceVolumeInfoDump.
 * @tc.number: AudioPolicyDumpUnitTest_002
 * @tc.desc  : Test AllDeviceVolumeInfoDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_002, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();
    auto remoteDeviceDescriptorTest = std::make_shared<AudioDeviceDescriptor>();
    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.AddConnectedDevice(remoteDeviceDescriptorTest);

    audioPolicyDumpTest->AllDeviceVolumeInfoDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "DeviceType";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetDumpDevices.
 * @tc.number: AudioPolicyDumpUnitTest_003
 * @tc.desc  : Test GetDumpDevices interface. hasSystemPermission = false
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_003, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescsTest;
    deviceDescsTest = audioPolicyDumpTest->GetDumpDevices(ALL_L_D_DEVICES_FLAG);
    EXPECT_EQ(deviceDescsTest.empty(), false);
}

/**
 * @tc.name  : Test GetDumpDevices.
 * @tc.number: AudioPolicyDumpUnitTest_004
 * @tc.desc  : Test GetDumpDevices interface. hasSystemPermission = false
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_004, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);
    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescsTest;
    deviceDescsTest = audioPolicyDumpTest->GetDumpDevices(INPUT_DEVICES_FLAG);
    EXPECT_EQ(deviceDescsTest.empty(), true);
}

/**
 * @tc.name  : Test GetDumpDevices.
 * @tc.number: AudioPolicyDumpUnitTest_005
 * @tc.desc  : Test GetDumpDevices interface. hasSystemPermission = false
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_005, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();
    auto remoteDeviceDescriptorTest = std::make_shared<AudioDeviceDescriptor>();
    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.AddConnectedDevice(remoteDeviceDescriptorTest);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescsTest;
    deviceDescsTest = audioPolicyDumpTest->GetDumpDevices(INPUT_DEVICES_FLAG);
    EXPECT_EQ(deviceDescsTest.empty(), true);
}

/**
 * @tc.name  : Test GetDumpDeviceInfo.
 * @tc.number: AudioPolicyDumpUnitTest_006
 * @tc.desc  : Test GetDumpDeviceInfo interface
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_006, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();
    auto remoteDeviceDescriptorTest = std::make_shared<AudioDeviceDescriptor>();
    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.AddConnectedDevice(remoteDeviceDescriptorTest);

    std::string dumpString = "";
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescsTest;
    deviceDescsTest = audioPolicyDumpTest->GetDumpDeviceInfo(dumpString, INPUT_DEVICES_FLAG);
    EXPECT_EQ(deviceDescsTest.empty(), true);
    EXPECT_EQ(audioPolicyDumpTest->conneceType_, CONNECT_TYPE_LOCAL);
}

/**
 * @tc.name  : Test GetDumpDeviceInfo.
 * @tc.number: AudioPolicyDumpUnitTest_007
 * @tc.desc  : Test GetDumpDeviceInfo interface
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_007, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();
    auto remoteDeviceDescriptorTest = std::make_shared<AudioDeviceDescriptor>();
    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.AddConnectedDevice(remoteDeviceDescriptorTest);

    std::string dumpString = "";
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescsTest;
    deviceDescsTest = audioPolicyDumpTest->GetDumpDeviceInfo(dumpString, OUTPUT_DEVICES_FLAG);
    EXPECT_EQ(deviceDescsTest.empty(), true);
    EXPECT_EQ(audioPolicyDumpTest->conneceType_, CONNECT_TYPE_LOCAL);
}

/**
 * @tc.name  : Test GetDumpDeviceInfo.
 * @tc.number: AudioPolicyDumpUnitTest_008
 * @tc.desc  : Test GetDumpDeviceInfo interface
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_008, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();
    auto remoteDeviceDescriptorTest = std::make_shared<AudioDeviceDescriptor>();
    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.AddConnectedDevice(remoteDeviceDescriptorTest);

    std::string dumpString = "";
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescsTest;
    deviceDescsTest = audioPolicyDumpTest->GetDumpDeviceInfo(dumpString, ALL_DEVICES_FLAG);
    EXPECT_EQ(deviceDescsTest.empty(), false);
    std::string TestString = "connect type";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetDumpDeviceInfo.
 * @tc.number: AudioPolicyDumpUnitTest_009
 * @tc.desc  : Test GetDumpDeviceInfo interface
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_009, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.connectedDevices_.clear();
    auto remoteDeviceDescriptorTest = std::make_shared<AudioDeviceDescriptor>();
    remoteDeviceDescriptorTest->audioStreamInfo_.clear();
    DeviceStreamInfo streamInfoTest(AudioSamplingRate::SAMPLE_RATE_44100,
        AudioEncodingType::ENCODING_PCM, AudioSampleFormat::SAMPLE_S16LE, AudioChannelLayout::CH_LAYOUT_MONO);
    remoteDeviceDescriptorTest->audioStreamInfo_.push_back(streamInfoTest);

    audioPolicyDumpTest->audioVolumeManager_.audioConnectedDevice_.AddConnectedDevice(remoteDeviceDescriptorTest);

    std::string dumpString = "";
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescsTest;
    deviceDescsTest = audioPolicyDumpTest->GetDumpDeviceInfo(dumpString, ALL_DEVICES_FLAG);
    EXPECT_EQ(deviceDescsTest.empty(), false);
    std::string TestString = "device sampleRates:";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetRingerModeDump.
 * @tc.number: AudioPolicyDumpUnitTest_010
 * @tc.desc  : Test GetRingerModeDump interface
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_010, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioPolicyManager_.SetRingerMode(AudioRingerMode::RINGER_MODE_SILENT);
    audioPolicyDumpTest->GetRingerModeDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "SILENT";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetRingerModeDump.
 * @tc.number: AudioPolicyDumpUnitTest_011
 * @tc.desc  : Test GetRingerModeDump interface
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_011, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioPolicyManager_.SetRingerMode(AudioRingerMode::RINGER_MODE_VIBRATE);
    audioPolicyDumpTest->GetRingerModeDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "VIBRATE";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetRingerModeDump.
 * @tc.number: AudioPolicyDumpUnitTest_012
 * @tc.desc  : Test GetRingerModeDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_012, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioPolicyManager_.SetRingerMode(static_cast<AudioRingerMode>(-1));

    audioPolicyDumpTest->GetRingerModeDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "UNKNOWN";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetRingerModeInfoDump.
 * @tc.number: AudioPolicyDumpUnitTest_013
 * @tc.desc  : Test GetRingerModeInfoDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_013, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    AudioRingerMode ringMode = AudioRingerMode::RINGER_MODE_VIBRATE;
    std::string callerName = "Test";
    std::string invocationTime ="Test";
    audioPolicyDumpTest->audioPolicyManager_.SaveRingerModeInfo(ringMode, callerName, invocationTime);

    audioPolicyDumpTest->GetRingerModeInfoDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "RINGER_MODE_VIBRATE";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetRingerModeInfoDump.
 * @tc.number: AudioPolicyDumpUnitTest_014
 * @tc.desc  : Test GetRingerModeInfoDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_014, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    AudioRingerMode ringMode = AudioRingerMode::RINGER_MODE_VIBRATE;
    audioPolicyDumpTest->GetRingerModeInfoDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "nothing Info to hidumper\n";
    EXPECT_FALSE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test StreamVolumesDump.
 * @tc.number: AudioPolicyDumpUnitTest_015
 * @tc.desc  : Test StreamVolumesDump interface. volumeKeyRegistrations.size() == 0
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_015, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.volumeKeyRegistrations_->Clear();

    audioPolicyDumpTest->StreamVolumesDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "nothing Info to hidumper";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetVolumeConfigDump.
 * @tc.number: AudioPolicyDumpUnitTest_016
 * @tc.desc  : Test GetVolumeConfigDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_016, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    AudioAdapterManager audioAdapterManager;
    audioAdapterManager.streamVolumeInfos_.clear();

    std::shared_ptr<StreamVolumeInfo> streamVolumeInfoPtr = std::make_shared<StreamVolumeInfo>();
    streamVolumeInfoPtr->streamType = AudioVolumeType::STREAM_ALL;
    audioAdapterManager.streamVolumeInfos_.insert({streamVolumeInfoPtr->streamType, streamVolumeInfoPtr});

    audioPolicyDumpTest->audioPolicyManager_ = audioAdapterManager;
    audioPolicyDumpTest->GetVolumeConfigDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "GetStreamMute of STREAM_ALL for streamType";
    EXPECT_FALSE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetAdjustVolumeDump.
 * @tc.number: AudioPolicyDumpUnitTest_017
 * @tc.desc  : Test GetAdjustVolumeDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_017, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->audioVolumeManager_.systemVolumeLevelInfo_->Clear();

    AudioStreamType streamType = STREAM_MEDIA;
    int32_t volumeLevel = 0;
    int32_t appUid = 0;
    std::string invocationTime = "";
    audioPolicyDumpTest->audioVolumeManager_.SaveSystemVolumeLevelInfo(streamType, volumeLevel, appUid, invocationTime);

    audioPolicyDumpTest->GetAdjustVolumeDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "DeviceType";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test AdjustVolumeAppend.
 * @tc.number: AudioPolicyDumpUnitTest_018
 * @tc.desc  : Test AdjustVolumeAppend interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_018, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    std::vector<AdjustStreamVolumeInfo> adjustInfo;
    AdjustStreamVolumeInfo adjustStreamVolumeInfoTest;
    adjustInfo.push_back(adjustStreamVolumeInfoTest);

    audioPolicyDumpTest->AdjustVolumeAppend(adjustInfo, dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "VolumeValue";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test AdjustVolumeAppend.
 * @tc.number: AudioPolicyDumpUnitTest_019
 * @tc.desc  : Test AdjustVolumeAppend interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_019, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    std::vector<AdjustStreamVolumeInfo> adjustInfo;
    audioPolicyDumpTest->AdjustVolumeAppend(adjustInfo, dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "nothing Info to hidumper";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test AudioStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_020
 * @tc.desc  : Test AudioStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_020, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioRendererChangeInfos_.clear();

    audioPolicyDumpTest->AudioStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "audiorenderer stream size";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test AudioStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_021
 * @tc.desc  : Test AudioStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_021, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioRendererChangeInfos_.clear();
    std::shared_ptr<AudioRendererChangeInfo> rendererChangeInfo = make_shared<AudioRendererChangeInfo>();
    EXPECT_NE(rendererChangeInfo, nullptr);

    rendererChangeInfo->rendererInfo.rendererFlags = 0;
    audioPolicyDumpTest->streamCollector_.audioRendererChangeInfos_.push_back(move(rendererChangeInfo));

    audioPolicyDumpTest->AudioStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "normal AudioCapturer stream";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test AudioStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_022
 * @tc.desc  : Test AudioStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_022, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioRendererChangeInfos_.clear();
    std::shared_ptr<AudioRendererChangeInfo> rendererChangeInfo = make_shared<AudioRendererChangeInfo>();
    EXPECT_NE(rendererChangeInfo, nullptr);

    rendererChangeInfo->rendererInfo.rendererFlags = 1;
    audioPolicyDumpTest->streamCollector_.audioRendererChangeInfos_.push_back(move(rendererChangeInfo));

    audioPolicyDumpTest->AudioStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "fast AudioCapturer stream";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test AudioStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_023
 * @tc.desc  : Test AudioStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_023, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioRendererChangeInfos_.clear();
    std::shared_ptr<AudioRendererChangeInfo> rendererChangeInfo = make_shared<AudioRendererChangeInfo>();
    EXPECT_NE(rendererChangeInfo, nullptr);

    rendererChangeInfo->rendererInfo.rendererFlags = 2;
    audioPolicyDumpTest->streamCollector_.audioRendererChangeInfos_.push_back(move(rendererChangeInfo));

    audioPolicyDumpTest->AudioStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "rendererStatus";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetCapturerStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_024
 * @tc.desc  : Test GetCapturerStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_024, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioCapturerChangeInfos_.clear();
    std::shared_ptr<AudioCapturerChangeInfo> capturerChangeInfos_ = make_shared<AudioCapturerChangeInfo>();
    EXPECT_NE(capturerChangeInfos_, nullptr);

    capturerChangeInfos_->clientUID = 0;
    capturerChangeInfos_->capturerInfo.capturerFlags = 0;
    audioPolicyDumpTest->streamCollector_.audioCapturerChangeInfos_.push_back(move(capturerChangeInfos_));

    audioPolicyDumpTest->GetCapturerStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "normal AudioCapturer stream";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetCapturerStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_025
 * @tc.desc  : Test GetCapturerStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_025, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioCapturerChangeInfos_.clear();
    std::shared_ptr<AudioCapturerChangeInfo> capturerChangeInfos_ = make_shared<AudioCapturerChangeInfo>();
    EXPECT_NE(capturerChangeInfos_, nullptr);

    capturerChangeInfos_->clientUID = 0;
    capturerChangeInfos_->capturerInfo.capturerFlags = 1;
    audioPolicyDumpTest->streamCollector_.audioCapturerChangeInfos_.push_back(move(capturerChangeInfos_));

    audioPolicyDumpTest->GetCapturerStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "fast AudioCapturer stream";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetCapturerStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_026
 * @tc.desc  : Test GetCapturerStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_026, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioCapturerChangeInfos_.clear();

    audioPolicyDumpTest->GetCapturerStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "audiocapturer stream size";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetCapturerStreamDump.
 * @tc.number: AudioPolicyDumpUnitTest_027
 * @tc.desc  : Test GetCapturerStreamDump interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_027, TestSize.Level4)
{
    std::string dumpString = "";
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    audioPolicyDumpTest->streamCollector_.audioCapturerChangeInfos_.clear();
    std::shared_ptr<AudioCapturerChangeInfo> capturerChangeInfos_ = make_shared<AudioCapturerChangeInfo>();
    EXPECT_NE(capturerChangeInfos_, nullptr);

    capturerChangeInfos_->clientUID = 0;
    capturerChangeInfos_->capturerInfo.capturerFlags = 2;
    audioPolicyDumpTest->streamCollector_.audioCapturerChangeInfos_.push_back(move(capturerChangeInfos_));

    audioPolicyDumpTest->GetCapturerStreamDump(dumpString);
    EXPECT_TRUE(dumpString.size() > 0);
    std::string TestString = "capturerState";
    EXPECT_TRUE(dumpString.find(TestString) != std::string::npos);
}

/**
 * @tc.name  : Test GetRingerModeType.
 * @tc.number: AudioPolicyDumpUnitTest_028
 * @tc.desc  : Test GetRingerModeType interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_028, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    std::string ret = "Test";
    ret = audioPolicyDumpTest->GetRingerModeType(static_cast<AudioRingerMode>(-1));
    EXPECT_EQ(ret, "UNKNOWMTYPE");
}

/**
 * @tc.name  : Test GetRingerModeType.
 * @tc.number: AudioPolicyDumpUnitTest_029
 * @tc.desc  : Test GetRingerModeType interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_029, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    std::string ret = "Test";
    ret = audioPolicyDumpTest->GetRingerModeType(RINGER_MODE_SILENT);
    EXPECT_EQ(ret, "RINGER_MODE_SILENT");
}

/**
 * @tc.name  : Test GetRingerModeType.
 * @tc.number: AudioPolicyDumpUnitTest_030
 * @tc.desc  : Test GetRingerModeType interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_030, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    std::string ret = "Test";
    ret = audioPolicyDumpTest->GetRingerModeType(RINGER_MODE_VIBRATE);
    EXPECT_EQ(ret, "RINGER_MODE_VIBRATE");
}

/**
 * @tc.name  : Test GetRingerModeType.
 * @tc.number: AudioPolicyDumpUnitTest_031
 * @tc.desc  : Test GetRingerModeType interface.
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_031, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    EXPECT_NE(audioPolicyDumpTest, nullptr);

    std::string ret = "Test";
    ret = audioPolicyDumpTest->GetRingerModeType(RINGER_MODE_NORMAL);
    EXPECT_EQ(ret, "RINGER_MODE_NORMAL");
}

/**
* @tc.name  : Test AudioPolicyDumpUnitTest.
* @tc.number: AudioPolicyDumpUnitTest_001
* @tc.desc  : Test AllDeviceVolumeInfoDump interface.
*/
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_032, TestSize.Level4)
{
    auto audioPolicyDump = AudioPolicyDump::GetInstance();
    std::string dumpString = "";
    audioPolicyDump.AllDeviceVolumeInfoDump(dumpString);
    EXPECT_NE(0, dumpString.size());
}

/**
* @tc.name  : Test AudioPolicyDumpUnitTest.
* @tc.number: AudioPolicyDumpUnitTest_002
* @tc.desc  : Test GetRingerModeDump interface.
*/
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_033, TestSize.Level4)
{
    auto audioPolicyDump = AudioPolicyDump::GetInstance();
    std::string dumpString = "";
    AudioPolicyManagerFactory::GetAudioPolicyManager().SetRingerMode(RINGER_MODE_SILENT);
    audioPolicyDump.GetRingerModeDump(dumpString);
    AudioPolicyManagerFactory::GetAudioPolicyManager().SetRingerMode(RINGER_MODE_VIBRATE);
    audioPolicyDump.GetRingerModeDump(dumpString);
    AudioPolicyManagerFactory::GetAudioPolicyManager().SetRingerMode(static_cast<AudioRingerMode>(3));
    audioPolicyDump.GetRingerModeDump(dumpString);
    EXPECT_NE(0, dumpString.size());
}

/**
* @tc.name  : Test AudioPolicyDumpUnitTest.
* @tc.number: AudioPolicyDumpUnitTest_003
* @tc.desc  : Test GetRingerModeInfoDump interface.
*/
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_034, TestSize.Level4)
{
    auto audioPolicyDump = AudioPolicyDump::GetInstance();
    std::string dumpString = "";
    audioPolicyDump.GetRingerModeInfoDump(dumpString);
    EXPECT_NE(0, dumpString.size());
}


/**
* @tc.name  : Test AudioPolicyDumpUnitTest.
* @tc.number: AudioPolicyDumpUnitTest_004
* @tc.desc  : Test GetRingerModeType interface.
*/
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_035, TestSize.Level4)
{
    auto audioPolicyDump = AudioPolicyDump::GetInstance();
    AudioRingerMode ringerMode = RINGER_MODE_SILENT;
    auto ret = audioPolicyDump.GetRingerModeType(ringerMode);
    EXPECT_NE(0, ret.size());
    ringerMode = RINGER_MODE_VIBRATE;
    ret = audioPolicyDump.GetRingerModeType(ringerMode);
    EXPECT_NE(0, ret.size());
    ringerMode = RINGER_MODE_NORMAL;
    ret = audioPolicyDump.GetRingerModeType(ringerMode);
    EXPECT_NE(0, ret.size());
    ringerMode = static_cast<AudioRingerMode>(3);
    ret = audioPolicyDump.GetRingerModeType(ringerMode);
    EXPECT_NE(0, ret.size());
}

/**
 * @tc.name  : Test RecordBootStateTime.
 * @tc.number: AudioPolicyDumpUnitTest_036
 * @tc.desc  : Test RecordBootStateTime AudioPolicyServerBootState
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_036, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    ASSERT_NE(audioPolicyDumpTest, nullptr);

    // Call each state to cover branches
    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::BEGIN, 100);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.begin, 100);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LOAD_LIBXML2, 200);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.loadLibxml2, 200);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LOAD_AUDIO_POLICY_CONFIG, 300);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.loadAudioPolicyConfig, 300);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LOAD_AUDIO_VOLUME_CONFIG, 400);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.loadAudioVolumeConfig, 400);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LOAD_POLICY_CONFIG, 500);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.loadPolicyConfig, 500);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LOAD_AUDIO_EFFECT_CONFIG, 600);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.loadAudioEffectConfig, 600);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LOAD_AUDIO_POLICY_GLOBAL_CONFIG, 700);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.loadAudioPolicyGlobalConfig, 700);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LOAD_AUDIO_TONE_DTMF_CONFIG, 800);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.loadAudioToneDtmfConfig, 800);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::LISTENING_DEVICE_STATUS, 900);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.listeningDeviceStatus, 900);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::PUBLISH_AVAILABLE, 1000);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.publishAvailable, 1000);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::REGISTER_ACCESS_TOKEN_CB, 1100);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.registerAccessTokenCb, 1100);
}

/**
 * @tc.name  : Test RecordBootStateTime.
 * @tc.number: AudioPolicyDumpUnitTest_037
 * @tc.desc  : Test RecordBootStateTime AudioPolicyServerBootState
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_037, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    ASSERT_NE(audioPolicyDumpTest, nullptr);

    // Call each state to cover branches
    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::REGISTER_VOLUME_KEY_EVENT, 1200);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.registerVolumeKeyEvent, 1200);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::INIT_VOLUME_DATABASE, 1300);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.initVolumeDatabase, 1300);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::INIT_DATABASE, 1400);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.initDatabase, 1400);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::GET_SCREEN_STATUS, 1450);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.getScreenStatus, 1450);

    audioPolicyDumpTest->RecordBootStateTime(AudioPolicyServerBootState::END, 1500);
    EXPECT_EQ(audioPolicyDumpTest->bootStateTimes_.end, 1500);
}

/**
 * @tc.name  : Test RecordBootStateTime.
 * @tc.number: AudioPolicyDumpUnitTest_038
 * @tc.desc  : Test RecordBootStateTime BootAnimationState
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_038, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    ASSERT_NE(audioPolicyDumpTest, nullptr);

    int32_t uid = 1003; // UID_BOOT_ANIMATION / BOOT_ANIMATION_UID

    // Branch coverage for BootAnimationState
    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::CREATE_RENDERER_BEGIN, uid, 100);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.createRendererBegin, 100);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::CHECK_POLICY_SERVICE_AVAILABLE, uid, 200);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.checkPolicyServiceAvailable, 200);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::GET_BUNDLE_NAME, uid, 300);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.getBundleName, 300);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::VERIFY_PERMISSION_IN_CREATE, uid, 400);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.verifyPermissionInCreate, 400);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::PREPARE_AUDIO_STREAM, uid, 500);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.prepareAudioStream, 500);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::WAIT_FOR_SERVICE_READY, uid, 600);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.waitForServiceReady, 600);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::INIT_AUDIO_STREAM, uid, 700);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.initAudioStream, 700);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::CREATE_FROM_LOCAL, uid, 800);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.createFromLocal, 800);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::SET_AUDIO_STREAM_INFO, uid, 900);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.setAudioStreamInfo, 900);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::CREATE_RENDERER_END, uid, 1000);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.createRendererEnd, 1000);
}

/**
 * @tc.name  : Test RecordBootStateTime.
 * @tc.number: AudioPolicyDumpUnitTest_039
 * @tc.desc  : Test RecordBootStateTime BootAnimationState
 */
HWTEST_F(AudioPolicyDumpUnitTest, AudioPolicyDumpUnitTest_039, TestSize.Level4)
{
    auto audioPolicyDumpTest = std::make_shared<AudioPolicyDump>();
    ASSERT_NE(audioPolicyDumpTest, nullptr);

    int32_t uid = 1003; // UID_BOOT_ANIMATION / BOOT_ANIMATION_UID

    // Branch coverage for BootAnimationState
    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::START_RENDERER_BEGIN, uid, 1100);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.startRendererBegin, 1100);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::FETCH_OUTPUT_DEVICES, uid, 1200);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.fetchOutputDevices, 1200);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::VERIFY_PERMISSION_IN_START, uid, 1300);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.verifyPermissionInStart, 1300);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::ACTIVATE_AUDIO_INTERRUPT, uid, 1400);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.activateAudioInterrupt, 1400);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::SET_VOLUME_DB, uid, 1500);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.setVolumeDb, 1500);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::PREE_AUDIO_START, uid, 1600);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.preAudioStart, 1600);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::WAIT_FOR_DATA_CONNECTION, uid, 1700);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.waitForDataConnection, 1700);

    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::START_AUDIO_STREAM, uid, 1800);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.startAudioStream, 1800);
    
    audioPolicyDumpTest->RecordBootStateTime(BootAnimationState::START_RENDERER_END, uid, 1900);
    EXPECT_EQ(audioPolicyDumpTest->bootAnimationStateTimes_.startRendererEnd, 1900);
}
} // namespace AudioStandard
} // namespace OHOS