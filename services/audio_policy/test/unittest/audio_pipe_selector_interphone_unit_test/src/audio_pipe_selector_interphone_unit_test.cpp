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

#include "audio_pipe_selector.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_stream_info.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioPipeSelectorInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name   : AudioPipeSelectorInterphone_GetInputPipeType_001
 * @tc.number : GetInputPipeType_001
 * @tc.desc   : Test GetInputPipeType with AUDIO_INPUT_FLAG_INTERPHONE
 */
HWTEST_F(AudioPipeSelectorInterphoneUnitTest, GetInputPipeType_001, TestSize.Level1)
{
    AudioPipeSelector selector;
    
    uint32_t flag = AUDIO_INPUT_FLAG_INTERPHONE;
    AudioPipeType result = selector.GetInputPipeType(flag);
    
    EXPECT_EQ(result, PIPE_TYPE_IN_INTERPHONE);
}

/**
 * @tc.name   : AudioPipeSelectorInterphone_GetInputPipeType_002
 * @tc.number : GetInputPipeType_002
 * @tc.desc   : Test GetInputPipeType with INTERPHONE flag priority
 */
HWTEST_F(AudioPipeSelectorInterphoneUnitTest, GetInputPipeType_002, TestSize.Level1)
{
    AudioPipeSelector selector;
    
    // Test that INTERPHONE is prioritized over NORMAL
    AudioPipeType result1 = selector.GetInputPipeType(AUDIO_INPUT_FLAG_INTERPHONE | AUDIO_INPUT_FLAG_NORMAL);
    EXPECT_EQ(result1, PIPE_TYPE_IN_INTERPHONE);
    
    // Test that VOIP has higher priority than INTERPHONE
    AudioPipeType result2 = selector.GetInputPipeType(AUDIO_INPUT_FLAG_FAST | AUDIO_INPUT_FLAG_VOIP | AUDIO_INPUT_FLAG_INTERPHONE);
    EXPECT_EQ(result2, PIPE_TYPE_IN_VOIP);
    
    // Test that FAST has higher priority than INTERPHONE
    AudioPipeType result3 = selector.GetInputPipeType(AUDIO_INPUT_FLAG_FAST | AUDIO_INPUT_FLAG_INTERPHONE);
    EXPECT_EQ(result3, PIPE_TYPE_IN_LOWLATENCY);
    
    // Test that AI has higher priority than INTERPHONE
    AudioPipeType result4 = selector.GetInputPipeType(AUDIO_INPUT_FLAG_AI | AUDIO_INPUT_FLAG_INTERPHONE);
    EXPECT_EQ(result4, PIPE_TYPE_IN_NORMAL_AI);
}

/**
 * @tc.name   : AudioPipeSelectorInterphone_GetPipeType_001
 * @tc.number : GetPipeType_001
 * @tc.desc   : Test GetPipeType with AUDIO_OUTPUT_FLAG_INTERPHONE
 */
HWTEST_F(AudioPipeSelectorInterphoneUnitTest, GetPipeType_001, TestSize.Level1)
{
    AudioPipeSelector selector;
    
    uint32_t flag = AUDIO_OUTPUT_FLAG_INTERPHONE;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = selector.GetPipeType(flag, audioMode);
    
    EXPECT_EQ(result, PIPE_TYPE_OUT_INTERPHONE);
}

/**
 * @tc.name   : AudioPipeSelectorInterphone_GetPipeType_002
 * @tc.number : GetPipeType_002
 * @tc.desc   : Test GetPipeType with INTERPHONE flag priority
 */
HWTEST_F(AudioPipeSelectorInterphoneUnitTest, GetPipeType_002, TestSize.Level1)
{
    AudioPipeSelector selector;
    
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    
    // Test that INTERPHONE is prioritized over NORMAL
    AudioPipeType result1 = selector.GetPipeType(AUDIO_OUTPUT_FLAG_INTERPHONE | AUDIO_OUTPUT_FLAG_NORMAL, audioMode);
    EXPECT_EQ(result1, PIPE_TYPE_OUT_INTERPHONE);
    
    // Test that MODEM_COMMUNICATION has higher priority than INTERPHONE
    AudioPipeType result2 = selector.GetPipeType(AUDIO_OUTPUT_FLAG_MODEM_COMMUNICATION | AUDIO_OUTPUT_FLAG_INTERPHONE, audioMode);
    EXPECT_EQ(result2, PIPE_TYPE_OUT_CELLULAR_CALL);
    
    // Test that OFFLOAD has higher priority than INTERPHONE
    AudioPipeType result3 = selector.GetPipeType(AUDIO_OUTPUT_FLAG_LOWPOWER | AUDIO_OUTPUT_FLAG_COMPRESS_OFFLOAD | AUDIO_OUTPUT_FLAG_INTERPHONE, audioMode);
    EXPECT_EQ(result3, PIPE_TYPE_OUT_OFFLOAD);
}

/**
 * @tc.name   : AudioPipeSelectorInterphone_GetPipeType_003
 * @tc.number : GetPipeType_003
 * @tc.desc   : Test GetPipeType with INTERPHONE flag in RECORD mode
 */
HWTEST_F(AudioPipeSelectorInterphoneUnitTest, GetPipeType_003, TestSize.Level1)
{
    AudioPipeSelector selector;
    
    uint32_t flag = AUDIO_OUTPUT_FLAG_INTERPHONE;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    
    // Should return default input pipe type since mode is RECORD
    AudioPipeType result = selector.GetPipeType(flag, audioMode);
    
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL);
}

/**
 * @tc.name   : AudioPipeSelectorInterphone_GetPipeType_004
 * @tc.number : GetPipeType_004
 * @tc.desc   : Test GetPipeType with AUDIO_INPUT_FLAG_INTERPHONE in PLAYBACK mode
 */
HWTEST_F(AudioPipeSelectorInterphoneUnitTest, GetPipeType_004, TestSize.Level1)
{
    AudioPipeSelector selector;
    
    uint32_t flag = AUDIO_INPUT_FLAG_INTERPHONE;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    
    // Should return default output pipe type since mode is PLAYBACK
    AudioPipeType result = selector.GetPipeType(flag, audioMode);
    
    EXPECT_EQ(result, PIPE_TYPE_OUT_NORMAL);
}

/**
 * @tc.name   : AudioPipeSelectorInterphone_PipeTypeComparison_001
 * @tc.number : PipeTypeComparison_001
 * @tc.desc   : Test INTERPHONE pipe types are unique
 */
HWTEST_F(AudioPipeSelectorInterphoneUnitTest, PipeTypeComparison_001, TestSize.Level1)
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
    
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_LOWLATENCY);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_VOIP);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_AI);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_UNPROCESS);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_ULTRASONIC);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_VOICE_RECOGNITION);
    EXPECT_NE(PIPE_TYPE_IN_INTERPHONE, PIPE_TYPE_IN_NORMAL_RAW_AI);
}

} // namespace AudioStandard
} // namespace OHOS