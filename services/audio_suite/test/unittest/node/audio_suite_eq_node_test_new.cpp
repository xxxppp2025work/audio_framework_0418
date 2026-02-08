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
#include "audio_suite_eq_node.h"
#include "audio_suite_unittest_tools.h"

using namespace OHOS;
using namespace AudioStandard;
using namespace AudioSuite;
using namespace testing::ext;
using namespace testing;
using namespace std;

class AudioSuiteEqNodeTest : public testing::Test {
public:
    void SetUp();
    void TearDown();
};

void AudioSuiteEqNodeTest::SetUp()
{
    if (!AllNodeTypesSupported()) {
        GTEST_SKIP() << "not support all node types, skip this test";
    }
}

void AudioSuiteEqNodeTest::TearDown()
{}

namespace {
constexpr uint32_t TEST_SAMPLE_RATE_48000 = 48000;
constexpr uint32_t TEST_CHANNELS_STEREO = 2;
constexpr uint32_t TEST_FORMAT_S16LE = 1;
constexpr uint32_t TEST_FRAMES_480 = 480;
constexpr uint32_t TEST_FRAMES_960 = 960;

HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSignalProcess_SineWave, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    ASSERT_EQ(node->Init(), 0);

    std::string name = "AudioEqualizerFrequencyBandGains";
    std::string eqValue = "5:2:1:-1:-5:-5:-2:1:2:4";
    EXPECT_EQ(node->SetOptions(name, eqValue), 0);

    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_48000, TEST_CHANNELS_STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};

    PcmTestData testData = GenerateSineWavePcm(TEST_SAMPLE_RATE_48000, TEST_CHANNELS_STEREO,
                                            SAMPLE_S16LE, TEST_FRAMES_480, 440.0f);
    FillPcmBuffer(inputBuffer, testData);

    EXPECT_EQ(TestEffectNodeSignalProcessInMemory(node, inputs, testData), SUCCESS);
    EXPECT_EQ(node->DeInit(), 0);
}

HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSignalProcess_Silence, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    ASSERT_EQ(node->Init(), 0);

    std::string name = "AudioEqualizerFrequencyBandGains";
    std::string eqValue = "5:2:1:-1:-5:-5:-2:1:2:4";
    EXPECT_EQ(node->SetOptions(name, eqValue), 0);

    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_48000, TEST_CHANNELS_STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};

    PcmTestData testData = GenerateSilencePcm(TEST_SAMPLE_RATE_48000, TEST_CHANNELS_STEREO,
                                           SAMPLE_S16LE, TEST_FRAMES_960);
    FillPcmBuffer(inputBuffer, testData);

    EXPECT_EQ(TestEffectNodeSignalProcessInMemory(node, inputs, testData), SUCCESS);
    EXPECT_EQ(node->DeInit(), 0);
}

HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSetOptions, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    node->Init();

    std::string value = "";
    EXPECT_EQ(node->SetOptions("AudioEqualizerFrequencyBandGains", "8:8:8:8:8:8:8:8:0:10:-10"), 0);
    EXPECT_EQ(node->GetOptions("AudioEqualizerFrequencyBandGains", value), 0);
    EXPECT_EQ(value, "8:8:8:8:8:8:8:0:10:-10");

    EXPECT_NE(node->SetOptions("-------------", "0:0:0:0:0:0:0:0:0:0:0"), 0);
    EXPECT_NE(node->GetOptions("-------------", value), 0);
    EXPECT_EQ(value, "8:8:8:8:8:8:8:0:10:-10");
}

HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeDeInit, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    EXPECT_EQ(node->Init(), 0);
    EXPECT_NE(node->Init(), 0);
    EXPECT_EQ(node->DeInit(), 0);
}

HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSignalProcess_Abnormal, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_48000, TEST_CHANNELS_STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};

    EXPECT_EQ(node->Init(), 0);

    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);

    std::vector<AudioSuitePcmBuffer*> emptyInputs(0);
    EXPECT_EQ(node->SignalProcess(emptyInputs) == nullptr, true);

    EXPECT_EQ(node->SignalProcess(inputs) != nullptr, true);
    inputs = {nullptr};
    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);

    AudioSuitePcmBuffer wrongPcmBuffer({TEST_SAMPLE_RATE_48000, MONO, CH_LAYOUT_MONO, SAMPLE_S16LE});
    inputs = {&wrongPcmBuffer};
    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);

    EXPECT_EQ(node->DeInit(), 0);
    EXPECT_EQ(node->SignalProcess(inputs) == nullptr, true);
}

HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeMultipleProcesses, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    ASSERT_EQ(node->Init(), 0);

    std::string name = "AudioEqualizerFrequencyBandGains";
    std::string eqValue = "5:2:1:-1:-5:-5:-2:1:2:4";
    EXPECT_EQ(node->SetOptions(name, eqValue), 0);

    AudioSuitePcmBuffer inputBuffer({
        TEST_SAMPLE_RATE_48000, TEST_CHANNELS_STEREO, CH_LAYOUT_STEREO, SAMPLE_S16LE});
    std::vector<AudioSuitePcmBuffer*> inputs = {&inputBuffer};

    for (int i = 0; i < 10; i++) {
        PcmTestData testData = GenerateSineWavePcm(TEST_SAMPLE_RATE_48000, TEST_CHANNELS_STEREO,
                                                SAMPLE_S16LE, TEST_FRAMES_480, 440.0f + i * 50.0f);
        FillPcmBuffer(inputBuffer, testData);
        EXPECT_EQ(TestEffectNodeSignalProcessInMemory(node, inputs, testData), SUCCESS);
    }

    EXPECT_EQ(node->DeInit(), 0);
}

}  // namespace
