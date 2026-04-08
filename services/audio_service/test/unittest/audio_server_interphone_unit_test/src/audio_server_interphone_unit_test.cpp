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

#include "audio_server.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_stream_info.h"
#include "audio_errors.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioServerInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tc.name   : AudioServerInterphone_IsNoDataStream_001
 * @tc.number : IsNoDataStream_001
 * @tc.desc   : Test IsNoDataStream when no streams exist
 */
HWTEST_F(AudioServerInterphoneUnitTest, IsNoDataStream_001, TestSize.Level1)
{
    AudioServer audioServer;
    
    bool result = audioServer.IsNoDataStream();
    
    EXPECT_TRUE(result);
}

/**
 * @tc.name   : AudioServerInterphone_CreateNoDataStream_001
 * @tc.number : CreateNoDataStream_001
 * @tc.desc   : Test CreateNoDataStream function
 */
HWTEST_F(AudioServerInterphoneUnitTest, CreateNoDataStream_001, TestSize.Level1)
{
    AudioServer audioServer;
    
    int32_t result = audioServer.CreateNoDataStream();
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioServerInterphone_SetVoiceVolume_001
 * @tc.number : SetVoiceVolume_001
 * @tc.desc   : Test SetVoiceVolume with INTERPHONE stream usage
 */
HWTEST_F(AudioServerInterphoneUnitTest, SetVoiceVolume_001, TestSize.Level1)
{
    AudioServer audioServer;
    
    AudioStreamDescriptor streamDesc;
    streamDesc.rendererInfo_.streamUsage = STREAM_USAGE_INTERPHONE;
    streamDesc.audioMode_ = AUDIO_MODE_PLAYBACK;
    
    float volume = 0.5f;
    int32_t result = audioServer.SetVoiceVolume(streamDesc, volume);
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioServerInterphone_SetVoiceVolume_002
 * @tc.number : SetVoiceVolume_002
 * @tc.desc   : Test SetVoiceVolume with normal stream usage
 */
HWTEST_F(AudioServerInterphoneUnitTest, SetVoiceVolume_002, TestSize.Level1)
{
    AudioServer audioServer;
    
    AudioStreamDescriptor streamDesc;
    streamDesc.rendererInfo_.streamUsage = STREAM_USAGE_MUSIC;
    streamDesc.audioMode_ = AUDIO_MODE_PLAYBACK;
    
    float volume = 0.5f;
    int32_t result = audioServer.SetVoiceVolume(streamDesc, volume);
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioServerInterphone_CreateHdiSinkPort_001
 * @tc.number : CreateHdiSinkPort_001
 * @tc.desc   : Test CreateHdiSinkPort with INTERPHONE flag
 */
HWTEST_F(AudioServerInterphoneUnitTest, CreateHdiSinkPort_001, TestSize.Level1)
{
    AudioServer audioServer;
    
    IAudioSinkAttr attr;
    attr.audioStreamFlag = AUDIO_OUTPUT_FLAG_INTERPHONE;
    
    int32_t ioHandle = 0;
    int32_t result = audioServer.CreateHdiSinkPort(attr, ioHandle);
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioServerInterphone_CreateHdiSinkPort_002
 * @tc.number : CreateHdiSinkPort_002
 * @tc.desc   : Test CreateHdiSinkPort with normal flag
 */
HWTEST_F(AudioServerInterphoneUnitTest, CreateHdiSinkPort_002, TestSize.Level1)
{
    AudioServer audioServer;
    
    IAudioSinkAttr attr;
    attr.audioStreamFlag = AUDIO_OUTPUT_FLAG_NORMAL;
    
    int32_t ioHandle = 0;
    int32_t result = audioServer.CreateHdiSinkPort(attr, ioHandle);
    
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name   : AudioServerInterphone_AudioFlagInterphoneVoip_001
 * @tc.number : AudioFlagInterphoneVoip_001
 * @tc.desc   : Test AUDIO_FLAG_INTERPHONE_VOIP constant value
 */
HWTEST_F(AudioServerInterphoneUnitTest, AudioFlagInterphoneVoip_001, TestSize.Level1)
{
    EXPECT_EQ(AUDIO_FLAG_INTERPHONE_VOIP, 12);
}

/**
 * @tc.name   : AudioServerInterphone_InterphoneFlagComparison_001
 * @tc.number : InterphoneFlagComparison_001
 * @tc.desc   : Test INTERPHONE flags are unique
 */
HWTEST_F(AudioServerInterphoneUnitTest, InterphoneFlagComparison_001, TestSize.Level1)
{
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_NORMAL);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_FAST);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_DIRECT);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_VOIP);
    EXPECT_NE(AUDIO_OUTPUT_FLAG_INTERPHONE, AUDIO_OUTPUT_FLAG_MODEM_COMMUNICATION);
    
    EXPECT_NE_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_NORMAL);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_FAST);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_VOIP);
    EXPECT_NE(AUDIO_INPUT_FLAG_INTERPHONE, AUDIO_INPUT_FLAG_AI);
}

} // namespace AudioStandard
} // namespace OHOS