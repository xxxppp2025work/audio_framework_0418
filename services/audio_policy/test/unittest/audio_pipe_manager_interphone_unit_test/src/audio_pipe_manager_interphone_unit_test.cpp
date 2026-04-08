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

#include "audio_pipe_manager.h"

#include <gtest/gtest.h>

#include "audio_common_log.h"
#include "audio_stream_info.h"
#include "audio_definitions_unit_test_utils.h"

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace AudioStandard {

class AudioPipeManagerInterphoneUnitTest : public ::testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    virtual void SetUp(){};
    virtual void TearDown(){};
};

/**
 * @tctc.name   : AudioPipeManagerInterphone_GetStreamDescsByStreamUsage_001
 * @tc.number : GetStreamDescsByStreamUsage_001
 * @tc.desc   : Test GetStreamDescsByStreamUsage with STREAM_USAGE_INTERPHONE when no streams exist
 */
HWTEST_F(AudioPipeManagerInterphoneUnitTest, GetStreamDescsByStreamUsage_001, TestSize.Level1)
{
    AudioPipeManager pipeManager;
    
    std::vector<std::shared_ptr<AudioStreamDescriptor>> result = 
        pipeManager.GetStreamDescsByStreamUsage(STREAM_USAGE_INTERPHONE);
    
    EXPECT_TRUE(result.empty());
}

/**
 * @tc.name   : AudioPipeManagerInterphone_GetStreamDescsBySourceType_001
 * @tc.number : GetStreamDescsBySourceType_001
 * @tc.desc   : Test GetStreamDescsBySourceType with SOURCE_TYPE_INTERPHONE when no streams exist
 */
HWTEST_F(AudioPipeManagerInterphoneUnitTest, GetStreamDescsBySourceType_001, TestSize.Level1)
{
    AudioPipeManager pipeManager;
    
    std::vector<std::shared_ptr<AudioStreamDescriptor>> result = 
        pipeManager.GetStreamDescsBySourceType(SOURCE_TYPE_INTERPHONE);
    
    EXPECT_TRUE(result.empty());
}

/**
 * @tc.name   : AudioPipeManagerInterphone_IsSpecialPipe_001
 * @tc.number : IsSpecialPipe_001
 * @tc.desc   : Test IsSpecialPipe with AUDIO_OUTPUT_FLAG_INTERPHONE
 */
HWTEST_F(AudioPipeManagerInterphoneUnitTest, IsSpecialPipe_001, TestSize.Level1)
{
    AudioPipeManager pipeManager;
    
    bool result = pipeManager.IsSpecialPipe(AUDIO_OUTPUT_FLAG_INTERPHONE);
    
    EXPECT_TRUE(result);
}

/**
 * @tc.name   : AudioPipeManagerInterphone_IsSpecialPipe_002
 * @tc.number : IsSpecialPipe_002
 * @tc.desc   : Test IsSpecialPipe with AUDIO_INPUT_FLAG_INTERPHONE
 */
HWTEST_F(AudioPipeManagerInterphoneUnitTest, IsSpecialPipe_002, TestSize.Level1)
{
    AudioPipeManager pipeManager;
    
    bool result = pipeManager.IsSpecialPipe(AUDIO_INPUT_FLAG_INTERPHONE);
    
    EXPECT_TRUE(result);
}

/**
 * @tc.name   : AudioPipeManagerInterphone_IsSpecialPipe_003
 * @tc.number : IsSpecialPipe_003
 * @tc.desc   : Test IsSpecialPipe with normal flags
 */
HWTEST_F(AudioPipeManagerInterphoneUnitTest, IsSpecialPipe_003, TestSize.Level1)
{
    AudioPipeManager pipeManager;
    
    EXPECT_FALSE(pipeManager.IsSpecialPipe(AUDIO_OUTPUT_FLAG_NORMAL));
    EXPECT_FALSE(pipeManager.IsSpecialPipe(AUDIO_INPUT_FLAG_NORMAL));
    EXPECT_FALSE(pipeManager.IsSpecialPipe(0));
}

} // namespace AudioStandard
} // namespace OHOS