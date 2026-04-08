/*
 * Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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

#include "audio_stream_collector.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_stream_info.h"
#include "audio_definitions_unit_test_utils.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioStreamCollectorInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name   : AudioStreamCollectorInterphone_IsInterphoneStreamActive_001
 * @tc.number : IsInterphoneStreamActive_001
 * @tc.desc   : Test IsInterphoneStreamActive when no interphone stream exists
 */
HWTEST_F(AudioStreamCollectorInterphoneUnitTest, IsInterphoneStreamActive_001, TestSize.Level1)
{
    AudioStreamCollector collector;
    
    bool result = collector.IsInterphoneStreamActive();
    
    EXPECT_FALSE(result);
}

/**
 * @tc.name   : AudioStreamCollectorInterphone_IsInterphoneCapturerActive_001
 * @tc.number : IsInterphoneCapturerActive_001
 * @tc.desc   : Test IsInterphoneCapturerActive when no interphone capturer exists
 */
HWTEST_F(AudioStreamCollectorInterphoneUnitTest, IsInterphoneCapturerActive_001, TestSize.Level1)
{
    AudioStreamCollector collector;
    
    bool result = collector.IsInterphoneCapturerActive();
    
    EXPECT_FALSE(result);
}

/**
 * @tc.name   : AudioStreamCollectorInterphone_IsVoipOrCellularStreamActive_001
 * @tc.number : IsVoipOrCellularStreamActive_001
 * @tc.desc   : Test IsVoipOrCellularStreamActive when no voip/cellular stream exists
 */
HWTEST_F(AudioStreamCollectorInterphoneUnitTest, IsVoipOrCellularStreamActive_001, TestSize.Level1)
{
    AudioStreamCollector collector;
    
    bool result = collector.IsVoipOrCellularStreamActive();
    
    EXPECT_FALSE(result);
}

/**
 * @tc.name   : AudioStreamCollectorInterphone_IsCallStreamUsage_001
 * @tc.number : IsCallStreamUsage_001
 * @tc.desc   : Test IsCallStreamUsage with STREAM_USAGE_INTERPHONE
 */
HWTEST_F(AudioStreamCollectorInterphoneUnitTest, IsCallStreamUsage_001, TestSize.Level1)
{
    AudioStreamCollector collector;
    
    bool result = collector.IsCallStreamUsage(STREAM_USAGE_INTERPHONE);
    
    EXPECT_TRUE(result);
}

/**
 * @tc.name   : AudioStreamCollectorInterphone_IsCallStreamUsage_002
 * @tc.number : IsCallStreamUsage_002
 * @tc.desc   : Test IsCallStreamUsage with other call stream usages
 */
HWTEST_F(AudioStreamCollectorInterphoneUnitTest, IsCallStreamUsage_002, TestSize.Level1)
{
    AudioStreamCollector collector;
    
    EXPECT_TRUE(collector.IsCallStreamUsage(STREAM_USAGE_VOICE_COMMUNICATION));
    EXPECT_TRUE(collector.IsCallStreamUsage(STREAM_USAGE_VIDEO_COMMUNICATION));
    EXPECT_TRUE(collector.IsCallStreamUsage(STREAM_USAGE_VOICE_MODEM_COMMUNICATION));
}

/**
 * @tc.name   : AudioStreamCollectorInterphone_CreateStreamMap_001
 * @tc.number : CreateStreamMap_001
 * @tc.desc   : Test CreateStreamMap includes STREAM_USAGE_INTERPHONE mapping
 */
HWTEST_F(AudioStreamCollectorInterphoneUnitTest, CreateStreamMap_001, TestSize.Level1)
{
    auto streamMap = AudioStreamCollector::CreateStreamMap();
    
    auto it = streamMap.find(std::make_pair(CONTENT_TYPE_SPEECH, STREAM_USAGE_INTERPHONE));
    EXPECT_NE(it, streamMap.end());
    EXPECT_EQ(it->second, STREAM_VOICE_CALL);
    
    auto it2 = streamMap.find(std::make_pair(CONTENT_TYPE_UNKNOWN, STREAM_USAGE_INTERPHONE));
    EXPECT_NE(it2, streamMap.end());
    EXPECT_EQ(it2->second, STREAM_VOICE_CALL);
}

/**
 * @tc.name   : AudioStreamCollectorInterphone_CreateStreamTypeMap_001
 * @tc.number : CreateStreamTypeMap_001
 * @tc.desc   : Test CreateStreamTypeMap includes STREAM_USAGE_INTERPHONE mapping
 */
HWTEST_F(AudioStreamCollectorInterphoneUnitTest, CreateStreamTypeMap_001, TestSize.Level1)
{
    auto streamMap = AudioStreamCollector::CreateStreamTypeMap();
    
    auto it = streamMap.find(std::make_pair(CONTENT_TYPE_SPEECH, STREAM_USAGE_INTERPHONE));
    EXPECT_NE(it, streamMap.end());
    EXPECT_EQ(it->second, STREAM_VOICE_CALL);
    
    auto it2 = streamMap.find(std::make_pair(CONTENT_TYPE_UNKNOWN, STREAM_USAGE_INTERPHONE));
    EXPECT_NE(it2, streamMap.end());
    EXPECT_EQ(it2->second, STREAM_VOICE_CALL);
}

} // namespace AudioStandard
} // namespace OHOS