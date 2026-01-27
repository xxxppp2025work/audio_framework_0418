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

#ifndef AUDIO_VOLUME_PARSER_UNIT_TEST_H
#define AUDIO_VOLUME_PARSER_UNIT_TEST_H

#include "gtest/gtest.h"

#include "audio_volume_parser.h"

namespace OHOS {
namespace AudioStandard {

class TestAudioXmlNode : public AudioXmlNode{
public:
    std::shared_ptr<AudioXmlNode> GetChildrenNode() override {return nullptr;};
    std::shared_ptr<AudioXmlNode> GetCopyNode() override {return nullptr;};
    int32_t Config(const char *fileName, const char *encoding, int32_t options) override {return 0;};
    void MoveToNext() override {};
    void MoveToChildren() override {};

    bool IsNodeValid() override {return true;};
    bool HasProp(const char *propName) override {return true;};
    int32_t GetProp(const char *propName, std::string &result) override 
    {
        if (std::strcmp(propName, "type") == 0) {
            result = pValueStr_;
        } else if (std::strcmp(propName, "enable") == 0) {
            result = volumeFix_;
        }
        return SUCCESS;
    };
    int32_t GetContent(std::string &result) override {return 0;};
    std::string GetName() override {return "";};
    bool CompareName(const char *propName) override {return true;};
    bool IsElementNode() override {return true;};

    void FreeDoc() override {};
    void FreeProp(char *propName) override {};

    int32_t SetProp(const char *propName, std::string prop)
    {
        if (std::strcmp(propName, "type") == 0) {
            pValueStr_ = prop;
        } else if (std::strcmp(propName, "enable") == 0) {
            volumeFix_ = prop;
        }
        return SUCCESS;
    };
private:
    std::string pValueStr_;
    std::string volumeFix_;
};

class AudioVolumeParserUnitTest : public testing::Test {
public:
    // SetUpTestCase: Called before all test cases
    static void SetUpTestCase(void);
    // TearDownTestCase: Called after all test case
    static void TearDownTestCase(void);
    // SetUp: Called before each test cases
    void SetUp(void);
    // TearDown: Called after each test cases
    void TearDown(void);

public:
    std::shared_ptr<AudioVolumeParser> audioVolumeParser_ = nullptr;
};
} // namespace AudioStandard
} // namespace OHOS
#endif //AUDIO_VOLUME_PARSER_UNIT_TEST_H