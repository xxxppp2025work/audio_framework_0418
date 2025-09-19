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
#include <gmock/gmock.h>
#include "audio_suite_aiss_node.h"
#include "audio_suite_aiss_algo_interface_impl.h"
#include "audio_suite_algo_interface.h"

using namespace OHOS;
using namespace AudioStandard;
using namespace AudioSuite;
using namespace testing::ext;
using ::testing::_;
using ::testing::Return;
using ::testing::NiceMock;

class MockAudioSuiteAlgoInterface : public AudioSuiteAlgoInterface {
public:
    MOCK_METHOD(int32_t, Init, (), (override));
    MOCK_METHOD(int32_t, Deinit, (), (override));
    MOCK_METHOD(int32_t, Apply, (const std::vector<uint8_t*>&, const std::vector<uint8_t*>&), (override));
}

class MockSuiteNodeReadTapDataCallback : public SuiteNodeReadTapDataCallback {
    MOCK_METHOD(void, OnReadTapDataCallback, (void*, size_t), (override));
}

class TestableAudioSuiteAissNode : public AudioSuiteAissNode {
public:
    TestableAudioSuiteAissNode(AudioNodeType nodeType, AudioFormat audioFormat)
        : AudioSuiteAissNode(nodeType, audioFormat) {}

    void SetMockAlgo(MockAudioSuiteAlgoInterface* mockAlgo) {
        aissAlgo_ = mockAlgo;
    }

    AudioSuiteAlgoInterface* CreateAlgo() override {
        return nullptr;
    }
}

class AudioSuiteAissNodeTest : public testing::Test {
public:
    void SetUp() override {
        AudioFormat format;
        format.rate = SAMPLING_RATE_48000;
        format.audioChannelInfo.numChannels = 2;
        format.audioChannelInfo.channelLayout = STEREO;
        node_ = std::make_unique<TestableAudioSuiteAissNode>(AUDIO_NODE_TYPE_AUDIO_SEPARATION, format);
        mockAlgo_ = new NiceMock<MockAudioSuiteAlgoInterface>();
        node_->SetMockAlgo(mockAlgo_);
    }
    void TearDown() override {
        node_->reset();
        delete mockAlgo_;
    }
    std::unique_ptr<TestableAudioSuiteAissNode> node_;
    MockAudioSuiteAlgoInterface* mockAlgo_;
}

namespace {
    HWTEST(AudioSuiteAissNodeTest, InitTest, TestSize.Level0) {
        EXPECT_CALL(*mockAlgo_, Init()).WillOnce(Return(SUCCESS));
        EXPECT_EQ(node_->Init(), SUCCESS);
        EXPECT_CALL(*mockAlgo_, Deinit()).WillOnce(Return(SUCCESS));
        EXPECT_EQ(node_->DeInit(), SUCCESS);
    }

    HWTEST(AudioSuiteAissNodeTest, GetOutputPortTest, TestSize.Level0) {
        auto humanPort = node_->GetOutputPort(AUDIO_NODE_HUMAN_SOUND_OUTPORT_TYPE);
        ASSERT_NE(humanPort, nullptr);
        auto bkgPort = node_->GetOutputPort(AUDIO_NODE_BACKGROUND_SOUND_OUTPORT_TYPE);
        ASSERT_NE(bkgPort, nullptr);
        auto port = node_->GetOutputPort(static_cast<AudioNodePortType>(100));
        ASSERT_EQ(port, nullptr);
    }

    HWTEST(AudioSuiteAissNodeTest, FlushTest, TestSize.Level0) {
        EXPECT_EQ(node_->Flush(), SUCCESS);
    }

    HWTEST(AudioSuiteAissNodeTest, ResetTest, TestSize.Level0) {
        EXPECT_CALL(*mockAlgo_, Init()).WillOnce(Return(SUCCESS));
        EXPECT_EQ(node_->Reset(), SUCCESS);
    }

    HWTEST(AudioSuiteAissNodeTest, TapTest, TestSize.Level0) {
        auto humanCallback = std::make_shared<MockSuiteNodeReadTapDataCallback>();
        auto bkgCallback = std::make_shared<MockSuiteNodeReadTapDataCallback>();
        EXPECT_EQ(node_->InstallTap(AUDIO_NODE_HUMAN_SOUND_OUTPORT_TYPE, humanCallback), SUCCESS);
        EXPECT_EQ(node_->InstallTap(AUDIO_NODE_BACKGROUND_SOUND_OUTPORT_TYPE, bkgCallback), SUCCESS);
        EXPECT_EQ(node_->InstallTap(static_cast<AudioNodePortType>(100), humanCallback), ERROR);
        AudioSuitePcmBuffer buffer(SAMPLING_RATE_48000, 2, STEREO);
        buffer.SetFrameLen(1024);
        EXPECT_CALL(*humanCallback, OnReadTapDataCallback(_, buffer.GetFrameLen() * sizeof(float)));
        EXPECT_CALL(*bkgCallback, OnReadTapDataCallback(_, buffer.GetFrameLen() * sizeof(float)));
        node_->HandleTapCallback(&buffer);
        EXPECT_EQ(node_->RemoveTap(AUDIO_NODE_HUMAN_SOUND_OUTPORT_TYPE), SUCCESS);
        EXPECT_EQ(node_->RemoveTap(AUDIO_NODE_BACKGROUND_SOUND_OUTPORT_TYPE), SUCCESS);
        EXPECT_EQ(node_->RemoveTap(static_cast<AudioNodePortType>(100)), ERROR);
    }
}