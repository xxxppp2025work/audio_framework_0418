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

#include "audio_converter_parser_unit_test.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudioConverterParserUnitTest::SetUpTestCase(void) {}
void AudioConverterParserUnitTest::TearDownTestCase(void) {}
void AudioConverterParserUnitTest::SetUp(void)
{
    audioConverterParser_ = std::make_shared<AudioConverterParser>();
    ASSERT_TRUE(audioConverterParser_ != nullptr);

    mockAudioXmlNode_ = std::make_shared<MockAudioXmlNode>();
    ASSERT_TRUE(mockAudioXmlNode_ != nullptr);
}
void AudioConverterParserUnitTest::TearDown(void)
{
    audioConverterParser_ = nullptr;
    mockAudioXmlNode_ = nullptr;
}

/**
 * @tc.name  : Test LoadConfig.
 * @tc.number: AudioConverterParserUnitTest_001
 * @tc.desc  : Test LoadConfig interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_001, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), Config(testing::_, testing::_, testing::_)).WillOnce(Return(ERROR));
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid()).WillOnce(Return(false));
    audioConverterParser_->LoadConfig();
}

/**
 * @tc.name  : Test LoadConfig.
 * @tc.number: AudioConverterParserUnitTest_002
 * @tc.desc  : Test LoadConfig interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_002, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), Config(testing::_, testing::_, testing::_)).WillOnce(Return(SUCCESS));
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    std::string input = "test";
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(testing::_)).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("version"), _))
        .WillOnce(DoAll(SetArgReferee<1>(input), Return(0)));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);

    audioConverterParser_->LoadConfig();
}

/**
 * @tc.name  : Test LoadConfig.
 * @tc.number: AudioConverterParserUnitTest_003
 * @tc.desc  : Test LoadConfig interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_003, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), Config(testing::_, testing::_, testing::_)).WillOnce(Return(SUCCESS));
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    std::string input = "test";
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(testing::_)).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("version"), _))
        .WillOnce(DoAll(SetArgReferee<1>(input), Return(0)));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsElementNode()).WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToNext()).Times(1);

    audioConverterParser_->LoadConfig();
}

/**
 * @tc.name  : Test LoadConfigLibrary.
 * @tc.number: AudioConverterParserUnitTest_004
 * @tc.desc  : Test LoadConfigLibrary interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_004, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), Config(testing::_, testing::_, testing::_)).WillOnce(Return(SUCCESS));
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    std::string input = "test";
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(StrEq("audio_converter_conf"))).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(StrEq("library"))).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("version"), _))
        .WillOnce(DoAll(SetArgReferee<1>(input), Return(0)));
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("name"), _))
        .WillOnce(DoAll(SetArgReferee<1>(input), Return(0)));
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("path"), _))
        .WillOnce(DoAll(SetArgReferee<1>(input), Return(0)));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsElementNode()).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), GetCopyNode()).WillOnce(Return(mockAudioXmlNode_));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToNext()).Times(1);

    audioConverterParser_->LoadConfig();
}

/**
 * @tc.name  : Test LoadConfigChannelLayout.
 * @tc.number: AudioConverterParserUnitTest_005
 * @tc.desc  : Test LoadConfigChannelLayout interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_005, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(false));

    std::unique_ptr<ConverterConfig> cfg = std::make_unique<ConverterConfig>();
    ConverterConfig &result = *cfg;
    audioConverterParser_->LoadConfigChannelLayout(result, mockAudioXmlNode_);
}

/**
 * @tc.name  : Test LoadConfigChannelLayout.
 * @tc.number: AudioConverterParserUnitTest_006
 * @tc.desc  : Test LoadConfigChannelLayout interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_006, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), IsElementNode()).WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToNext()).Times(1);

    std::unique_ptr<ConverterConfig> cfg = std::make_unique<ConverterConfig>();
    ConverterConfig &result = *cfg;
    audioConverterParser_->LoadConfigChannelLayout(result, mockAudioXmlNode_);
}

/**
 * @tc.name  : Test LoadConfigChannelLayout.
 * @tc.number: AudioConverterParserUnitTest_007
 * @tc.desc  : Test LoadConfigChannelLayout interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_007, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), IsElementNode()).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(StrEq("layout_conf"))).WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), GetName()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToNext()).Times(1);

    std::unique_ptr<ConverterConfig> cfg = std::make_unique<ConverterConfig>();
    ConverterConfig &result = *cfg;
    audioConverterParser_->LoadConfigChannelLayout(result, mockAudioXmlNode_);
}

/**
 * @tc.name  : Test LoadConfigChannelLayout.
 * @tc.number: AudioConverterParserUnitTest_008
 * @tc.desc  : Test LoadConfigChannelLayout interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_008, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), IsElementNode()).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(StrEq("layout_conf"))).WillOnce(Return(true));
    std::string input = "test";
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("out_channel_layout"), _))
        .WillOnce(DoAll(SetArgReferee<1>(input), Return(ERROR)));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToNext()).Times(1);

    std::unique_ptr<ConverterConfig> cfg = std::make_unique<ConverterConfig>();
    ConverterConfig &result = *cfg;
    audioConverterParser_->LoadConfigChannelLayout(result, mockAudioXmlNode_);
}

/**
 * @tc.name  : Test LoadConfigChannelLayout.
 * @tc.number: AudioConverterParserUnitTest_009
 * @tc.desc  : Test LoadConfigChannelLayout interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_009, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), IsElementNode()).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(StrEq("layout_conf"))).WillOnce(Return(true));
    std::string outChannelLayout = "CH_LAYOUT_5POINT1POINT2";
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("out_channel_layout"), _))
        .WillOnce(DoAll(SetArgReferee<1>(outChannelLayout), Return(0)));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToNext()).Times(1);

    std::unique_ptr<ConverterConfig> cfg = std::make_unique<ConverterConfig>();
    ConverterConfig &result = *cfg;
    audioConverterParser_->LoadConfigChannelLayout(result, mockAudioXmlNode_);
}

/**
 * @tc.name  : Test LoadConfigChannelLayout.
 * @tc.number: AudioConverterParserUnitTest_010
 * @tc.desc  : Test LoadConfigChannelLayout interface.
 */
HWTEST_F(AudioConverterParserUnitTest, AudioConverterParserUnitTest_010, TestSize.Level4)
{
    audioConverterParser_->curNode_ = mockAudioXmlNode_;
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToChildren()).Times(1);
    EXPECT_CALL(*(mockAudioXmlNode_), IsNodeValid())
        .WillOnce(Return(true))
        .WillOnce(Return(false));
    EXPECT_CALL(*(mockAudioXmlNode_), IsElementNode()).WillOnce(Return(true));
    EXPECT_CALL(*(mockAudioXmlNode_), CompareName(StrEq("layout_conf"))).WillOnce(Return(true));
    std::string input = "test";
    EXPECT_CALL(*(mockAudioXmlNode_), GetProp(StrEq("out_channel_layout"), _))
        .WillOnce(DoAll(SetArgReferee<1>(input), Return(0)));
    EXPECT_CALL(*(mockAudioXmlNode_), MoveToNext()).Times(1);

    std::unique_ptr<ConverterConfig> cfg = std::make_unique<ConverterConfig>();
    ConverterConfig &result = *cfg;
    audioConverterParser_->LoadConfigChannelLayout(result, mockAudioXmlNode_);
}
} // namespace AudioStandard
} // namespace OHOSu