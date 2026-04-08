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

#include "audio_capture_source.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_stream_info.h"
#include "audio_errors.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioCaptureSourceInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name   : AudioCaptureSourceInterphone_ConvertToHDIAudioInputType_001
 * @tc.number : ConvertToHDIAudioInputType_001
 * @tc.desc   : Test ConvertToHDIAudioInputType with SOURCE_TYPE_INTERPHONE
 */
HWTEST_F(AudioCaptureSourceInterphoneUnitTest, ConvertToHDIAudioInputType_001, TestSize.Level1)
{
    AudioCaptureSource captureSource;
    
    AudioInputType result = captureSource.ConvertToHDIAudioInputType(SOURCE_TYPE_INTERPHONE);
    
    EXPECT_EQ(result, AUDIO_INPUT_INTERPHON_TYPE);
}

/**
 * @tc.name   : AudioCaptureSourceInterphone_ConvertToAudioInputRouteFlag_001
 * @tc.number : ConvertToAudioInputRouteFlag_001
 * @tc.desc   : Test ConvertToAudioInputRouteFlag with SOURCE_TYPE_INTERPHONE
 */
HWTEST_F(AudioCaptureSourceInterphoneUnitTest, ConvertToAudioInputRouteFlag_001, TestSize.Level1)
{
{
    AudioCaptureSource captureSource;
    
    uint32_t result = captureSource.ConvertToAudioInputRouteFlag(SOURCE_TYPE_INTERPHONE);
    
    EXPECT_EQ(result, AUDIO_INPUT_FLAG_INTERPHONE);
}

/**
 * @tc.name   : AudioCaptureSourceInterphone_GenerateUniqueIDByHdiSource_001
 * @tc.number : GenerateUniqueIDByHdiSource_001
 * @tc.desc   : Test GenerateUniqueIDByHdiSource with AUDIO_INPUT_INTERPHON_TYPE
 */
HWTEST_F(AudioCaptureSourceInterphoneUnitTest, GenerateUniqueIDByHdiSource_001, TestSize.Level1)
{
    AudioCaptureSource captureSource;
    
    uint32_t result = captureSource.GenerateUniqueIDByHdiSource(AUDIO_INPUT_INTERPHON_TYPE);
    
    EXPECT_NE(result, 0);
}

/**
 * @tc.name   : AudioInputTypeComparison_001
 * @tc.number : AudioInputTypeComparison_001
 * @tc.desc   : Test AUDIO_INPUT_INTERPHON_TYPE is unique
 */
HWTEST_F(AudioCaptureSourceInterphoneUnitTest, AudioInputTypeComparison_001, TestSize.Level1)
{
    EXPECT_NE(AUDIO_INPUT_INTERPHON_TYPE, AUDIO_INPUT_MIC_TYPE);
    EXPECT_NE(AUDIO_INPUT_INTERPHON_TYPE, AUDIO_INPUT_VOICE_COMMUNICATION_TYPE);
    EXPECT_NE(AUDIO_INPUT_INTERPHON_TYPE, AUDIO_INPUT_VOICE_ASSISTANT_TYPE);
    EXPECT_NE(AUDIO_INPUT_INTERPHON_TYPE, AUDIO_INPUT_VOICE_RECOGNITION_TYPE);
    EXPECT_NE(AUDIO_INPUT_INTERPHON_TYPE, AUDIO_INPUT_VOICE_TRANSCRIPTION_TYPE);
    EXPECT_NE(AUDIO_INPUT_INTERPHON_TYPE, AUDIO_INPUT_ULTRASONIC_TYPE);
    EXPECT_NE(AUDIO_INPUT_INTERPHON_TYPE, AUDIO_INPUT_RAW_AI_TYPE);
}

/**
 * @tc.name   : AudioCaptureSourceInterphone_SourceTypeMapping_001
 * @tc.number : SourceTypeMapping_001
 * @tc.desc   : Test all source type mappings including INTERPHONE
 */
HWTEST_F(AudioCaptureSourceInterphoneUnitTest, SourceTypeMapping_001, TestSize.Level2)
{
    AudioCaptureSource captureSource;
    
    EXPECT_EQ(captureSource.ConvertToHDIAudioInputType(SOURCE_TYPE_DEFAULT), AUDIO_INPUT_MIC_TYPE);
    EXPECT_EQ(captureSource.ConvertToHDIAudioInputType(SOURCE_TYPE_MIC), AUDIO_INPUT_MIC_TYPE);
    EXPECT_EQ(captureSource.ConvertToHDIAudioInputType(SOURCE_TYPE_VOICE_COMMUNICATION), AUDIO_INPUT_VOICE_COMMUNICATION_TYPE);
    EXPECT_EQ(captureSource.ConvertToHDIAudioInputType(SOURCE_TYPE_INTERPHONE), AUDIO_INPUT_INTERPHON_TYPE);
}

/**
 * @tc.name   : AudioCaptureSourceInterphone_RouteFlagMapping_001
 * @tc.number : RouteFlagMapping_001
 * @tc.desc   : Test all route flag mappings including INTERPHONE
 */
HWTEST_F(AudioCaptureSourceInterphoneUnitTest, RouteFlagMapping_001, TestSize.Level2)
{
    AudioCaptureSource captureSource;
    
    EXPECT_EQ(captureSource.ConvertToAudioInputRouteFlag(SOURCE_TYPE_DEFAULT), AUDIO_INPUT_FLAG_NORMAL);
    EXPECT_EQ(captureSource.ConvertToAudioInputRouteFlag(SOURCE_TYPE_VOICE_COMMUNICATION), AUDIO_INPUT_FLAG_NORMAL);
    EXPECT_EQ(captureSource.ConvertToAudioInputRouteFlag(SOURCE_TYPE_INTERPHONE), AUDIO_INPUT_FLAG_INTERPHONE);
}

} // namespace AudioStandard
} // namespace OHOS