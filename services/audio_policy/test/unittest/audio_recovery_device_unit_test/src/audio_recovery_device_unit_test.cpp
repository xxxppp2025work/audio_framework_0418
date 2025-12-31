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

#include "audio_recovery_device_unit_test.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudioRecoveryDeviceUnitTest::SetUpTestCase(void) {}
void AudioRecoveryDeviceUnitTest::TearDownTestCase(void) {}
void AudioRecoveryDeviceUnitTest::SetUp(void) {}
void AudioRecoveryDeviceUnitTest::TearDown(void) {}

/**
* @tc.name  : Test AudioRecoveryDevice.
* @tc.number: AudioRecoveryDeviceUnitTest_001.
* @tc.desc  : Test RecoveryPreferredDevices.
*/
HWTEST_F(AudioRecoveryDeviceUnitTest, AudioRecoveryDeviceUnitTest_001, TestSize.Level1)
{
    auto audioRecoveryDevice = std::make_shared<AudioRecoveryDevice>();
    audioRecoveryDevice->RecoveryPreferredDevices();
    EXPECT_NE(audioRecoveryDevice, nullptr);
}

/**
* @tc.name  : Test AudioRecoveryDevice.
* @tc.number: AudioRecoveryDeviceUnitTest_002.
* @tc.desc  : Test RecoverExcludedOutputDevices.
*/
HWTEST_F(AudioRecoveryDeviceUnitTest, AudioRecoveryDeviceUnitTest_002, TestSize.Level1)
{
    auto audioRecoveryDevice = std::make_shared<AudioRecoveryDevice>();
    audioRecoveryDevice->RecoverExcludedOutputDevices();
    EXPECT_NE(audioRecoveryDevice, nullptr);
}

/**
* @tc.name  : Test AudioRecoveryDevice.
* @tc.number: AudioRecoveryDeviceUnitTest_003.
* @tc.desc  : Test HandleExcludedOutputDevicesRecovery.
*/
HWTEST_F(AudioRecoveryDeviceUnitTest, AudioRecoveryDeviceUnitTest_003, TestSize.Level1)
{
    auto audioRecoveryDevice = std::make_shared<AudioRecoveryDevice>();
    std::vector<std::shared_ptr<Media::MediaMonitor::MonitorDeviceInfo>> excludedDevices;
    auto mediaMonitor = std::make_shared<Media::MediaMonitor::MonitorDeviceInfo>();
    excludedDevices.push_back(mediaMonitor);
    auto result = audioRecoveryDevice->HandleExcludedOutputDevicesRecovery(AudioDeviceUsage::ALL_CALL_DEVICES,
        excludedDevices);
    EXPECT_EQ(result, ERROR);
}

/**
* @tc.name  : Test SelectOutputDevice.
* @tc.number: AudioRecoveryDeviceUnitTest_004.
* @tc.desc  : Test SelectOutputDevice.
*/
HWTEST_F(AudioRecoveryDeviceUnitTest, AudioRecoveryDeviceUnitTest_004, TestSize.Level1)
{
    auto audioRecoveryDevice = std::make_shared<AudioRecoveryDevice>();
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    ASSERT_NE(nullptr, audioRendererFilter) << "audioRendererFilter is nullptr.";
    audioRendererFilter->uid = getuid();
    audioRendererFilter->rendererInfo.rendererFlags = AUDIO_FLAG_NORMAL;
    audioRendererFilter->rendererInfo.streamUsage = STREAM_USAGE_MUSIC;

    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    ASSERT_NE(nullptr, audioDeviceDescriptor) << "audioDeviceDescriptor is nullptr.";
    audioDeviceDescriptor->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    audioDeviceDescriptor->deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescriptorVector;
    deviceDescriptorVector.push_back(audioDeviceDescriptor);

    auto result = audioRecoveryDevice->SelectOutputDevice(audioRendererFilter, deviceDescriptorVector, 
        AudioDeviceSelectMode::SELECT_STRATEGY_DEFAULT, false);
    EXPECT_EQ(result, SUCCESS);
}


/**
* @tc.name  : Test SelectOutputDevice.
* @tc.number: AudioRecoveryDeviceUnitTest_005.
* @tc.desc  : Test SelectOutputDevice.
*/
HWTEST_F(AudioRecoveryDeviceUnitTest, AudioRecoveryDeviceUnitTest_004, TestSize.Level1)
{
    auto audioRecoveryDevice = std::make_shared<AudioRecoveryDevice>();
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    ASSERT_NE(nullptr, audioRendererFilter) << "audioRendererFilter is nullptr.";
    audioRendererFilter->uid = getuid();
    audioRendererFilter->rendererInfo.rendererFlags = AUDIO_FLAG_NORMAL;
    audioRendererFilter->rendererInfo.streamUsage = STREAM_USAGE_MUSIC;

    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    ASSERT_NE(nullptr, audioDeviceDescriptor) << "audioDeviceDescriptor is nullptr.";
    audioDeviceDescriptor->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    audioDeviceDescriptor->deviceRole_ = DeviceRole::OUTPUT_DEVICE;
    vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescriptorVector;
    deviceDescriptorVector.push_back(audioDeviceDescriptor);

    auto result = audioRecoveryDevice->SelectOutputDevice(audioRendererFilter, deviceDescriptorVector, 
        AudioDeviceSelectMode::SELECT_STRATEGY_DEFAULT, true);
    EXPECT_EQ(result, SUCCESS);
}
} // namespace AudioStandard
} // namespace OHOS