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
#include <vector>
#include <map>
#include <gtest/gtest.h>
#include "audio_engine_log.h"
#include "audio_proresampler.h"
#include "audio_stream_info.h"
#include "securec.h"

using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {
namespace HPAE {
const static std::vector<uint32_t> TEST_CHANNELS = {MONO, STEREO, CHANNEL_6};

const static std::map<uint32_t, uint32_t> TEST_SAMPLE_RATE_COMBINATION = {
    // {input, output} combination
    {SAMPLE_RATE_24000, SAMPLE_RATE_48000},
    {SAMPLE_RATE_16000, SAMPLE_RATE_48000},
    {SAMPLE_RATE_44100, SAMPLE_RATE_192000},
    {SAMPLE_RATE_48000, SAMPLE_RATE_24000},
    {SAMPLE_RATE_48000, SAMPLE_RATE_16000},
    {SAMPLE_RATE_192000, SAMPLE_RATE_44100},
};

constexpr uint32_t INVALID_QUALITY = -1;
constexpr uint32_t QUALITY_ONE = 1;
constexpr uint32_t FRAME_LEN_20MS = 20;
constexpr uint32_t FRAME_LEN_40MS = 40;
constexpr uint32_t FRAME_LEN_100MS = 100;
constexpr uint32_t MS_PER_SECOND = 1000;
constexpr uint32_t SAMPLE_RATE_48010 = 48010;

constexpr uint32_t MIN_SAMPLE_RATE = 8000;
constexpr uint32_t MAX_SAMPLE_RATE = 384000;

constexpr uint32_t MAX_CHANNEL_NUM = 16;
constexpr uint32_t SAMPLE_RATE_STEP = 10;
constexpr uint32_t INVALID_CHANNELS = 100;
constexpr uint32_t INVALID_CHANNELS2 = 0;

static float MAX_BUFFER[MAX_SAMPLE_RATE * FRAME_LEN_100MS * MAX_CHANNEL_NUM];

constexpr uint32_t SUPPORT_SAMPLE_RATES[15] = {
    MIN_SAMPLE_RATE + SAMPLE_RATE_STEP,
    8000,
    11025,
    12000,
    16000,
    22050,
    24000,
    32000,
    44100,
    48000,
    64000,
    88200,
    96000,
    176400,
    192000
};

constexpr uint32_t SUPPORT_CHANNEL_NUMS[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

constexpr uint32_t SUPPORT_QUALITYS[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

class AudioProResamplerTest : public testing::Test {
public:
    void SetUp();
    void TearDown();
};

void AudioProResamplerTest::SetUp()
{}

void AudioProResamplerTest::TearDown()
{}

HWTEST_F(AudioProResamplerTest, InitTest_001, TestSize.Level0)
{
    // test invalid input
    int32_t err = RESAMPLER_ERR_SUCCESS;
    SingleStagePolyphaseResamplerInit(STEREO, SAMPLE_RATE_24000, SAMPLE_RATE_48000, INVALID_QUALITY, &err);
    EXPECT_EQ(err, RESAMPLER_ERR_INVALID_ARG);

    // inRate and outRate should be different
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_48000, STEREO, QUALITY_ONE);
    EXPECT_EQ(resampler.state_, nullptr);

    // test valid input
    SingleStagePolyphaseResamplerInit(STEREO, SAMPLE_RATE_24000, SAMPLE_RATE_48000, QUALITY_ONE, &err);
    EXPECT_EQ(err, RESAMPLER_ERR_SUCCESS);

    // test 11025 input
    ProResampler resampler1(SAMPLE_RATE_11025, SAMPLE_RATE_48000, STEREO, QUALITY_ONE);

    // test other input
    ProResampler resampler2(SAMPLE_RATE_48000, SAMPLE_RATE_44100, STEREO, QUALITY_ONE);

    // test custom sample rate that is not multiples of 50
    ProResampler resampler3(SAMPLE_RATE_48010, SAMPLE_RATE_44100, STEREO, QUALITY_ONE);
}

HWTEST_F(AudioProResamplerTest, ProcessTest_001, TestSize.Level0)
{
    // test all input/output combination
    for (uint32_t channels : TEST_CHANNELS) {
        for (auto pair : TEST_SAMPLE_RATE_COMBINATION) {
            uint32_t inRate = pair.first;
            uint32_t outRate = pair.second;
            uint32_t inFrameLen = inRate * FRAME_LEN_20MS / MS_PER_SECOND;
            uint32_t outFrameLen = outRate * FRAME_LEN_20MS / MS_PER_SECOND;
            ProResampler resampler(inRate, outRate, channels, QUALITY_ONE);
            std::vector<float> in(inFrameLen * channels);
            std::vector<float> out(outFrameLen * channels);
            int32_t ret = resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
            EXPECT_EQ(ret, EOK);
        }
    }

    // test 11025 spetial case
    ProResampler resampler(SAMPLE_RATE_11025, SAMPLE_RATE_48000, STEREO, QUALITY_ONE);
    uint32_t inFrameLen = SAMPLE_RATE_11025 * FRAME_LEN_40MS / MS_PER_SECOND;
    uint32_t outFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    std::vector<float> in(inFrameLen * STEREO);
    std::vector<float> out(outFrameLen * STEREO);
    // Process first 40ms frame, send first half of data to output
    int32_t ret = resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
    EXPECT_EQ(ret, EOK);
    inFrameLen = 0;
    // no new data in, send stored 20ms
    ret = resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
    EXPECT_EQ(ret, EOK);
    // no data left, send 0s
    ret = resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
    EXPECT_EQ(ret, EOK);
}

HWTEST_F(AudioProResamplerTest, ProcessTest_002, TestSize.Level0)
{
    // test special case customSampleRate that is not multiples of 50
    ProResampler resampler(SAMPLE_RATE_48010, SAMPLE_RATE_48000, STEREO, QUALITY_ONE);
    uint32_t inFrameLen = SAMPLE_RATE_48010 * FRAME_LEN_100MS / MS_PER_SECOND;
    uint32_t outFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    std::vector<float> in(inFrameLen * STEREO);
    std::vector<float> out(outFrameLen * STEREO);
    // Process first 100ms frame, send first 1/5 of data to output
    int32_t ret = resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
    EXPECT_EQ(ret, EOK);
    inFrameLen = 0;
    // no new data in, send stored 20ms
    for (uint8_t i = 0; i < 4; i++) {
        ret = resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
        EXPECT_EQ(ret, EOK);
    }
    // no data left, send 0s
    ret = resampler.Process(in.data(), inFrameLen, out.data(), outFrameLen);
    EXPECT_EQ(ret, EOK);
}
/*
 * @tc.name  : Test UpdateChannels API.
 * @tc.type  : FUNC
 * @tc.number: UpdateChannelsTest_001.
 * @tc.desc  : Test UpdateChannels, from valid channel state to invalid state.
 */
HWTEST_F(AudioProResamplerTest, UpdateChannelTest_001, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(resampler.channels_, STEREO);
    EXPECT_NE(resampler.state_, nullptr);

    resampler.UpdateChannels(INVALID_CHANNELS);
    EXPECT_EQ(resampler.channels_, STEREO);
    EXPECT_NE(resampler.state_, nullptr);
}

/*
 * @tc.name  : Test UpdateChannels API.
 * @tc.type  : FUNC
 * @tc.number: UpdateChannelsTest_002.
 * @tc.desc  : Test UpdateChannels, from invalid channel state to valid state.
 */
HWTEST_F(AudioProResamplerTest, UpdateChannelTest_002, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, INVALID_CHANNELS, QUALITY_ONE);
    EXPECT_EQ(resampler.channels_, 0);
    EXPECT_EQ(resampler.state_, nullptr);

    resampler.UpdateChannels(CHANNEL_6);
    EXPECT_EQ(resampler.channels_, 0);
    EXPECT_EQ(resampler.state_, nullptr);
}

/*
 * @tc.name  : Test UpdateChannels API.
 * @tc.type  : FUNC
 * @tc.number: UpdateChannelsTest_003.
 * @tc.desc  : Test UpdateChannels, from valid to valid or invalid to invalid.
 */
HWTEST_F(AudioProResamplerTest, UpdateChannelTest_003, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(resampler.channels_, STEREO);
    EXPECT_NE(resampler.state_, nullptr);

    resampler.UpdateChannels(CHANNEL_6);
    EXPECT_EQ(resampler.channels_, CHANNEL_6);
    EXPECT_NE(resampler.state_, nullptr);

    ProResampler resampler1(SAMPLE_RATE_48000, SAMPLE_RATE_96000, INVALID_CHANNELS, QUALITY_ONE);
    EXPECT_EQ(resampler1.channels_, 0);
    EXPECT_EQ(resampler1.state_, nullptr);

    resampler1.UpdateChannels(INVALID_CHANNELS2);
    EXPECT_EQ(resampler1.channels_, 0);
    EXPECT_EQ(resampler1.state_, nullptr);
}
/*
 * @tc.name  : Test UpdateRates API.
 * @tc.type  : FUNC
 * @tc.number: UpdateRatesTest001.
 * @tc.desc  : Test UpdateRates, to 11025 input.
 */
HWTEST_F(AudioProResamplerTest, UpdateRates_001, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(resampler.inSampleRate_, SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.outSampleRate_, SAMPLE_RATE_96000);
    EXPECT_EQ(resampler.expectedInFrameLen_, SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND);
    EXPECT_EQ(resampler.expectedOutFrameLen_, SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND);

    resampler.UpdateRates(SAMPLE_RATE_11025, SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.inSampleRate_, SAMPLE_RATE_11025);
    EXPECT_EQ(resampler.outSampleRate_, SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.expectedInFrameLen_, SAMPLE_RATE_11025 * FRAME_LEN_40MS / MS_PER_SECOND);
    EXPECT_EQ(resampler.expectedOutFrameLen_, SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND);
}

/*
 * @tc.name  : Test UpdateRates API.
 * @tc.type  : FUNC
 * @tc.number: UpdateRatesTest_02.
 * @tc.desc  : Test UpdateRates, set inRate is 48010.
 */
HWTEST_F(AudioProResamplerTest, UpdateRatesTest_003, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(resampler.inSampleRate_, SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.outSampleRate_, SAMPLE_RATE_96000);
    EXPECT_EQ(resampler.expectedInFrameLen_, SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND);
    EXPECT_EQ(resampler.expectedOutFrameLen_, SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND);

    resampler.UpdateRates(SAMPLE_RATE_48010, SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.inSampleRate_, SAMPLE_RATE_48010);
    EXPECT_EQ(resampler.outSampleRate_, SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.expectedInFrameLen_, SAMPLE_RATE_48010 * FRAME_LEN_100MS / MS_PER_SECOND);
    EXPECT_EQ(resampler.expectedOutFrameLen_, SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND);
}

/*
 * @tc.name  : Test UpdateRates API.
 * @tc.type  : FUNC
 * @tc.number: UpdateRatesTest_04.
 * @tc.desc  : Test UpdateRates, update resampler from invalid state to valid state.
 */
HWTEST_F(AudioProResamplerTest, UpdateRatesTest_04, TestSize.Level0)
{
    // initialize resampler to invalid state
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_48000, STEREO, QUALITY_ONE);
    EXPECT_EQ(resampler.inSampleRate_, 0);
    EXPECT_EQ(resampler.outSampleRate_, 0);
    EXPECT_EQ(resampler.state_, nullptr);

    resampler.UpdateRates(SAMPLE_RATE_48000, SAMPLE_RATE_96000);
    EXPECT_EQ(resampler.state_, nullptr);
    EXPECT_EQ(resampler.inSampleRate_, 0);
    EXPECT_EQ(resampler.outSampleRate_, 0);
    EXPECT_EQ(resampler.expectedInFrameLen_, 0);
    EXPECT_EQ(resampler.expectedOutFrameLen_, 0);
}

/*
 * @tc.name  : Test ErrCodeToString API.
 * @tc.type  : FUNC
 * @tc.number: ErrCodeToString_01.
 * @tc.desc  : Test ErrCodeToString, set errCode is RESAMPLER_ERR_SUCCESS.
 */
HWTEST_F(AudioProResamplerTest, ErrCodeToString_01, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    std::string ret = resampler.ErrCodeToString(RESAMPLER_ERR_SUCCESS);
    ASSERT_STREQ(ret.c_str(), "RESAMPLER_ERR_SUCCESS");
}

/*
 * @tc.name  : Test ErrCodeToString API.
 * @tc.type  : FUNC
 * @tc.number: ErrCodeToString_02.
 * @tc.desc  : Test ErrCodeToString, set errCode is RESAMPLER_ERR_ALLOC_FAILED.
 */
HWTEST_F(AudioProResamplerTest, ErrCodeToString_02, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    std::string ret = resampler.ErrCodeToString(RESAMPLER_ERR_ALLOC_FAILED);
    ASSERT_STREQ(ret.c_str(), "RESAMPLER_ERR_ALLOC_FAILED");
}

/*
 * @tc.name  : Test ErrCodeToString API.
 * @tc.type  : FUNC
 * @tc.number: ErrCodeToString_03.
 * @tc.desc  : Test ErrCodeToString, set errCode is RESAMPLER_ERR_OVERFLOW.
 */
HWTEST_F(AudioProResamplerTest, ErrCodeToString_03, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    std::string ret = resampler.ErrCodeToString(RESAMPLER_ERR_OVERFLOW);
    ASSERT_STREQ(ret.c_str(), "RESAMPLER_ERR_OVERFLOW");
}

/*
 * @tc.name  : Test ErrCodeToString API.
 * @tc.type  : FUNC
 * @tc.number: ErrCodeToString_04.
 * @tc.desc  : Test ErrCodeToString, set errCode is 7.
 */
HWTEST_F(AudioProResamplerTest, ErrCodeToString_04, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    std::string ret = resampler.ErrCodeToString(7);
    ASSERT_STREQ(ret.c_str(), "Unknown Error Code");
}

/*
 * @tc.name  : Test ErrCodeToString API.
 * @tc.type  : FUNC
 * @tc.number: ErrCodeToString_05.
 * @tc.desc  : Test ErrCodeToString, set errCode is RESAMPLER_ERR_INVALID_ARG.
 */
HWTEST_F(AudioProResamplerTest, ErrCodeToString_05, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    std::string ret = resampler.ErrCodeToString(RESAMPLER_ERR_INVALID_ARG);
    ASSERT_STREQ(ret.c_str(), "RESAMPLER_ERR_INVALID_ARG");
}

HWTEST_F(AudioProResamplerTest, InitSameParam_WillSuccess_While_ProResamplerObjectWithCorrectParam, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, InitCorrectParam_WillSuccess_While_ProResamplerObjectWithWrongParam, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, -1);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, Init_WillSuccess_WhileParamIsCorrect, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret;
    const int rateSize = sizeof(SUPPORT_SAMPLE_RATES) / sizeof(SUPPORT_SAMPLE_RATES[0]);
    const int channelSize = sizeof(SUPPORT_CHANNEL_NUMS) / sizeof(SUPPORT_CHANNEL_NUMS[0]);
    const int qualitySize = sizeof(SUPPORT_QUALITYS) / sizeof(SUPPORT_QUALITYS[0]);
    for (int i = 0; i < rateSize; ++i) {
        for (int i2 = 0; i2 < rateSize; ++i2) {
            for (int j = 0; j < channelSize; ++j) {
                for (int k = 0; k < qualitySize; ++k) {
                    if (i == i2) {
                        continue;
                    }
                    ret = resampler.Init(SUPPORT_SAMPLE_RATES[i],
                        SUPPORT_SAMPLE_RATES[i2],
                        SUPPORT_CHANNEL_NUMS[j],
                        SUPPORT_QUALITYS[k]);
                    if (ret != RESAMPLER_ERR_SUCCESS) {
                        EXPECT_EQ(0, SUPPORT_SAMPLE_RATES[i]);
                        EXPECT_EQ(0, SUPPORT_SAMPLE_RATES[i2]);
                        EXPECT_EQ(0, SUPPORT_CHANNEL_NUMS[j]);
                        EXPECT_EQ(0, SUPPORT_QUALITYS[k]);
                        std::string ret = resampler.ErrCodeToString(7);
                        ASSERT_STREQ(ret.c_str(), "RESAMPLER_ERR_SUCCESS");
                    }
                }
            }
        }
    }
}

HWTEST_F(AudioProResamplerTest, Init_WillFailed_While_InSampleRateIsWrong, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(0, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(192001, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(5, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(-1, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, Init_WillFailed_While_OutSampleRateIsWrong, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, 0, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(SAMPLE_RATE_48000, MAX_SAMPLE_RATE + SAMPLE_RATE_STEP, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_STEP + 1, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_STEP - 1, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(SAMPLE_RATE_48000, -1, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, Init_Failed_While_OutSampleRateEqInSampleRate, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_48000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, Init_WillFailed_While_ChannelNumIsWrong, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_48000, 0, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_48000, 0, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_48000, 17, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, Init_WillFailed_While_QualityIsWrong, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_48000, STEREO, 11);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, UpdateRates_WillSuccess, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret;
    const int rateSize = sizeof(SUPPORT_SAMPLE_RATES) / sizeof(SUPPORT_SAMPLE_RATES[0]);
    for (int i = 0; i < rateSize; ++i) {
        for (int j = 0; j < rateSize; ++j) {
            ret = resampler.UpdateRates(SUPPORT_SAMPLE_RATES[i], SUPPORT_SAMPLE_RATES[j]);
            EXPECT_EQ(SUPPORT_SAMPLE_RATES[i], resampler.GetInRate());
            EXPECT_EQ(SUPPORT_SAMPLE_RATES[j], resampler.GetOutRate());
            ASSERT_EQ(RESAMPLER_ERR_SUCCESS, ret);
        }
    }
}

HWTEST_F(AudioProResamplerTest, UpdateRates_WillFailed_While_InSampleRateInvalid, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.UpdateRates(MIN_SAMPLE_RATE - SAMPLE_RATE_STEP, SAMPLE_RATE_96000);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateRates(MAX_SAMPLE_RATE - 5, SAMPLE_RATE_96000);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateRates(MAX_SAMPLE_RATE + SAMPLE_RATE_STEP, SAMPLE_RATE_48000);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, UpdateRates_WillFailed_While_OutSampleRateInvalid, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.UpdateRates(SAMPLE_RATE_48000, 0);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateRates(SAMPLE_RATE_48000, MIN_SAMPLE_RATE - SAMPLE_RATE_STEP);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateRates(SAMPLE_RATE_48000, MIN_SAMPLE_RATE + SAMPLE_RATE_STEP - 1);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateRates(SAMPLE_RATE_48000, MAX_SAMPLE_RATE + SAMPLE_RATE_STEP);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, UpdateRates_WillFailed_While_ProResamplerCreateWithWrongParams, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, 0, QUALITY_ONE);

    int32_t ret = resampler.UpdateRates(SAMPLE_RATE_96000, SAMPLE_RATE_48000);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(AudioProResamplerTest, UpdateRates_WillFailed_While_InitFailed, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_96000, 0, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateRates(SAMPLE_RATE_96000, SAMPLE_RATE_48000);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(AudioProResamplerTest, UpdateChannels_WillSuccess, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret;
    const int channelsSize = sizeof(SUPPORT_CHANNEL_NUMS) / sizeof(SUPPORT_CHANNEL_NUMS[0]);
    for (int i = 0; i < channelsSize; ++i) {
        ret = resampler.UpdateChannels(SUPPORT_CHANNEL_NUMS[i]);
        EXPECT_EQ(SUPPORT_CHANNEL_NUMS[i], resampler.GetChannels());
        ASSERT_EQ(RESAMPLER_ERR_SUCCESS, ret);
    }
}

HWTEST_F(AudioProResamplerTest, UpdateChannels_WillFailed_While_ChannelNumIsInvalid, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.UpdateChannels(0);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateChannels(MAX_CHANNEL_NUM + 1);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, UpdateChannel_WillFailed_While_ProResamplerCreateWithWrongParams, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, 0, QUALITY_ONE);

    int32_t ret = resampler.UpdateChannels(4);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(AudioProResamplerTest, UpdateChannel_WillFailed_While_InitFailed, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_48000, 0, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateChannels(STEREO);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(AudioProResamplerTest, ProResampleDoNotChange_While_UpdateChannelFailed, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.UpdateChannels(0);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
    EXPECT_EQ(STEREO, resampler.GetChannels());

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;
    ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);

    ret = resampler.UpdateChannels(1);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
    EXPECT_EQ(1, resampler.GetChannels());

    ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillSucess_While_ProResamplerObjectWithCorrectParam, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillFailed_While_ProResamplerObjectWithWrongParam, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, -1);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(
    AudioProResamplerTest, Process_WillSucess_While_ProResamplerObjectWithWrongParam_But_InitSuccess, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, -1);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(
    AudioProResamplerTest, Process_WillFailed_While_ProResamplerObjectWithCorrectParam_But_InitFailed, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_48000, SAMPLE_RATE_96000, 0, QUALITY_ONE);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillFailed_While_InBufferPtrIsNullptr, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(nullptr, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillFailed_While_OutBufferPtrIsNullptr, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen, nullptr, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_ALLOC_FAILED, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillFailed_While_InFrameLen_Is_LT_ExpecetInFrameLen, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen - 1, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Process(MAX_BUFFER, 0, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(
    AudioProResamplerTest, Process_NormalRate_WillSuccess_While_InFrameLen_Is_GE_ExpecetInFrameLen, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    const uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_40MS / MS_PER_SECOND;
    const uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);

    ret = resampler.Process(MAX_BUFFER, inFrameLen + 1, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillSuccess_While_InFrameLen_Is_Zero_But_11025SampleRate, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_11025, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    const uint32_t inFrameLen = SAMPLE_RATE_11025 * FRAME_LEN_40MS / MS_PER_SECOND;
    const uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);

    ret = resampler.Process(MAX_BUFFER, 0, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(
    AudioProResamplerTest, Process_SpecialRate_WillFailed_While_InFrameLen_Is_NotEq_ExpecetInFrameLen, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_11025, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    uint32_t inFrameLen = SAMPLE_RATE_11025 * FRAME_LEN_40MS / MS_PER_SECOND;
    const uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen + 1, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Process(MAX_BUFFER, inFrameLen - 1, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.UpdateRates(44110, SAMPLE_RATE_96000);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);

    inFrameLen = 44110 * FRAME_LEN_40MS / MS_PER_SECOND;
    ret = resampler.Process(MAX_BUFFER, inFrameLen + 1, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Process(MAX_BUFFER, inFrameLen - 1, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillSuccess_While_InFrameLen_Is_Zero_But_SpecialSampleRate, TestSize.Level0)
{
    const uint32_t specialSampleRate = SAMPLE_RATE_48000 + SAMPLE_RATE_STEP;
    ProResampler resampler(specialSampleRate, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    const uint32_t inFrameLen = specialSampleRate * FRAME_LEN_100MS / MS_PER_SECOND;
    const uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);

    ret = resampler.Process(MAX_BUFFER, 0, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillSuccess_While_SpecialInRateAndIncreaseChannel, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_11025, SAMPLE_RATE_96000, 1, QUALITY_ONE);

    int32_t ret = resampler.UpdateChannels(STEREO);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
    EXPECT_EQ(STEREO, resampler.GetChannels());

    constexpr uint32_t inFrameLen = SAMPLE_RATE_11025 * FRAME_LEN_40MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;
    ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillSuccess_While_UpdateInRateToSpecialRate, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.UpdateRates(SAMPLE_RATE_11025, SAMPLE_RATE_96000);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
    EXPECT_EQ(SAMPLE_RATE_11025, resampler.GetInRate());

    constexpr uint32_t inFrameLen = SAMPLE_RATE_11025 * FRAME_LEN_40MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;
    ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);
}

HWTEST_F(AudioProResamplerTest, Process_WillFailed_While_OutFrameLen_Is_NotGT_ExpecetOutFrameLen, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    constexpr uint32_t inFrameLen = SAMPLE_RATE_48000 * FRAME_LEN_20MS / MS_PER_SECOND;
    constexpr uint32_t outFrameLen = SAMPLE_RATE_96000 * FRAME_LEN_20MS / MS_PER_SECOND;

    int32_t ret = resampler.Process(MAX_BUFFER, inFrameLen, MAX_BUFFER, outFrameLen - 1);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);

    ret = resampler.Process(MAX_BUFFER, 0, MAX_BUFFER, outFrameLen);
    EXPECT_EQ(RESAMPLER_ERR_INVALID_ARG, ret);
}

HWTEST_F(AudioProResamplerTest, GetFuncReturns_Will_Eq_ProResamplerObjectWithCorrectParam, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    EXPECT_EQ(resampler.GetInRate(), SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.GetOutRate(), SAMPLE_RATE_96000);
    EXPECT_EQ(resampler.GetChannels(), STEREO);
    EXPECT_EQ(resampler.GetQuality(), QUALITY_ONE);
}

HWTEST_F(AudioProResamplerTest, GetFuncReturns_Will_Eq_InitCorrectParam, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, STEREO, QUALITY_ONE);

    int32_t ret = resampler.Init(SAMPLE_RATE_96000, SAMPLE_RATE_48000, 4, 2);
    EXPECT_EQ(RESAMPLER_ERR_SUCCESS, ret);

    EXPECT_EQ(resampler.GetInRate(), SAMPLE_RATE_96000);
    EXPECT_EQ(resampler.GetOutRate(), SAMPLE_RATE_48000);
    EXPECT_EQ(resampler.GetChannels(), 4);
    EXPECT_EQ(resampler.GetQuality(), 2);
}

HWTEST_F(AudioProResamplerTest, GetFuncReturns_Will_Eq_Zero_While_ProResamplerCreateWithWrongParams, TestSize.Level0)
{
    ProResampler resampler(SAMPLE_RATE_48000, SAMPLE_RATE_96000, 0, QUALITY_ONE);

    EXPECT_EQ(resampler.GetInRate(), 0);
    EXPECT_EQ(resampler.GetOutRate(), 0);
    EXPECT_EQ(resampler.GetChannels(), 0);
    EXPECT_EQ(resampler.GetQuality(), 0);
}

}  // namespace HPAE
}  // namespace AudioStandard
}  // namespace OHOS