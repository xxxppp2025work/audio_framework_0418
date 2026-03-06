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

#include "audio_errors.h"
#include "audio_device_factory.h"
#include "audio_stream_descriptor.h"
#include "audio_device_descriptor.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

class AudioDeviceFactoryUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void) {}
    static void TearDownTestCase(void) {}
    void SetUp(void) {}
    void TearDown(void) {}
};

/**
* @tc.name  : Test AudioDeviceFactory::CreateDeviceBehavior
* @tc.number: CreateDeviceBehavior_001
* @tc.desc  : Test CreateDeviceBehavior with valid device types
*/
HWTEST_F(AudioDeviceFactoryUnitTest, CreateDeviceBehavior_001, TestSize.Level1)
{
    // Arrange
    AudioDeviceFactory& factory = AudioDeviceFactory::GetInstance();

    // Act & Assert - Test DEVICE_TYPE_BLUETOOTH_SCO
    auto scoBehavior = factory.CreateDeviceBehavior(DEVICE_TYPE_BLUETOOTH_SCO);
    ASSERT_NE(scoBehavior, nullptr);
    EXPECT_EQ(scoBehavior->GetDeviceType(), DEVICE_TYPE_BLUETOOTH_SCO);

    // Act & Assert - Test DEVICE_TYPE_BLUETOOTH_A2DP
    auto a2dpBehavior = factory.CreateDeviceBehavior(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_NE(a2dpBehavior, nullptr);
    EXPECT_EQ(a2dpBehavior->GetDeviceType(), DEVICE_TYPE_BLUETOOTH_A2DP);

    // Act & Assert - Test DEVICE_TYPE_NEARLINK
    auto sleBehavior = factory.CreateDeviceBehavior(DEVICE_TYPE_NEARLINK);
    ASSERT_NE(sleBehavior, nullptr);
    EXPECT_EQ(sleBehavior->GetDeviceType(), DEVICE_TYPE_NEARLINK);

    // Act & Assert - Test DEVICE_TYPE_USB_ARM_HEADSET
    auto armBehavior = factory.CreateDeviceBehavior(DEVICE_TYPE_USB_ARM_HEADSET);
    ASSERT_NE(armBehavior, nullptr);
    EXPECT_EQ(armBehavior->GetDeviceType(), DEVICE_TYPE_USB_ARM_HEADSET);

    // Act & Assert - Test DEVICE_TYPE_HEARING_AID
    auto hearingAidBehavior = factory.CreateDeviceBehavior(DEVICE_TYPE_HEARING_AID);
    ASSERT_NE(hearingAidBehavior, nullptr);
    EXPECT_EQ(hearingAidBehavior->GetDeviceType(), DEVICE_TYPE_HEARING_AID);
}

/**
* @tc.name  : : Test AudioDeviceFactory::CreateDeviceBehavior
* @tc.number: CreateDeviceBehavior_002
* @tc.desc  : Test CreateDeviceBehavior with invalid device type
*/
HWTEST_F(AudioDeviceFactoryUnitTest, CreateDeviceBehavior_002, TestSize.Level1)
{
    // Arrange
    AudioDeviceFactory& factory = AudioDeviceFactory::GetInstance();

    // Act
    auto invalidBehavior = factory.CreateDeviceBehavior(DEVICE_TYPE_NONE);

    // Assert
    EXPECT_EQ(invalidBehavior, nullptr);
}

/**
* @tc.name  : Test AudioDeviceFactory::CreateDeviceBehavior
* @tc.number: CreateDeviceBehavior_003
* @tc.desc  : Test CreateDeviceBehavior with unsupported device type
*/
HWTEST_F(AudioDeviceFactoryUnitTest, CreateDeviceBehavior_003, TestSize.Level1)
{
    // Arrange
    AudioDeviceFactory& factory = AudioDeviceFactory::GetInstance();

    // Act
    auto unsupportedBehavior = factory.CreateDeviceBehavior(DEVICE_TYPE_SPEAKER);

    // Assert
    EXPECT_EQ(unsupportedBehavior, nullptr);
}

/**
* @tc.name  : Test AudioDeviceFactory::ActivateDevice
* @tc.number: ActivateDevice_001
* @tc.desc  : Test ActivateDevice with null streamDesc
*/
HWTEST_F(AudioDeviceFactoryUnitTest, ActivateDevice_001, TestSize.Level1)
{
    // Arrange
    AudioDeviceFactory& factory = AudioDeviceFactory::GetInstance();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = nullptr;
    AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE;

    // Act
    int32_t result = factory.ActivateDevice(streamDesc, reason);

    // Assert
    EXPECT_EQ(result, ERR_NULL_POINTER);
}

/**
* @tc.name  : Test AudioDeviceFactory::ActivateDevice
* @tc.number: ActivateDevice_002
* @tc.desc  : Test ActivateDevice with null deviceDesc
*/
HWTEST_F(AudioDeviceFactoryUnitTest, ActivateDevice_002, TestSize.Level1)
{
    // Arrange
    AudioDeviceFactory& factory = AudioDeviceFactory::GetInstance();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->newDeviceDescs_.clear();
    AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE;

    // Act
    int32_t result = factory.ActivateDevice(streamDesc, reason);

    // Assert
    EXPECT_EQ(result, ERR_NULL_POINTER);
}

/**
* @tc.name  : Test AudioDeviceFactory::ActivateDevice
* @tc.number: ActivateDevice_003
* @tc.desc  : Test ActivateDevice with invalid device type
*/
HWTEST_F(AudioDeviceFactoryUnitTest, ActivateDevice_003, TestSize.Level1)
{
    // Arrange
    AudioDeviceFactory& factory = AudioDeviceFactory::GetInstance();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_NONE;
    streamDesc->newDeviceDescs_.push_back(deviceDesc);
    AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE;

    // Act
    int32_t result = factory.ActivateDevice(streamDesc, reason);

    // Assert
    EXPECT_EQ(result, ERR_OPERATION_FAILED);
}

/**
* @tc.name  : Test AudioDeviceFactory::ActivateDevice
* @tc.number: ActivateDevice_004
* @tc.desc  : Test ActivateDevice cache hit path
*/
HWTEST_F(AudioDeviceFactoryUnitTest, ActivateDevice_004, TestSize.Level1)
{
    // Arrange
    AudioDeviceFactory& factory = AudioDeviceFactory::GetInstance();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    deviceDesc->isEnable_ = false;
    streamDesc->newDeviceDescs_.push_back(deviceDesc);
    AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE;

    // Act - First call (cache miss)
    int32_t result1 = factory.ActivateDevice(streamDesc, reason);

    // Act - Second call (cache hit)
    int32_t result2 = factory.ActivateDevice(streamDesc, reason);

    // Assert
    EXPECT_EQ(result1, SUCCESS);
    EXPECT_EQ(result2, SUCCESS);
}

} // namespace AudioStandard
} // namespace OHOS