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
#include "adapter/bluetooth_device_manager.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
class BluetoothDeviceManagerUnitTest : public testing::Test {
public:
    static void SetUpTestCase() {}
    static void TearDownTestCase() {}
    virtual void SetUp() {}
    virtual void TearDown() {}

    static int32_t BluetoothCreateRender(BtAudioAdapter *self, struct AudioDeviceDescriptor *deviceDesc,
        struct AudioSampleAttributes *param, BtAudioRender **render);
    static int32_t BluetoothDestroyRender(BtAudioAdapter *self, BtAudioRender *render);
    static int32_t BluetoothCreateCapture(BtAudioAdapter *self, struct AudioDeviceDescriptor *deviceDesc,
        struct AudioSampleAttributes *param, BtAudioCapture **capture);
    static int32_t BluetoothDestroyCapture(BtAudioAdapter *self, BtAudioCapture *capture);

protected:
    std::string adapterName_ = "test";
};

int32_t BluetoothDeviceManagerUnitTest::BluetoothCreateRender(BtAudioAdapter *self,
    struct AudioDeviceDescriptor *deviceDesc, struct AudioSampleAttributes *param, BtAudioRender **render)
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

int32_t BluetoothDeviceManagerUnitTest::BluetoothDestroyRender(BtAudioAdapter *self, BtAudioRender *render)
{
    (void)self;
    (void)render;
    return SUCCESS;
}

int32_t BluetoothDeviceManagerUnitTest::BluetoothCreateCapture(BtAudioAdapter *self,
    struct AudioDeviceDescriptor *deviceDesc, struct AudioSampleAttributes *param, BtAudioCapture **capture)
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

int32_t BluetoothDeviceManagerUnitTest::BluetoothDestroyCapture(BtAudioAdapter *self, BtAudioCapture *capture)
{
    (void)self;
    (void)capture;
    return SUCCESS;
}

/**
 * @tc.name   : BluetoothDeviceManager_CreateRenderReuseId_001
 * @tc.number : BluetoothDeviceManager_CreateRenderReuseId_001
 * @tc.desc   : Test BluetoothDeviceManager render id allocation and reuse.
 */
HWTEST_F(BluetoothDeviceManagerUnitTest, BluetoothDeviceManager_CreateRenderReuseId_001, TestSize.Level1)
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
HWTEST_F(BluetoothDeviceManagerUnitTest, BluetoothDeviceManager_CreateCaptureReuseId_001, TestSize.Level1)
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
