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

#include <gtest/gtest.h>
#include "audio_suite_nr_node.h"
#include "audio_suite_unittest_tools.h"

using namespace OHOS;
using namespace AudioStandard;
using namespace AudioSuite;
using namespace testing::ext;
using namespace testing;
using namespace std;

namespace {
constexpr uint32_t TEST_SAMPLE_RATE_16000 = 16000;
constexpr uint32_t TEST_CHANNELS_MONO = 1;
constexpr uint32_t TEST_FORMAT_S16LE = 1;
constexpr uint32_t TEST_FRAMES_160 = 160;

class AudioSuiteNrNodeUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void){};
    static void TearDownTestCase(void){};
    void SetUp(void)
    {
        if (!AllNodeTypesSupported()) {
            GTEST_SKIP() << "not support all node types, skip this test";
        }
    };
    void TearDown(void){};
};

HWTEST_F(AudioSuiteNrNodeUnitTest, TestInitAndDeinit, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteNrNode>();

    ASSERT_EQ(node->Init(), SUCCESS);
    
    EXPECT_EQ(node->DeInit(), SUCCESS);
    EXPECT_EQ(node->Init(), SUCCESS);

    EXPECT_EQ(node->Init(), SUCCESS);
    EXPECT_EQ(node->Init(), SUCCESS);

    EXPECT_EQ(node->DeInit(), SUCCESS);
}

HWTEST_F(AudioSuiteNrNodeUnitTest, TestSignalProcess_SineWave, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteNrNode>();
    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_16000, MONO, CH_LAYOUT_MONO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};
    ASSERT_EQ(node->Init(), SUCCESS);
    
    PcmTestData testData = GenerateSineWavePcm(TEST_SAMPLE_RATE_16000, TEST_CHANNELS_MONO,
                                            SAMPLE_S16LE, TEST_FRAMES_160, 1000.0f);
    FillPcmBuffer(inputBuffer, testData);
    
    EXPECT_EQ(TestEffectNodeSignalProcessInMemory(node, inputs, testData), SUCCESS);

    EXPECT_EQ(node->DeInit(), SUCCESS);
}

HWTEST_F(AudioSuiteNrNodeUnitTest, TestSignalProcess_Silence, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteNrNode>();
    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_16000, MONO, CH_LAYOUT_MONO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};
    ASSERT_EQ(node->Init(), SUCCESS);
    
    PcmTestData testData = GenerateSilencePcm(TEST_SAMPLE_RATE_16000, TEST_CHANNELS_MONO,
                                           SAMPLE_S16LE, TEST_FRAMES_160);
    FillPcmBuffer(inputBuffer, testData);
    
    EXPECT_EQ(TestEffectNodeSignalProcessInMemory(node, inputs, testData), SUCCESS);

    EXPECT_EQ(node->DeInit(), SUCCESS);
}

HWTEST_F(AudioSuiteNrNodeUnitTest, TestSignalProcess_abnormal, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteNrNode>();
    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_16000, MONO, CH_LAYOUT_MONO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};

    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);

    ASSERT_EQ(node->Init(), SUCCESS);
    std::vector<AudioSuitePcmBuffer*> emptyInputs(0);
    EXPECT_EQ(node->SignalProcess(emptyInputs) == nullptr, true);
    
    EXPECT_EQ(node->SignalProcess(inputs) != nullptr, true);
    inputs = {nullptr};
    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);

    AudioSuitePcmBuffer wrongPcmBuffer({TEST_SAMPLE_RATE_16000, STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
    inputs = {&wrongPcmBuffer};
    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);

    EXPECT_EQ(node->DeInit(), SUCCESS);
    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);
}

HWTEST_F(AudioSuiteNrNodeUnitTest, TestMultipleFrames, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteNrNode>();
    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_16000, MONO, CH_LAYOUT_MONO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};
    ASSERT_EQ(node->Init(), SUCCESS);
    
    for (int i = 0; i < 20; i++) {
        PcmTestData testData = GenerateSineWavePcm(TEST_SAMPLE_RATE_16000, TEST_CHANNELS_MONO,
                                                SAMPLE_S16LE, TEST_FRAMES_160, 500.0f + i * 100.0f);
        FillPcmBuffer(inputBuffer, testData);
        EXPECT_EQ(TestEffectNodeSignalProcessInMemory(node, inputs, testData), SUCCESS);
    }

    EXPECT_EQ(node->DeInit(), SUCCESS);
}

}  // namespace
