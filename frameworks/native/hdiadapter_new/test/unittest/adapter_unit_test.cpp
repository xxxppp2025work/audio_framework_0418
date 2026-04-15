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

#include <iostream>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "audio_utils.h"
#include "common/hdi_adapter_info.h"
#include "manager/hdi_adapter_manager.h"
#include "manager/hdi_adapter_factory.h"
#include "adapter/bluetooth_device_manager.h"
#include "adapter/local_device_manager.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
class AdapterUnitTest : public testing::Test {
public:
    static void SetUpTestCase() {}
    static void TearDownTestCase() {}
    virtual void SetUp() {}
    virtual void TearDown() {}

    void TestAction(HdiDeviceManagerType type);
    void TestSetAndGet(HdiDeviceManagerType type);
    static int32_t BluetoothCreateRender(BtAudioAdapter *self, struct AudioDeviceDescriptor *deviceDesc,
        struct AudioSampleAttributes *param, BtAudioRender **render);
    static int32_t BluetoothDestroyRender(BtAudioAdapter *self, BtAudioRender *render);
    static int32_t BluetoothCreateCapture(BtAudioAdapter *self, struct AudioDeviceDescriptor *deviceDesc,
        struct AudioSampleAttributes *param, BtAudioCapture **capture);
    static int32_t BluetoothDestroyCapture(BtAudioAdapter *self, BtAudioCapture *capture);

protected:
    std::string adapterName_ = "test";
};

int32_t AdapterUnitTest::BluetoothCreateRender(BtAudioAdapter *self, struct AudioDeviceDescriptor *deviceDesc,
    struct AudioSampleAttributes *param, BtAudioRender **render)
{
    (void)self;
    (void)deviceDesc;
    (void)param;
    if (render == nullptr) {
        return ERR_INVALID_PARAM;
    }
    *render = reinterpret_cast<BtAudioRender *>(0x1);
    return SUCCESS;
}

int32_t AdapterUnitTest::BluetoothDestroyRender(BtAudioAdapter *self, BtAudioRender *render)
{
    (void)self;
    (void)render;
    return SUCCESS;
}

int32_t AdapterUnitTest::BluetoothCreateCapture(BtAudioAdapter *self, struct AudioDeviceDescriptor *deviceDesc,
    struct AudioSampleAttributes *param, BtAudioCapture **capture)
{
    (void)self;
    (void)deviceDesc;
    (void)param;
    if (capture == nullptr) {
        return ERR_INVALID_PARAM;
    }
    *capture = reinterpret_cast<BtAudioCapture *>(0x2);
    return SUCCESS;
}

int32_t AdapterUnitTest::BluetoothDestroyCapture(BtAudioAdapter *self, BtAudioCapture *capture)
{
    (void)self;
    (void)capture;
    return SUCCESS;
}

void AdapterUnitTest::TestAction(HdiDeviceManagerType type)
{
    std::shared_ptr<IDeviceManager> deviceManager = HdiAdapterManager::GetInstance().GetDeviceManager(type);
    ASSERT_NE(deviceManager, nullptr);

    auto ret = deviceManager->LoadAdapter(adapterName_);
    EXPECT_NE(ret, SUCCESS);

    uint32_t id = 0;
    void *render = deviceManager->CreateRender(adapterName_, nullptr, nullptr, id);
    EXPECT_EQ(render, nullptr);
    deviceManager->DestroyRender(adapterName_, id);

    void *capture = deviceManager->CreateCapture(adapterName_, nullptr, nullptr, id);
    EXPECT_EQ(capture, nullptr);
    deviceManager->DestroyCapture(adapterName_, id);

    deviceManager->UnloadAdapter(adapterName_);
}

void AdapterUnitTest::TestSetAndGet(HdiDeviceManagerType type)
{
    std::shared_ptr<IDeviceManager> deviceManager = HdiAdapterManager::GetInstance().GetDeviceManager(type);
    ASSERT_NE(deviceManager, nullptr);

    deviceManager->SetAudioParameter(adapterName_, AudioParamKey::NONE, "", "");

    std::string value = deviceManager->GetAudioParameter(adapterName_, AudioParamKey::NONE, "");
    EXPECT_EQ(value, "");

    auto ret = deviceManager->SetVoiceVolume(adapterName_, 0.0);
    EXPECT_NE(ret, SUCCESS);

    ret = deviceManager->SetOutputRoute(adapterName_, { DEVICE_TYPE_SPEAKER, DEVICE_TYPE_EARPIECE }, 0);
    EXPECT_NE(ret, SUCCESS);

    ret = deviceManager->SetInputRoute(adapterName_, DEVICE_TYPE_MIC, 0, 0);
    EXPECT_NE(ret, SUCCESS);

    deviceManager->SetMicMute(adapterName_, false);
}

/**
 * @tc.name   : Test Adapter API
 * @tc.number : AdapterUnitTest_001
 * @tc.desc   : Test local adapter action
 */
HWTEST_F(AdapterUnitTest, AdapterUnitTest_001, TestSize.Level1)
{
    TestAction(HDI_DEVICE_MANAGER_TYPE_LOCAL);
}

/**
 * @tc.name   : Test Adapter API
 * @tc.number : AdapterUnitTest_002
 * @tc.desc   : Test local adapter set/get operation
 */
HWTEST_F(AdapterUnitTest, AdapterUnitTest_002, TestSize.Level1)
{
    TestSetAndGet(HDI_DEVICE_MANAGER_TYPE_LOCAL);
}

/**
 * @tc.name   : Test Adapter API
 * @tc.number : AdapterUnitTest_003
 * @tc.desc   : Test bt adapter action
 */
HWTEST_F(AdapterUnitTest, AdapterUnitTest_003, TestSize.Level1)
{
    TestAction(HDI_DEVICE_MANAGER_TYPE_BLUETOOTH);
}

/**
 * @tc.name   : Test Adapter API
 * @tc.number : AdapterUnitTest_004
 * @tc.desc   : Test bt adapter set/get operation
 */
HWTEST_F(AdapterUnitTest, AdapterUnitTest_004, TestSize.Level1)
{
    TestSetAndGet(HDI_DEVICE_MANAGER_TYPE_BLUETOOTH);
}

/**
 * @tc.name   : Test Adapter API
 * @tc.number : AdapterUnitTest_005
 * @tc.desc   : Test remote adapter action
 */
HWTEST_F(AdapterUnitTest, AdapterUnitTest_005, TestSize.Level1)
{
    TestAction(HDI_DEVICE_MANAGER_TYPE_REMOTE);
}

/**
 * @tc.name   : Test Adapter API
 * @tc.number : AdapterUnitTest_006
 * @tc.desc   : Test remote adapter set/get operation
 */
HWTEST_F(AdapterUnitTest, AdapterUnitTest_006, TestSize.Level1)
{
    TestSetAndGet(HDI_DEVICE_MANAGER_TYPE_REMOTE);
}

/**
 * @tc.name   : Test Adapter API
 * @tc.number : AdapterUnitTest_007
 * @tc.desc   : Test CreateBluetoothRenderSink
 */
HWTEST_F(AdapterUnitTest, AdapterUnitTest_007, TestSize.Level1)
{
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    auto sink = fac.CreateBluetoothRenderSink(HDI_ID_INFO_HEARING_AID);
    ASSERT_TRUE(sink != nullptr);

    sink = fac.CreateBluetoothRenderSink(HDI_ID_INFO_MMAP);
    ASSERT_TRUE(sink != nullptr);

    sink = fac.CreateBluetoothRenderSink(HDI_ID_INFO_DEFAULT);
    ASSERT_TRUE(sink != nullptr);
}

/**
 * @tc.name   : Test DoSetSinkPrestoreInfo API
 * @tc.number : DoSetSinkPrestoreInfo_001
 * @tc.desc   : Test DoSetSinkPrestoreInfo_001
 */
HWTEST_F(AdapterUnitTest, DoSetSinkPrestoreInfo_001, TestSize.Level1)
{
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    auto sink = fac.CreateBluetoothRenderSink("bluetooth");

    HdiAdapterManager::GetInstance().
        UpdateSinkPrestoreInfo<std::pair<AudioParamKey, std::pair<std::string, std::string>>>(
            PRESTORE_INFO_AUDIO_BT_PARAM, {AudioParamKey::A2DP_SUSPEND_STATE, {"", "test"}});
    HdiAdapterManager::GetInstance().DoSetSinkPrestoreInfo(sink, HDI_ID_TYPE_PRIMARY);

    std::pair<AudioParamKey, std::pair<std::string, std::string>> param = {AudioParamKey::NONE, {"", ""}};
    int32_t ret = HdiAdapterManager::GetInstance().sinkPrestoreInfo_.Get(PRESTORE_INFO_AUDIO_BT_PARAM, param);
    EXPECT_EQ(param.second.second, "test");
}

/**
 * @tc.name   : Test DoSetSinkPrestoreInfo API
 * @tc.number : ReportBundleNameEvent_001
 * @tc.desc   : Test ReportBundleNameEvent
 */
HWTEST_F(AdapterUnitTest, ReportBundleNameEvent_001, TestSize.Level1)
{
    LocalDeviceManager manager;
    const std::string value = "test";

    manager.ReportBundleNameEvent(value);
    EXPECT_EQ(value, "test");
}

/**
 * @tc.name   : Test DoSetSinkPrestoreInfo API
 * @tc.number : ReportBundleNameEvent_002
 * @tc.desc   : Test ReportBundleNameEvent
 */
HWTEST_F(AdapterUnitTest, ReportBundleNameEvent_002, TestSize.Level1)
{
    LocalDeviceManager manager;
    const std::string value = "test=false";

    manager.ReportBundleNameEvent(value);
    EXPECT_EQ(value, "test=false");
}

/**
 * @tc.name   : Test DoSetSinkPrestoreInfo API
 * @tc.number : ReportBundleNameEvent_003
 * @tc.desc   : Test ReportBundleNameEvent
 */
HWTEST_F(AdapterUnitTest, ReportBundleNameEvent_003, TestSize.Level1)
{
    LocalDeviceManager manager;
    const std::string value = "output_mute=false";

    manager.ReportBundleNameEvent(value);
    EXPECT_EQ(value, "output_mute=false");
}

/**
 * @tc.name   : BluetoothDeviceManager_CreateRenderReuseId_001
 * @tc.number : BluetoothDeviceManager_CreateRenderReuseId_001
 * @tc.desc   : Test BluetoothDeviceManager render id allocation and reuse.
 */
HWTEST_F(AdapterUnitTest, BluetoothDeviceManager_CreateRenderReuseId_001, TestSize.Level1)
{
    BluetoothDeviceManager manager;
    BtAudioAdapter adapter = {};
    adapter.CreateRender = BluetoothCreateRender;
    adapter.DestroyRender = BluetoothDestroyRender;

    auto wrapper = std::make_shared<BluetoothAdapterWrapper>();
    wrapper->adapter_ = &adapter;
    manager.adapters_[adapterName_] = wrapper;

    struct AudioSampleAttributes param = {};
    struct AudioDeviceDescriptor deviceDesc = {};
    uint32_t hdiRenderId = 0;
    void *render = manager.CreateRender(adapterName_, &param, &deviceDesc, hdiRenderId);
    ASSERT_NE(render, nullptr);
    EXPECT_EQ(hdiRenderId, 0);
    EXPECT_EQ(wrapper->renders_.count(hdiRenderId), 1);
    EXPECT_TRUE(wrapper->freeHdiRenderIdSet_.empty());

    manager.DestroyRender(adapterName_, hdiRenderId);
    EXPECT_TRUE(wrapper->renders_.empty());
    EXPECT_EQ(wrapper->freeHdiRenderIdSet_.count(hdiRenderId), 1);

    render = manager.CreateRender(adapterName_, &param, &deviceDesc, hdiRenderId);
    ASSERT_NE(render, nullptr);
    EXPECT_EQ(hdiRenderId, 0);
    EXPECT_EQ(wrapper->renders_.count(hdiRenderId), 1);
    EXPECT_TRUE(wrapper->freeHdiRenderIdSet_.empty());
}

/**
 * @tc.name   : BluetoothDeviceManager_CreateCaptureReuseId_001
 * @tc.number : BluetoothDeviceManager_CreateCaptureReuseId_001
 * @tc.desc   : Test BluetoothDeviceManager capture id allocation and reuse.
 */
HWTEST_F(AdapterUnitTest, BluetoothDeviceManager_CreateCaptureReuseId_001, TestSize.Level1)
{
    BluetoothDeviceManager manager;
    BtAudioAdapter adapter = {};
    adapter.CreateCapture = BluetoothCreateCapture;
    adapter.DestroyCapture = BluetoothDestroyCapture;

    auto wrapper = std::make_shared<BluetoothAdapterWrapper>();
    wrapper->adapter_ = &adapter;
    manager.adapters_[adapterName_] = wrapper;

    struct AudioSampleAttributes param = {};
    struct AudioDeviceDescriptor deviceDesc = {};
    uint32_t hdiCaptureId = 0;
    void *capture = manager.CreateCapture(adapterName_, &param, &deviceDesc, hdiCaptureId);
    ASSERT_NE(capture, nullptr);
    EXPECT_EQ(hdiCaptureId, 0);
    EXPECT_EQ(wrapper->captures_.count(hdiCaptureId), 1);
    EXPECT_TRUE(wrapper->freeHdiCaptureIdSet_.empty());

    manager.DestroyCapture(adapterName_, hdiCaptureId);
    EXPECT_TRUE(wrapper->captures_.empty());
    EXPECT_EQ(wrapper->freeHdiCaptureIdSet_.count(hdiCaptureId), 1);

    capture = manager.CreateCapture(adapterName_, &param, &deviceDesc, hdiCaptureId);
    ASSERT_NE(capture, nullptr);
    EXPECT_EQ(hdiCaptureId, 0);
    EXPECT_EQ(wrapper->captures_.count(hdiCaptureId), 1);
    EXPECT_TRUE(wrapper->freeHdiCaptureIdSet_.empty());
}

} // namespace AudioStandard
} // namespace OHOS
