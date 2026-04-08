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

#include "audio_usage_strategy_parser.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioUsageStrategyParserInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name   : AudioUsageStrategyParserInterphone_StreamUsage_001
 * @tc.number : StreamUsage_001
 * @tc.desc   : Test STREAM_USAGE_INTERPHONE parsing
 */
HWTEST_F(AudioUsageStrategyParserInterphoneUnitTest, StreamUsage_001, TestSize.Level1)
{
    AudioUsageStrategyParser parser;
    
    std::string streamUsageStr = "STREAM_USAGE_INTERPHONE";
    StreamUsage result = parser.GetStreamUsage(streamUsageStr);
    
    EXPECT_EQ(result, STREAM_USAGE_INTERPHONE);
}

/**
 * @tc.name   : AudioUsageStrategyParserInterphone_SourceType_001
 * @tc.number : SourceType_001
 * @tc.desc   : Test SOURCE_TYPE_INTERPHONE parsing
 */
HWTEST_F(AudioUsageStrategyParserInterphoneUnitTest, SourceType_001, TestSize.Level1)
{
    AudioUsageStrategyParser parser;
    
    std::string sourceTypeStr = "SOURCE_TYPE_INTERPHONE";
    SourceType result = parser.GetSourceType(sourceTypeStr);
    
    EXPECT_EQ(result, SOURCE_TYPE_INTERPHONE);
}

/**
 * @tc.name   : AudioUsageStrategyParserInterphone_InvalidStreamUsage_001
 * @tc.number : InvalidStreamUsage_001
 * @tc.desc   : Test invalid stream usage string returns STREAM_USAGE_UNKNOWN
 */
HWTEST_F(AudioUsageStrategyParserInterphoneUnitTest, InvalidStreamUsage_001, TestSize.Level1)
{
    AudioUsageStrategyParser parser;
    
    std::string invalidStr = "STREAM_USAGE_INVALID_TEST";
    StreamUsage result = parser.GetStreamUsage(invalidStr);
    
    EXPECT_EQ(result, STREAM_USAGE_UNKNOWN);
}

/**
 * @tc.name   : AudioUsageStrategyParserInterphone_InvalidSourceType_001
 * @tc.number : InvalidSourceType_001
 * @tc.desc   : Test invalid source type string returns SOURCE_TYPE_DEFAULT
 */
HWTEST_F(AudioUsageStrategyParserInterphoneUnitTest, InvalidSourceType_001, TestSize.Level1)
{
    AudioUsageStrategyParser parser;
    
    std::string invalidStr = "SOURCE_TYPE_INVALID_TEST";
    SourceType result = parser.GetSourceType(invalidStr);
    
    EXPECT_EQ(result, SOURCE_TYPE_DEFAULT);
}

/**
 * @tc.name   : AudioUsageStrategyParserInterphone_StreamUsageMap_001
 * @tc.number : StreamUsageMap_001
 * @tc.desc   : Test all stream usage mappings including INTERPHONE
 */
HWTEST_F(AudioUsageStrategyParserInterphoneUnitTest, StreamUsageMap_001, TestSize.Level2)
{
    AudioUsageStrategyParser parser;
    
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_UNKNOWN"), STREAM_USAGE_UNKNOWN);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_MEDIA"), STREAM_USAGE_MEDIA);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_MUSIC"), STREAM_USAGE_MUSIC);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_VOICE_COMMUNICATION"), STREAM_USAGE_VOICE_COMMUNICATION);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_VIDEO_COMMUNICATION"), STREAM_USAGE_VIDEO_COMMUNICATION);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_INTERPHONE"), STREAM_USAGE_INTERPHONE);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_VOICE_ASSISTANT"), STREAM_USAGE_VOICE_ASSISTANT);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_ALARM"), STREAM_USAGE_ALARM);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_VOICE_MESSAGE"), STREAM_USAGE_VOICE_MESSAGE);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_NOTIFICATION_RINGTONE"), STREAM_USAGE_NOTIFICATION_RINGTONE);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_NOTIFICATION"), STREAM_USAGE_NOTIFICATION);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_ACCESSIBILITY"), STREAM_USAGE_ACCESSIBILITY);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_SYSTEM"), STREAM_USAGE_SYSTEM);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_MOVIE"), STREAM_USAGE_MOVIE);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_GAME"), STREAM_USAGE_GAME);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_AUDIOBOOK"), STREAM_USAGE_AUDIOBOOK);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_NAVIGATION"), STREAM_USAGE_NAVIGATION);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_DTMF"), STREAM_USAGE_DTMF);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_ENFORCED_TONE"), STREAM_USAGE_ENFORCED_TONE);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_ULTRASONIC"), STREAM_USAGE_ULTRASONIC);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_RANGING"), STREAM_USAGE_RANGING);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_VOICE_MODEM_COMMUNICATION"), STREAM_USAGE_VOICE_MODEM_COMMUNICATION);
    EXPECT_EQ(parser.GetStreamUsage("StreamUsage_VOICE_RINGTONE"), STREAM_USAGE_VOICE_RINGTONE);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_VOICE_CALL_ASSISTANT"), STREAM_USAGE_VOICE_CALL_ASSISTANT);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_ANNOUNCEMENT"), STREAM_USAGE_ANNOUNCEMENT);
    EXPECT_EQ(parser.GetStreamUsage("STREAM_USAGE_EMERGENCY"), STREAM_USAGE_EMERGENCY);
}

/**
 * @tc.name   : AudioUsageStrategyParserInterphone_SourceTypeMap_001
 * @tc.number : SourceTypeMap_001
 * @tc.desc   : Test all source type mappings including INTERPHONE
 */
HWTEST_F(AudioUsageStrategyParserInterphoneUnitTest, SourceTypeMap_001, TestSize.Level2)
{
    AudioUsageStrategyParser parser;
    
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_DEFAULT"), SOURCE_TYPE_DEFAULT);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_MIC"), SOURCE_TYPE_MIC);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_VOICE_COMMUNICATION"), SOURCE_TYPE_VOICE_COMMUNICATION);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_VOICE_CALL"), SOURCE_TYPE_VOICE_CALL);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_VOICE_ASSISTANT"), SOURCE_TYPE_VOICE_ASSISTANT);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_VOICE_RECOGNITION"), SOURCE_TYPE_VOICE_RECOGNITION);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_VOICE_MESSAGE"), SOURCE_TYPE_VOICE_MESSAGE);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_VOICE_RINGTONE"), SOURCE_TYPE_VOICE_RINGTONE);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_WAKEUP"), SOURCE_TYPE_WAKEUP);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_ULTRASONIC"), SOURCE_TYPE_ULTRASONIC);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_VOICE_TRANSCRIPTION"), SOURCE_TYPE_VOICE_TRANSCRIPTION);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_CAMCORDER"), SOURCE_TYPE_CAMCORDER);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_UNPROCESSED"), SOURCE_TYPE_UNPROCESSED);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_LIVE"), SOURCE_TYPE_LIVE);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_OFFLOAD_CAPTURE"), SOURCE_TYPE_OFFLOAD_CAPTURE);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT"), SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT);
    EXPECT_EQ(parser.GetSourceType("SOURCE_TYPE_INTERPHONE"), SOURCE_TYPE_INTERPHONE);
}

} // namespace AudioStandard
} // namespace OHOS