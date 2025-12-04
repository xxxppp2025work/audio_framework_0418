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
#include "gtest/gtest.h"
#include "audio_engine_client_manager.h"

namespace OHOS {
namespace AudioStandard {

class AudioEngineClientManagerUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp();
    virtual void TearDown(){};

private:
    std::shared_ptr<AudioEngineClientManager> testClient_ = nullptr;
};

void AudioEngineClientManagerUnitTest::SetUp()
{
    testClient_ = DelayedSingleton<AudioEngineClientManager>::GetInstance();
}

/**
 * @tc.name   : AudioStreamDescriptor_AllSimpleGet_001
 * @tc.number : AllSimpleGet_001
 * @tc.desc   : Test all simple Get() funcs by renderer AudioStreamDescriptor instance
 */
HWTEST_F(AudioEngineClientManagerUnitTest, AllSimpleGet_001, TestSize.Level2)
{
    testClient_

    EXPECT_EQ(AUDIO_STREAM_ACTION_DEFAULT, testRendererStream_->GetAction());
}

}  // namespace AudioStandard
}  // namespace OHOS
