/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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

#include "audio_device_descriptor.h"
#include "audio_device_info.h"
#include "audio_device_manager_unit_test.h"
#include "audio_policy_utils.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudioDeviceManagerUnitTest::SetUpTestCase(void) {}
void AudioDeviceManagerUnitTest::TearDownTestCase(void) {}
void AudioDeviceManagerUnitTest::SetUp(void) {}
void AudioDeviceManagerUnitTest::TearDown(void) {}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_001.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_001, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:55";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::OUTPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DeviceType::DEVICE_TYPE_BLUETOOTH_SCO);
    EXPECT_EQ(result->macAddress_, scoMac);
    EXPECT_EQ(result->deviceRole_, DeviceRole::OUTPUT_DEVICE);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_002.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_002, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:66";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::OUTPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->macAddress_, "");
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_003.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_003, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:55";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::INPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->macAddress_, "");
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_004.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_004, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:99";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:99";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::OUTPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->macAddress_, "");
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_005.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_005, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:55";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::INPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->macAddress_, "");
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_006.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_006, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:66";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::INPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->macAddress_, "");
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_007.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_007, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:66";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::OUTPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->macAddress_, "");
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: AudioDeviceManagerUnitTest_008.
* @tc.desc  : Test GetActiveScoDevice.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_008, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    std::string scoMac = "00:11:22:33:44:66";
    auto result = AudioDeviceManager::GetAudioDeviceManager().GetActiveScoDevice(scoMac,
        DeviceRole::INPUT_DEVICE);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->macAddress_, "");
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDeviceDescriptor_001.
* @tc.desc  : Test MakePairedDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, MakePairedDeviceDescriptor_001, TestSize.Level4)
{
    std::shared_ptr<AudioDeviceDescriptor> outDesc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_NEARLINK, DeviceRole::OUTPUT_DEVICE);
    outDesc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(outDesc);
    auto inDesc = std::make_shared<AudioDeviceDescriptor>(outDesc);
    inDesc->deviceRole_ = DeviceRole::INPUT_DEVICE;
    inDesc->deviceType_ = DeviceType::DEVICE_TYPE_NEARLINK_IN;
    AudioDeviceManager::GetAudioDeviceManager().MakePairedDeviceDescriptor(inDesc);
    EXPECT_EQ(outDesc->pairDeviceDescriptor_ != nullptr, true);
    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(outDesc);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDeviceDescriptor_002.
* @tc.desc  : Test MakePairedDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, MakePairedDeviceDescriptor_002, TestSize.Level4)
{
    std::shared_ptr<AudioDeviceDescriptor> outDesc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    outDesc->macAddress_ = "00:11:22:33:44:55";
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(outDesc);
    auto inDesc = std::make_shared<AudioDeviceDescriptor>(outDesc);
    inDesc->deviceRole_ = DeviceRole::INPUT_DEVICE;
    inDesc->deviceType_ = DeviceType::DEVICE_TYPE_NEARLINK_IN;
    AudioDeviceManager::GetAudioDeviceManager().MakePairedDeviceDescriptor(inDesc);
    EXPECT_EQ(outDesc->pairDeviceDescriptor_ != nullptr, false);
    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(outDesc);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: UpdateExistDeviceDescriptor.
* @tc.desc  : Test UpdateExistDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_011, TestSize.Level4)
{
    std::shared_ptr<AudioDeviceDescriptor> desc1 = std::make_shared<AudioDeviceDescriptor>();
    AudioDeviceManager &adm = AudioDeviceManager::GetAudioDeviceManager();
    adm.AddConnectedDevices(desc1);
    std::shared_ptr<AudioDeviceDescriptor> desc2 = std::make_shared<AudioDeviceDescriptor>();
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);

    desc1->deviceType_ = DEVICE_TYPE_USB_HEADSET;
    desc2->deviceType_ = DEVICE_TYPE_USB_HEADSET;
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);
    desc1->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    desc2->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);
    desc1->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    desc2->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);
    desc1->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    desc2->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);
    desc1->deviceType_ = DEVICE_TYPE_NEARLINK;
    desc2->deviceType_ = DEVICE_TYPE_NEARLINK;
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);
    desc1->deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    desc2->deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);
    desc1->deviceType_ = DEVICE_TYPE_REMOTE_DAUDIO;
    desc2->deviceType_ = DEVICE_TYPE_REMOTE_DAUDIO;
    EXPECT_EQ(adm.UpdateExistDeviceDescriptor(desc2), true);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDPDeviceDescriptor.
* @tc.desc  : Test MakePairedDPDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_012, TestSize.Level1)
{
    AudioDeviceManager &audioDeviceManager = AudioDeviceManager::GetAudioDeviceManager();
    std::shared_ptr<AudioDeviceDescriptor> desc1 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_MIC, DeviceRole::INPUT_DEVICE);
    desc1->networkId_ = "444455556666abcdef";
    audioDeviceManager.AddConnectedDevices(desc1);

    std::shared_ptr<AudioDeviceDescriptor> desc2 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_DP, DeviceRole::OUTPUT_DEVICE);
    desc2->networkId_ = "444455556666abcdef";

    audioDeviceManager.MakePairedDPDeviceDescriptor(desc2, DeviceRole::OUTPUT_DEVICE);
    EXPECT_NE(desc2->pairDeviceDescriptor_, desc1);
    audioDeviceManager.MakePairedDPDeviceDescriptor(desc2, DeviceRole::INPUT_DEVICE);
    EXPECT_EQ(desc2->pairDeviceDescriptor_, desc1);
    audioDeviceManager.RemoveConnectedDevices(desc1);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDPDeviceDescriptor.
* @tc.desc  : Test MakePairedDPDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_013, TestSize.Level1)
{
    AudioDeviceManager &audioDeviceManager = AudioDeviceManager::GetAudioDeviceManager();
    std::shared_ptr<AudioDeviceDescriptor> desc1 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_DP, DeviceRole::OUTPUT_DEVICE);
    desc1->networkId_ = "444455556666abcdef";
    audioDeviceManager.AddConnectedDevices(desc1);

    audioDeviceManager.MakePairedDPDeviceDescriptor(desc1, DeviceRole::INPUT_DEVICE);
    EXPECT_NE(desc1->pairDeviceDescriptor_, desc1);
    audioDeviceManager.RemoveConnectedDevices(desc1);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDPDeviceDescriptor.
* @tc.desc  : Test MakePairedDPDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_014, TestSize.Level1)
{
    AudioDeviceManager &audioDeviceManager = AudioDeviceManager::GetAudioDeviceManager();
    std::shared_ptr<AudioDeviceDescriptor> desc1 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_MIC, DeviceRole::INPUT_DEVICE);
    desc1->networkId_ = "444455556666123456";
    audioDeviceManager.AddConnectedDevices(desc1);

    std::shared_ptr<AudioDeviceDescriptor> desc2 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_DP, DeviceRole::OUTPUT_DEVICE);
    desc2->networkId_ = "444455556666abcdef";

    audioDeviceManager.MakePairedDPDeviceDescriptor(desc2, DeviceRole::INPUT_DEVICE);
    EXPECT_NE(desc2->pairDeviceDescriptor_, desc1);
    audioDeviceManager.RemoveConnectedDevices(desc1);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDPDeviceDescriptor.
* @tc.desc  : Test MakePairedDPDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_015, TestSize.Level1)
{
    AudioDeviceManager &audioDeviceManager = AudioDeviceManager::GetAudioDeviceManager();
    std::shared_ptr<AudioDeviceDescriptor> desc1 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_MIC, DeviceRole::INPUT_DEVICE);
    desc1->networkId_ = "444455556666abcdef";
    
    std::shared_ptr<AudioDeviceDescriptor> desc2 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_DP, DeviceRole::OUTPUT_DEVICE);
    desc2->networkId_ = "444455556666abcdef";
    audioDeviceManager.AddConnectedDevices(desc2);

    audioDeviceManager.MakePairedDPDeviceDescriptor(desc1, DeviceRole::INPUT_DEVICE);
    EXPECT_NE(desc1->pairDeviceDescriptor_, desc2);
    audioDeviceManager.MakePairedDPDeviceDescriptor(desc1, DeviceRole::OUTPUT_DEVICE);
    EXPECT_EQ(desc1->pairDeviceDescriptor_, desc2);
    audioDeviceManager.RemoveConnectedDevices(desc2);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDPDeviceDescriptor.
* @tc.desc  : Test MakePairedDPDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_016, TestSize.Level1)
{
    AudioDeviceManager &audioDeviceManager = AudioDeviceManager::GetAudioDeviceManager();
    std::shared_ptr<AudioDeviceDescriptor> desc1 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_MIC, DeviceRole::OUTPUT_DEVICE);
    desc1->networkId_ = "444455556666abcdef";
    audioDeviceManager.AddConnectedDevices(desc1);


    audioDeviceManager.MakePairedDPDeviceDescriptor(desc1, DeviceRole::OUTPUT_DEVICE);
    EXPECT_NE(desc1->pairDeviceDescriptor_, desc1);
    audioDeviceManager.RemoveConnectedDevices(desc1);
}

/**
* @tc.name  : Test AudioDeviceManager.
* @tc.number: MakePairedDPDeviceDescriptor.
* @tc.desc  : Test MakePairedDPDeviceDescriptor.
*/
HWTEST_F(AudioDeviceManagerUnitTest, AudioDeviceManagerUnitTest_017, TestSize.Level1)
{
    AudioDeviceManager &audioDeviceManager = AudioDeviceManager::GetAudioDeviceManager();
    std::shared_ptr<AudioDeviceDescriptor> desc1 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_MIC, DeviceRole::INPUT_DEVICE);
    desc1->networkId_ = "444455556666abcdef";

    std::shared_ptr<AudioDeviceDescriptor> desc2 = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_DP, DeviceRole::OUTPUT_DEVICE);
    desc2->macAddress_ = "444455556666123456";
    audioDeviceManager.AddConnectedDevices(desc2);

    audioDeviceManager.MakePairedDPDeviceDescriptor(desc1, DeviceRole::OUTPUT_DEVICE);
    EXPECT_NE(desc1->pairDeviceDescriptor_, desc2);
    audioDeviceManager.RemoveConnectedDevices(desc2);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: CheckNearlinkInHQRecordingSupport_001.
 * @tc.desc  : Test CheckNearlinkInHQRecordingSupport.
 */
HWTEST_F(AudioDeviceManagerUnitTest, CheckNearlinkInHQRecordingSupport_001, TestSize.Level4)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_NEARLINK_IN, DeviceRole::INPUT_DEVICE);
    desc->highQualityRecordingSupported_ = true;
    bool result = AudioDeviceManager::GetAudioDeviceManager().CheckNearlinkInHQRecordingSupport(
        desc, DeviceRole::INPUT_DEVICE, DeviceUsage::MEDIA);
    EXPECT_EQ(result, true);

    desc->highQualityRecordingSupported_ = false;
    result = AudioDeviceManager::GetAudioDeviceManager().CheckNearlinkInHQRecordingSupport(
        desc, DeviceRole::INPUT_DEVICE, DeviceUsage::MEDIA);
    EXPECT_EQ(result, false);

    result = AudioDeviceManager::GetAudioDeviceManager().CheckNearlinkInHQRecordingSupport(
        desc, DeviceRole::INPUT_DEVICE, DeviceUsage::VOICE);
    EXPECT_EQ(result, true);

    result = AudioDeviceManager::GetAudioDeviceManager().CheckNearlinkInHQRecordingSupport(
        desc, DeviceRole::OUTPUT_DEVICE, DeviceUsage::VOICE);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: UpdateDeviceConnectTimestamp_001.
 * @tc.desc  : Test UpdateDeviceConnectTimestamp.
 */
HWTEST_F(AudioDeviceManagerUnitTest, UpdateDeviceConnectTimestamp_001, TestSize.Level4)
{
    AudioDeviceDescriptor desc{DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE};

    auto ts = AudioPolicyUtils::GetInstance().GetCurrentTimeMS();

    desc.deviceCategory_ = CATEGORY_DEFAULT;
    AudioDeviceManager::GetAudioDeviceManager().UpdateDeviceConnectTimestamp(desc);
    EXPECT_GE(desc.connectTimeStamp_, ts);

    desc.deviceCategory_ = BT_GLASSES;
    desc.glassesWearCount_ = 0;
    AudioDeviceManager::GetAudioDeviceManager().UpdateDeviceConnectTimestamp(desc);
    EXPECT_GE(desc.connectTimeStamp_, ts);

    desc.deviceCategory_ = BT_GLASSES;
    desc.glassesWearCount_ = 1;
    AudioDeviceManager::GetAudioDeviceManager().UpdateDeviceConnectTimestamp(desc);
    EXPECT_LE(desc.connectTimeStamp_, ts);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: IsConnectedDevices_001.
 * @tc.desc  : Test IsConnectedDevices.
 */
HWTEST_F(AudioDeviceManagerUnitTest, IsConnectedDevices_001, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    desc->networkId_ = LOCAL_NETWORK_ID;

    bool result = AudioDeviceManager::GetAudioDeviceManager().IsConnectedDevices(desc);
    EXPECT_EQ(result, false);

    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    result = AudioDeviceManager::GetAudioDeviceManager().IsConnectedDevices(desc);
    EXPECT_EQ(result, true);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: UpdateDeviceCategory_001.
 * @tc.desc  : Test UpdateDeviceCategory.
 */
HWTEST_F(AudioDeviceManagerUnitTest, UpdateDeviceCategory_001, TestSize.Level4)
{
    auto &deviceManager = AudioDeviceManager::GetAudioDeviceManager();
    auto backup = deviceManager.connectedDevices_;

    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    desc->deviceCategory_ = BT_GLASSES;

    deviceManager.connectedDevices_ = { std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE) };
    desc->glassesWearCount_ = 0;
    EXPECT_TRUE(deviceManager.UpdateDeviceCategory(desc));

    deviceManager.connectedDevices_ = { std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE) };
    desc->glassesWearCount_ = 2;
    EXPECT_TRUE(deviceManager.UpdateDeviceCategory(desc));

    deviceManager.connectedDevices_ = backup;
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: HasConnectedA2dp_001.
 * @tc.desc  : Test HasConnectedA2dp.
 */
HWTEST_F(AudioDeviceManagerUnitTest, HasConnectedA2dp_001, TestSize.Level1)
{
    bool result = AudioDeviceManager::GetAudioDeviceManager().HasConnectedA2dp();
    EXPECT_EQ(result, false);

    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    desc->connectState_ = CONNECTED;
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);

    result = AudioDeviceManager::GetAudioDeviceManager().HasConnectedA2dp();
    EXPECT_EQ(result, true);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: HasConnectedA2dp_002.
 * @tc.desc  : Test HasConnectedA2dp with virtual connected device.
 */
HWTEST_F(AudioDeviceManagerUnitTest, HasConnectedA2dp_002, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    desc->connectState_ = VIRTUAL_CONNECTED;
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);

    bool result = AudioDeviceManager::GetAudioDeviceManager().HasConnectedA2dp();
    EXPECT_EQ(result, false);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: IsVirtualDevicesExist_001.
 * @tc.desc  : Test IsVirtualDevicesExist.
 */
HWTEST_F(AudioDeviceManagerUnitTest, IsVirtualDevicesExist_001, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    desc->networkId_ = LOCAL_NETWORK_ID;

    bool result = AudioDeviceManager::GetAudioDeviceManager().IsVirtualDevicesExist(desc);
    EXPECT_EQ(result, false);

    AudioDeviceManager::GetAudioDeviceManager().UpdateVirtualDevices(desc, true);
    result = AudioDeviceManager::GetAudioDeviceManager().IsVirtualDevicesExist(desc);
    EXPECT_EQ(result, true);

    AudioDeviceManager::GetAudioDeviceManager().UpdateVirtualDevices(desc, false);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: IsArmUsbDevice_001.
 * @tc.desc  : Test IsArmUsbDevice.
 */
HWTEST_F(AudioDeviceManagerUnitTest, IsArmUsbDevice_001, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_USB_ARM_HEADSET, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    desc->deviceId_ = 100;

    bool result = AudioDeviceManager::GetAudioDeviceManager().IsArmUsbDevice(*desc);
    EXPECT_EQ(result, false);

    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    result = AudioDeviceManager::GetAudioDeviceManager().IsArmUsbDevice(*desc);
    EXPECT_EQ(result, true);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: IsArmUsbDevice_002.
 * @tc.desc  : Test IsArmUsbDevice with non-arm usb device.
 */
HWTEST_F(AudioDeviceManagerUnitTest, IsArmUsbDevice_002, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_USB_HEADSET, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    desc->deviceId_ = 100;

    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    bool result = AudioDeviceManager::GetAudioDeviceManager().IsArmUsbDevice(*desc);
    EXPECT_EQ(result, false);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindConnectedDeviceById_001.
 * @tc.desc  : Test FindConnectedDeviceById.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindConnectedDeviceById_001, TestSize.Level1)
{
    int32_t testDeviceId = 100;
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(testDeviceId);
    EXPECT_EQ(result, nullptr);

    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    desc->deviceId_ = testDeviceId;
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);

    result = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(testDeviceId);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceId_, testDeviceId);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: GetDevicePriority_001.
 * @tc.desc  : Test GetDevicePriority.
 */
HWTEST_F(AudioDeviceManagerUnitTest, GetDevicePriority_001, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    desc->networkId_ = LOCAL_NETWORK_ID;

    int32_t priority = AudioDeviceManager::GetAudioDeviceManager().GetDevicePriority(desc);
    EXPECT_EQ(priority, AudioDeviceManager::PRIORITY_BASE);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: GetDevicePriority_002.
 * @tc.desc  : Test GetDevicePriority with distributed speaker.
 */
HWTEST_F(AudioDeviceManagerUnitTest, GetDevicePriority_002, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    desc->networkId_ = "remote_network_id";

    int32_t priority = AudioDeviceManager::GetAudioDeviceManager().GetDevicePriority(desc);
    EXPECT_EQ(priority, AudioDeviceManager::PRIORITY_DISTRIBUTED);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: GetDevicePriority_003.
 * @tc.desc  : Test GetDevicePriority with remote cast device.
 */
HWTEST_F(AudioDeviceManagerUnitTest, GetDevicePriority_003, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_REMOTE_CAST, DeviceRole::OUTPUT_DEVICE);

    int32_t priority = AudioDeviceManager::GetAudioDeviceManager().GetDevicePriority(desc);
    EXPECT_EQ(priority, AudioDeviceManager::PRIORITY_DISTRIBUTED);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: ExistsByType_001.
 * @tc.desc  : Test ExistsByType.
 */
HWTEST_F(AudioDeviceManagerUnitTest, ExistsByType_001, TestSize.Level1)
{
    bool result = AudioDeviceManager::GetAudioDeviceManager().ExistsByType(DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result, false);

    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);

    result = AudioDeviceManager::GetAudioDeviceManager().ExistsByType(DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result, true);

    result = AudioDeviceManager::GetAudioDeviceManager().ExistsByType(DEVICE_TYPE_MIC);
    EXPECT_EQ(result, false);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: ExistsByTypeAndAddress_001.
 * @tc.desc  : Test ExistsByTypeAndAddress.
 */
HWTEST_F(AudioDeviceManagerUnitTest, ExistsByTypeAndAddress_001, TestSize.Level1)
{
    std::string testAddress = "00:11:22:33:44:55";
    bool result = AudioDeviceManager::GetAudioDeviceManager().ExistsByTypeAndAddress(
        DEVICE_TYPE_SPEAKER, testAddress);
    EXPECT_EQ(result, false);

    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = testAddress;
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);

    result = AudioDeviceManager::GetAudioDeviceManager().ExistsByTypeAndAddress(
        DEVICE_TYPE_SPEAKER, testAddress);
    EXPECT_EQ(result, true);

    result = AudioDeviceManager::GetAudioDeviceManager().ExistsByTypeAndAddress(
        DEVICE_TYPE_SPEAKER, "00:11:22:33:44:66");
    EXPECT_EQ(result, false);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: IsVirtualConnectedDevice_001.
 * @tc.desc  : Test IsVirtualConnectedDevice.
 */
HWTEST_F(AudioDeviceManagerUnitTest, IsVirtualConnectedDevice_001, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    desc->macAddress_ = "00:11:22:33:44:55";
    desc->networkId_ = LOCAL_NETWORK_ID;

    bool result = AudioDeviceManager::GetAudioDeviceManager().IsVirtualConnectedDevice(desc);
    EXPECT_EQ(result, false);

    desc->connectState_ = VIRTUAL_CONNECTED;
    AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
    result = AudioDeviceManager::GetAudioDeviceManager().IsVirtualConnectedDevice(desc);
    EXPECT_EQ(result, true);

    AudioDeviceManager::GetAudioDeviceManager().RemoveConnectedDevices(desc);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_001.
 * @tc.desc  : Test FindAvailableDevice with available device.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_001, TestSize.Level1)
{
    // Create target device
    std::shared_ptr<AudioDeviceDescriptor> targetDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    targetDevice->macAddress_ = "00:11:22:33:44:55";
    targetDevice->networkId_ = LOCAL_NETWORK_ID;
    targetDevice->deviceId_ = 1;

    // Create available device list
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;
    std::shared_ptr<AudioDeviceDescriptor> availableDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    availableDevice->macAddress_ = "00:11:22:33:44:55";
    availableDevice->networkId_ = LOCAL_NETWORK_ID;
    availableDevice->isEnable_ = true;
    availableDevice->exceptionFlag_ = false;
    availableDevice->connectState_ = CONNECTED;
    availableDevice->deviceUsage_ = DeviceUsage::VOICE;
    deviceList.push_back(availableDevice);

    // Find available device
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        targetDevice, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result->deviceId_, 1);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_002.
 * @tc.desc  : Test FindAvailableDevice with exception flag set.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_002, TestSize.Level1)
{
    // Create target device
    std::shared_ptr<AudioDeviceDescriptor> targetDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    targetDevice->macAddress_ = "00:11:22:33:44:55";
    targetDevice->networkId_ = LOCAL_NETWORK_ID;

    // Create device list with exception flag set
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;
    std::shared_ptr<AudioDeviceDescriptor> device = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    device->macAddress_ = "00:11:22:33:44:55";
    device->networkId_ = LOCAL_NETWORK_ID;
    device->isEnable_ = true;
    device->exceptionFlag_ = true;
    device->connectState_ = CONNECTED;
    device->deviceUsage_ = DeviceUsage::VOICE;
    deviceList.push_back(device);

    // Find available device
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        targetDevice, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_003.
 * @tc.desc  : Test FindAvailableDevice with device not enabled.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_003, TestSize.Level1)
{
    // Create target device
    std::shared_ptr<AudioDeviceDescriptor> targetDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    targetDevice->macAddress_ = "00:11:22:33:44:55";
    targetDevice->networkId_ = LOCAL_NETWORK_ID;

    // Create device list with device not enabled
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;
    std::shared_ptr<AudioDeviceDescriptor> device = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    device->macAddress_ = "00:11:22:33:44:55";
    device->networkId_ = LOCAL_NETWORK_ID;
    device->isEnable_ = false;
    device->exceptionFlag_ = false;
    device->connectState_ = CONNECTED;
    device->deviceUsage_ = DeviceUsage::VOICE;
    deviceList.push_back(device);

    // Find available device
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        targetDevice, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_004.
 * @tc.desc  : Test FindAvailableDevice with virtual connected device.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_004, TestSize.Level1)
{
    // Create target device
    std::shared_ptr<AudioDeviceDescriptor> targetDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    targetDevice->macAddress_ = "00:11:22:33:44:55";
    targetDevice->networkId_ = LOCAL_NETWORK_ID;

    // Create device list with virtual connected device
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;
    std::shared_ptr<AudioDeviceDescriptor> device = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    device->macAddress_ = "00:11:22:33:44:55";
    device->networkId_ = LOCAL_NETWORK_ID;
    device->isEnable_ = true;
    device->exceptionFlag_ = false;
    device->connectState_ = VIRTUAL_CONNECTED;
    device->deviceUsage_ = DeviceUsage::VOICE;
    deviceList.push_back(device);

    // Find available device
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        targetDevice, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_005.
 * @tc.desc  : Test FindAvailableDevice with mismatched device usage.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_005, TestSize.Level1)
{
    // Create target device
    std::shared_ptr<AudioDeviceDescriptor> targetDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    targetDevice->macAddress_ = "00:11:22:33:44:55";
    targetDevice->networkId_ = LOCAL_NETWORK_ID;

    // Create device list with MEDIA device but looking for CALL device
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;
    std::shared_ptr<AudioDeviceDescriptor> device = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    device->macAddress_ = "00:11:22:33:44:55";
    device->networkId_ = LOCAL_NETWORK_ID;
    device->isEnable_ = true;
    device->exceptionFlag_ = false;
    device->connectState_ = CONNECTED;
    device->deviceUsage_ = DeviceUsage::MEDIA;
    deviceList.push_back(device);

    // Find available device for CALL usage
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        targetDevice, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_006.
 * @tc.desc  : Test FindAvailableDevice with SCO device in SUSPEND_CONNECTED state.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_006, TestSize.Level1)
{
    // Create target device
    std::shared_ptr<AudioDeviceDescriptor> targetDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    targetDevice->macAddress_ = "00:11:22:33:44:55";
    targetDevice->networkId_ = LOCAL_NETWORK_ID;

    // Create device list with SCO device in SUSPEND_CONNECTED state
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;
    std::shared_ptr<AudioDeviceDescriptor> device = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    device->macAddress_ = "00:11:22:33:44:55";
    device->networkId_ = LOCAL_NETWORK_ID;
    device->isEnable_ = true;
    device->exceptionFlag_ = false;
    device->connectState_ = SUSPEND_CONNECTED;
    device->deviceUsage_ = DeviceUsage::VOICE;
    deviceList.push_back(device);

    // Find available device
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        targetDevice, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_007.
 * @tc.desc  : Test FindAvailableDevice with no matching device.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_007, TestSize.Level1)
{
    // Create target device
    std::shared_ptr<AudioDeviceDescriptor> targetDevice = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_SPEAKER, DeviceRole::OUTPUT_DEVICE);
    targetDevice->macAddress_ = "00:11:22:33:44:55";
    targetDevice->networkId_ = LOCAL_NETWORK_ID;

    // Create device list with different device
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;
    std::shared_ptr<AudioDeviceDescriptor> device = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_MIC, DeviceRole::INPUT_DEVICE);
    device->macAddress_ = "11:22:33:44:55:66";
    device->networkId_ = LOCAL_NETWORK_ID;
    device->isEnable_ = true;
    device->exceptionFlag_ = false;
    device->connectState_ = CONNECTED;
    device->deviceUsage_ = DeviceUsage::VOICE;
    deviceList.push_back(device);

    // Find available device
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        targetDevice, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AudioDeviceManager.
 * @tc.number: FindAvailableDevice_008.
 * @tc.desc  : Test FindAvailableDevice with null target device.
 */
HWTEST_F(AudioDeviceManagerUnitTest, FindAvailableDevice_008, TestSize.Level1)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceList;

    // Find available device with null target
    auto result = AudioDeviceManager::GetAudioDeviceManager().FindAvailableDevice(
        nullptr, deviceList, CALL_OUTPUT_DEVICES);

    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}
} // namespace AudioStandard
} // namespace OHOS