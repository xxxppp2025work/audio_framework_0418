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

#ifndef AUDIO_SUITE_PURE_VOICE_CHANGE_ALGO_INTERFACE_IMPL_H
#define AUDIO_SUITE_PURE_VOICE_CHANGE_ALGO_INTERFACE_IMPL_H
#define ALGO_CHANNEL_NUM (1)    // 算法声道数
#define ALGO_BYTE_NUM (2)       // 算法每个采样点的字节数
#define MASTERVOLUME (15)       // 算法音量设置
#define TWO_BYTES_WIDTH (16)
#define AUDIO_DURATION (2)        // 输入音频的持续时间，以10ms为单位

#include "audio_suite_algo_interface.h"
#include "imedia_api.h"
#include "audio_suite_log.h"
#include <utility>
#include <dlfcn.h>

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

using FunVoiceMphGetSize = int (*)(AudioVoiceMphMemSize *memSize);
using FunVoiceMphInit = int (*)(char *handle, char *scratchBuf);
using FunVoiceMphApply = int (*)(char *handle, AudioVoiceMphType type);
using FunVoiceMphSetPara = int (*)(char *handle, AudioVoiceMorphingType *type);

struct VoiceMphAlgoApi {
    FunVoiceMphGetSize getSize{nullptr};
    FunVoiceMphInit initAlgo{nullptr};
    FunVoiceMphApply applyAlgo{nullptr};
    FunVoiceMphSetPara setPara{nullptr};
};

// 要修改枚举类型为传统变声
static const std::unordered_map<std::string, AudioVoiceMorphingType> typeMap = {
    {"1", AUDIO_VOICE_MORPH_CLEAR},
    {"2", AUDIO_VOICE_MORPH_THEATRE},
    {"3", AUDIO_VOICE_MORPH_CD},
    {"4", AUDIO_VOICE_MORPH_RECORDING_STUDIO},
    {"5", AUDIO_VOICE_MPH_SEASONED},
    {"6", AUDIO_VOICE_MPH_CUTE},
    {"7", AUDIO_VOICE_MPH_FEMALE},
    {"8", AUDIO_VOICE_MPH_MALE},
    {"9", AUDIO_VOICE_MPH_MONSTER},
    {"10", AUDIO_VOICE_MPH_TRILL},
    {"11", AUDIO_VOICE_MPH_CYBERPUNK},
    {"12", AUDIO_VOICE_MPH_WAR},
    {"13", AUDIO_VOICE_MPH_MIX},
    {"14", AUDIO_VOICE_MPH_SYNTH}
} ;

class AudioSuitePureVoiceChangeAlgoInterfaceImpl : public AudioSuiteAlgoInterface {
public:
    AudioSuitePureVoiceChangeAlgoInterfaceImpl();
    ~AudioSuitePureVoiceChangeAlgoInterfaceImpl();

    int32_t Init() override;
    int32_t Deinit() override;
    int32_t SetParameter(const std::string &paramType, const std::string &paramValue) override;
    int32_t GetParameter(const std::string &paramType, std::string &paramValue) override;
    int32_t Apply(std::vector<uint8_t *> &v1, std::vector<uint8_t *> &v2) override;

private:
    bool isAlgoInit_ = false;
    std::vector<char> runBuf_;
    std::vector<char> scratchBuf_;

    void *libHandle_{nullptr};
    VoiceMphAlgoApi algoApi_{0};

    // dataIn dataOut可以修改为uint16_t
    std::vector<uint32_t> dataIn_;
    std::vector<uint32_t> dataOut_;
    
    size_t frameLen_;
    size_t inputSamples_;
};

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS
#endif  // AUDIO_SUITE_PURE_VOICE_CHANGE_ALGO_INTERFACE_IMPL_H