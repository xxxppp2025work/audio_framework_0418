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
#include <iostream>
#include <vector>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <chrono>
#include <thread>
#include <dlfcn.h>
#include "securec.h"
#include "audio_suite_aiss_algo_interface_impl.h"
#include "audio_suite_algo_interface.h"

using namespace OHOS;
using namespace AudioStandard;
using namespace AudioSuite;
using namespace testing::ext;

class AudioSuiteAissAlgoInterfaceImplTest : public testing::Test {
public:
    void SetUp() {
    }
    void TearDown() {
    }
}
namespace {
    const std::string inputPath = "./AISSInput.pcm";
    const std::string outputPath = "./output.pcm";
    const std::string humanSoundPath = "./humanSound.pcm";
    const std::string bkgSoundPath = "./bkgSound.pcm";
    constexpr uint32_t FRAME_LEN_MS = 20;
    constexpr uint32_t DEFAULT_SAMPLING_RATE = 48000;
    constexpr uint32_t DEFAULT_CHANNELS_IN = 2;
    constexpr uint32_t DEFAULT_CHANNELS_OUT = 4;
    constexpr uint32_t BYTES_PER_SAMPLE = 4;

    HWTEST(AudioSuiteAissAlgoInterfaceImplTest, UnifyFloatValueTest, TestSize.Level0) {
        EXPECT_FLOAT_EQ(UnifyFloatValue(1.5f), 1.0f);
        EXPECT_FLOAT_EQ(UnifyFloatValue(-2.0f), -1.0f);
        EXPECT_FLOAT_EQ(UnifyFloatValue(0.5f), 0.5f);
    }

    HWTEST(AudioSuiteAissAlgoInterfaceImplTest, CheckFilePathTest, TestSize.Level0) {
        std::string path = inputPath;
        AudioSuiteAissAlgoInterfaceImpl impl;
        ASSERT_EQ(impl.CheckFilePath(path), SUCCESS);
        path = "./errorPath";
        ASSERT_EQ(impl.CheckFilePath(path), ERROR);
    }

    HWTEST(AudioSuiteAissAlgoInterfaceImplTest, SeparateChannelsTest, TestSize.Level0) {
        const int frameLength = 2;
        float input[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        float humanOut[4];
        float bkgOut[4];
        AudioSuiteAissAlgoInterfaceImpl impl;
        impl.SeparateChannels(frameLength, input, humanOut, bkgOut);
        EXPECT_FLOAT_EQ(humanOut[0], 1);
        EXPECT_FLOAT_EQ(humanOut[1], 2);
        EXPECT_FLOAT_EQ(humanOut[2], 5);
        EXPECT_FLOAT_EQ(humanOut[3], 6);
        EXPECT_FLOAT_EQ(bkgOut[0], 3);
        EXPECT_FLOAT_EQ(bkgOut[1], 4);
        EXPECT_FLOAT_EQ(bkgOut[2], 7);
        EXPECT_FLOAT_EQ(bkgOut[3], 8);
    }

    HWTEST(AudioSuiteAissAlgoInterfaceImplTest, InitDeinitTest, TestSize.Level0) {
        AudioSuiteAissAlgoInterfaceImpl impl;
        ASSERT_EQ(impl.Init(), SUCCESS);
        ASSERT_EQ(impl.Deinit(), SUCCESS);
    }

    HWTEST(AudioSuiteAissAlgoInterfaceImplTest, ApplyProcessTest, TestSize.Level0) {
        AudioSuiteAissAlgoInterfaceImpl impl;
        ASSERT_EQ(impl.Init(), SUCCESS);
        const uint32_t byteSizePerFrameIn = DEFAULT_SAMPLING_RATE * FRAME_LEN_MS / 1000 * DEFAULT_CHANNELS_IN * BYTES_PER_SAMPLE;
        const uint32_t byteSizePerFrameOut = DEFAULT_SAMPLING_RATE * FRAME_LEN_MS / 1000 * DEFAULT_CHANNELS_OUT * BYTES_PER_SAMPLE;
        std::vector<uint8_t> inBuffer(byteSizePerFrameIn);
        std::vector<uint8_t> outBuffer(byteSizePerFrameOut);
        std::vector<uint8_t> humanSoundBuffer(byteSizePerFrameIn);
        std::vector<uint8_t> bkgSoundBuffer(byteSizePerFrameIn);
        File *fpIn = fopen(inputPath.c_str(), "rb");
        ASSERT_TRUE(fpIn != nullptr);
        File *fpOut = fopen(outputPath.c_str(), "ab");
        ASSERT_TRUE(fpOut != nullptr);
        File *fpOutHumanSound = fopen(humanSoundPath.c_str(), "ab");
        ASSERT_TRUE(fpOutHumanSound != nullptr);
        File *fpOutBkgSound = fopen(bkgSoundPath.c_str(), "ab");
        ASSERT_TRUE(fpOutBkgSound != nullptr);

        std::vector<uint8_t *> tmpin;
        std::vector<uint8_t *> tmpout;
        while (true) {
            size_t bytesRead = fread(inBuffer.data(), 1, byteSizePerFrameIn, fpIn);
            if (bytesRead == 0) {
                break;
            }
            if (bytesRead < byteSizePerFrameIn) {
                memset_s(inBuffer.data() + bytesRead, byteSizePerFrameIn - bytesRead, 0, byteSizePerFrameIn - bytesRead);
            }
            tmpin.clear();
            tmpout.clear();
            tmpin.emplace_back(reinterpret_cast<uint8_t *>(inBuffer.data()));
            tmpout.emplace_back(reinterpret_cast<uint8_t *>(outBuffer.data()));
            tmpout.emplace_back(reinterpret_cast<uint8_t *>(humanSoundBuffer.data()));
            tmpout.emplace_back(reinterpret_cast<uint8_t *>(bkgSoundBuffer.data()));
            ASSERT_EQ(impl.Apply(tmpin, tmpout), SUCCESS);
            fwrite(outBuffer.data(), 1, byteSizePerFrameOut, fpOut);
            fwrite(humanSoundBuffer.data(), 1, byteSizePerFrameIn, fpHumanOut);
            fwrite(bkgSoundBuffer.data(), 1, byteSizePerFrameIn, fpBkgOut);
        }
        fclose(fpIn);
        fclose(fpOut);
        fclose(fpOutHumanSound);
        fclose(fpOutBkgSound);
        ASSERT_EQ(impl.Deinit(), SUCCESS);
    }
}