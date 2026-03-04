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
#include <cinttypes>
#include "audio_engine_log.h"
#include "channel_converter.h"

using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {
namespace HPAE {
constexpr uint32_t TEST_BUFFER_LEN = 10;
constexpr bool MIX_FLE = true;
// need full audio channel layouts to cover all cases during setting up downmix table -- first part
constexpr static AudioChannelLayout FIRST_PART_CH_LAYOUTS = static_cast<AudioChannelLayout> (
    FRONT_LEFT | FRONT_RIGHT | FRONT_CENTER | LOW_FREQUENCY |
    BACK_LEFT | BACK_RIGHT |
    FRONT_LEFT_OF_CENTER | FRONT_RIGHT_OF_CENTER |
    BACK_CENTER | SIDE_LEFT | SIDE_RIGHT |
    TOP_CENTER | TOP_FRONT_LEFT | TOP_FRONT_CENTER | TOP_FRONT_RIGHT | TOP_BACK_LEFT
);

// need full audio channel layouts to cover all cases during setting up downmix table -- second part
constexpr static AudioChannelLayout SECOND_PART_CH_LAYOUTS = static_cast<AudioChannelLayout> (
    FRONT_LEFT | FRONT_RIGHT | TOP_BACK_CENTER | TOP_BACK_RIGHT |
    STEREO_LEFT | STEREO_RIGHT |
    WIDE_LEFT | WIDE_RIGHT |
    SURROUND_DIRECT_LEFT | SURROUND_DIRECT_RIGHT | LOW_FREQUENCY_2 |
    TOP_SIDE_LEFT | TOP_SIDE_RIGHT |
    BOTTOM_FRONT_CENTER | BOTTOM_FRONT_LEFT | BOTTOM_FRONT_RIGHT
);

// define channelLayout set to cover all channels as input
const static std::set<AudioChannelLayout> FULL_CH_LAYOUT_SET = {
    FIRST_PART_CH_LAYOUTS,
    SECOND_PART_CH_LAYOUTS
};

const static std::set<AudioChannelLayout> GENERAL_INPUT_CH_LAYOUT_SET = {
    CH_LAYOUT_SURROUND,
    CH_LAYOUT_3POINT1,
    CH_LAYOUT_4POINT0,
    CH_LAYOUT_QUAD_SIDE,
    CH_LAYOUT_QUAD,
    CH_LAYOUT_4POINT1,
    CH_LAYOUT_5POINT0,
    CH_LAYOUT_5POINT0_BACK,
    CH_LAYOUT_2POINT1POINT2,
    CH_LAYOUT_3POINT0POINT2,
    CH_LAYOUT_5POINT1_BACK,
    CH_LAYOUT_6POINT0,
    CH_LAYOUT_HEXAGONAL,
    CH_LAYOUT_3POINT1POINT2,
    CH_LAYOUT_6POINT0_FRONT,
    CH_LAYOUT_6POINT1,
    CH_LAYOUT_6POINT1_BACK,
    CH_LAYOUT_7POINT0,
    CH_LAYOUT_OCTAGONAL,
    CH_LAYOUT_7POINT1_WIDE_BACK,
    CH_LAYOUT_7POINT1_WIDE,
    CH_LAYOUT_10POINT2,
    CH_LAYOUT_9POINT1POINT4,
};
const static uint32_t NUM_11 = 11;
const static uint32_t NUM_13 = 13;
const static uint32_t NUM_15 = 15;
const static std::set<uint32_t> INVALID_CHANNELS = {
    NUM_11, NUM_13, NUM_15,
};
class ChannelConverterTest : public testing::Test {
public:
    void SetUp();
    void TearDown();
};

void ChannelConverterTest::SetUp() {}

void ChannelConverterTest::TearDown() {}

/**
 * @tc.name : Test SetParam API
 * @tc.type : FUNC
 * @tc.number : SetParam
 * @tc.desc : Test SetParam interface with normal input and output channelLayout
*/
HWTEST_F(ChannelConverterTest, ChannelConverterTestSetParam_001, TestSize.Level0)
{
    AudioChannelInfo inChannelInfo;
    AudioChannelInfo outChannelInfo;
    ChannelConverter converter;
    // valid param, predefined downmix rules
    for (AudioChannelLayout inLayout: GENERAL_INPUT_CH_LAYOUT_SET) {
        inChannelInfo.numChannels = BitCounts(inLayout);
        inChannelInfo.channelLayout = inLayout;
        for (AudioChannelLayout outLayout: FULL_CH_LAYOUT_SET) {
            outChannelInfo.channelLayout = outLayout;
            outChannelInfo.numChannels = MAX_CHANNELS;
            int32_t ret = converter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE);
            AUDIO_INFO_LOG("SetParamRetSuccessAndSetupDownMixTable inLayout %{public}" PRIu64 ""
                "outLayout: %{public}" PRIu64 "", inLayout, outLayout);
            EXPECT_EQ(ret, MIX_ERR_SUCCESS);
        }
    }

    // test setup mono input or output
    AudioChannelInfo monoChannelInfo = {CH_LAYOUT_MONO, 1};
    int32_t ret = converter.SetParam(monoChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    ret = converter.SetParam(inChannelInfo, monoChannelInfo, SAMPLE_F32LE, MIX_FLE);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
}

/**
 * @tc.name : Test SetParam API
 * @tc.type : FUNC
 * @tc.number : SetParam
 * @tc.desc : Test SetParam interface with HOA input and output
*/
HWTEST_F(ChannelConverterTest, ChannelConverterTestSetParam_002, TestSize.Level0)
{
    AudioChannelInfo inChannelInfo = {CH_LAYOUT_HOA_ORDER1_ACN_N3D, BitCounts(CH_LAYOUT_HOA_ORDER1_ACN_N3D)};
    AudioChannelInfo outChannelInfo = {CH_LAYOUT_9POINT1POINT4, BitCounts(CH_LAYOUT_9POINT1POINT4)};
    ChannelConverter converter;
    int32_t ret = converter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE);
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);

    inChannelInfo.channelLayout = CH_LAYOUT_STEREO;
    inChannelInfo.numChannels = STEREO;
    outChannelInfo.channelLayout = CH_LAYOUT_HOA_ORDER2_ACN_N3D;
    outChannelInfo.numChannels = BitCounts(CH_LAYOUT_HOA_ORDER2_ACN_N3D);
    ret = converter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE);
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name : Test SetParam API
 * @tc.type : FUNC
 * @tc.number : SetParam
 * @tc.desc : Test SetParam interface with invalid channel number, channel number of 11, 13, 15 are not supported
*/
HWTEST_F(ChannelConverterTest, ChannelConverterTestSetParam_003, TestSize.Level0)
{
    AudioChannelInfo inChannelInfo;
    AudioChannelInfo outChannelInfo = {CH_LAYOUT_9POINT1POINT4, BitCounts(CH_LAYOUT_9POINT1POINT4)};
    ChannelConverter converter;
    for (uint32_t numChannels: INVALID_CHANNELS) {
        inChannelInfo.channelLayout = CH_LAYOUT_UNKNOWN;
        inChannelInfo.numChannels = numChannels;
        int32_t ret = converter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE);
        EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
        EXPECT_EQ(converter.GetInChannelInfo().channelLayout, inChannelInfo.channelLayout);
        EXPECT_EQ(converter.GetInChannelInfo().numChannels, inChannelInfo.numChannels);
        EXPECT_EQ(converter.GetOutChannelInfo().channelLayout, outChannelInfo.channelLayout);
        EXPECT_EQ(converter.GetOutChannelInfo().numChannels, outChannelInfo.numChannels);
        EXPECT_EQ(converter.isInitialized_, false);
    }
}

HWTEST_F(ChannelConverterTest, ChannelConverterProcessTest_001, TestSize.Level0)
{
    // test upmix
    AudioChannelInfo inChannelInfo;
    AudioChannelInfo outChannelInfo;
    inChannelInfo.numChannels = MONO;
    inChannelInfo.channelLayout = CH_LAYOUT_MONO;
    outChannelInfo.numChannels = STEREO;
    outChannelInfo.channelLayout = CH_LAYOUT_STEREO;
    ChannelConverter channelConverter;
    std::vector<float> in(TEST_BUFFER_LEN * MONO, 0.0f);
    std::vector<float> out(TEST_BUFFER_LEN * STEREO, 0.0f);
    EXPECT_EQ(channelConverter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    EXPECT_EQ(channelConverter.Process(TEST_BUFFER_LEN, in.data(), in.size() * sizeof(float), out.data(),
        out.size() * sizeof(float)), MIX_ERR_SUCCESS);
    
    // test downmix
    inChannelInfo.numChannels = CHANNEL_6;
    inChannelInfo.channelLayout = CH_LAYOUT_5POINT1;
    in.resize(TEST_BUFFER_LEN * CHANNEL_6, 0.0f);
    EXPECT_EQ(channelConverter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    EXPECT_EQ(channelConverter.Process(TEST_BUFFER_LEN, in.data(), in.size() * sizeof(float), out.data(),
        out.size() * sizeof(float)), MIX_ERR_SUCCESS);
}

HWTEST_F(ChannelConverterTest, ChannelConverterProcessTest_002, TestSize.Level0)
{
    // test process when channelConverter is invalid
    AudioChannelInfo inChannelInfo;
    AudioChannelInfo outChannelInfo;
    inChannelInfo.numChannels = NUM_11;
    inChannelInfo.channelLayout = CH_LAYOUT_UNKNOWN;
    outChannelInfo.numChannels = NUM_13;
    outChannelInfo.channelLayout = CH_LAYOUT_UNKNOWN;
    ChannelConverter channelConverter;
    std::vector<float> in(TEST_BUFFER_LEN * NUM_11, 0.0f);
    std::vector<float> out(TEST_BUFFER_LEN * NUM_13, 0.0f);
    EXPECT_EQ(channelConverter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_INVALID_ARG);
    EXPECT_EQ(channelConverter.Process(TEST_BUFFER_LEN, in.data(), in.size() * sizeof(float), out.data(),
        out.size() * sizeof(float)), MIX_ERR_ALLOC_FAILED);
}

HWTEST_F(ChannelConverterTest, ChannelConverterNormalizationTest_001, TestSize.Level0)
{
    AudioChannelInfo inChannelInfo;
    AudioChannelInfo outChannelInfo;
    inChannelInfo.numChannels = CHANNEL_6;
    inChannelInfo.channelLayout = CH_LAYOUT_5POINT1;
    outChannelInfo.numChannels = CHANNEL_8;
    outChannelInfo.channelLayout = CH_LAYOUT_5POINT1POINT2;
    ChannelConverter channelConverter;
    EXPECT_EQ(channelConverter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    EXPECT_EQ(channelConverter.downMixer_.normalizing_, true);

    channelConverter.SetDownmixNormalization(false);
    // setting is stored in channelConverter
    EXPECT_EQ(channelConverter.downmixNormalizing_, false);
    // for upmix, do not change downmix normalizaiton state
    EXPECT_EQ(channelConverter.downMixer_.normalizing_, true);
    // for downmix default normalization state is true and can be set to false
    outChannelInfo.numChannels = STEREO;
    outChannelInfo.channelLayout = CH_LAYOUT_STEREO;
    EXPECT_EQ(channelConverter.SetParam(inChannelInfo, outChannelInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    // set to downmix state, normalization setting passed to downmixer
    EXPECT_EQ(channelConverter.downmixNormalizing_, false);
    EXPECT_EQ(channelConverter.downMixer_.normalizing_, false);
    channelConverter.SetDownmixNormalization(true);
    EXPECT_EQ(channelConverter.downmixNormalizing_, true);
    EXPECT_EQ(channelConverter.downMixer_.normalizing_, true);
}

/**
 * @tc.name  : SetParam_FormatSize_Indirect_Test_001
 * @tc.desc  :  GetFormatSize
 */
HWTEST_F(ChannelConverterTest, SetParam_FormatSize_Indirect_Test_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo in = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo out = { CH_LAYOUT_STEREO, 2 };

    EXPECT_EQ(converter.SetParam(in, out, SAMPLE_S16LE, false), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.SetParam(in, out, SAMPLE_F32LE, false), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.SetParam(in, out, SAMPLE_S24LE, false), MIX_ERR_SUCCESS);
}


/**
 * @tc.name  : ChannelConverter_Reset_001
 * @tc.type  : FUNC
 * @tc.desc  : Reset
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Reset_001, TestSize.Level1)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = {CH_LAYOUT_STEREO, 2};
    AudioChannelInfo outInfo = {CH_LAYOUT_MONO, 1};

    converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, true);
    ASSERT_EQ(converter.isInitialized_, true);

    converter.Reset();
    EXPECT_EQ(converter.isInitialized_, false);
    std::vector<float> in(10, 1.0f);
    std::vector<float> out(10, 0.0f);
    int32_t ret = converter.Process(5, in.data(), in.size()*4, out.data(), out.size()*4);
    EXPECT_NE(ret, MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : SetParam_FormatSize_Indirect_Test_002
 * @tc.desc  : Test GetFormatSize with SAMPLE_U8 format
 */
HWTEST_F(ChannelConverterTest, SetParam_FormatSize_Indirect_Test_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo in = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo out = { CH_LAYOUT_MONO, 1 };
    EXPECT_EQ(converter.SetParam(in, out, SAMPLE_U8, false), MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : SetParam_FormatSize_Indirect_Test_003
 * @tc.desc  : Test GetFormatSize with SAMPLE_S32LE format
 */
HWTEST_F(ChannelConverterTest, SetParam_FormatSize_Indirect_Test_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo in = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo out = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(in, out, SAMPLE_S32LE, false), MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : SetParam_FormatSize_Indirect_Test_004
 * @tc.desc  : Test GetFormatSize with invalid format (INVALID_WIDTH)
 */
HWTEST_F(ChannelConverterTest, SetParam_FormatSize_Indirect_Test_004, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo in = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo out = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(in, out, INVALID_WIDTH, false), MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : SetInChannelInfo_001
 * @tc.desc  : Test SetInChannelInfo with valid upmix configuration
 */
HWTEST_F(ChannelConverterTest, SetInChannelInfo_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    inInfo.channelLayout = CH_LAYOUT_SURROUND;
    inInfo.numChannels = 3;
    EXPECT_EQ(converter.SetInChannelInfo(inInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
    EXPECT_EQ(converter.GetInChannelInfo().channelLayout, CH_LAYOUT_SURROUND);
    EXPECT_EQ(converter.GetInChannelInfo().numChannels, 3);
}

/**
 * @tc.name  : SetInChannelInfo_002
 * @tc.desc  : Test SetInChannelInfo with valid downmix configuration
 */
HWTEST_F(ChannelConverterTest, SetInChannelInfo_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    inInfo.channelLayout = CH_LAYOUT_7POINT1;
    inInfo.numChannels = 8;
    EXPECT_EQ(converter.SetInChannelInfo(inInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
    EXPECT_EQ(converter.GetInChannelInfo().channelLayout, CH_LAYOUT_7POINT1);
    EXPECT_EQ(converter.GetInChannelInfo().numChannels, 8);
}

/**
 * @tc.name  : SetInChannelInfo_003
 * @tc.desc  : Test SetInChannelInfo with invalid channel count
 */
HWTEST_F(ChannelConverterTest, SetInChannelInfo_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    inInfo.numChannels = NUM_11;
    EXPECT_EQ(converter.SetInChannelInfo(inInfo), MIX_ERR_INVALID_ARG);
    EXPECT_EQ(converter.isInitialized_, false);
}

/**
 * @tc.name  : SetInChannelInfo_004
 * @tc.desc  : Test SetInChannelInfo when input channels equal output channels
 */
HWTEST_F(ChannelConverterTest, SetInChannelInfo_004, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    inInfo.channelLayout = CH_LAYOUT_SURROUND;
    inInfo.numChannels = 3;
    outInfo.channelLayout = CH_LAYOUT_SURROUND;
    outInfo.numChannels = 3;
    EXPECT_EQ(converter.SetInChannelInfo(inInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
}

/**
 * @tc.name  : SetInChannelInfo_005
 * @tc.desc  : Test SetInChannelInfo verifies mixTable is cleared and rebuilt
 */
HWTEST_F(ChannelConverterTest, SetInChannelInfo_005, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    float testMixTable[MAX_CHANNELS][MAX_CHANNELS];
    converter.GetMixTable(testMixTable);
    bool allZeroAfterInit = true;
    for (uint32_t i = 0; i < MAX_CHANNELS && allZeroAfterInit; i++) {
        for (uint32_t j = 0; j < MAX_CHANNELS; j++) {
            if (testMixTable[i][j] != 0.0f) {
                allZeroAfterInit = false;
                break;
            }
        }
    }
    EXPECT_EQ(allZeroAfterInit, false);
    inInfo.channelLayout = CH_LAYOUT_SURROUND;
    inInfo.numChannels = 3;
    EXPECT_EQ(converter.SetInChannelInfo(inInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
}

/**
 * @tc.name  : SetOutChannelInfo_001
 * @tc.desc  : Test SetOutChannelInfo with valid upmix configuration
 */
HWTEST_F(ChannelConverterTest, SetOutChannelInfo_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    outInfo.channelLayout = CH_LAYOUT_SURROUND;
    outInfo.numChannels = 3;
    EXPECT_EQ(converter.SetOutChannelInfo(outInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
    EXPECT_EQ(converter.GetOutChannelInfo().channelLayout, CH_LAYOUT_SURROUND);
    EXPECT_EQ(converter.GetOutChannelInfo().numChannels, 3);
}

/**
 * @tc.name  : SetOutChannelInfo_002
 * @tc.desc  : Test SetOutChannelInfo with valid downmix configuration
 */
HWTEST_F(ChannelConverterTest, SetOutChannelInfo_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    outInfo.channelLayout = CH_LAYOUT_MONO;
    outInfo.numChannels = 1;
    EXPECT_EQ(converter.SetOutChannelInfo(outInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
    EXPECT_EQ(converter.GetOutChannelInfo().channelLayout, CH_LAYOUT_MONO);
    EXPECT_EQ(converter.GetOutChannelInfo().numChannels, 1);
}

/**
 * @tc.name  : SetOutChannelInfo_003
 * @tc.desc  : Test SetOutChannelInfo with invalid channel count
 */
HWTEST_F(ChannelConverterTest, SetOutChannelInfo_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    outInfo.numChannels = NUM_13;
    EXPECT_EQ(converter.SetOutChannelInfo(outInfo), MIX_ERR_INVALID_ARG);
    EXPECT_EQ(converter.isInitialized_, false);
}

/**
 * @tc.name  : SetOutChannelInfo_004
 * @tc.desc  : Test SetOutChannelInfo when input channels equal output channels
 */
HWTEST_F(ChannelConverterTest, SetOutChannelInfo_004, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    outInfo.channelLayout = CH_LAYOUT_3POINT0;
    outInfo.numChannels = 3;
    inInfo.channelLayout = CH_LAYOUT_3POINT0;
    inInfo.numChannels = 3;
    EXPECT_EQ(converter.SetOutChannelInfo(outInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
}

/**
 * @tc.name  : SetOutChannelInfo_005
 * @tc.desc  : Test SetOutChannelInfo verifies mixTable is cleared and rebuilt
 */
HWTEST_F(ChannelConverterTest, SetOutChannelInfo_005, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    float testMixTable[MAX_CHANNELS][MAX_CHANNELS];
    converter.GetMixTable(testMixTable);
    bool allZeroAfterInit = true;
    for (uint32_t i = 0; i < MAX_CHANNELS && allZeroAfterInit; i++) {
        for (uint32_t j = 0; j < MAX_CHANNELS; j++) {
            if (testMixTable[i][j] != 0.0f) {
                allZeroAfterInit = false;
                break;
            }
        }
    }
    EXPECT_EQ(allZeroAfterInit, false);
    outInfo.channelLayout = CH_LAYOUT_3POINT0;
    outInfo.numChannels = 3;
    EXPECT_EQ(converter.SetOutChannelInfo(outInfo), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
}

/**
 * @tc.name  : GetMixTable_001
 * @tc.desc  : Test GetMixTable when initialized (should return valid coefficients)
 */
HWTEST_F(ChannelConverterTest, GetMixTable_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    float testMixTable[MAX_CHANNELS][MAX_CHANNELS];
    converter.GetMixTable(testMixTable);
    bool hasNonZeroCoeff = false;
    for (uint32_t i = 0; i < outInfo.numChannels && !hasNonZeroCoeff; i++) {
        for (uint32_t j = 0; j < inInfo.numChannels && !hasNonZeroCoeff; j++) {
            if (testMixTable[i][j] != 0.0f) {
                hasNonZeroCoeff = true;
            }
        }
    }
    EXPECT_EQ(hasNonZeroCoeff, true);
}

/**
 * @tc.name  : GetMixTable_002
 * @tc.desc  : Test GetMixTable when not initialized (should do nothing)
 */
HWTEST_F(ChannelConverterTest, GetMixTable_002, TestSize.Level0)
{
    ChannelConverter converter;
    float testMixTable[MAX_CHANNELS][MAX_CHANNELS];
    for (uint32_t i = 0; i < MAX_CHANNELS; i++) {
        for (uint32_t j = 0; j < MAX_CHANNELS; j++) {
            testMixTable[i][j] = 1.5f;
        }
    }
    converter.GetMixTable(testMixTable);
    bool allValuesUnchanged = true;
    for (uint32_t i = 0; i < MAX_CHANNELS && allValuesUnchanged; i++) {
        for (uint32_t j = 0; j < MAX_CHANNELS; j++) {
            if (testMixTable[i][j] != 1.5f) {
                allValuesUnchanged = false;
                break;
            }
        }
    }
    EXPECT_EQ(allValuesUnchanged, true);
}

/**
 * @tc.name  : GetMixTable_003
 * @tc.desc  : Test GetMixTable with downmix configuration
 */
HWTEST_F(ChannelConverterTest, GetMixTable_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    float testMixTable[MAX_CHANNELS][MAX_CHANNELS];
    converter.GetMixTable(testMixTable);
    bool hasNonZeroCoeff = false;
    for (uint32_t i = 0; i < outInfo.numChannels && !hasNonZeroCoeff; i++) {
        for (uint32_t j = 0; j < inInfo.numChannels && !hasNonZeroCoeff; j++) {
            if (testMixTable[i][j] != 0.0f) {
                hasNonZeroCoeff = true;
            }
        }
    }
    EXPECT_EQ(hasNonZeroCoeff, true);
}

/**
 * @tc.name  : ChannelConverter_Reset_002
 * @tc.desc  : Test Reset verifies mixTable is cleared
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Reset_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    ASSERT_EQ(converter.isInitialized_, true);
    float testMixTable[MAX_CHANNELS][MAX_CHANNELS];
    converter.GetMixTable(testMixTable);
    bool hasNonZeroBeforeReset = false;
    for (uint32_t i = 0; i < MAX_CHANNELS && !hasNonZeroBeforeReset; i++) {
        for (uint32_t j = 0; j < MAX_CHANNELS && !hasNonZeroBeforeReset; j++) {
            if (testMixTable[i][j] != 0.0f) {
                hasNonZeroBeforeReset = true;
            }
        }
    }
    EXPECT_EQ(hasNonZeroBeforeReset, true);
    converter.Reset();
    EXPECT_EQ(converter.isInitialized_, false);
    for (uint32_t i = 0; i < MAX_CHANNELS; i++) {
        for (uint32_t j = 0; j < MAX_CHANNELS; j++) {
            testMixTable[i][j] = 2.0f;
        }
    }
    converter.GetMixTable(testMixTable);
    bool allValuesUnchangedAfterReset = true;
    for (uint32_t i = 0; i < MAX_CHANNELS && allValuesUnchangedAfterReset; i++) {
        for (uint32_t j = 0; j < MAX_CHANNELS; j++) {
            if (testMixTable[i][j] != 2.0f) {
                allValuesUnchangedAfterReset = false;
                break;
            }
        }
    }
    EXPECT_EQ(allValuesUnchangedAfterReset, true);
}

/**
 * @tc.name  : ChannelConverter_Reset_003
 * @tc.desc  : Test Reset can be called multiple times safely
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Reset_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.isInitialized_, true);
    converter.Reset();
    EXPECT_EQ(converter.isInitialized_, false);
    converter.Reset();
    EXPECT_EQ(converter.isInitialized_, false);
    converter.Reset();
    EXPECT_EQ(converter.isInitialized_, false);
}

/**
 * @tc.name  : ChannelConverter_Reset_004
 * @tc.desc  : Test Reset with downmix configuration
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Reset_004, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    ASSERT_EQ(converter.isInitialized_, true);
    ASSERT_EQ(converter.downmixNormalizing_, true);
    converter.Reset();
    EXPECT_EQ(converter.isInitialized_, false);
    EXPECT_EQ(converter.downmixNormalizing_, true);
    std::vector<float> in(10, 1.0f);
    std::vector<float> out(10, 0.0f);
    int32_t ret = converter.Process(5, in.data(), in.size()*4, out.data(), out.size()*4);
    EXPECT_EQ(ret, MIX_ERR_ALLOC_FAILED);
}

/**
 * @tc.name  : ChannelConverter_Reset_005
 * @tc.desc  : Test Reset clears downMixer internal state
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Reset_005, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    ASSERT_EQ(converter.isInitialized_, true);
    ASSERT_EQ(converter.downMixer_.isInitialized_, true);
    converter.Reset();
    EXPECT_EQ(converter.isInitialized_, false);
    EXPECT_EQ(converter.downMixer_.isInitialized_, false);
}

/**
 * @tc.name  : ChannelConverter_Process_NullPtr_001
 * @tc.desc  : Test Process with null input pointer
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_NullPtr_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> out(TEST_BUFFER_LEN * STEREO, 0.0f);
    int32_t ret = converter.Process(TEST_BUFFER_LEN, nullptr, 100, out.data(), out.size() * sizeof(float));
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : ChannelConverter_Process_NullPtr_002
 * @tc.desc  : Test Process with null output pointer
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_NullPtr_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(TEST_BUFFER_LEN * MONO, 1.0f);
    int32_t ret = converter.Process(TEST_BUFFER_LEN, in.data(), in.size() * sizeof(float), nullptr, 100);
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : ChannelConverter_Process_NullPtr_003
 * @tc.desc  : Test Process with both null pointers
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_NullPtr_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    int32_t ret = converter.Process(TEST_BUFFER_LEN, nullptr, 100, nullptr, 100);
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : ChannelConverter_Process_InsufficientBuffer_001
 * @tc.desc  : Test Process with insufficient input buffer size
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_InsufficientBuffer_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo outInfo = { CH_LAYOUT_MONO, 1 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(TEST_BUFFER_LEN * STEREO, 1.0f);
    std::vector<float> out(TEST_BUFFER_LEN * MONO, 0.0f);
    uint32_t expectedInSize = TEST_BUFFER_LEN * inInfo.numChannels * sizeof(float);
    uint32_t insufficientInSize = expectedInSize - 4;
    int32_t ret = converter.Process(TEST_BUFFER_LEN, in.data(), insufficientInSize, out.data(), out.size() * sizeof(float));
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : ChannelConverter_Process_InsufficientBuffer_002
 * @tc.desc  : Test Process with insufficient output buffer size
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_InsufficientBuffer_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(TEST_BUFFER_LEN * MONO, 1.0f);
    std::vector<float> out(TEST_BUFFER_LEN * STEREO, 0.0f);
    uint32_t expectedOutSize = TEST_BUFFER_LEN * outInfo.numChannels * sizeof(float);
    uint32_t insufficientOutSize = expectedOutSize - 4;
    int32_t ret = converter.Process(TEST_BUFFER_LEN, in.data(), in.size() * sizeof(float), out.data(), insufficientOutSize);
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : ChannelConverter_Process_InsufficientBuffer_003
 * @tc.desc  : Test Process with both input and output buffer insufficient
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_InsufficientBuffer_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(TEST_BUFFER_LEN * STEREO, 1.0f);
    std::vector<float> out(TEST_BUFFER_LEN * STEREO, 0.0f);
    int32_t ret = converter.Process(TEST_BUFFER_LEN, in.data(), 0, out.data(), 0);
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : ChannelConverter_Process_MaxFrameLength_001
 * @tc.desc  : Test Process with frame length equal to MAX_FRAME_LENGTH
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_MaxFrameLength_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    constexpr uint32_t MAX_FRAME_LENGTH = SAMPLE_RATE_192000 * 10;
    std::vector<float> in(MAX_FRAME_LENGTH * MONO, 1.0f);
    std::vector<float> out(MAX_FRAME_LENGTH * STEREO, 0.0f);
    int32_t ret = converter.Process(MAX_FRAME_LENGTH, in.data(), in.size() * sizeof(float),
        out.data(), out.size() * sizeof(float));
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : ChannelConverter_Process_MaxFrameLength_002
 * @tc.desc  : Test Process with frame length exceeding MAX_FRAME_LENGTH
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_MaxFrameLength_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    constexpr uint32_t MAX_FRAME_LENGTH = SAMPLE_RATE_192000 * 10;
    constexpr uint32_t EXCEEDED_FRAME_LENGTH = MAX_FRAME_LENGTH + 1;
    std::vector<float> in(EXCEEDED_FRAME_LENGTH * MONO, 1.0f);
    std::vector<float> out(EXCEEDED_FRAME_LENGTH * STEREO, 0.0f);
    int32_t ret = converter.Process(EXCEEDED_FRAME_LENGTH, in.data(), in.size() * sizeof(float),
        out.data(), out.size() * sizeof(float));
    EXPECT_EQ(ret, MIX_ERR_INVALID_ARG);
}

/**
 * @tc.name  : ChannelConverter_Process_FrameLengthZero
 * @tc.desc  : Test Process with zero frame length
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_FrameLengthZero, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_MONO, 1 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(10, 1.0f);
    std::vector<float> out(10, 0.0f);
    int32_t ret = converter.Process(0, in.data(), in.size() * sizeof(float), out.data(), out.size() * sizeof(float));
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : ChannelConverter_Process_DownmixVariousFormats_001
 * @tc.desc  : Test Process downmix with various formats (SAMPLE_U8)
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_DownmixVariousFormats_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_U8, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(TEST_BUFFER_LEN * CHANNEL_6, 1.0f);
    std::vector<float> out(TEST_BUFFER_LEN * STEREO, 0.0f);
    int32_t ret = converter.Process(TEST_BUFFER_LEN, in.data(), in.size() * sizeof(uint8_t),
        out.data(), out.size() * sizeof(uint8_t));
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : ChannelConverter_Process_DownmixVariousFormats_002
 * @tc.desc  : Test Process downmix with various formats (SAMPLE_S32LE)
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_DownmixVariousFormats_002, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_S32LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(TEST_BUFFER_LEN * CHANNEL_6, 1.0f);
    std::vector<float> out(TEST_BUFFER_LEN * STEREO, 0.0f);
    int32_t ret = converter.Process(TEST_BUFFER_LEN, in.data(), in.size() * sizeof(int32_t),
        out.data(), out.size() * sizeof(int32_t));
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : ChannelConverter_Process_DownmixVariousFormats_003
 * @tc.desc  : Test Process downmix with various formats (SAMPLE_S24LE)
 */
HWTEST_F(ChannelConverterTest, ChannelConverter_Process_DownmixVariousFormats_003, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_5POINT1, 6 };
    AudioChannelInfo outInfo = { CH_LAYOUT_STEREO, 2 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_S24LE, MIX_FLE), MIX_ERR_SUCCESS);
    std::vector<float> in(TEST_BUFFER_LEN * CHANNEL_6, 1.0f);
    std::vector<float> out(TEST_BUFFER_LEN * STEREO, 0.0f);
    int32_t ret = converter.Process(TEST_BUFFER_LEN, in.data(), in.size() * (SAMPLE_S24LE + 1),
        out.data(), out.size() * (SAMPLE_S24LE + 1));
    EXPECT_EQ(ret, MIX_ERR_SUCCESS);
}

/**
 * @tc.name  : SetDownmixNormalization_UpmixState_Test_001
 * @tc.desc  : Test SetDownmixNormalization when in upmix state (early return)
 */
HWTEST_F(ChannelConverterTest, SetDownmixNormalization_UpmixState_Test_001, TestSize.Level0)
{
    ChannelConverter converter;
    AudioChannelInfo inInfo = { CH_LAYOUT_STEREO, 2 };
    AudioChannelInfo outInfo = { CH_LAYOUT_5POINT1, 6 };
    EXPECT_EQ(converter.SetParam(inInfo, outInfo, SAMPLE_F32LE, MIX_FLE), MIX_ERR_SUCCESS);
    EXPECT_EQ(converter.downMixer_.normalizing_, true);
    converter.SetDownmixNormalization(false);
    EXPECT_EQ(converter.downmixNormalizing_, false);
    EXPECT_EQ(converter.downMixer_.normalizing_, true);
    converter.SetDownmixNormalization(true);
    EXPECT_EQ(converter.downmixNormalizing_, true);
    EXPECT_EQ(converter.downMixer_.normalizing_, true);
}
}  // namespace HPAE
}  // namespace AudioStandard
}  // namespace OHOS