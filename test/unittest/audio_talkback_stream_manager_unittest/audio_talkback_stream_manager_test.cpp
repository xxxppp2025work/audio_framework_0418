/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include <gtest/gtest.h>
#include "audio_talkback_stream_manager.h"

using namespace OHOS::AudioStandard;

class AudioTalkbackStreamManagerTest : public testing::Test {
public:
    static void SetUpTestCase()
    {
    }

    static void TearDownTestCase()
    {
    }

    void SetUp() override
    {
        talkbackManager_ = AudioTalkbackStreamManager::GetInstance();
    }

    void TearDown() override
    {
        if (talkbackManager_) {
            talkbackManager_->ReleaseTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
            talkbackManager_->ReleaseTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK);
        }
    }

protected:
    AudioTalkbackStreamManager *talkbackManager_ = nullptr;
};

TEST_F(AudioTalkbackStreamManagerTest, CreateUplinkStream_Success)
{
    int32_t ret = talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK, 16000, 1);
    EXPECT_EQ(ret, SUCCESS);
    
    TalkbackStreamState state = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(state, TALKBACK_STREAM_STATE_CREATED);
    
    uint32_t routeFlag = talkbackManager_->GetRouteFlag(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(routeFlag, AUDIO_INPUT_FLAG_INTERPHONE);
}

TEST_F(AudioTalkbackStreamManagerTest, CreateStream_InvalidType)
{
    int32_t ret = talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_INVALID, 16000, 1);
    EXPECT_NE(ret, SUCCESS);
}

TEST_F(AudioTalkbackStreamManagerTest, StartUplinkStream_Success)
{
    talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK, 16000, 1);
    
    int32_t ret = talkbackManager_->StartTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(ret, SUCCESS);
    
    TalkbackStreamState state = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(state, TALKBACK_STREAM_STATE_STARTED);
}

TEST_F(AudioTalkbackStreamManagerTest, StartDownlinkStream_Success)
{
    talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK, 16000, 1);
    
    int32_t ret = talkbackManager_->StartTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK);
    EXPECT_EQ(ret, SUCCESS);
    
    TalkbackStreamState state = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_DOWNLINK);
    EXPECT_EQ(state, TALKBACK_STREAM_STATE_STARTED);
}

TEST_F(AudioTalkbackStreamManagerTest, StopUplinkStream_Success)
{
    talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK, 16000, 1);
    talkbackManager_->StartTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    
    int32_t ret = talkbackManager_->StopTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(ret, SUCCESS);
    
    TalkbackStreamState state = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(state, TALKBACK_STREAM_STATE_STOPPED);
}

TEST_F(AudioTalkbackStreamManagerTest, ReleaseUplinkStream_Success)
{
    talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK, 16000, 1);
    talkbackManager_->StartTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    talkbackManager_->StopTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    
    int32_t ret = talkbackManager_->ReleaseTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(ret, SUCCESS);
    
    TalkbackStreamState state = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_UPLINK);
    EXPECT_EQ(state, TALKBACK_STREAM_STATE_RELEASED);
}

TEST_F(AudioTalkbackStreamManagerTest, SetVolume_Success)
{
    float testVolume = 0.5f;
    int32_t ret = talkbackManager_->SetTalkbackVolume(testVolume);
    EXPECT_EQ(ret, SUCCESS);
    
    float volume = talkbackManager_->GetTalkbackVolume();
    EXPECT_FLOAT_EQ(volume, testVolume);
}

TEST_F(AudioTalkbackStreamManagerTest, SetVolume_InvalidValue)
{
    int32_t ret = talkbackManager_->SetTalkbackVolume(1.5f);
    EXPECT_NE(ret, SUCCESS);
    
    ret = talkbackManager_->SetTalkbackVolume(-0.1f);
    EXPECT_NE(ret, SUCCESS);
}

TEST_F(AudioTalkbackStreamManagerTest, SetMute_Success)
{
    int32_t ret = talkbackManager_->SetTalkbackMute(true);
    EXPECT_EQ(ret, SUCCESS);
    
    bool isMuted = talkbackManager_->IsTalkbackMuted();
    EXPECT_TRUE(isMuted);
    
    ret = talkbackManager_->SetTalkbackMute(false);
    EXPECT_EQ(ret, SUCCESS);
    
    isMuted = talkbackManager_->IsTalkbackMuted();
    EXPECT_FALSE(isMuted);
}

TEST_F(AudioTalkbackStreamManagerTest, IndependentUplinkDownlink)
{
    talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK, 16000, 1);
    talkbackManager_->CreateTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK, 16000, 1);
    
    talkbackManager_->StartTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    talkbackManager_->StartTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK);
    
    TalkbackStreamState uplinkState = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_UPLINK);
    TalkbackStreamState downlinkState = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_DOWNLINK);
    
    EXPECT_EQ(uplinkState, TALKBACK_STREAM_STATE_STARTED);
    EXPECT_EQ(downlinkState, TALKBACK_STREAM_STATE_STARTED);
    
    talkbackManager_->StopTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    
    uplinkState = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_UPLINK);
    downlinkState = talkbackManager_->GetTalkbackStreamState(TALKBACK_STREAM_TYPE_DOWNLINK);
    
    EXPECT_EQ(uplinkState, TALKBACK_STREAM_STATE_STOPPED);
    EXPECT_EQ(downlinkState, TALKBACK_STREAM_STATE_STARTED);
}