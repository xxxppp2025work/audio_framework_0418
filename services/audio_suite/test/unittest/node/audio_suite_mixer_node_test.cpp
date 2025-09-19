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
#include <vector>
#include <cmath>
#include <memory>
#include <fstream>
#include <cstring>
#include "audio_suite_node.h"
#include "audio_suite_output_node.h"
#include "audio_suite_input_node.h"
#include "audio_suite_process_node.h"
#include "audio_errors.h"

#include "audio_suite_input_node.h"
#include "audio_suite_mixer_node.h"
#include "audio_suite_output_node.h"
#include "audio_suite_pcm_buffer.h"
#include "audio_limiter.h"

using namespace OHOS;
using namespace AudioStandard;
using namespace AudioSuite;
using namespace testing::ext;
using namespace testing;

std::string filename1 = "/data/44100_2_32f.pcm";
std::string filename2 = "/data/96000_1_32f.pcm";
std::string outfilename = "/data/out.pcm";
std::string basefilename = "/data/base_96000_2_32f.pcm";

AudioFormat audioFormat = {
    {
        CH_LAYOUT_STEREO,
        2,
    },
    SAMPLE_F32LE,
    SAMPLE_RATE_96000
};
AudioNodeType nodeType = NODE_TYPE_AUDIO_MIXER;
const uint32_t sampleRate = 44100;
const uint32_t channelCount = 2;
const AudioChannelLayout layout = CH_LAYOUT_STEREO;

const uint32_t sampleRate2 = 96000;
const uint32_t channelCount2 = 1;
const AudioChannelLayout layout2 = CH_LAYOUT_MONO;

size_t frameCount20ms = (sampleRate * channelCount * 20) / 1000; // 20ms of data
size_t frameCount20ms2 = (sampleRate2 * channelCount2 * 20) / 1000; // 20ms of data

class AudioSuiteMixerTest : public testing::Test {
public:
    void SetUp();
    void TearDown();
};

void AudioSuiteMixerTest::SetUp()
{}

void AudioSuiteMixerTest::TearDown()
{}

namespace {
HWTEST_F(AudioSuiteMixerTest, constructHpaeMixerNode, TestSize.Level0)
{
    std::shared_ptr<AudioSuiteMixerNode> audioSuiteMixerNode =std::make_shared<AudioSuiteMixerNode>(nodeType,
        audioFormat);
    EXPECT_EQ(audioSuiteMixerNode->GetSampleRate(), audioFormat.rate);
}

HWTEST_F(AudioSuiteMixerTest, constructHpaeMixerNode1, TestSize.Level0)
{
    AudioSuiteMixerNode mixer(nodeType, audioFormat);   //初始化一个节点

    std::ifstream file1(filename1, std::ios::binary | std::ios::ate);
    std::ifstream file2(filename2, std::ios::binary | std::ios::ate);

    ASSERT_TRUE(file1.is_open()) << "Failed to open file1: " << filename1;
    ASSERT_TRUE(file2.is_open()) << "Failed to open file2: " << filename2;

    file1.seekg(0, std::ios::beg);
    file2.seekg(0, std::ios::beg);

    std::vector<AudioSuitePcmBuffer *> inputs;
    std::ofstream outProcessedFile(outfilename, std::ios::binary);

    while (true) {
        AudioSuitePcmBuffer *buffer1 = new AudioSuitePcmBuffer(sampleRate, channelCount, layout);
        buffer1->ResizePcmBuffer(sampleRate, channelCount);
        buffer1->pcmDataBuffer_.resize(frameCount20ms);

        AudioSuitePcmBuffer *buffer2 = new AudioSuitePcmBuffer(sampleRate2, channelCount2, layout2);
        buffer2->ResizePcmBuffer(sampleRate2, channelCount2);
        buffer2->pcmDataBuffer_.resize(frameCount20ms2);

        file1.read(reinterpret_cast<char *>(buffer1->GetPcmDataBuffer()), frameCount20ms * sizeof(float));
        file2.read(reinterpret_cast<char *>(buffer2->GetPcmDataBuffer()), frameCount20ms2 * sizeof(float));

        if (file1.eof() || file2.eof()) {
            break;
        }
        inputs.push_back(buffer1);
        inputs.push_back(buffer2);

        outProcessedFile.write(reinterpret_cast<const char *>((mixer.SignalProcess(inputs))->GetPcmDataBuffer()),
            frameCount20ms2 * 2 * sizeof(float));

        for (auto &input : inputs) {
            delete input;
        }
        inputs.clear();
    }
    file1.close();
    file2.close();
    outProcessedFile.close();
}

HWTEST_F(AudioSuiteMixerTest, constructHpaeMixerNode2, TestSize.Level0)
{
    std::ifstream out_file(outfilename, std::ios::binary);
    std::ifstream base_file(basefilename, std::ios::binary);

    ASSERT_TRUE(out_file.is_open()) << "Failed to open out.pcm";
    ASSERT_TRUE(base_file.is_open()) << "Failed to open base.pcm";

    std::vector<char> out_data;
    std::vector<char> base_data;

    out_file.seekg(0, std::ios::end);
    out_data.resize(out_file.tellg());
    out_file.seekg(0, std::ios::beg);
    out_file.read(out_data.data(), out_data.size());

    base_file.seekg(0, std::ios::end);
    base_data.resize(base_file.tellg());
    base_file.seekg(0, std::ios::beg);
    base_file.read(base_data.data(), base_data.size());

    out_file.close();
    base_file.close();

    EXPECT_EQ(out_data, base_data) << "out.pcm and base.pcm are not identical";
}
}  // namespace