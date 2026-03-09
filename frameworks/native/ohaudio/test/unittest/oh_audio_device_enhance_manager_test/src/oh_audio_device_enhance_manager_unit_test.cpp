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

#include "oh_audio_device_enhance_manager_unit_test.h"

#include <cstdlib>

#include "OHAudioDeviceEnhanceManager.h"
#include "audio_errors.h"
#include "native_audio_device_enhance_manager.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

namespace {
void OnOutputDeviceChanged(OH_AudioDeviceDescriptorArray *devices, OH_AudioStream_DeviceChangeReason changeReason,
    OH_AudioDeviceEnhanceManager_OutputDeviceChangeRecommendedAction action)
{
    (void)devices;
    (void)changeReason;
    (void)action;
}

void OnInputDeviceChanged(OH_AudioDeviceDescriptorArray *devices, OH_AudioStream_DeviceChangeReason changeReason)
{
    (void)devices;
    (void)changeReason;
}
} // namespace

void OHAudioDeviceEnhanceManagerUnitTest::SetUpTestCase(void) {}

void OHAudioDeviceEnhanceManagerUnitTest::TearDownTestCase(void) {}

void OHAudioDeviceEnhanceManagerUnitTest::SetUp(void) {}

void OHAudioDeviceEnhanceManagerUnitTest::TearDown(void) {}

/**
 * @tc.name  : Test OH_AudioManager_GetAudioDeviceEnhanceManager.
 * @tc.number: OH_AudioManager_GetAudioDeviceEnhanceManager_001
 * @tc.desc  : Test null output parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioManager_GetAudioDeviceEnhanceManager_001, TestSize.Level0)
{
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioManager_GetAudioDeviceEnhanceManager.
 * @tc.number: OH_AudioManager_GetAudioDeviceEnhanceManager_002
 * @tc.desc  : Test valid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioManager_GetAudioDeviceEnhanceManager_002, TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported.
 * @tc.number: OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported_001
 * @tc.desc  : Test invalid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported_001,
    TestSize.Level0)
{
    bool supported = false;
    auto ret = OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported(nullptr, &supported);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported.
 * @tc.number: OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported_002
 * @tc.desc  : Test supported output parameter is null.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported_002,
    TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported(manager, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported.
 * @tc.number: OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported_003
 * @tc.desc  : Test valid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported_003,
    TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    bool supported = false;
    ret = OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported(manager, &supported);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_EQ(supported, true);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_SelectOutputDevice.
 * @tc.number: OH_AudioDeviceEnhanceManager_SelectOutputDevice_001
 * @tc.desc  : Test null manager.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_SelectOutputDevice_001, TestSize.Level0)
{
    auto ret = OH_AudioDeviceEnhanceManager_SelectOutputDevice(nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_SelectInputDevice.
 * @tc.number: OH_AudioDeviceEnhanceManager_SelectInputDevice_001
 * @tc.desc  : Test null manager.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_SelectInputDevice_001, TestSize.Level0)
{
    auto ret = OH_AudioDeviceEnhanceManager_SelectInputDevice(nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer.
 * @tc.number: OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer_001
 * @tc.desc  : Test null renderer.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer_001,
    TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer(manager, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer.
 * @tc.number: OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer_002
 * @tc.desc  : Test null manager and valid renderer.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer_002,
    TestSize.Level0)
{
    auto *renderer = reinterpret_cast<OH_AudioRenderer *>(0x1);
    auto ret = OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer(nullptr, renderer, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer.
 * @tc.number: OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer_001
 * @tc.desc  : Test null capturer.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer_001,
    TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer(manager, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer.
 * @tc.number: OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer_002
 * @tc.desc  : Test null manager and valid capturer.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer_002,
    TestSize.Level0)
{
    auto *capturer = reinterpret_cast<OH_AudioCapturer *>(0x1);
    auto ret = OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer(nullptr, capturer, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test output callback register and unregister invalid parameter.
 * @tc.number: OH_AudioDeviceEnhanceManager_OutputCallback_ParamCheck_001
 * @tc.desc  : Test callback registration invalid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_OutputCallback_ParamCheck_001,
    TestSize.Level0)
{
    auto ret = OH_AudioDeviceEnhanceManager_RegisterCurrentOutputDeviceChangeCallback(nullptr, OnOutputDeviceChanged);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);

    OH_AudioDeviceEnhanceManager *manager = nullptr;
    ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_RegisterCurrentOutputDeviceChangeCallback(manager, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);

    ret = OH_AudioDeviceEnhanceManager_UnregisterCurrentOutputDeviceChangeCallback(nullptr, OnOutputDeviceChanged);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test output callback register valid parameter.
 * @tc.number: OH_AudioDeviceEnhanceManager_OutputCallback_ParamCheck_002
 * @tc.desc  : Test callback registration valid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_OutputCallback_ParamCheck_002,
    TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_RegisterCurrentOutputDeviceChangeCallback(manager, OnOutputDeviceChanged);
    EXPECT_NE(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test input callback register and unregister invalid parameter.
 * @tc.number: OH_AudioDeviceEnhanceManager_InputCallback_ParamCheck_001
 * @tc.desc  : Test callback registration invalid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_InputCallback_ParamCheck_001,
    TestSize.Level0)
{
    auto ret = OH_AudioDeviceEnhanceManager_RegisterCurrentInputDeviceChangeCallback(nullptr, OnInputDeviceChanged);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);

    OH_AudioDeviceEnhanceManager *manager = nullptr;
    ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_RegisterCurrentInputDeviceChangeCallback(manager, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);

    ret = OH_AudioDeviceEnhanceManager_UnregisterCurrentInputDeviceChangeCallback(nullptr, OnInputDeviceChanged);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test input callback register valid parameter.
 * @tc.number: OH_AudioDeviceEnhanceManager_InputCallback_ParamCheck_002
 * @tc.desc  : Test callback registration valid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_InputCallback_ParamCheck_002,
    TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_RegisterCurrentInputDeviceChangeCallback(manager, OnInputDeviceChanged);
    EXPECT_NE(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_ReleaseDevices.
 * @tc.number: OH_AudioDeviceEnhanceManager_ReleaseDevices_001
 * @tc.desc  : Test invalid parameter.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_ReleaseDevices_001, TestSize.Level0)
{
    auto ret = OH_AudioDeviceEnhanceManager_ReleaseDevices(nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);

    OH_AudioDeviceEnhanceManager *manager = nullptr;
    ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_ReleaseDevices(manager, nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_ReleaseDevices.
 * @tc.number: OH_AudioDeviceEnhanceManager_ReleaseDevices_002
 * @tc.desc  : Test valid parameter and empty descriptors.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OH_AudioDeviceEnhanceManager_ReleaseDevices_002, TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    auto *deviceArray = static_cast<OH_AudioDeviceDescriptorArray *>(malloc(sizeof(OH_AudioDeviceDescriptorArray)));
    ASSERT_NE(deviceArray, nullptr);
    deviceArray->size = 0;
    deviceArray->descriptors = nullptr;

    ret = OH_AudioDeviceEnhanceManager_ReleaseDevices(manager, deviceArray);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_UnregisterCurrentOutputDeviceChangeCallback.
 * @tc.number: OH_AudioDeviceEnhanceManager_UnregisterCurrentOutputDeviceChangeCallback_001
 * @tc.desc  : Test manager valid and callback null.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest,
    OH_AudioDeviceEnhanceManager_UnregisterCurrentOutputDeviceChangeCallback_001, TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_UnregisterCurrentOutputDeviceChangeCallback(manager, nullptr);
    EXPECT_TRUE(ret == AUDIOCOMMON_RESULT_SUCCESS || ret == AUDIOCOMMON_RESULT_ERROR_SYSTEM);
}

/**
 * @tc.name  : Test OH_AudioDeviceEnhanceManager_UnregisterCurrentInputDeviceChangeCallback.
 * @tc.number: OH_AudioDeviceEnhanceManager_UnregisterCurrentInputDeviceChangeCallback_001
 * @tc.desc  : Test manager valid and callback null.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest,
    OH_AudioDeviceEnhanceManager_UnregisterCurrentInputDeviceChangeCallback_001, TestSize.Level0)
{
    OH_AudioDeviceEnhanceManager *manager = nullptr;
    auto ret = OH_AudioManager_GetAudioDeviceEnhanceManager(&manager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(manager, nullptr);

    ret = OH_AudioDeviceEnhanceManager_UnregisterCurrentInputDeviceChangeCallback(manager, nullptr);
    EXPECT_TRUE(ret == AUDIOCOMMON_RESULT_SUCCESS || ret == AUDIOCOMMON_RESULT_ERROR_SYSTEM);
}

/**
 * @tc.name  : Test OHAudioDeviceEnhanceManager singleton.
 * @tc.number: OHAudioDeviceEnhanceManager_GetInstance_001
 * @tc.desc  : Test singleton and member API basic behavior.
 */
HWTEST(OHAudioDeviceEnhanceManagerUnitTest, OHAudioDeviceEnhanceManager_GetInstance_001, TestSize.Level0)
{
    auto *manager = OHAudioDeviceEnhanceManager::GetInstance();
    EXPECT_NE(manager, nullptr);

    auto ret = manager->IsEnhancedRoutingSupported(nullptr);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);

    bool supported = false;
    ret = manager->IsEnhancedRoutingSupported(&supported);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_EQ(supported, true);
}
} // namespace AudioStandard
} // namespace OHOS
