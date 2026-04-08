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
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KINDred, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "audio_stream_info.h"
#include "audio_source_type.h"
#include "audio_stream_enum.h"
#include "audio_info.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_utils.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name   : AudioInterphone_StreamUsage_001
 * @tc.number : StreamUsage_001
 * @tc.desc   : Test STREAM_USAGE_INTERPHONE enum value
 */
HWTEST_F(AudioInterphoneUnitTest, StreamUsage_001, TestSize.Level1)
{
    EXPECT_EQ(STREAM_USAGE_INTERPHONE, 24);
}

/**
 * @tc.name   : AudioInterphone_StreamUsage_002
 * @tc.number : StreamUsage_002
 * @tc.desc   : Test STREAM_USAGE_MAX equals STREAM_USAGE_INTERPHONE
 */
HWTEST_F(AudioInterphoneUnitTest, StreamUsage_002, TestSize.Level1)
{
    EXPECT_EQ(STREAM_USAGE_MAX, STREAM_USAGE_INTERPHONE);
}

/**
 * @tc.name   : AudioInterphone_SourceType_001
 * @tc.number : SourceType_001
 * @tc.desc   : Test SOURCE_TYPE_INTERPHONE enum value
 */
HWTEST_F(AudioInterphoneUnitTest, SourceType_001, TestSize.Level1)
{
    EXPECT_EQ(SOURCE_TYPE_INTERPHONE, 20);
}

/**
 * @tc.name   : AudioInterphone_SourceType_002
 * @tc.number : SourceType_002
 * @tc.desc   : Test SOURCE_TYPE_MAX equals SOURCE_TYPE_INTERPHONE
 */
HWTEST_F(AudioInterphoneUnitTest, SourceType_002, TestSize.Level1)
{
    EXPECT_EQ(SOURCE_TYPE_MAX, SOURCE_TYPE_INTERPHONE);
}

/**
 * @tc.name   : AudioInterphone_OutputFlag_001
 * @tc.number : OutputFlag_001
 * @tc.desc   : Test AUDIO_OUTPUT_FLAG_INTERPHONE flag value
 */
HWTEST_F(AudioInterphoneUnitTest, OutputFlag_001, TestSize.Level1)
{
    EXPECT_EQ(AUDIO_OUTPUT_FLAG_INTERPHONE, 0x1000000);
}

/**
 * @tc.name   : AudioInterphone_InputFlag_001
 * @tc.number : InputFlag_001
 * @tc.desc   : Test AUDIO_INPUT_FLAG_INTERPHONE flag value
 */
HWTEST_F(AudioInterphoneUnitTest, InputFlag_001, TestSize.Level1)
{
    EXPECT_EQ(AUDIO_INPUT_FLAG_INTERPHONE, 0x800000);
}

/**
 * @tc.name   : AudioInterphone_PipeType_001
 * @tc.number : PipeType_001
 * @tc.desc   : Test PIPE_TYPE_OUT_INTERPHONE enum value
 */
HWTEST_F(AudioInterphoneUnitTest, PipeType_001, TestSize.Level1)
{
    EXPECT_EQ(PIPE_TYPE_OUT_INTERPHONE, 19);
}

/**
 * @tc.name   : AudioInterphone_PipeType_002
 * @tc.number : PipeType_002
 * @tc.desc   : Test PIPE_TYPE_IN_INTERPHONE enum value
 */
HWTEST_F(AudioInterphoneUnitTest, PipeType_002, TestSize.Level1)
{
    EXPECT_EQ(PIPE_TYPE_IN_INTERPHONE, 20);
}

/**
 * @tc.name   : AudioInterphone_AudioFlag_001
 * @tc.number : AudioFlag_001
 * @tc.desc   : Test AUDIO_FLAG_INTERPHONE_VOIP constant value
 */
HWTEST_F(AudioInterphoneUnitTest, AudioFlag_001, TestSize.Level1)
{
    EXPECT_EQ(AUDIO_FLAG_INTERPHONE_VOIP, 12);
}

/**
 * @tc.name   : AudioInterphone_HdiCaptureOffset_001
 * @tc.number : HdiCaptureOffset_001
 * @tc.desc   : Test HDI_CAPTURE_OFFSET_INTERPHON enum value
 */
HWTEST_F(AudioInterphoneUnitTest, HdiCaptureOffset_001, TestSize.Level1)
{
    EXPECT_EQ(HDI_CAPTURE_OFFSET_INTERPHON, 17);
}

/**
 * @tc.name   : AudioInterphone_HdiRenderOffset_001
 * @tc.number : HdiRenderOffset_001
 * @tc.desc   : Test HDI_RENDER_OFFSET_INTERPHON enum value
 */
HWTEST_F(AudioInterphoneUnitTest, HdiRenderOffset_001, TestSize.Level1)
{
    EXPECT_EQ(HDI_RENDER_OFFSET_INTERPHON, 17);
}

/**
 * @tc.name   : AudioInterphone_SupportedStreamUsages_001
 * @tc.number : SupportedStreamUsages_001
 * @tc.desc   : Test STREAM_USAGE_INTERPHONE is in AUDIO_SUPPORTED_STREAM_USAGES
 */
HWTEST_F(AudioInterphoneUnitTest, SupportedStreamUsages_001, TestSize.Level1)
{
    auto it = std::find(AUDIO_SUPPORTED_STREAM_USAGES.begin(), 
                       AUDIO_SUPPORTED_STREAM_USAGES.end(), 
                       STREAM_USAGE_INTERPHONE);
    EXPECT_NE(it, AUDIO_SUPPORTED_STREAM_USAGES.end());
}

/**
 * @tc.name   : AudioInterphone_FlagComparison_001
 * @tc.number : FlagComparison_001
 * @tc.desc   : Test AUDIO_OUTPUT_FLAG_INTERPHONE is unique and not overlapping
 */
HWTEST_F(AudioInterphoneUnitTest, FlagComparison_001, TestSize.Level1)
{
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_NORMAL);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_FAST);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_DIRECT);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_VOIP);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_MODEM_COMMUNICATION);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_HWDECODING);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_COMPRESS_OFFLOAD);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_MULTICHANNEL);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_3DA_DIRECT);
}

/**
 * @tc.name   : AudioInterphone_InputFlagComparison_001
 * @tc.number : InputFlagComparison_001
 * @tc.desc   : Test AUDIO_INPUT_FLAG_INTERPHONE is unique and not overlapping
 */
HWTEST_F(AudioInterphoneUnitTest, InputFlagComparison_001, TestSize.Level1)
{
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_NORMAL);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_FAST);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_VOIP);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_AI);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_UNPROCESS);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_ULTRASONIC);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_VOICE_RECOGNITION);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_RAW_AI);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_OFFLOAD);
}

/**
 * @tc.name   : AudioInterphone_PipeTypeComparison_001
 * @tc.number : PipeTypeComparison_001
 * @tc.desc   : Test PIPE_TYPE_OUT_INTERPHONE is unique
 */
HWTEST_F(AudioInterphoneUnitTest, PipeTypeComparison_001, TestSize.Level1)
{
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_NORMAL);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_LOWLATENCY);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_VOIP);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_DIRECT_NORMAL);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_OFFLOAD);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_CELLULAR_CALL);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_MULTICHANNEL);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_HWDECODING);
    EXPECT_NE(PIPE_TYPE_OUT_INTERPHONE, PIPE_TYPE_OUT_3DA_DIRECT);
}

/**
 * @tc.name   : AudioInterphone_PipeTypeComparison_002
 * @tc.number : PipeTypeComparison_002
 * @tc.desc   : Test PIPE_TYPE_IN_INTERPHONE is unique
 */
HWTEST_F(AudioInterphoneUnitTest, PipeTypeComparison_002, TestSize.Level1)
{
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_LOWLATENCY);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_VOIP);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_AI);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_UNPROCESS);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_ULTRASONIC);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_VOICE_RECOGNITION);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_RAW_AI);
}

/**
 * @tc.name   : AudioInterphone_StreamUsageComparison_001
 * @tc.number : StreamUsageComparison_001
 * @tc.desc   : Test STREAM_USAGE_INTERPHONE is unique
 */
HWTEST_F(AudioInterphoneUnitTest, StreamUsageComparison_001, TestSize.Level1)
{
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_UNKNOWN);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_MEDIA);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_VOICE_COMMUNICATION);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_VOICE_ASSISTANT);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_ALARM);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_VOICE_MESSAGE);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_NOTIFICATION_RINGTONE);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_NOTIFICATION);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_ACCESSIBILITY);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_VIDEO_COMMUNICATION);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_VOICE_MODEM_COMMUNICATION);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_VOICE_RINGTONE);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_VOICE_CALL_ASSISTANT);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_ANNOUNCEMENT);
    EXPECT_NE(STREAM_USAGE_INTERPHONE, STREAM_USAGE_EMERGENCY);
}

/**
 * @tc.name   : AudioInterphone_SourceTypeComparison_001
 * @tc.number : SourceTypeComparison_001
 * @tc.desc   : Test SOURCE_TYPE_INTERPHONE is unique
 */
HWTEST_F(AudioInterphoneUnitTest, SourceTypeComparison_001, TestSize.Level1)
{
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_DEFAULT);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_MIC);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_VOICE_COMMUNICATION);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_VOICE_CALL);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_VOICE_ASSISTANT);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_VOICE_RECOGNITION);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_VOICE_MESSAGE);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_VOICE_RINGTONE);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_WAKEUP);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_ULTRASONIC);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_VOICE_TRANSCRIPTION);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_CAMCORDER);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_UNPROCESSED);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_LIVE);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_OFFLOAD_CAPTURE);
    EXPECT_NE(SOURCE_TYPE_INTERPHONE, SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT);
}

} // namespace AudioStandard
} // namespace OHOS