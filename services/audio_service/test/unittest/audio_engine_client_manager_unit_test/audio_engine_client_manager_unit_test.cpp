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
 * @tc.name   : AudioEngineClientManagerUnitTest_GetCurrentOutputPipeChangeInfos_001
 * @tc.number : GetCurrentOutputPipeChangeInfos_001
 * @tc.desc   : Test basic GetCurrentOutputPipeChangeInfos()
 */
HWTEST_F(AudioEngineClientManagerUnitTest, GetCurrentOutputPipeChangeInfos_001, TestSize.Level2)
{
    std::vector<std::shared_ptr<AudioOutputPipeInfo>> pipeChangeInfos;
    int32_t status = testClient_->GetCurrentOutputPipeChangeInfos(pipeChangeInfos);
    EXPECT_EQ(SUCCESS, status);
}

/**
 * @tc.name   : AudioEngineClientManagerUnitTest_GetCurrentInputPipeChangeInfos_001
 * @tc.number : GetCurrentInputPipeChangeInfos_001
 * @tc.desc   : Test basic GetCurrentInputPipeChangeInfos()
 */
HWTEST_F(AudioEngineClientManagerUnitTest, GetCurrentInputPipeChangeInfos_001, TestSize.Level2)
{
    std::vector<std::shared_ptr<AudioInputPipeInfo>> pipeChangeInfos;
    int32_t status = testClient_->GetCurrentInputPipeChangeInfos(pipeChangeInfos);
    EXPECT_EQ(SUCCESS, status);
}

/**
 * @tc.name   : AudioEngineClientManagerUnitTest_RegisterOutputPipeChangeCallback_001
 * @tc.number : RegisterOutputPipeChangeCallback_001
 * @tc.desc   : Test basic GetCurrentInputPipeChangeInfos()
 */
HWTEST_F(AudioEngineClientManagerUnitTest, RegisterOutputPipeChangeCallback_001, TestSize.Level2)
{
    std::vector<std::shared_ptr<AudioInputPipeInfo>> pipeChangeInfos;
    int32_t status = testClient_->GetCurrentInputPipeChangeInfos(pipeChangeInfos);
    EXPECT_EQ(SUCCESS, status);
}

}  // namespace AudioStandard
}  // namespace OHOS
