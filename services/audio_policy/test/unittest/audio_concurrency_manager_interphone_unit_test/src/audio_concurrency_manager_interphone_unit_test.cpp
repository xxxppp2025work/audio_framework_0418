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

#include "audio_errors.h"
#include "audio_concurrency_manager.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_stream_info.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioConcurrencyManagerInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneOutput_001
 * @tc.number: GetPipeTypeByRouteFlag_InterphoneOutput_001
 * @tc.desc: Test GetPipeTypeByRouteFlag with AUDIO_OUTPUT_FLAG_INTERPHONE
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneOutput_001, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_INTERPHONE;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;

    AudioConcurrencyManager &concurrencyService = AudioConcurrencyManager::GetInstance();

    AudioPipeType result = concurrencyService.GetPipeTypeByRouteFlag(flag, audioMode);

    EXPECT_EQ(result, PIPE_TYPE_OUT_INTERPHONE);
}

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneInput_001
 * @tc.number: GetPipeTypeByRouteFlag_InterphoneInput_001
 * @tc.desc: Test GetPipeTypeByRouteFlag with AUDIO_INPUT_FLAG_INTERPHONE
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneInput_001, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_INTERPHONE;
    AudioMode audioMode = AUDIO_MODE_RECORD;

    AudioConcurrencyManager &concurrencyService = AudioConcurrencyManager::GetInstance();

    AudioPipeType result = concurrencyService.GetPipeTypeByRouteFlag(flag, audioMode);

    EXPECT_EQ(result, PIPE_TYPE_IN_INTERPHONE);
}

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneOutputPriority_001
 * @tc.number: GetPipeTypeByRouteFlag_InterphoneOutputPriority_001
 * @tc.desc: Test INTERPHONE output flag priority in correct order
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneOutputPriority_001, TestSize.Level2)
{
    AudioConcurrencyManager &concurrencyService = AudioConcurrencyManager::GetInstance();

    // Test that INTERPHONE is prioritized over NORMAL
    AudioPipeType result1 = concurrencyService.GetPipeTypeByRouteFlag(
        AUDIO_OUTPUT_FLAG_INTERPHONE | AUDIO_OUTPUT_FLAG_NORMAL, AUDIO_MODE_PLAYBACK);
    EXPECT_EQ(result1, PIPE_TYPE_OUT_INTERPHONE);

    // Test that MODEM_COMMUNICATION has higher priority than INTERPHONE
    AudioPipeType result2 = concurrencyService.GetPipeTypeByRouteFlag(
        AUDIO_OUTPUT_FLAG_MODEM_COMMUNICATION | AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_MODE_PLAYBACK);
    EXPECT_EQ(result2, PIPE_TYPE_OUT_CELLULAR_CALL);

    // Test that OFFLOAD has higher priority than INTERPHONE
    AudioPipeType result3 = concurrencyService.GetPipeTypeByRouteFlag(
        AUDIO_OUTPUT_FLAG_LOWPOWER | AUDIO_OUTPUT_FLAG_COMPRESS_OFFLOAD | AUDIO_OUTPUT_FLAG_INTERPHONE, 
        AUDIO_MODE_PLAYBACK);
    EXPECT_EQ(result3, PIPE_TYPE_OUT_OFFLOAD);
}

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneInputPriority_001
 * @tc.number: GetPipeTypeByRouteFlag_InterphoneInputPriority_001
 * @tc.desc: Test INTERPHONE input flag priority in correct order
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneInputPriority_001, TestSize.Level2)
{
    AudioConcurrencyManager &concurrencyService = AudioConcurrencyManager::GetInstance();

    // Test that INTERPHONE is prioritized over NORMAL
    AudioPipeType result1 = concurrencyService.GetPipeTypeByRouteFlag(
        AUDIO_INPUT_FLAG_INTERPHONE | AUDIO_INPUT_FLAG_NORMAL, AUDIO_MODE_RECORD);
    EXPECT_EQ(result1, PIPE_TYPE_IN_INTERPHONE);

    // Test that VOIP has higher priority than INTERPHONE
    AudioPipeType result2 = concurrencyService.GetPipeTypeByRouteFlag(
        AUDIO_INPUT_FLAG_FAST | AUDIO_INPUT_FLAG_VOIP | AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_MODE_RECORD);
    EXPECT_EQ(result2, PIPE_TYPE_IN_VOIP);

    // Test that FAST has higher priority than INTERPHONE
    AudioPipeType result3 = concurrencyService.GetPipeTypeByRouteFlag(
        AUDIO_INPUT_FLAG_FAST | AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_MODE_RECORD);
    EXPECT_EQ(result3, PIPE_TYPE_IN_LOWLATENCY);

    // Test that AI has higher priority than INTERPHONE
    AudioPipeType result4 = concurrencyService.GetPipeTypeByRouteFlag(
        AUDIO_INPUT_FLAG_AI | AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_MODE_RECORD);
    EXPECT_EQ(result4, PIPE_TYPE_IN_NORMAL_AI);
}

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneOutput_002
 * @tc.number: GetPipeTypeByRouteFlag_InterphoneOutput_002
 * @tc.desc: Test GetPipeTypeByRouteFlag with INTERPHONE flag in RECORD mode (should return default)
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneOutput_002, TestSize.Level2)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_INTERPHONE;
    AudioMode audioMode = AUDIO_MODE_RECORD;

    AudioConcurrencyManager &concurrencyService = AudioConcurrencyManager::GetInstance();

    AudioPipeType result = concurrencyService.GetPipeTypeByRouteFlag(flag, audioMode);

    // Should return default input pipe type since mode is RECORD
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL);
}

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneInput_002
 * @tc.number: GetPipeTypeByRouteFlag_InterphoneInput_002
 * @tc.desc: Test GetPipeTypeByRouteFlag with INTERPHONE flag in PLAYBACK mode (should return default)
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneInput_002, TestSize.Level2)
{
    uint32_t flag = AUDIO_INPUT_FLAG_INTERPHONE;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;

    AudioConcurrencyManager &concurrencyService = AudioConcurrencyManager::GetInstance();

    AudioPipeType result = concurrencyService.GetPipeTypeByRouteFlag(flag, audioMode);

    // Should return default output pipe type since mode is PLAYBACK
    EXPECT_EQ(result, PIPE_TYPE_OUT_NORMAL);
}

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneFlagValues_001
 * @tc.number: GetPipeTypeTypeByRouteFlag_InterphoneFlagValues_001
 * @tc.desc: Test INTERPHONE flag values are correct
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneFlagValues_001, TestSize.Level1)
{
    EXPECT_EQ(AUDIO_OUTPUT_FLAG_INTERPHONE, 0x1000000);
    EXPECT_EQ(AUDIO_INPUT_FLAG_INTERPHONE, 0x800000);
    
    EXPECT_EQ(PIPE_TYPE_OUT_INTERPHONE, 19);
    EXPECT_EQ(PIPE_TYPE_IN_INTERPHONE, 20);
}

/**
 * @tc.name: GetPipeTypeByRouteFlag_InterphoneUniqueFlags_001
 * @tc.number: GetPipeTypeByRouteFlag_InterphoneUniqueFlags_001
 * @tc.desc: Test INTERPHONE flags are unique
 */
HWTEST_F(AudioConcurrencyManagerInterphoneUnitTest, GetPipeTypeByRouteFlag_InterphoneUniqueFlags_001, TestSize.Level1)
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

} // namespace AudioStandard
} // namespace OHOS