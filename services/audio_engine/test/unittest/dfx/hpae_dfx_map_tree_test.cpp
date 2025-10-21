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
#include <string>
#include <thread>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <algorithm>
#include "hpae_dfx_map_tree.h"
using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {
namespace HPAE {

class HpaeDfxMapTreeTest : public testing::Test {
public:
    void SetUp();
    void TearDown();
    void BuildComplexGraph();
    void BuildCycleGraph();
    void BuildMultiParentGraph();

protected:
    std::shared_ptr<HpaeDfxMapTree> dfxTree_ = nullptr;

    HpaeDfxNodeInfo inputNode_ {1, 1001, 1024, 0, SAMPLE_RATE_48000, 0, SAMPLE_F32LE, STEREO, 
                               CH_LAYOUT_STEREO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                               "", "", "", "Input", SOURCE_TYPE_INVALID};
    
    HpaeDfxNodeInfo effectNode_ {2, 1002, 1024, 0, SAMPLE_RATE_48000, 0, SAMPLE_F32LE, STEREO, 
                                CH_LAYOUT_STEREO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                                "", "", "", "Effect", SOURCE_TYPE_INVALID};
    
    HpaeDfxNodeInfo outputNode_ {3, 1003, 1024, 0, SAMPLE_RATE_48000, 0, SAMPLE_F32LE, STEREO, 
                                CH_LAYOUT_STEREO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                                "", "", "", "Output", SOURCE_TYPE_INVALID};
    
    HpaeDfxNodeInfo mixerNode_ {4, 1004, 1024, 0, SAMPLE_RATE_48000, 0, SAMPLE_F32LE, STEREO, 
                               CH_LAYOUT_STEREO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                               "", "", "", "Mixer", SOURCE_TYPE_INVALID};
    
    HpaeDfxNodeInfo convertNode_ {5, 1005, 1024, 0, SAMPLE_RATE_48000, 0, SAMPLE_F32LE, STEREO, 
                             CH_LAYOUT_STEREO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                             "", "", "", "Convert", SOURCE_TYPE_INVALID};

    HpaeDfxNodeInfo node6_ {6, 1006, 512, 0, SAMPLE_RATE_16000, 0, SAMPLE_S16LE, MONO, 
                           CH_LAYOUT_MONO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                           "", "", "", "Node6", SOURCE_TYPE_INVALID};
    
    HpaeDfxNodeInfo node7_ {7, 1007, 1024, 0, SAMPLE_RATE_48000, 0, SAMPLE_F32LE, STEREO, 
                           CH_LAYOUT_STEREO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                           "", "", "", "Node7", SOURCE_TYPE_INVALID};
};

void HpaeDfxMapTreeTest::SetUp()
{
    dfxTree_ = std::make_shared<HpaeDfxMapTree>();
}

void HpaeDfxMapTreeTest::TearDown()
{
    dfxTree_ = nullptr;
}

void HpaeDfxMapTreeTest::BuildComplexGraph()
{
    // A->B->D, A->C->D, E->F->G
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    dfxTree_->ConnectNodes(inputNode_, mixerNode_);
    dfxTree_->ConnectNodes(effectNode_, outputNode_);
    dfxTree_->ConnectNodes(mixerNode_, outputNode_);
    dfxTree_->ConnectNodes(convertNode_, node6_);
    dfxTree_->ConnectNodes(node6_, node7_);
}

void HpaeDfxMapTreeTest::BuildCycleGraph()
{
    // A->B->C->A
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    dfxTree_->ConnectNodes(effectNode_, mixerNode_);
}

void HpaeDfxMapTreeTest::BuildMultiParentGraph()
{
    // A->C, B->C, C->D
    dfxTree_->ConnectNodes(inputNode_, outputNode_);
    dfxTree_->ConnectNodes(effectNode_, outputNode_);
    dfxTree_->ConnectNodes(outputNode_, mixerNode_);
}


/**
 * @tc.name  : Test Basic Connection
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_001
 * @tc.desc  : test basic connect
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_001, TestSize.Level1)
{
    bool result = dfxTree_->ConnectNodes(inputNode_, effectNode_);
    EXPECT_TRUE(result);

    auto parent = dfxTree_->FindDfxNode(inputNode_.nodeId);
    auto child = dfxTree_->FindDfxNode(effectNode_.nodeId);
    
    EXPECT_NE(parent, nullptr);
    EXPECT_NE(child, nullptr);
    EXPECT_TRUE(parent->GetChildrenIds().count(effectNode_.nodeId) > 0);
    EXPECT_TRUE(child->GetParentIds().count(inputNode_.nodeId) > 0);
}

/**
 * @tc.name  : Test Self Connection Prevention
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_002
 * @tc.desc  : test connect self
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_002, TestSize.Level1)
{
    bool result = dfxTree_->ConnectNodes(inputNode_, inputNode_);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test Complex Cycle Detection
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_003
 * @tc.desc  : test cycle connect
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_003, TestSize.Level1)
{
    BuildCycleGraph();
    bool result = dfxTree_->ConnectNodes(mixerNode_, inputNode_);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test Duplicate Connection
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_004
 * @tc.desc  : test connect node which has connected
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_004, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    bool result = dfxTree_->ConnectNodes(inputNode_, effectNode_);
    EXPECT_TRUE(result);

    auto parent = dfxTree_->FindDfxNode(inputNode_.nodeId);
    EXPECT_EQ(parent->GetChildrenCount(), 1);
}

/**
 * @tc.name  : Test Multiple Parent Connections
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_005
 * @tc.desc  : test multi parent node connect
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_005, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, mixerNode_);
    dfxTree_->ConnectNodes(effectNode_, mixerNode_);

    auto child = dfxTree_->FindDfxNode(mixerNode_.nodeId);
    EXPECT_NE(child, nullptr);
    EXPECT_EQ(child->GetParentCount(), 2);
    EXPECT_TRUE(child->GetParentIds().count(inputNode_.nodeId) > 0);
    EXPECT_TRUE(child->GetParentIds().count(effectNode_.nodeId) > 0);
}

/**
 * @tc.name  : Test Multiple Child Connections
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_006
 * @tc.desc  : test multi child node connect
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_006, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    dfxTree_->ConnectNodes(inputNode_, mixerNode_);
    dfxTree_->ConnectNodes(inputNode_, outputNode_);

    auto parent = dfxTree_->FindDfxNode(inputNode_.nodeId);
    EXPECT_NE(parent, nullptr);
    EXPECT_EQ(parent->GetChildrenCount(), 3);
}

/**
 * @tc.name  : Test Basic Disconnection
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_007
 * @tc.desc  : test remove all node after disconnection node
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_007, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    EXPECT_TRUE(dfxTree_->DisConnectNodes(inputNode_.nodeId, effectNode_.nodeId));

    EXPECT_EQ(dfxTree_->FindDfxNode(inputNode_.nodeId), nullptr);
    EXPECT_EQ(dfxTree_->FindDfxNode(effectNode_.nodeId), nullptr);
}

/**
 * @tc.name  : Test Partial Disconnection
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_008
 * @tc.desc  : test disconnection
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_008, TestSize.Level1)
{
    BuildMultiParentGraph();
    
    dfxTree_->DisConnectNodes(inputNode_.nodeId, outputNode_.nodeId);
    auto middle = dfxTree_->FindDfxNode(outputNode_.nodeId);
    EXPECT_NE(middle, nullptr);
    EXPECT_EQ(middle->GetParentCount(), 1);
    EXPECT_TRUE(middle->GetParentIds().count(effectNode_.nodeId) > 0);
}

/**
 * @tc.name  : Test Disconnect Non-existent Nodes
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_009
 * @tc.desc  : test disconnection for node 
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_009, TestSize.Level1)
{
    bool result = dfxTree_->DisConnectNodes(9999, 8888); // 9999 and 8888 for test error nodeid
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test Disconnect Non-existent Connection
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_010
 * @tc.desc  : test disconnect edge which not exit
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_010, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    bool result = dfxTree_->DisConnectNodes(inputNode_.nodeId, mixerNode_.nodeId);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test Find Existing Node
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_011
 * @tc.desc  : test findnode
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_011, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    auto node = dfxTree_->FindDfxNode(inputNode_.nodeId);
    EXPECT_NE(node, nullptr);
    EXPECT_EQ(node->GetNodeInfo().nodeId, inputNode_.nodeId);
}

/**
 * @tc.name  : Test Node Root Status
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_012
 * @tc.desc  : test isroot
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_012, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    
    auto rootNode = dfxTree_->FindDfxNode(inputNode_.nodeId);
    auto childNode = dfxTree_->FindDfxNode(effectNode_.nodeId);
    
    EXPECT_TRUE(rootNode->IsRoot());
    EXPECT_FALSE(childNode->IsRoot());
}

/**
 * @tc.name  : Test Node Leaf Status
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_013
 * @tc.desc  : test isleaf
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_013, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    dfxTree_->ConnectNodes(effectNode_, outputNode_);
    
    auto middleNode = dfxTree_->FindDfxNode(effectNode_.nodeId);
    auto leafNode = dfxTree_->FindDfxNode(outputNode_.nodeId);
    
    EXPECT_FALSE(middleNode->IsLeaf());
    EXPECT_TRUE(leafNode->IsLeaf());
}

/**
 * @tc.name  : Test Update Node Info
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_014
 * @tc.desc  : test update nodeinfo
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_014, TestSize.Level1)
{
    dfxTree_->ConnectNodes(inputNode_, effectNode_);
    
    HpaeDfxNodeInfo updatedEffect {2, 2002, 2048, 10, SAMPLE_RATE_96000, 0, SAMPLE_S24LE, MONO, 
                                  CH_LAYOUT_MONO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                                  "BT", "net123", "BT Speaker", "EnhancedEffect", SOURCE_TYPE_INVALID};
    
    dfxTree_->UpdateNodeInfo(effectNode_.nodeId, updatedEffect);

    auto node = dfxTree_->FindDfxNode(effectNode_.nodeId);
    EXPECT_NE(node, nullptr);
    EXPECT_EQ(node->GetNodeInfo().nodeName, "EnhancedEffect");
    EXPECT_EQ(node->GetNodeInfo().sessionId, 2002);
    EXPECT_EQ(node->GetNodeInfo().frameLen, 2048);
    EXPECT_EQ(node->GetNodeInfo().samplingRate, SAMPLE_RATE_96000);
    EXPECT_EQ(node->GetNodeInfo().format, SAMPLE_S24LE);
    EXPECT_EQ(node->GetNodeInfo().channels, MONO);
    EXPECT_EQ(node->GetNodeInfo().fadeType, NONE_FADE);
    EXPECT_EQ(node->GetNodeInfo().streamType, STREAM_MUSIC);
    EXPECT_EQ(node->GetNodeInfo().sceneType, HPAE_SCENE_DEFAULT);
    EXPECT_EQ(node->GetNodeInfo().deviceClass, "BT");
    EXPECT_EQ(node->GetNodeInfo().sourceType, SOURCE_TYPE_INVALID);
    
    EXPECT_EQ(node->GetParentCount(), 1);
    EXPECT_TRUE(node->GetParentIds().count(inputNode_.nodeId) > 0);
}

/**
 * @tc.name  : Test Update Non-existent Node
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_015
 * @tc.desc  : test update nodeinfo which not exit
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_015, TestSize.Level1)
{
    HpaeDfxNodeInfo nonExistentInfo {9999, 9999, 1024, 0, SAMPLE_RATE_48000, 0, SAMPLE_F32LE, STEREO, 
                                    CH_LAYOUT_STEREO, NONE_FADE, STREAM_MUSIC, HPAE_SCENE_DEFAULT,
                                    "", "", "", "NonExistent", SOURCE_TYPE_INVALID};
    
    dfxTree_->UpdateNodeInfo(9999, nonExistentInfo);
    
    auto node = dfxTree_->FindDfxNode(9999);
    EXPECT_EQ(node, nullptr);
}

/**
 * @tc.name  : Test Get Roots From Empty Tree
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_016
 * @tc.desc  : test get root from empty tree
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_016, TestSize.Level1)
{
    auto roots = dfxTree_->GetRoots();
    EXPECT_TRUE(roots.empty());
}

/**
 * @tc.name  : Test Get Roots From Complex Graph
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_017
 * @tc.desc  : test getroots
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_017, TestSize.Level1)
{
    BuildComplexGraph();
    auto roots = dfxTree_->GetRoots();
    
    EXPECT_EQ(roots.size(), 2);
    EXPECT_TRUE(std::find(roots.begin(), roots.end(), inputNode_.nodeId) != roots.end());
    EXPECT_TRUE(std::find(roots.begin(), roots.end(), convertNode_.nodeId) != roots.end());
}

/**
 * @tc.name  : Test Remove Subtree
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_018
 * @tc.desc  : delete subtree
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_018, TestSize.Level1)
{
    BuildComplexGraph();
    
    auto effect = dfxTree_->FindDfxNode(effectNode_.nodeId);
    ASSERT_NE(effect, nullptr);
    
    dfxTree_->RemoveSubTree(effectNode_.nodeId);

    EXPECT_EQ(dfxTree_->FindDfxNode(effectNode_.nodeId), nullptr);
    EXPECT_EQ(dfxTree_->FindDfxNode(outputNode_.nodeId), nullptr);
    
    EXPECT_NE(dfxTree_->FindDfxNode(inputNode_.nodeId), nullptr);
    EXPECT_NE(dfxTree_->FindDfxNode(mixerNode_.nodeId), nullptr);
}

/**
 * @tc.name  : Test Remove Non-existent Subtree
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_019
 * @tc.desc  : delete node not exit
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_019, TestSize.Level1)
{
    dfxTree_->RemoveSubTree(9999);
    SUCCEED();
}

/**
 * @tc.name  : Test Empty Tree Operations
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_020
 * @tc.desc  : test empty tree
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_020, TestSize.Level1)
{
    auto roots = dfxTree_->GetRoots();
    EXPECT_TRUE(roots.empty());
    
    auto node = dfxTree_->FindDfxNode(1);
    EXPECT_EQ(node == nullptr, true);
    
    std::string output;
    dfxTree_->PrintTree(output);
    EXPECT_TRUE(output.find("Graph is empty") != std::string::npos);
}

/**
 * @tc.name  : Test Complex Graph Structure
 * @tc.type  : FUNC
 * @tc.number: HpaeDfxMapTree_021
 * @tc.desc  : test complex tree
 */
HWTEST_F(HpaeDfxMapTreeTest, HpaeDfxMapTree_021, TestSize.Level1)
{
    BuildComplexGraph();
    
    auto input = dfxTree_->FindDfxNode(inputNode_.nodeId);
    auto effect = dfxTree_->FindDfxNode(effectNode_.nodeId);
    auto output = dfxTree_->FindDfxNode(outputNode_.nodeId);
    auto mixer = dfxTree_->FindDfxNode(mixerNode_.nodeId);
    auto convert = dfxTree_->FindDfxNode(convertNode_.nodeId);
    
    EXPECT_NE(input, nullptr);
    EXPECT_NE(effect, nullptr);
    EXPECT_NE(output, nullptr);
    EXPECT_NE(mixer, nullptr);
    EXPECT_NE(convert, nullptr);
    
    EXPECT_EQ(input->GetChildrenCount(), 2);
    EXPECT_EQ(effect->GetChildrenCount(), 1);
    EXPECT_EQ(output->GetParentCount(), 2);
    EXPECT_EQ(mixer->GetChildrenCount(), 1);
    EXPECT_EQ(convert->GetChildrenCount(), 1);

    std::string outStr;
    dfxTree_->PrintTree(outStr);
    EXPECT_FALSE(outStr.empty());
    EXPECT_TRUE(outStr.find("Input") != std::string::npos);
    EXPECT_TRUE(outStr.find("Effect") != std::string::npos);
    EXPECT_TRUE(outStr.find("Output") != std::string::npos);
    EXPECT_TRUE(outStr.find("Mixer") != std::string::npos);
    EXPECT_TRUE(outStr.find("Convert") != std::string::npos);
    EXPECT_TRUE(outStr.find("Node6") != std::string::npos);
    EXPECT_TRUE(outStr.find("Node7") != std::string::npos);
}
} // HPAE
} // AudioStandard
} // OHOS