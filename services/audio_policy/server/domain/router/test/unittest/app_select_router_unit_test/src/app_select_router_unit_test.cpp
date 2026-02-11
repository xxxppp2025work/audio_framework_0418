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

#include "app_select_router_unit_test.h"
#include "audio_errors.h"
#include "audio_policy_log.h"

#include <memory>
#include <thread>
#include <vector>
using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

const static int32_t TEST_CLIENT_UID = 1000;
const static uint32_t TEST_SESSION_ID = 2000;

void AppSelectRouterUnitTest::SetUpTestCase(void)
{
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

void AppSelectRouterUnitTest::TearDownTestCase(void) {}

void AppSelectRouterUnitTest::SetUp(void)
{
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

void AppSelectRouterUnitTest::TearDown(void) {}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetMediaRenderDevice_001
 * @tc.desc  : Test GetMediaRenderDevice interface.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetMediaRenderDevice_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetMediaRenderDevice(STREAM_USAGE_MEDIA, TEST_CLIENT_UID);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetMediaRenderDevice_002
 * @tc.desc  : Test GetMediaRenderDevice with different stream usage.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetMediaRenderDevice_002, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetMediaRenderDevice(STREAM_USAGE_RINGTONE, 101);
    EXPECT_NE(ret, nullptr);
    ret = router.GetMediaRenderDevice(STREAM_USAGE_VOICE_RINGTONE, 102);
    EXPECT_NE(ret, nullptr);
    ret = router.GetMediaRenderDevice(STREAM_USAGE_ALARM, 103);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetCallRenderDevice_001
 * @tc.desc  : Test GetCallRenderDevice interface.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetCallRenderDevice_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetCallRenderDevice(STREAM_USAGE_VOICE_COMMUNICATION, TEST_CLIENT_UID);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetCallRenderDevice_002
 * @tc.desc  : Test GetCallRenderDevice with different clientUID.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetCallRenderDevice_002, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetCallRenderDevice(STREAM_USAGE_MEDIA, 201);
    EXPECT_NE(ret, nullptr);
    ret = router.GetCallRenderDevice(STREAM_USAGE_RINGTONE, 202);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetCallCaptureDevice_001
 * @tc.desc  : Test GetCallCaptureDevice interface.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetCallCaptureDevice_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_COMMUNICATION, TEST_CLIENT_UID, TEST_SESSION_ID);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetCallCaptureDevice_002
 * @tc.desc  : Test GetCallCaptureDevice with different source types.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetCallCaptureDevice_002, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 301, 3001);
    EXPECT_NE(ret, nullptr);
    ret = router.GetCallCaptureDevice(SOURCE_TYPE_MIC, 302, 3002);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetRingRenderDevices_001
 * @tc.desc  : Test GetRingRenderDevices returns empty vector.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetRingRenderDevices_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetRingRenderDevices(STREAM_USAGE_RINGTONE, TEST_CLIENT_UID);
    EXPECT_EQ(ret.size(), 0u);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetRingRenderDevices_002
 * @tc.desc  : Test GetRingRenderDevices with different stream usage.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetRingRenderDevices_002, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetRingRenderDevices(STREAM_USAGE_VOICE_RINGTONE, 401);
    EXPECT_EQ(ret.size(), 0u);
    ret = router.GetRingRenderDevices(STREAM_USAGE_ALARM, 402);
    EXPECT_EQ(ret.size(), 0u);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetRecordCaptureDevice_001
 * @tc.desc  : Test GetRecordCaptureDevice interface.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetRecordCaptureDevice_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_MIC, TEST_CLIENT_UID, TEST_SESSION_ID);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetRecordCaptureDevice_002
 * @tc.desc  : Test GetRecordCaptureDevice with different source types.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetRecordCaptureDevice_002, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_RECOGNITION, 501, 5001);
    EXPECT_NE(ret, nullptr);
    ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_COMMUNICATION, 502, 5002);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetRecordCaptureDevice_003
 * @tc.desc  : Test GetRecordCaptureDevice with SOURCE_TYPE_VOICE_RECOGNITION.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetRecordCaptureDevice_003, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_RECOGNITION, TEST_CLIENT_UID, TEST_SESSION_ID);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetToneRenderDevice_001
 * @tc.desc  : Test GetToneRenderDevice interface.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetToneRenderDevice_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetToneRenderDevice(STREAM_USAGE_NOTIFICATION, TEST_CLIENT_UID);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetToneRenderDevice_002
 * @tc.desc  : Test GetToneRenderDevice with different stream usage.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetToneRenderDevice_002, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetToneRenderDevice(STREAM_USAGE_SYSTEM, 601);
    EXPECT_NE(ret, nullptr);
    ret = router.GetToneRenderDevice(STREAM_USAGE_ENFORCED_TONE, 602);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetRouterType_001
 * @tc.desc  : Test GetRouterType returns correct type.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetRouterType_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetRouterType();
    EXPECT_EQ(ret, ROUTER_TYPE_APP_SELECT);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_GetClassName_001
 * @tc.desc  : Test GetClassName returns correct name.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_GetClassName_001, TestSize.Level4)
{
    AppSelectRouter router;
    auto ret = router.GetClassName();
    EXPECT_EQ(ret, "app_select_router");
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_ConnectDevices_001
 * @tc.desc  : Test GetCallCaptureDevice with connected devices.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_ConnectDevices_001, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 100;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_BUILTIN_MIC;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);

    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 701, 7001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_BUILTIN_MIC);
    EXPECT_EQ(ret->deviceId_, 100);
    EXPECT_EQ(ret->isEnable_, true);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_ConnectDevices_002
 * @tc.desc  : Test GetRecordCaptureDevice with connected devices.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_ConnectDevices_002, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 200;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);

    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_MIC, 801, 8001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_USB_ARM_HEADSET);
    EXPECT_EQ(ret->deviceId_, 200);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_VRScenario_001
 * @tc.desc  : Test GetRecordCaptureDevice with VR scenario (SOURCE_TYPE_VOICE_RECOGNITION).
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_VRScenario_001, TestSize.Level4)
{
    auto btSppDevice = std::make_shared<AudioDeviceDescriptor>();
    btSppDevice->deviceId_ = 300;
    btSppDevice->deviceType_ = DEVICE_TYPE_BT_SPP;
    btSppDevice->deviceRole_ = INPUT_DEVICE;
    btSppDevice->connectState_ = ConnectState::CONNECTED;
    btSppDevice->exceptionFlag_ = false;
    btSppDevice->isEnable_ = true;

    auto activeDevice = std::make_shared<AudioDeviceDescriptor>();
    activeDevice->deviceId_ = 400;
    activeDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    activeDevice->deviceRole_ = OUTPUT_DEVICE;
    activeDevice->connectState_ = ConnectState::CONNECTED;
    activeDevice->exceptionFlag_ = false;
    activeDevice->isEnable_ = true;

    auto pairDevice = std::make_shared<AudioDeviceDescriptor>();
    pairDevice->deviceId_ = 500;
    pairDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    pairDevice->deviceRole_ = INPUT_DEVICE;
    pairDevice->connectState_ = ConnectState::CONNECTED;
    pairDevice->exceptionFlag_ = false;
    pairDevice->isEnable_ = true;
    pairDevice->isVrSupported_ = true;

    activeDevice->pairDeviceDescriptor_ = pairDevice;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(btSppDevice);
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(activeDevice);

    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_RECOGNITION, 901, 9001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);
    EXPECT_EQ(ret->deviceId_, 500);
    EXPECT_EQ(ret->isVrSupported_, true);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_VRScenario_002
 * @tc.desc  : Test GetRecordCaptureDevice with non-VR source type.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_VRScenario_002, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 600;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_BUILTIN_MIC;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = true;
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);
    
    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_MIC, 1001, 10001);
    EXPECT_NE(ret, nullptr);
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_SCODevice_001
 * @tc.desc  : Test GetCallCaptureDevice with SCO device.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_SCODevice_001, TestSize.Level4)
{
    auto scoDevice = std::make_shared<AudioDeviceDescriptor>();
    scoDevice->deviceId_ = 700;
    scoDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    scoDevice->deviceRole_ = INPUT_DEVICE;
    scoDevice->connectState_ = ConnectState::CONNECTED;
    scoDevice->exceptionFlag_ = false;
    scoDevice->isEnable_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(scoDevice);

    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 1101, 11001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_PairingLogic_001
 * @tc.desc  : Test GetCallCaptureDevice with pair device logic.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_PairingLogic_001, TestSize.Level4)
{
    auto outputDevice = std::make_shared<AudioDeviceDescriptor>();
    outputDevice->deviceId_ = 800;
    outputDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    outputDevice->deviceRole_ = OUTPUT_DEVICE;
    outputDevice->connectState_ = ConnectState::CONNECTED;
    outputDevice->exceptionFlag_ = false;
    outputDevice->isEnable_ = true;
    
    auto inputDevice = std::make_shared<AudioDeviceDescriptor>();
    inputDevice->deviceId_ = 900;
    inputDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    inputDevice->deviceRole_ = INPUT_DEVICE;
    inputDevice->connectState_ = ConnectState::CONNECTED;
    inputDevice->exceptionFlag_ = false;
    inputDevice->isEnable_ = true;
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(outputDevice);
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(inputDevice);
    
    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 1201, 12001);
    EXPECT_NE(ret, nullptr);
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_FallbackStrategy_001
 * @tc.desc  : Test GetRecordCaptureDevice fallback strategy.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_FallbackStrategy_001, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 1000;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_BUILTIN_MIC;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = true;
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);
    
    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_RECOGNITION, 1301, 13001);
    EXPECT_NE(ret, nullptr);
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_MultipleUID_001
 * @tc.desc  : Test router with different client UIDs.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_MultipleUID_001, TestSize.Level4)
{
    AppSelectRouter router;
    
    auto ret1 = router.GetMediaRenderDevice(STREAM_USAGE_MEDIA, 1001);
    EXPECT_NE(ret1, nullptr);
    
    auto ret2 = router.GetCallRenderDevice(STREAM_USAGE_VOICE_COMMUNICATION, 1002);
    EXPECT_NE(ret2, nullptr);
    
    auto ret3 = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 1003, 10003);
    EXPECT_NE(ret3, nullptr);
    
    auto ret4 = router.GetToneRenderDevice(STREAM_USAGE_NOTIFICATION, 1004);
    EXPECT_NE(ret4, nullptr);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_ExceptionHandling_001
 * @tc.desc  : Test GetCallCaptureDevice with exception device.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_ExceptionHandling_001, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 1100;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = true;
    device->isEnable_ = true;
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);
    
    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 1401, 14001);
    EXPECT_NE(ret, nullptr);
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_DisabledDevice_001
 * @tc.desc  : Test GetCallCaptureDevice with disabled device.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_DisabledDevice_001, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 1200;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = false;
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);
    
    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 1501, 15001);
    EXPECT_NE(ret, nullptr);
    
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_NoneDeviceType_001
 * @tc.desc  : Test GetCallCaptureDevice returns none device type.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_NoneDeviceType_001, TestSize.Level4)
{
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();

    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 1601, 16001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_PrivacyPublic_001
 * @tc.desc  : Test GetRecordCaptureDevice with PUBLIC privacy device type.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_PrivacyPublic_001, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 1700;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_BUILTIN_MIC;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);

    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_RECOGNITION, 1701, 17001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_BUILTIN_MIC);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_VRScenarioNoPairDevice_001
 * @tc.desc  : Test VR scenario with no pair device, should fallback to SCO device.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_VRScenarioNoPairDevice_001, TestSize.Level4)
{
    auto btSppDevice = std::make_shared<AudioDeviceDescriptor>();
    btSppDevice->deviceId_ = 1800;
    btSppDevice->deviceType_ = DEVICE_TYPE_BT_SPP;
    btSppDevice->deviceRole_ = INPUT_DEVICE;
    btSppDevice->connectState_ = ConnectState::CONNECTED;
    btSppDevice->exceptionFlag_ = false;
    btSppDevice->isEnable_ = true;

    auto activeDevice = std::make_shared<AudioDeviceDescriptor>();
    activeDevice->deviceId_ = 1900;
    activeDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    activeDevice->deviceRole_ = OUTPUT_DEVICE;
    activeDevice->connectState_ = ConnectState::CONNECTED;
    activeDevice->exceptionFlag_ = false;
    activeDevice->isEnable_ = true;

    auto scoDevice = std::make_shared<AudioDeviceDescriptor>();
    scoDevice->deviceId_ = 2000;
    scoDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    scoDevice->deviceRole_ = INPUT_DEVICE;
    scoDevice->connectState_ = ConnectState::CONNECTED;
    scoDevice->exceptionFlag_ = false;
    scoDevice->isEnable_ = true;
    scoDevice->isVrSupported_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(btSppDevice);
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(activeDevice);
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(scoDevice);

    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_RECOGNITION, 1901, 19001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_VRScenarioNoVRSupport_001
 * @tc.desc  : Test VR scenario with device that doesn't support VR.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_VRScenarioNoVRSupport_001, TestSize.Level4)
{
    auto btSppDevice = std::make_shared<AudioDeviceDescriptor>();
    btSppDevice->deviceId_ = 2100;
    btSppDevice->deviceType_ = DEVICE_TYPE_BT_SPP;
    btSppDevice->deviceRole_ = INPUT_DEVICE;
    btSppDevice->connectState_ = ConnectState::CONNECTED;
    btSppDevice->exceptionFlag_ = false;
    btSppDevice->isEnable_ = true;

    auto activeDevice = std::make_shared<AudioDeviceDescriptor>();
    activeDevice->deviceId_ = 2200;
    activeDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    activeDevice->deviceRole_ = OUTPUT_DEVICE;
    activeDevice->connectState_ = ConnectState::CONNECTED;
    activeDevice->exceptionFlag_ = false;
    activeDevice->isEnable_ = true;

    auto pairDevice = std::make_shared<AudioDeviceDescriptor>();
    pairDevice->deviceId_ = 2300;
    pairDevice->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    pairDevice->deviceRole_ = INPUT_DEVICE;
    pairDevice->connectState_ = ConnectState::CONNECTED;
    pairDevice->exceptionFlag_ = false;
    pairDevice->isEnable_ = true;
    pairDevice->isVrSupported_ = false;

    activeDevice->pairDeviceDescriptor_ = pairDevice;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(btSppDevice);
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(activeDevice);

    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_VOICE_RECOGNITION, 2301, 23001);
    EXPECT_NE(ret, nullptr);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_FallbackChain_001
 * @tc.desc  : Test fallback chain when GetSelectedCaptureDevice returns nullptr.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_FallbackChain_001, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 2400;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    device->connectState_ = ConnectState::CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);

    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_MIC, 2401, 24001);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(ret->deviceType_, DEVICE_TYPE_USB_ARM_HEADSET);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_MultipleDevices_001
 * @tc.desc  : Test with multiple connected devices to verify correct selection.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_MultipleDevices_001, TestSize.Level4)
{
    auto mic1 = std::make_shared<AudioDeviceDescriptor>();
    mic1->deviceId_ = 2500;
    mic1->deviceRole_ = INPUT_DEVICE;
    mic1->deviceType_ = DEVICE_TYPE_BUILTIN_MIC;
    mic1->connectState_ = ConnectState::CONNECTED;
    mic1->exceptionFlag_ = false;
    mic1->isEnable_ = true;

    auto mic2 = std::make_shared<AudioDeviceDescriptor>();
    mic2->deviceId_ = 2600;
    mic2->deviceRole_ = INPUT_DEVICE;
    mic2->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    mic2->connectState_ = ConnectState::CONNECTED;
    mic2->exceptionFlag_ = false;
    mic2->isEnable_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(mic1);
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(mic2);

    AppSelectRouter router;
    auto ret = router.GetRecordCaptureDevice(SOURCE_TYPE_MIC, 2601, 26001);
    EXPECT_NE(ret, nullptr);
    EXPECT_TRUE(ret->deviceType_ == DEVICE_TYPE_BUILTIN_MIC ||
                ret->deviceType_ == DEVICE_TYPE_USB_ARM_HEADSET);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

/**
 * @tc.name  : Test AppSelectRouter.
 * @tc.number: AppSelectRouter_SuspendConnectedDevice_001
 * @tc.desc  : Test with SUSPEND_CONNECTED state device.
 */
HWTEST(AppSelectRouterUnitTest, AppSelectRouter_SuspendConnectedDevice_001, TestSize.Level4)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceId_ = 2700;
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_BUILTIN_MIC;
    device->connectState_ = ConnectState::SUSPEND_CONNECTED;
    device->exceptionFlag_ = false;
    device->isEnable_ = true;

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.push_back(device);

    AppSelectRouter router;
    auto ret = router.GetCallCaptureDevice(SOURCE_TYPE_VOICE_CALL, 2701, 27001);
    EXPECT_NE(ret, nullptr);

    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
}

} // namespace AudioStandard
} // namespace OHOS

