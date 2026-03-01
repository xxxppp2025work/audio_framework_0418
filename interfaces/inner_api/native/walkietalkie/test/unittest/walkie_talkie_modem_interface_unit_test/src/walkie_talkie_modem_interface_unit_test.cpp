/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses与其他LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef LOG_TAG
#define LOG_TAG "WalkieTalkieModemInterfaceUnitTest"
#endif

#include "walkie_talkie_modem_interface_unit_test.h"

#include "audio_errors.h"
#include "walkie_talkie_modem_interface.h"
#include "audio_common_log.h"

using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {

constexpr size_t TEST_DATA_SIZE = 320;
constexpr uint8_t TEST_DATA_PATTERN = 0xAA;

void WalkieTalkieModemInterfaceUnitTest::SetUpTestCase(void)
{
    AUDIO_INFO_LOG("WalkieTalkieModemInterfaceUnitTest::SetUpTestCase");
}

void WalkieTalkieModemInterfaceUnitTest::TearDownTestCase(void)
{
    AUDIO_INFO_LOG("WalkieTalkieModemInterfaceUnitTest::TearDownTestCase");
}

void WalkieTalkieModemInterfaceUnitTest::SetUp(void)
{
    AUDIO_INFO_LOG("WalkieTalkieModemInterfaceUnitTest::SetUp");
}

void WalkieTalkieModemInterfaceUnitTest::TearDown(void)
{
    AUDIO_INFO_LOG("WalkieTalkieModemInterfaceUnitTest::TearDown");
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_001_Create, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    EXPECT_TRUE(modem->IsUplinkActive() == false);
    EXPECT_TRUE(modem->IsDownlinkActive() == false);
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_002_Initialize, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    int32_t ret = modem->Initialize();
    EXPECT_EQ(ret, SUCCESS);
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_003_Deinitialize, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    int32_t ret = modem->Deinitialize();
    EXPECT_EQ(ret, SUCCESS);
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_004_StartUplink, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    int32_t ret = modem->StartUplink();
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_TRUE(modem->IsUplinkActive());
    
    modem->StopUplink();
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_005_StopUplink, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    modem->StartUplink();
    
    int32_t ret = modem->StopUplink();
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_FALSE(modem->IsUplinkActive());
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_006_StartDownlink, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    int32_t ret = modem->StartDownlink();
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_TRUE(modem->IsDownlinkActive());
    
    modem->StopDownlink();
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_007_StopDownlink, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    modem->StartDownlink();
    
    int32_t ret = modem->StopDownlink();
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_FALSE(modem->IsDownlinkActive());
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_008_SendUplinkData, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    modem->StartUplink();
    
    uint8_t testData[TEST_DATA_SIZE];
    memset(testData, TEST_DATA_PATTERN, TEST_DATA_SIZE);
    
    int32_t ret = modem->SendUplinkData(testData, TEST_DATA_SIZE);
    EXPECT_EQ(ret, SUCCESS);
    
    modem->StopUplink();
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_009_SendUplinkData_NullPtr, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    modem->StartUplink();
    
    int32_t ret = modem->SendUplinkData(nullptr, TEST_DATA_SIZE);
    EXPECT_NE(ret, SUCCESS);
    
    modem->StopUplink();
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_010_SendUplinkData_ZeroSize, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    modem->StartUplink();
    
    uint8_t testData[TEST_DATA_SIZE];
    memset(testData, TEST_DATA_PATTERN, TEST_DATA_SIZE);
    
    int32_t ret = modem->SendUplinkData(test(testData, 0);
    EXPECT_NE(ret, SUCCESS);
    
    modem->StopUplink();
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_011_IsUplinkActive, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    EXPECT_FALSE(modem->IsUplinkActive());
    
    modem->StartUplink();
    EXPECT_TRUE(modem->IsUplinkActive());
    
    modem->StopUplink();
    EXPECT_FALSE(modem->IsUplinkActive());
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_012_IsDownlinkActive, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    EXPECT_FALSE(modem->IsDownlinkActive());
    
    modem->StartDownlink();
    EXPECT_TRUE(modem->IsDownlinkActive());
    
    modem->StopDownlink();
    EXPECT_FALSE(modem->IsDownlinkActive());
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_013_BidirectionalStreams, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    EXPECT_EQ(modem->StartUplink(), SUCCESS);
    EXPECT_EQ(modem->StartDownlink(), SUCCESS);
    
    EXPECT_TRUE(modem->IsUplinkActive());
    EXPECT_TRUE(modem->IsDownlinkActive());
    
    EXPECT_EQ(modem->StopUplink(), SUCCESS);
    EXPECT_EQ(modem->StopDownlink(), SUCCESS);
    
    EXPECT_FALSE(modem->IsUplinkActive());
    EXPECT_FALSE(modem->IsDownlinkActive());
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_014_MultipleStartStop, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    EXPECT_EQ(modem->StartUplink(), SUCCESS);
    EXPECT_EQ(modem->StartUplink(), SUCCESS);
    
    EXPECT_EQ(modem->StopUplink(), SUCCESS);
    EXPECT_EQ(modem->StopUplink(), SUCCESS);
    
    modem->Deinitialize();
}

HWTEST(WalkieTalkieModemInterfaceUnitTest, WalkieTalkieModemInterface_015_Lifecycle, TestSize.Level1)
{
    auto modem = WalkieTalkieModemImpl::Create();
    ASSERT_NE(modem, nullptr);
    
    EXPECT_EQ(modem->Initialize(), SUCCESS);
    EXPECT_EQ(modem->StartUplink(), SUCCESS);
    EXPECT_EQ(modem->StartDownlink(), SUCCESS);
    
    uint8_t testData[TEST_DATA_SIZE];
    memset(testData, TEST_DATA_PATTERN, TEST_DATA_SIZE);
    EXPECT_EQ(modem->SendUplinkData(testData, TEST_DATA_SIZE), SUCCESS);
    
    EXPECT_EQ(modem->StopUplink(), SUCCESS);
    EXPECT_EQ(modem->StopDownlink(), SUCCESS);
    EXPECT_EQ(modem->Deinitialize(), SUCCESS);
}

} 
} 
