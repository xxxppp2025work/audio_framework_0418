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
#include "audio_a2dp_device_behavior.h"
#include "audio_stream_descriptor.h"
#include "audio_device_descriptor.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

class AudioA2dpDeviceBehaviorUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void) {}
    static void TearDownTestCase(void) {}
    void SetUp(void) {}
    void TearDown(void) {}
};

/**
* @tc.name  : Test AudioA2dpDeviceBehavior::ActivateDevice
* @tc.number: ActivateDevice_001
* @tc.desc  : Test ActivateDevice with null streamDesc
*/
HWTEST_F(AudioA2dpDeviceBehaviorUnitTest, ActivateDevice_001, TestSize.Level1)
{
    // Arrange
    AudioA2dpDeviceBehavior behavior(DEVICE_TYPE_BLUETOOTH_A2DP);
    std::shared_ptr<AudioStreamDescriptor> streamDesc = nullptr;
    AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE;

    // Act
    int32_t result = behavior.ActivateDevice(streamDesc, reason);

    // Assert
    EXPECT_EQ(result, ERR_NULL_POINTER);
}

/**
* @tc.name  : Test AudioA2dpDeviceBehavior::ActivateDevice
* @tc.number: ActivateDevice_002
* @tc.desc  : Test ActivateDevice with null deviceDesc
*/
HWTEST_F(AudioA2dpDeviceBehaviorUnitTest, ActivateDevice_002, TestSize.Level1)
{
    // Arrange
    AudioA2dpDeviceBehavior behavior(DEVICE_TYPE_BLUETOOTH_A2DP);
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->newDeviceDescs_.clear();
    AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE;

    // Act
    int32_t result = behavior.ActivateDevice(streamDesc, reason);

    // Assert
    EXPECT_EQ(result, ERR_NULL_POINTER);
}

/**
* @tc.name  : Test AudioA2dpDeviceBehavior::ActivateDevice
* @tc.number: ActivateDevice_003
* @tc.desc  : Test ActivateDevice with isEnable_ = false
*/
HWTEST_F(AudioA2dpDeviceBehaviorUnitTest, ActivateDevice_003, TestSize.Level1)
{
    // Arrange
    AudioA2dpDeviceBehavior behavior(DEVICE_TYPE_BLUETOOTH_A2DP);
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    deviceDesc->isEnable_ = false;
    streamDesc->newDeviceDescs_.push_back(deviceDesc);
    AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE;

    // Act
    int32_t result = behavior.ActivateDevice(streamDesc, reason);

    // Assert
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioA2dpDeviceBehavior::DeactivateDevice
* @tc.number: DeactivateDevice_001
* @tc.desc  : Test DeactivateDevice with null deviceDesc
*/
HWTEST_F(AudioA2dpDeviceBehaviorUnitTest, DeactivateDevice_001, TestSize.Level1)
{
    // Arrange
    AudioA2dpDeviceBehavior behavior(DEVICE_TYPE_BLUETOOTH_A2DP);
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = nullptr;
    bool isRunning = true;

    // Act
    int32_t result = behavior.DeactivateDevice(deviceDesc, isRunning);

    // Assert
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioA2dpDeviceBehavior::DeactivateDevice
* @tc.number: DeactivateDevice_002
* @tc.desc  : Test DeactivateDevice with valid deviceDesc
*/
HWTEST_F(AudioA2dpDeviceBehaviorUnitTest, DeactivateDevice_002, TestSize.Level1)
{
    // Arrange
    AudioA2dpDeviceBehavior behavior(DEVICE_TYPE_BLUETOOTH_A2DP);
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    bool isRunning = true;

    // Act
    int32_t result = behavior.DeactivateDevice(deviceDesc, isRunning);

    // Assert
    EXPECT_EQ(result, SUCCESS);
}

} // namespace AudioStandard
} // namespace OHOS