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

#ifndef AUDIO_SUITE_UNITTEST_TOOLS_H
#define AUDIO_SUITE_UNITTEST_TOOLS_H

#include <string>
#include <cstdint>
#include <memory>
#include <vector>
#include <cmath>
#include "audio_suite_pcm_buffer.h"
#include "audio_suite_node.h"
#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

struct PcmTestData {
    std::vector<uint8_t> data;
    uint32_t sampleRate;
    uint32_t channels;
    uint32_t format;
    uint32_t frameSize;

    PcmTestData(uint32_t rate, uint32_t ch, uint32_t fmt, uint32_t frames)
        : sampleRate(rate), channels(ch), format(fmt), frameSize(frames) {
        uint32_t sampleSize = 0;
        switch (format) {
            case SAMPLE_S16LE:
                sampleSize = 2;
                break;
            case SAMPLE_S32LE:
            case SAMPLE_F32LE:
                sampleSize = 4;
                break;
            case SAMPLE_U8:
                sampleSize = 1;
                break;
            default:
                sampleSize = 2;
        }
        data.resize(frames * ch * sampleSize);
    }
};

bool AllNodeTypesSupported();

PcmTestData GenerateSineWavePcm(uint32_t sampleRate, uint32_t channels, uint32_t format,
                                 uint32_t frames, float frequency = 440.0f);

PcmTestData GenerateSilencePcm(uint32_t sampleRate, uint32_t channels, uint32_t format, uint32_t frames);

PcmTestData GenerateRandomPcm(uint32_t sampleRate, uint32_t channels, uint32_t format, uint32_t frames);

void FillPcmBuffer(AudioSuitePcmBuffer& buffer, const PcmTestData& testData);

template <typename T>
int32_t TestEffectNodeSignalProcessInMemory(std::shared_ptr<T> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const PcmTestData& inputData);

template <typename T>
int32_t TestEffectNodeSignalProcessWithFile(std::shared_ptr<T> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const std::string& inputFile,
    const std::string& outputFile, const std::string& targetFile);

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS
#endif
