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
#include "mixer_utils.h"

using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {
namespace HPAE {


class AudioMixingTableTest : public testing::Test {
protected:
    void SetUp() override
    {
        errno_t err = memset_s(coeffTable, sizeof(coeffTable), 0, sizeof(coeffTable));
        ASSERT_EQ(err, 0); // ensure memset_s succ
    }

    void TearDown() override {}

    float coeffTable[MAX_CHANNELS][MAX_CHANNELS];
};

/**
 * @tc.name: SetUpGeneralMixingTable_InputChannelsExceedMax_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_001
 * @tc.desc: Test input channels exceed maximum limit
 */
HWTEST_F(AudioMixingTableTest, InputChannelsExceedMax_ReturnsError, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, MAX_CHANNELS + 1};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};
    
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);
    
    EXPECT_EQ(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_OutputChannelsExceedMax_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_002
 * @tc.desc: Test output channels exceed maximum limit
 */
HWTEST_F(AudioMixingTableTest, OutputChannelsExceedMax_ReturnsError, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, MAX_CHANNELS + 1};
    
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);
    
    EXPECT_EQ(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_InvalidInputChannelInfo_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_003
 * @tc.desc: Test invalid input channel info with layout mismatch
 */
HWTEST_F(AudioMixingTableTest, InvalidInputChannelInfo_LayoutMismatch_ReturnsError, TestSize.Level1)
{
    // when input channelLayout does not match channel count, set channelLayout to default according to channel count,
    // SetUpGeneralMixingTable can still work properly
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 1}; // stereo layout but only 1 channel
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};
    
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);
    
    EXPECT_EQ(result, MIX_ERR_SUCCESS);
}

/**
 * @tc.name: SetUpGeneralMixingTable_InvalidOutputChannelInfo_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_004
 * @tc.desc: Test invalid output channel info with layout mismatch
 */
HWTEST_F(AudioMixingTableTest, InvalidOutputChannelInfo_LayoutMismatch_ReturnsError, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 1}; // stereo layout but only 1 channel

    // when output channelLayout does not match channel count, set channelLayout to default according to channel count,
    // SetUpGeneralMixingTable can still work properly
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);
    
    EXPECT_EQ(result, MIX_ERR_SUCCESS);
}

/**
 * @tc.name: SetUpGeneralMixingTable_UnknownInputLayout_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_005
 * @tc.desc: Test unknown input layout with valid channel count
 */
HWTEST_F(AudioMixingTableTest, UnknownInputLayout_ValidChannels_SetsDefault, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_UNKNOWN, 2}; // unknown layout but valid channel count
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    // This test assumes IsValidChLayout will set default stereo layout for 2 channels
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    // Since input layout will be set to valid layout, should continue processing instead of returning error
    EXPECT_NE(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_HOAOutput_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_006
 * @tc.desc: Test HOA output is not supported
 */
HWTEST_F(AudioMixingTableTest, HOAOutput_ReturnsError, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_HOA_ORDER1_ACN_N3D, 4}; // HOA output

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_HOAInput_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_007
 * @tc.desc: Test HOA input uses first channel for all outputs
 */
HWTEST_F(AudioMixingTableTest, HOAInput_UsesFirstChannelForAllOutputs, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_HOA_ORDER1_ACN_N3D, 4}; // HOA input
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_SUCCESS);
    // Verify all output channels use the first input channel
    for (uint32_t i = 0; i < outInfo.numChannels; i++) {
        EXPECT_FLOAT_EQ(coeffTable[i][0], COEF_0DB_F);
        // Other input channels should be 0
        for (uint32_t j = 1; j < inInfo.numChannels; j++) {
            EXPECT_FLOAT_EQ(coeffTable[i][j], 0.0f);
        }
    }
}

/**
 * @tc.name: SetUpGeneralMixingTable_MonoOutput_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_008
 * @tc.desc: Test mono output mixes all inputs to mono
 */
HWTEST_F(AudioMixingTableTest, MonoOutput_AllInputsToMono, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_MONO, 1};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_SUCCESS);
    // Verify all input channels are mixed to Mono output
    for (uint32_t i = 0; i < inInfo.numChannels; i++) {
        EXPECT_FLOAT_EQ(coeffTable[0][i], COEF_0DB_F);
    }
}

/**
 * @tc.name: SetUpGeneralMixingTable_MonoInput_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_009
 * @tc.desc: Test mono input is copied to all outputs
 */
HWTEST_F(AudioMixingTableTest, MonoInput_CopyToAllOutputs, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_MONO, 1};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_SUCCESS);
    // Verify Mono input is copied to all output channels
    for (uint32_t i = 0; i < outInfo.numChannels; i++) {
        EXPECT_FLOAT_EQ(coeffTable[0][i], COEF_0DB_F);
    }
}

/**
 * @tc.name: SetUpGeneralMixingTable_MonoToMono_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_010
 * @tc.desc: Test mono to mono conversion (mono input bypasses stereo check)
 */
HWTEST_F(AudioMixingTableTest, MonoToMono_CopyInputToOutput, TestSize.Level1)
{
    // Mono input bypasses stereo check, should copy input to output
    AudioChannelInfo inInfo = {CH_LAYOUT_MONO, 1};
    AudioChannelInfo outInfo = {CH_LAYOUT_MONO, 1};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_SUCCESS);
    EXPECT_FLOAT_EQ(coeffTable[0][0], COEF_0DB_F);
}

/**
 * @tc.name: SetUpGeneralMixingTable_InputMissingStereo_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_011
 * @tc.desc: Test input missing FRONT_LEFT|FRONT_RIGHT returns error
 */
HWTEST_F(AudioMixingTableTest, InputMissingStereo_ReturnsError, TestSize.Level1)
{
    // Input has FRONT_CENTER only (not stereo), output is STEREO
    // Non-mono input must have FRONT_LEFT|FRONT_RIGHT (CH_LAYOUT_STEREO)
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(FRONT_CENTER), 1};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_OutputMissingStereo_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_012
 * @tc.desc: Test output missing FRONT_LEFT|FRONT_RIGHT returns error
 */
HWTEST_F(AudioMixingTableTest, OutputMissingStereo_ReturnsError, TestSize.Level1)
{
    // Input is STEREO, output has FRONT_CENTER only (not stereo)
    // Non-mono output must have FRONT_LEFT|FRONT_RIGHT (CH_LAYOUT_STEREO)
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(FRONT_CENTER), 1};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_BothMissingStereo_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_013
 * @tc.desc: Test both input and output missing stereo returns error
 */
HWTEST_F(AudioMixingTableTest, BothMissingStereo_ReturnsError, TestSize.Level1)
{
    // Both input and output have FRONT_CENTER only (neither has stereo)
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(FRONT_CENTER), 1};
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(FRONT_CENTER), 1};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_EQ(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_StereoToStereo_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_011
 * @tc.desc: Test stereo to stereo conversion calls inner function
 */
HWTEST_F(AudioMixingTableTest, StereoToStereo_CallsInnerFunction, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, true);

    // Should call inner function and return success
    EXPECT_EQ(result, MIX_ERR_SUCCESS);
}

/**
 * @tc.name: SetUpGeneralMixingTable_ComplexLayout_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_012
 * @tc.desc: Test complex layout conversion calls inner function
 */
HWTEST_F(AudioMixingTableTest, ComplexLayout_CallsInnerFunction, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_5POINT1, 6};
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1, 8};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, true);

    // Should call inner function
    EXPECT_EQ(result, MIX_ERR_SUCCESS);
}

// Tests for helper functions
class AudioMixingUtilsTest : public testing::Test {
};

/**
 * @tc.name: SetDefaultChannelLayout_ValidInput_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_001
 * @tc.desc: Test setting default channel layout with valid input
 */
HWTEST_F(AudioMixingUtilsTest, SetDefaultChannelLayout_ValidInput, TestSize.Level1)
{
    AudioChannelLayout layout = CH_LAYOUT_UNKNOWN;
    bool result = SetDefaultChannelLayout(STEREO, layout);
    
    EXPECT_TRUE(result);
    EXPECT_NE(layout, CH_LAYOUT_UNKNOWN);
}

/**
 * @tc.name: SetDefaultChannelLayout_InvalidInput_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_002
 * @tc.desc: Test setting default channel layout with invalid input
 */
HWTEST_F(AudioMixingUtilsTest, SetDefaultChannelLayout_InvalidInput, TestSize.Level1)
{
    AudioChannelLayout layout = CH_LAYOUT_UNKNOWN;
    bool result = SetDefaultChannelLayout(static_cast<AudioChannel>(MAX_CHANNELS + 1), layout);
    
    EXPECT_FALSE(result);
}

/**
 * @tc.name: IsValidChLayout_ValidLayout_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_003
 * @tc.desc: Test valid channel layout validation
 */
HWTEST_F(AudioMixingUtilsTest, IsValidChLayout_ValidLayout, TestSize.Level1)
{
    AudioChannelLayout layout = CH_LAYOUT_STEREO;
    bool result = IsValidChLayout(layout, 2);

    EXPECT_TRUE(result);
    EXPECT_EQ(layout, CH_LAYOUT_STEREO); // layout should not change
}

/**
 * @tc.name: IsValidChLayout_UnknownLayout_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_004
 * @tc.desc: Test unknown channel layout sets default layout
 */
HWTEST_F(AudioMixingUtilsTest, IsValidChLayout_UnknownLayout_SetsDefault, TestSize.Level1)
{
    AudioChannelLayout layout = CH_LAYOUT_UNKNOWN;
    bool result = IsValidChLayout(layout, 2);

    EXPECT_TRUE(result);
    EXPECT_NE(layout, CH_LAYOUT_UNKNOWN); // should have set default layout
}

/**
 * @tc.name: IsValidChLayout_LayoutMismatch_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_005
 * @tc.desc: Test channel layout mismatch sets default layout
 */
HWTEST_F(AudioMixingUtilsTest, IsValidChLayout_LayoutMismatch_SetsDefault, TestSize.Level1)
{
    AudioChannelLayout layout = CH_LAYOUT_STEREO; // 2-channel layout
    bool result = IsValidChLayout(layout, 1); // but claiming only 1 channel

    EXPECT_TRUE(result);
    // Should set to default 1-channel layout
    EXPECT_EQ(layout, CH_LAYOUT_MONO);
}

/**
 * @tc.name: CheckIsHOA_HOALayout_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_006
 * @tc.desc: Test HOA layout detection returns true for HOA layouts
 */
HWTEST_F(AudioMixingUtilsTest, CheckIsHOA_HOALayout_ReturnsTrue, TestSize.Level1)
{
    // Test various HOA layouts
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER1_ACN_N3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER2_ACN_SN3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER3_FUMA));
}

/**
 * @tc.name: CheckIsHOA_NonHOALayout_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_007
 * @tc.desc: Test HOA layout detection returns false for non-HOA layouts
 */
HWTEST_F(AudioMixingUtilsTest, CheckIsHOA_NonHOALayout_ReturnsFalse, TestSize.Level1)
{
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_STEREO));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_MONO));
}

/**
 * @tc.name: CheckIsHOA_NonHOALayout_002
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_007
 * @tc.desc: Test HOA layout detection returns false for non-HOA layouts
 */
HWTEST_F(AudioMixingUtilsTest, CheckIsHOA_NonHOALayout_ReturnsFalse2, TestSize.Level1)
{
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_5POINT1));
}

/**
 * @tc.name: SetUpGeneralMixingTable_MaxChannelsInput_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_013
 * @tc.desc: Test maximum channels input works correctly
 */
HWTEST_F(AudioMixingTableTest, MaxChannelsInput_WorksCorrectly, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_7POINT1POINT4, MAX_CHANNELS}; // 16 channels
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_NE(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_MaxChannelsOutput_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_014
 * @tc.desc: Test maximum channels output works correctly
 */
HWTEST_F(AudioMixingTableTest, MaxChannelsOutput_WorksCorrectly, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1POINT4, MAX_CHANNELS}; // 16 channels

    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);

    EXPECT_NE(result, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name: SetUpGeneralMixingTable_WithLfeMix_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_015
 * @tc.desc: Test stereo to 5.1 conversion with LFE mixing
 */
HWTEST_F(AudioMixingTableTest, WithLfeMix_StereoTo51_CallsInnerFunction, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_5POINT1, 6};
    
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, true);
    
    EXPECT_EQ(result, MIX_ERR_SUCCESS);
}

/**
 * @tc.name: SetUpGeneralMixingTable_WithoutLfeMix_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_016
 * @tc.desc: Test stereo to 5.1 conversion without LFE mixing
 */
HWTEST_F(AudioMixingTableTest, WithoutLfeMix_StereoTo51_CallsInnerFunction, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_5POINT1, 6};
    
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);
    
    EXPECT_EQ(result, MIX_ERR_SUCCESS);
}

/**
 * @tc.name: SetUpGeneralMixingTable_SurroundToStereo_001
 * @tc.type: FUNC
 * @tc.number: SetUpGeneralMixingTable_017
 * @tc.desc: Test surround to stereo conversion calls inner function
 */
HWTEST_F(AudioMixingTableTest, SurroundToStereo_CallsInnerFunction, TestSize.Level1)
{
    AudioChannelInfo inInfo = {CH_LAYOUT_SURROUND, 3}; // 左、右、中置
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};
    
    int32_t result = SetUpGeneralMixingTable(coeffTable, inInfo, outInfo, false);
    
    EXPECT_EQ(result, MIX_ERR_SUCCESS);
}

/**
 * @tc.name: BitCounts_Calculation_001
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_008
 * @tc.desc: Test bit counts calculation for MONO channel layout
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_CalculatesCorrectChannelCount_Mono, TestSize.Level1)
{
    EXPECT_EQ(BitCounts(CH_LAYOUT_MONO), 1);
}

/**
 * @tc.name: BitCounts_Calculation_002
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_008
 * @tc.desc: Test bit counts calculation for STEREO channel layout
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_CalculatesCorrectChannelCount_Stereo, TestSize.Level1)
{
    EXPECT_EQ(BitCounts(CH_LAYOUT_STEREO), 2);
}

/**
 * @tc.name: BitCounts_Calculation_003
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_008
 * @tc.desc: Test bit counts calculation for 5_1 channel layout
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_CalculatesCorrectChannelCount_5_1, TestSize.Level1)
{
    EXPECT_EQ(BitCounts(CH_LAYOUT_5POINT1), 6);
}

/**
 * @tc.name: BitCounts_Calculation_004
 * @tc.type: FUNC
 * @tc.number: AudioMixingUtils_008
 * @tc.desc: Test bit counts calculation for 7_1 channel layout
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_CalculatesCorrectChannelCount_7_1, TestSize.Level1)
{
    EXPECT_EQ(BitCounts(CH_LAYOUT_7POINT1), 8);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixBottom_Fallback_002
 * @tc.desc  : Test mapping from Bottom Front Left (BFL) to Front Left (FL)
 * when the output has no bottom layer (Fallback).
 */
HWTEST_F(AudioMixingUtilsTest, SetUpGeneralMixingTable_MixBottom_Fallback_002, TestSize.Level0)
{
    // 修复 1: 增加嵌套括号解决 -Wmissing-braces 错误
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};

    // 修复 2: 使用 static_cast 解决 rvalue 类型不匹配问题
    // Input: FL | FR | BFL (3ch)
    AudioChannelInfo inInfo = {
        static_cast<AudioChannelLayout>(CH_LAYOUT_STEREO | BOTTOM_FRONT_LEFT), 3
    };

    // Output: FL | FR (2ch), no MASK_BOTTOM
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // BFL is input index 2
    // FL is output index 0
    // Expected: BFL signal projects to FL with 0dB (1.0f)
    EXPECT_NEAR(table[0][2], COEF_0DB_F, 0.0001f);
}

/**
 * @tc.name  : MixTopFront_Fallback_To_Mid_002
 * @tc.desc  : Test mapping from Top Front Left (TFL) to Front Left (FL)
 * when the output has no top layer (Fallback).
 */
HWTEST_F(AudioMixingUtilsTest, MixTopFront_Fallback_To_Mid_002, TestSize.Level0)
{
    // 修复 1: 嵌套大括号以满足 -Wmissing-braces 编译要求
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};

    // 修复 2: 使用 static_cast 显式转换位运算结果为 AudioChannelLayout 类型
    // Input: FL + FR + TOP_FRONT_LEFT (3ch)
    AudioChannelInfo inInfo = {
        static_cast<AudioChannelLayout>(CH_LAYOUT_STEREO | TOP_FRONT_LEFT), 3
    };

    // Output: Standard Stereo FL + FR (2ch)
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // TFL is input index 2.
    // FL is output index 0.
    // Expected: Direct projection (0dB)
    EXPECT_NEAR(table[0][2], COEF_0DB_F, 0.0001f);
}

/**
 * @tc.name  : BitCounts_AllZeroBits_001
 * @tc.desc  : Test BitCounts returns 0 for all zero bits
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_AllZeroBits_ReturnsZero, TestSize.Level1)
{
    EXPECT_EQ(BitCounts(0ULL), 0);
}

/**
 * @tc.name  : BitCounts_SingleBit_001
 * @tc.desc  : Test BitCounts returns 1 for single bit
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_SingleBit_ReturnsOne, TestSize.Level1)
{
    EXPECT_EQ(BitCounts(1ULL), 1);
    EXPECT_EQ(BitCounts(1ULL << 40U), 1);
}

/**
 * @tc.name  : BitCounts_AllBitsSet_001
 * @tc.desc  : Test BitCounts for all bits set
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_AllBitsSet_ReturnsCount, TestSize.Level1)
{
    // Test 64 bits all set
    EXPECT_EQ(BitCounts(0xFFFFFFFFFFFFFFFFULL), 64);
}

/**
 * @tc.name  : BitCounts_MultipleBits_001
 * @tc.desc  : Test BitCounts for various bit patterns
 */
HWTEST_F(AudioMixingUtilsTest, BitCounts_MultipleBits_ReturnsCorrectCount, TestSize.Level1)
{
    EXPECT_EQ(BitCounts(0x7ULL), 3);
    EXPECT_EQ(BitCounts(0xFFULL), 8);
    EXPECT_EQ(BitCounts(0xFFFFULL), 16);
    EXPECT_EQ(BitCounts(CH_LAYOUT_5POINT1), 6);
    EXPECT_EQ(BitCounts(CH_LAYOUT_7POINT1), 8);
}

/**
 * @tc.name  : SetDefaultChannelLayout_AllSupportedChannels_001
 * @tc.desc  : Test SetDefaultChannelLayout for all supported channel counts
 */
HWTEST_F(AudioMixingUtilsTest, SetDefaultChannelLayout_AllSupportedChannels_Success, TestSize.Level1)
{
    AudioChannelLayout layout;
    EXPECT_TRUE(SetDefaultChannelLayout(MONO, layout));
    EXPECT_EQ(layout, CH_LAYOUT_MONO);

    EXPECT_TRUE(SetDefaultChannelLayout(STEREO, layout));
    EXPECT_EQ(layout, CH_LAYOUT_STEREO);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_3, layout));
    EXPECT_EQ(layout, CH_LAYOUT_SURROUND);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_4, layout));
    EXPECT_EQ(layout, CH_LAYOUT_3POINT1);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_5, layout));
    EXPECT_EQ(layout, CH_LAYOUT_4POINT1);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_6, layout));
    EXPECT_EQ(layout, CH_LAYOUT_5POINT1);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_7, layout));
    EXPECT_EQ(layout, CH_LAYOUT_6POINT1);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_8, layout));
    EXPECT_EQ(layout, CH_LAYOUT_5POINT1POINT2);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_10, layout));
    EXPECT_EQ(layout, CH_LAYOUT_7POINT1POINT2);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_12, layout));
    EXPECT_EQ(layout, CH_LAYOUT_7POINT1POINT4);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_14, layout));
    EXPECT_EQ(layout, CH_LAYOUT_9POINT1POINT4);

    EXPECT_TRUE(SetDefaultChannelLayout(CHANNEL_16, layout));
    EXPECT_EQ(layout, CH_LAYOUT_9POINT1POINT6);
}

/**
 * @tc.name  : SetDefaultChannelLayout_ZeroChannel_001
 * @tc.desc  : Test SetDefaultChannelLayout returns false for zero channels
 */
HWTEST_F(AudioMixingUtilsTest, SetDefaultChannelLayout_ZeroChannel_ReturnsFalse, TestSize.Level1)
{
    AudioChannelLayout layout = CH_LAYOUT_UNKNOWN;
    bool result = SetDefaultChannelLayout(static_cast<AudioChannel>(0), layout);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : IsValidChLayout_ChannelMismatch_001
 * @tc.desc  : Test IsValidChLayout handles various channel count mismatches
 */
HWTEST_F(AudioMixingUtilsTest, IsValidChLayout_ChannelMismatch_SetsDefault, TestSize.Level1)
{
    AudioChannelLayout layout = CH_LAYOUT_STEREO;
    EXPECT_TRUE(IsValidChLayout(layout, 6));
    EXPECT_EQ(layout, CH_LAYOUT_5POINT1);

    layout = CH_LAYOUT_STEREO;
    EXPECT_TRUE(IsValidChLayout(layout, 8));
    EXPECT_EQ(layout, CH_LAYOUT_7POINT1);
}

/**
 * @tc.name  : CheckIsHOA_AllHOALayouts_001
 * @tc.desc  : Test CheckIsHOA for all HOA layout variants
 */
HWTEST_F(AudioMixingUtilsTest, CheckIsHOA_AllHOALayouts_ReturnsTrue, TestSize.Level1)
{
    // Order 1 HOA
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER1_ACN_N3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER1_ACN_SN3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER1_FUMA));

    // Order 2 HOA
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER2_ACN_N3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER2_ACN_SN3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER2_FUMA));

    // Order 3 HOA
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER3_ACN_N3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER3_ACN_SN3D));
    EXPECT_TRUE(CheckIsHOA(CH_LAYOUT_HOA_ORDER3_FUMA));
}

/**
 * @tc.name  : CheckIsHOA_NonHOACommonLayouts_001
 * @tc.desc  : Test CheckIsHOA returns false for common non-HOA layouts
 */
HWTEST_F(AudioMixingUtilsTest, CheckIsHOA_NonHOACommonLayouts_ReturnsFalse, TestSize.Level1)
{
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_MONO));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_STEREO));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_SURROUND));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_2POINT1));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_3POINT0));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_3POINT1));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_4POINT0));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_QUAD));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_QUAD_SIDE));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_2POINT0POINT2));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_4POINT1));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_5POINT0));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_5POINT0_BACK));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_2POINT1POINT2));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_3POINT0POINT2));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_5POINT1));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_5POINT1_BACK));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_6POINT0));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_HEXAGONAL));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_3POINT1POINT2));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_6POINT0_FRONT));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_6POINT1));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_6POINT1_BACK));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_6POINT1_FRONT));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_7POINT0));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_7POINT0_FRONT));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_7POINT1));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_OCTAGONAL));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_5POINT1POINT2));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_7POINT1_WIDE));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_7POINT1_WIDE_BACK));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_5POINT1POINT4));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_7POINT1POINT2));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_7POINT1POINT4));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_10POINT2));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_9POINT1POINT4));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_9POINT1POINT6));
    EXPECT_FALSE(CheckIsHOA(CH_LAYOUT_HEXADECAGONAL));
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidFront_FrontLeft_001
 * @tc.desc  : Test MixMidFront case FRONT_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixMidFront_FrontLeft_MapsDirectly, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_MONO, 1};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    // FRONT_CENTER is mono, need stereo with FRONT_LEFT
    inInfo = {static_cast<AudioChannelLayout>(FRONT_LEFT), 1};
    outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // FRONT_LEFT input should map to FRONT_LEFT output with 0dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidFront_FrontCenter_ToFrontLeftRight_001
 * @tc.desc  : Test MixMidFront case FRONT_CENTER to FRONT_LEFT and FRONT_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixMidFront_FrontCenter_ToFrontLeftRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: FRONT_CENTER only
    AudioChannelInfo inInfo = {CH_LAYOUT_MONO, 1};
    // Output: STEREO (FRONT_LEFT | FRONT_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // FRONT_CENTER should split equally to FRONT_LEFT and FRONT_RIGHT at -3dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_M3DB_F);
    EXPECT_FLOAT_EQ(table[1][0], COEF_M3DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidFront_FrontLeftOfCenter_ToFrontLeft_001
 * @tc.desc  : Test MixMidFront case FRONT_LEFT_OF_CENTER to FRONT_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixMidFront_FrontLeftOfCenter_ToFrontLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: FRONT_LEFT_OF_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(FRONT_LEFT_OF_CENTER), 1};
    // Output: FRONT_LEFT only (no FRONT_CENTER)
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(FRONT_LEFT), 1};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // FRONT_LEFT_OF_CENTER should map to FRONT_LEFT with 0dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidFront_WideLeft_ToFrontLeft_001
 * @tc.desc  : Test MixMidFront case WIDE_LEFT to FRONT_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixMidFront_WideLeft_ToFrontLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: WIDE_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(WIDE_LEFT), 1};
    // Output: FRONT_LEFT (no WIDE_LEFT in output)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // WIDE_LEFT should map to FRONT_LEFT with 0dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidFront_WideLeft_ToWideLeft_001
 * @tc.desc  : Test MixMidFront case WIDE_LEFT to WIDE_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixMidFront_WideLeft_ToWideLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: WIDE_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(WIDE_LEFT), 1};
    // Output: WIDE_LEFT
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(WIDE_LEFT), 1};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // WIDE_LEFT should map to WIDE_LEFT with 0dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidRear_BackCenter_ToBackLeftRight_001
 * @tc.desc  : Test MixMidRear case BACK_CENTER to BACK_LEFT and BACK_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixMidRear_BackCenter_ToBackLeftRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BACK_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BACK_CENTER), 1};
    // Output: QUAD (includes BACK_LEFT and BACK_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_QUAD, 4};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BACK_CENTER should split equally to BACK_LEFT and BACK_RIGHT at -3dB
    // Positions: 0=FL, 1=FR, 2=BL, 3=BR
    EXPECT_FLOAT_EQ(table[2][0], COEF_M3DB_F);
    EXPECT_FLOAT_EQ(table[3][0], COEF_M3DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidRear_BackCenter_ToSideLeftRight_001
 * @tc.desc  : Test MixMidRear case BACK_CENTER to SIDE_LEFT and SIDE_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixMidRear_BackCenter_ToSideLeftRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BACK_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BACK_CENTER), 1};
    // Output: QUAD_SIDE (includes SIDE_LEFT and SIDE_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_QUAD_SIDE, 4};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BACK_CENTER should split equally to SIDE_LEFT and SIDE_RIGHT at -3dB
    // Positions: 0=FL, 1=FR, 2=SL, 3=SR
    EXPECT_FLOAT_EQ(table[2][0], COEF_M3DB_F);
    EXPECT_FLOAT_EQ(table[3][0], COEF_M3DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidRear_BackLeft_ToSideLeft_001
 * @tc.desc  : Test MixMidRear case BACK_LEFT to SIDE_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixMidRear_BackLeft_ToSideLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BACK_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BACK_LEFT), 1};
    // Output: QUAD_SIDE (includes SIDE_LEFT)
    AudioChannelInfo outInfo = {CH_LAYOUT_QUAD_SIDE, 4};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BACK_LEFT should map to SIDE_LEFT with 0dB
    EXPECT_FLOAT_EQ(table[2][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidRear_SideLeft_ToBackLeft_001
 * @tc.desc  : Test MixMidRear case SIDE_LEFT to BACK_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixMidRear_SideLeft_ToBackLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: SIDE_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(SIDE_LEFT), 1};
    // Output: QUAD (includes BACK_LEFT)
    AudioChannelInfo outInfo = {CH_LAYOUT_QUAD, 4};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // SIDE_LEFT should map to BACK_LEFT with 0dB
    EXPECT_FLOAT_EQ(table[2][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidRear_SideLeft_ToWideLeft_001
 * @tc.desc  : Test MixMidRear case SIDE_LEFT to WIDE_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixMidRear_SideLeft_ToWideLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: SIDE_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(SIDE_LEFT), 1};
    // Output: 7.1 WIDE (includes WIDE_LEFT)
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1_WIDE, 8};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // SIDE_LEFT should map to WIDE_LEFT with 0dB
    // Position 6 is WIDE_LEFT in 7.1 WIDE layout
    EXPECT_FLOAT_EQ(table[6][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopCenter_ToTopFronts_001
 * @tc.desc  : Test MixTopCenter to TOP_FRONT_LEFT and TOP_FRONT_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixTopCenter_ToTopFronts, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_CENTER), 1};
    // Output: 2.0.2 (includes TOP_FRONT_LEFT and TOP_FRONT_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_2POINT0POINT2, 4};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_CENTER should distribute equally to top front channels
    // coeff = 1.0 / sqrt(2) ≈ 0.7071 (COEF_M3DB_F)
    EXPECT_NEAR(table[0][0], COEF_M3DB_F, 0.001f);
    EXPECT_NEAR(table[1][0], COEF_M3DB_F, 0.001f);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopCenter_ToMiddleFronts_001
 * @tc.desc  : Test MixTopCenter to FRONT_LEFT and FRONT_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixTopCenter_ToMiddleFronts, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_CENTER), 1};
    // Output: STEREO (no top channels)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_CENTER should distribute equally to FRONT_LEFT and FRONT_RIGHT
    EXPECT_NEAR(table[0][0], COEF_M3DB_F, 0.001f);
    EXPECT_NEAR(table[1][0], COEF_M3DB_F, 0.001f);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopFront_TopFrontCenter_ToTopFrontLeftRight_001
 * @tc.desc  : Test MixTopFront case TOP_FRONT_CENTER to TOP_FRONT_LEFT and TOP_FRONT_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixTopFront_TopFrontCenter_ToTopFrontLeftRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_FRONT_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_FRONT_CENTER), 1};
    // Output: 5.1.2 (includes TOP_FRONT_LEFT and TOP_FRONT_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_5POINT1POINT2, 8};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_FRONT_CENTER should split equally to TOP_FRONT_LEFT and TOP_FRONT_RIGHT
    EXPECT_FLOAT_EQ(table[6][0], COEF_M3DB_F);  // TOP_FRONT_LEFT
    EXPECT_FLOAT_EQ(table[7][0], COEF_M3DB_F);  // TOP_FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopFront_TopFrontLeft_ToTopFrontCenter_001
 * @tc.desc  : Test MixTopFront case TOP_FRONT_LEFT to TOP_FRONT_CENTER
 */
HWTEST_F(AudioMixingTableTest, MixTopFront_TopFrontLeft_ToTopFrontCenter, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_FRONT_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_FRONT_LEFT), 1};
    // Output: 3.0.2 (includes TOP_FRONT_CENTER)
    AudioChannelInfo outInfo = {CH_LAYOUT_3POINT0POINT2, 5};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_FRONT_LEFT should map to TOP_FRONT_CENTER with 0dB
    EXPECT_FLOAT_EQ(table[3][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopRear_TopBackCenter_ToTopBackLeftRight_001
 * @tc.desc  : Test MixTopRear case TOP_BACK_CENTER to TOP_BACK_LEFT and TOP_BACK_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixTopRear_TopBackCenter_ToTopBackLeftRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_BACK_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_BACK_CENTER), 1};
    // Output: 5.1.4 (includes TOP_BACK_LEFT and TOP_BACK_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_5POINT1POINT4, 10};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_BACK_CENTER should split equally to TOP_BACK_LEFT and TOP_BACK_RIGHT
    EXPECT_FLOAT_EQ(table[6][0], COEF_M3DB_F);  // TOP_BACK_LEFT
    EXPECT_FLOAT_EQ(table[9][0], COEF_M3DB_F);  // TOP_BACK_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopRear_TopBackCenter_ToTopSideLeftRight_001
 * @tc.desc  : Test MixTopRear case TOP_BACK_CENTER to TOP_SIDE_LEFT and TOP_SIDE_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixTopRear_TopBackCenter_ToTopSideLeftRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_BACK_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_BACK_CENTER), 1};
    // Output: 5.1.2 (includes TOP_SIDE_LEFT and TOP_SIDE_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_5POINT1POINT2, 8};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_BACK_CENTER should split equally to TOP_SIDE_LEFT and TOP_SIDE_RIGHT
    EXPECT_FLOAT_EQ(table[6][0], COEF_M3DB_F);  // TOP_SIDE_LEFT
    EXPECT_FLOAT_EQ(table[7][0], COEF_M3DB_F);  // TOP_SIDE_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopRear_TopBackLeft_ToTopSideLeft_001
 * @tc.desc  : Test MixTopRear case TOP_BACK_LEFT to TOP_SIDE_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixTopRear_TopBackLeft_ToTopSideLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_BACK_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_BACK_LEFT), 1};
    // Output: 5.1.2 (includes TOP_SIDE_LEFT)
    AudioChannelInfo outInfo = {CH_LAYOUT_5POINT1POINT2, 8};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_BACK_LEFT should map to TOP_SIDE_LEFT with 0dB
    EXPECT_FLOAT_EQ(table[6][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopRear_TopBackLeft_ToTopBackCenter_001
 * @tc.desc  : Test MixTopRear case TOP_BACK_LEFT to TOP_BACK_CENTER
 */
HWTEST_F(AudioMixingTableTest, MixTopRear_TopBackLeft_ToTopBackCenter, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_BACK_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_BACK_LEFT), 1};
    // Output: layout with TOP_BACK_CENTER only
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(TOP_BACK_CENTER), 1};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_BACK_LEFT should map to TOP_BACK_CENTER with 0dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopRear_TopBackLeft_ToBackLeft_001
 * @tc.desc  : Test MixTopRear case TOP_BACK_LEFT to BACK_LEFT
 */
HWTEST_F(AudioMixingTableTest, MixTopRear_TopBackLeft_ToBackLeft, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_BACK_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_BACK_LEFT), 1};
    // Output: QUAD (includes BACK_LEFT, no top channels)
    AudioChannelInfo outInfo = {CH_LAYOUT_QUAD, 4};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // TOP_BACK_LEFT should map to BACK_LEFT with 0dB
    EXPECT_FLOAT_EQ(table[2][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixBottom_BottomFrontCenter_ToBottomFrontLeftRight_001
 * @tc.desc  : Test MixBottom case BOTTOM_FRONT_CENTER to BOTTOM_FRONT_LEFT and BOTTOM_FRONT_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixBottom_BottomFrontCenter_ToBottomFrontLeftRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BOTTOM_FRONT_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BOTTOM_FRONT_CENTER), 1};
    // Output: with BOTTOM_FRONT_LEFT and BOTTOM_FRONT_RIGHT (in 7.1.4)
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1POINT4, 12};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BOTTOM_FRONT_CENTER should split equally to BOTTOM_FRONT_LEFT and BOTTOM_FRONT_RIGHT
    EXPECT_FLOAT_EQ(table[10][0], COEF_M3DB_F);  // BOTTOM_FRONT_LEFT
    EXPECT_FLOAT_EQ(table[11][0], COEF_M3DB_F);  // BOTTOM_FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixBottom_BottomFrontLeft_ToBottomFrontCenter_001
 * @tc.desc  : Test MixBottom case BOTTOM_FRONT_LEFT to BOTTOM_FRONT_CENTER
 */
HWTEST_F(AudioMixingTableTest, MixBottom_BottomFrontLeft_ToBottomFrontCenter, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BOTTOM_FRONT_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BOTTOM_FRONT_LEFT), 1};
    // Output: with BOTTOM_FRONT_CENTER (in 22.2 layout)
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(
        CH_LAYOUT_7POINT1POINT4 | BOTTOM_FRONT_CENTER), 13};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BOTTOM_FRONT_LEFT should map to BOTTOM_FRONT_CENTER with 0dB
    EXPECT_FLOAT_EQ(table[10][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixBottom_BottomFrontCenter_ToFrontCenter_001
 * @tc.desc  : Test MixBottom case BOTTOM_FRONT_CENTER to FRONT_CENTER (fallback)
 */
HWTEST_F(AudioMixingTableTest, MixBottom_BottomFrontCenter_ToFrontCenter, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BOTTOM_FRONT_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BOTTOM_FRONT_CENTER), 1};
    // Output: SURROUND (includes FRONT_CENTER, no bottom channels)
    AudioChannelInfo outInfo = {CH_LAYOUT_SURROUND, 3};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BOTTOM_FRONT_CENTER should map to FRONT_CENTER with 0dB
    EXPECT_FLOAT_EQ(table[2][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixLfe_LowFrequency_ToLowFrequency2_001
 * @tc.desc  : Test MixLfe case LOW_FREQUENCY to LOW_FREQUENCY_2
 */
HWTEST_F(AudioMixingTableTest, MixLfe_LowFrequency_ToLowFrequency2, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: 2.1 (includes LOW_FREQUENCY)
    AudioChannelInfo inInfo = {CH_LAYOUT_2POINT1, 3};
    // Output: with LOW_FREQUENCY_2 (22.2 layout)
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(
        CH_LAYOUT_7POINT1POINT4 | LOW_FREQUENCY_2), 13};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, true);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // LOW_FREQUENCY should map to LOW_FREQUENCY_2 with 0dB
    EXPECT_FLOAT_EQ(table[2][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixLfe_LowFrequency2_ToLowFrequency_001
 * @tc.desc  : Test MixLfe case LOW_FREQUENCY_2 to LOW_FREQUENCY
 */
HWTEST_F(AudioMixingTableTest, MixLfe_LowFrequency2_ToLowFrequency, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: with LOW_FREQUENCY_2
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(
        CH_LAYOUT_STEREO | LOW_FREQUENCY_2), 3};
    // Output: 2.1 (includes LOW_FREQUENCY)
    AudioChannelInfo outInfo = {CH_LAYOUT_2POINT1, 3};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, true);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // LOW_FREQUENCY_2 should map to LOW_FREQUENCY with 0dB
    EXPECT_FLOAT_EQ(table[2][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixLfe_LowFrequency2_ToStereo_001
 * @tc.desc  : Test MixLfe case LOW_FREQUENCY_2 to STEREO
 */
HWTEST_F(AudioMixingTableTest, MixLfe_LowFrequency2_ToStereo, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: STEREO + LOW_FREQUENCY_2
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(
        CH_LAYOUT_STEREO | LOW_FREQUENCY_2), 3};
    // Output: STEREO (no LFE)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, true);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // LOW_FREQUENCY_2 should map to FRONT_RIGHT only with -6dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_ZERO_F);   // FRONT_LEFT
    EXPECT_FLOAT_EQ(table[1][0], COEF_M6DB_F);  // FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixLfe_LowFrequency_ToStereo_001
 * @tc.desc  : Test MixLfe case LOW_FREQUENCY to STEREO
 */
HWTEST_F(AudioMixingTableTest, MixLfe_LowFrequency_ToStereo, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: 2.1 (STEREO + LOW_FREQUENCY)
    AudioChannelInfo inInfo = {CH_LAYOUT_2POINT1, 3};
    // Output: STEREO (no LFE)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, true);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // LOW_FREQUENCY should split equally to FRONT_LEFT and FRONT_RIGHT at -6dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_M6DB_F);  // FRONT_LEFT
    EXPECT_FLOAT_EQ(table[1][0], COEF_M6DB_F);  // FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixLfe_LowFrequency2_ToStereo_WithLFE2In_001
 * @tc.desc  : Test MixLfe case LOW_FREQUENCY to STEREO with LOW_FREQUENCY_2 in input
 */
HWTEST_F(AudioMixingTableTest, MixLfe_LowFrequency_ToStereo_WithLFE2In, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: with both LOW_FREQUENCY and LOW_FREQUENCY_2
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(
        CH_LAYOUT_STEREO | LOW_FREQUENCY | LOW_FREQUENCY_2), 4};
    // Output: STEREO (no LFE)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, true);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // LOW_FREQUENCY should map to FRONT_LEFT only with -6dB when LOW_FREQUENCY_2 exists
    EXPECT_FLOAT_EQ(table[0][0], COEF_M6DB_F);  // FRONT_LEFT
    EXPECT_FLOAT_EQ(table[1][0], COEF_ZERO_F);  // FRONT_RIGHT
    // LOW_FREQUENCY_2 should map to FRONT_RIGHT only with -6dB
    EXPECT_FLOAT_EQ(table[0][1], COEF_ZERO_F);   // FRONT_LEFT
    EXPECT_FLOAT_EQ(table[1][1], COEF_M6DB_F);  // FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_51To71Wide_001
 * @tc.desc  : Test 5.1 to 7.1 WIDE upmix
 */
HWTEST_F(AudioMixingTableTest, Mix_51To71Wide_Upmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_5POINT1, 6};
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1_WIDE, 8};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // FRONT_CENTER should map directly
    EXPECT_FLOAT_EQ(table[2][2], COEF_0DB_F);
    // LFE should map directly
    EXPECT_FLOAT_EQ(table[3][3], COEF_0DB_F);
    // SIDE_LEFT and SIDE_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[4][4], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[5][5], COEF_0DB_F);
    // BACK_LEFT and BACK_RIGHT should be added (no input for these)
    // WIDE_LEFT and WIDE_RIGHT should be added (no input for these)
}

/**
 * @tc.name  : SetUpGeneralMixingTable_71To51_001
 * @tc.desc  : Test 7.1 to 5.1 downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_71To51_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_7POINT1, 8};
    AudioChannelInfo outInfo = {CH_LAYOUT_5POINT1, 6};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // FRONT_CENTER should map directly
    EXPECT_FLOAT_EQ(table[2][2], COEF_0DB_F);
    // LFE should map directly
    EXPECT_FLOAT_EQ(table[3][3], COEF_0DB_F);
    // SIDE_LEFT and SIDE_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[4][4], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[5][5], COEF_0DB_F);
    // BACK_LEFT and BACK_RIGHT should be discarded (no output for these)
}

/**
 * @tc.name  : SetUpGeneralMixingTable_QuadToStereo_001
 * @tc.desc  : Test QUAD to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_QuadToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_QUAD, 4};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // BACK_LEFT and BACK_RIGHT should be discarded (no output for these)
}

/**
 * @tc.name  : SetUpGeneralMixingTable_SurroundToStereo_001
 * @tc.desc  : Test SURROUND to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_SurroundToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_SURROUND, 3};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // FRONT_CENTER should be discarded (no output for this)
}

/**
 * @tc.name  : SetUpGeneralMixingTable_5Point1Point4ToStereo_001
 * @tc.desc  : Test 5.1.4 to STEREO downmix (complex layout)
 */
HWTEST_F(AudioMixingTableTest, Mix_5Point1Point4ToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_5POINT1POINT4, 10};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // FRONT_CENTER, LFE, SIDE_LEFT, SIDE_RIGHT should be discarded
    // TOP_FRONT_LEFT, TOP_FRONT_RIGHT, TOP_BACK_LEFT, TOP_BACK_RIGHT should be discarded
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MinChannels_001
 * @tc.desc  : Test with minimum valid channel count (1)
 */
HWTEST_F(AudioMixingTableTest, MinChannels_WorksCorrectly, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_MONO, 1};
    AudioChannelInfo outInfo = {CH_LAYOUT_MONO, 1};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_ComplexUpmix_001
 * @tc.desc  : Test STEREO to 7.1.4 upmix (complex upmix)
 */
HWTEST_F(AudioMixingTableTest, ComplexUpmix_StereoTo714, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1POINT4, 12};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // All other output channels should have zero input
    for (uint32_t i = 2; i < outInfo.numChannels; i++) {
        for (uint32_t j = 0; j < inInfo.numChannels; j++) {
            EXPECT_FLOAT_EQ(table[i][j], 0.0f);
        }
    }
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixLfeDisabled_001
 * @tc.desc  : Test LFE mixing is disabled when mixLfe=false
 */
HWTEST_F(AudioMixingTableTest, MixLfeDisabled_LFEIgnored, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: 2.1 (STEREO + LOW_FREQUENCY)
    AudioChannelInfo inInfo = {CH_LAYOUT_2POINT1, 3};
    // Output: STEREO (no LFE)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // With mixLfe=false, LOW_FREQUENCY should be ignored (not mixed)
    // Only FRONT_LEFT and FRONT_RIGHT should have values
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // LOW_FREQUENCY (index 2) should not be mixed to outputs
    EXPECT_FLOAT_EQ(table[0][2], 0.0f);
    EXPECT_FLOAT_EQ(table[1][2], 0.0f);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_OctagonalToStereo_001
 * @tc.desc  : Test OCTAGONAL to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_OctagonalToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_OCTAGONAL, 8};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // All other input channels should be discarded
}

/**
 * @tc.name  : SetUpGeneralMixingTable_5Point0ToStereo_001
 * @tc.desc  : Test 5.0 to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_5Point0ToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_5POINT0, 5};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // FRONT_CENTER, SIDE_LEFT, SIDE_RIGHT should be discarded
}

/**
 * @tc.name  : SetUpGeneralMixingTable_7Point0ToStereo_001
 * @tc.desc  : Test 7.0 to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_7Point0ToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_7POINT0, 7};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // All other input channels should be discarded
}

/**
 * @tc.name  : SetUpGeneralMixingTable_3Point1Point2ToStereo_001
 * @tc.desc  : Test 3.1.2 to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_3Point1Point2ToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_3POINT1POINT2, 6};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // FRONT_CENTER, LFE, TOP_FRONT_LEFT, TOP_FRONT_RIGHT should be discarded
}

/**
 * @tc.name  : SetUpGeneralMixingTable_6Point0FrontToStereo_001
 * @tc.desc  : Test 6.0 FRONT to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_6Point0FrontToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_6POINT0_FRONT, 6};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // All other input channels should be discarded
}

/**
 * @tc.name  : SetUpGeneralMixingTable_QuadSideToStereo_001
 * @tc.desc  : Test QUAD_SIDE to STEREO downmix
 */
HWTEST_F(AudioMixingTableTest, Mix_QuadSideToStereo_Downmix, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_QUAD_SIDE, 4};
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // SIDE_LEFT and SIDE_RIGHT should be discarded
}

/**
 * @tc.name  : SetUpGeneralMixingTable_5Point1Point2To7Point1_001
 * @tc.desc  : Test 5.1.2 to 7.1 conversion
 */
HWTEST_F(AudioMixingTableTest, Mix_5Point1Point2To7Point1, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    AudioChannelInfo inInfo = {CH_LAYOUT_5POINT1POINT2, 8};
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1, 8};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    // FRONT_LEFT and FRONT_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[0][0], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[1][1], COEF_0DB_F);
    // FRONT_CENTER should map directly
    EXPECT_FLOAT_EQ(table[2][2], COEF_0DB_F);
    // LFE should map directly
    EXPECT_FLOAT_EQ(table[3][3], COEF_0DB_F);
    // SIDE_LEFT and SIDE_RIGHT should map directly
    EXPECT_FLOAT_EQ(table[4][4], COEF_0DB_F);
    EXPECT_FLOAT_EQ(table[5][5], COEF_0DB_F);
    // BACK_LEFT and BACK_RIGHT should be zero (no input for these)
    // TOP_SIDE_LEFT and TOP_SIDE_RIGHT should be zero (no output for these)
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidFront_FrontRightOfCenter_ToFrontCenterAndFrontRight_001
 * @tc.desc  : Test MixMidFront case FRONT_RIGHT_OF_CENTER to FRONT_CENTER and FRONT_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixMidFront_FrontRightOfCenter_ToFrontCenterAndFrontRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: FRONT_RIGHT_OF_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(FRONT_RIGHT_OF_CENTER), 1};
    // Output: 3.0 (includes FRONT_CENTER and FRONT_RIGHT)
    AudioChannelInfo outInfo = {CH_LAYOUT_SURROUND, 3};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // FRONT_RIGHT_OF_CENTER should split equally to FRONT_CENTER and FRONT_RIGHT at -3dB
    // Positions: 0=FL, 1=FR, 2=FC
    EXPECT_FLOAT_EQ(table[2][0], COEF_M3DB_F);  // FRONT_CENTER
    EXPECT_FLOAT_EQ(table[1][0], COEF_M3DB_F);  // FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidFront_FrontRightOfCenter_ToFrontRight_001
 * @tc.desc  : Test MixMidFront case FRONT_RIGHT_OF_CENTER to FRONT_RIGHT (fallback)
 */
HWTEST_F(AudioMixingTableTest, MixMidFront_FrontRightOfCenter_ToFrontRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: FRONT_RIGHT_OF_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(FRONT_RIGHT_OF_CENTER), 1};
    // Output: STEREO (no FRONT_CENTER)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // FRONT_RIGHT_OF_CENTER should map to FRONT_RIGHT with 0dB
    EXPECT_FLOAT_EQ(table[1][0], COEF_0DB_F);  // FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidRear_BackCenter_ToWideLeftWideRight_001
 * @tc.desc  : Test MixMidRear case BACK_CENTER to WIDE_LEFT and WIDE_RIGHT
 */
HWTEST_F(AudioMixingTableTest, MixMidRear_BackCenter_ToWideLeftWideRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BACK_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BACK_CENTER), 1};
    // Output: 5.0.2 (includes WIDE_LEFT and WIDE_RIGHT)
    AudioChannelInfo outInfo = {AudioChannelLayout::CH_LAYOUT_5POINT0POINT2, 7};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BACK_CENTER should split equally to WIDE_LEFT and WIDE_RIGHT at -3dB
    // Positions: 0=FL, 1=FR, 2=FC, 3=BL, 4=BR, 5=TFL, 6=TFR
    EXPECT_FLOAT_EQ(table[0][0], COEF_M3DB_F);  // WIDE_LEFT
    EXPECT_FLOAT_EQ(table[1][0], COEF_M3DB_F);  // WIDE_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixMidRear_BackCenter_ToFrontLeftFrontRight_001
 * @tc.desc  : Test MixMidRear case BACK_CENTER to FRONT_LEFT and FRONT_RIGHT (fallback)
 */
HWTEST_F(AudioMixingTableTest, MixMidRear_BackCenter_ToFrontLeftFrontRight, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: BACK_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BACK_CENTER), 1};
    // Output: STEREO (no back or side channels)
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // BACK_CENTER should split equally to FRONT_LEFT and FRONT_RIGHT at -3dB
    EXPECT_FLOAT_EQ(table[0][0], COEF_M3DB_F);  // FRONT_LEFT
    EXPECT_FLOAT_EQ(table[1][0], COEF_M3DB_F);  // FRONT_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopCenter_ThreeTopChannels_001
 * @tc.desc  : Test MixTopCenter with 3 top channels (TOP_FRONT_LEFT, TOP_FRONT_RIGHT, TOP_BACK_CENTER)
 */
HWTEST_F(AudioMixingTableTest, MixTopCenter_ThreeTopChannels_CalculatesCorrectCoefficients, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_CENTER), 1};
    // Output: Custom layout with 3 top channels
    const uint32_t OUTPUT_CHANNELS = 6;
    AudioChannelInfo outInfo = {
        static_cast<AudioChannelLayout>(CH_LAYOUT_STEREO | FRONT_CENTER | TOP_FRONT_LEFT | TOP_FRONT_RIGHT | TOP_BACK_CENTER),
        OUTPUT_CHANNELS
    };

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // For 3 top channels, coefficient should be 1/sqrt(3)
    const float EXPECTED_COEFF = 1.0f / sqrt(3.0f);
    // Find output indices for top channels
    for (uint32_t i = 0; i < OUTPUT_CHANNELS; i++) {
        if (table[i][0] != 0.0f) {
            EXPECT_NEAR(table[i][0], EXPECTED_COEFF, 0.001f);
        }
    }
}

/**
 * @tc.name  : SetUpGeneralMixingTable_MixTopCenter_FourTopChannels_001
 * @tc.desc  : Test MixTopCenter with 4 top channels
 */
HWTEST_F(AudioMixingTableTest, MixTopCenter_FourTopChannels_CalculatesCorrectCoefficients, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: TOP_CENTER
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(TOP_CENTER), 1};
    // Output: 7.1.4 (includes 4 top channels: TFL, TFR, TBL, TBR)
    AudioChannelInfo outInfo = {CH_LAYOUT_7POINT1POINT4, 12};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
    // For 4 top channels, coefficient should be 1/sqrt(4) = 0.5
    const float EXPECTED_COEFF = 1.0f / sqrt(4.0f);
    // Check top channels in 7.1.4 layout
    // 7.1.4 channel order: FL, FR, FC, LFE, BL, BR, TFL, TFR, TBL, TBR
    EXPECT_NEAR(table[6][0], EXPECTED_COEFF, 0.001f);  // TOP_FRONT_LEFT
    EXPECT_NEAR(table[7][0], EXPECTED_COEFF, 0.001f);  // TOP_FRONT_RIGHT
    EXPECT_NEAR(table[8][0], EXPECTED_COEFF, 0.001f);  // TOP_BACK_LEFT
    EXPECT_NEAR(table[9][0], EXPECTED_COEFF, 0.001f);  // TOP_BACK_RIGHT
}

/**
 * @tc.name  : SetUpGeneralMixingTable_StereoMissingFrontLeft_001
 * @tc.desc  : Test validation when layout has channels but lacks FRONT_LEFT - should return error
 */
HWTEST_F(AudioMixingTableTest, StereoMissingFrontLeft_ReturnsError, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: Layout with FRONT_RIGHT but no FRONT_LEFT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(FRONT_RIGHT | FRONT_CENTER), 2};
    // Output: STEREO
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    // Should return error because input lacks both FRONT_LEFT and FRONT_RIGHT
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_StereoMissingFrontRight_001
 * @tc.desc  : Test validation when layout has channels but lacks FRONT_RIGHT - should return error
 */
HWTEST_F(AudioMixingTableTest, StereoMissingFrontRight_ReturnsError, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: Layout with FRONT_LEFT but no FRONT_RIGHT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(FRONT_LEFT | FRONT_CENTER), 2};
    // Output: STEREO
    AudioChannelInfo outInfo = {CH_LAYOUT_STEREO, 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    // Should return error because input lacks both FRONT_LEFT and FRONT_RIGHT
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_StereoMissingBothFront_001
 * @tc.desc  : Test validation when layout lacks both FRONT_LEFT and FRONT_RIGHT - should return error
 */
HWTEST_F(AudioMixingTableTest, StereoMissingBothFront_ReturnsError, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: Layout with channels but no FRONT_LEFT or FRONT_RIGHT
    AudioChannelInfo inInfo = {static_cast<AudioChannelLayout>(BACK_LEFT | BACK_RIGHT), 2};
    // Output: QUAD (has stereo)
    AudioChannelInfo outInfo = {CH_LAYOUT_QUAD, 4};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    // Should return error because input lacks both FRONT_LEFT and FRONT_RIGHT
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_OutputStereoMissingFrontLeft_001
 * @tc.desc  : Test validation when output layout lacks FRONT_LEFT - should return error
 */
HWTEST_F(AudioMixingTableTest, OutputStereoMissingFrontLeft_ReturnsError, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: STEREO
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    // Output: Layout with FRONT_RIGHT but no FRONT_LEFT
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(FRONT_RIGHT | FRONT_CENTER), 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    // Should return error because output lacks both FRONT_LEFT and FRONT_RIGHT
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : SetUpGeneralMixingTable_OutputStereoMissingFrontRight_001
 * @tc.desc  : Test validation when output layout lacks FRONT_RIGHT - should return error
 */
HWTEST_F(AudioMixingTableTest, OutputStereoMissingFrontRight_ReturnsError, TestSize.Level1)
{
    float table[MAX_CHANNELS][MAX_CHANNELS] = {{0.0f}};
    // Input: STEREO
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    // Output: Layout with FRONT_LEFT but no FRONT_RIGHT
    AudioChannelInfo outInfo = {static_cast<AudioChannelLayout>(FRONT_LEFT | FRONT_CENTER), 2};

    int32_t ret = SetUpGeneralMixingTable(table, inInfo, outInfo, false);
    // Should return error because output lacks both FRONT_LEFT and FRONT_RIGHT
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

}  // namespace HPAE
}  // namespace AudioStandard
}  // namespace OHOS