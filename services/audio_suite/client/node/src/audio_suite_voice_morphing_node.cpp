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

#ifndef LOG_TAG
#define LOG_TAG "AudioSuiteVoiceMorphingNode"
#endif

#include "audio_suite_voice_morphing_node.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

static constexpr AudioSamplingRate VM_ALGO_SAMPLE_RATE = SAMPLE_RATE_48000;
static constexpr AudioSampleFormat VM_ALGO_SAMPLE_FORMAT = SAMPLE_S16LE;
static constexpr AudioChannel VM_ALGO_CHANNEL_COUNT = STEREO;
static constexpr AudioChannelLayout VM_ALGO_CHANNEL_LAYOUT = CH_LAYOUT_STEREO;

AudioSuiteVoiceMorphingNode::AudioSuiteVoiceMorphingNode()
    : AudioSuiteProcessNode(AudioNodeType::NODE_TYPE_VOICE_MORPHING,
          AudioFormat{{VM_ALGO_CHANNEL_LAYOUT, VM_ALGO_CHANNEL_COUNT}, VM_ALGO_SAMPLE_FORMAT, VM_ALGO_SAMPLE_RATE}),
      pcmBufferOutput_(VM_ALGO_SAMPLE_RATE, VM_ALGO_CHANNEL_COUNT, VM_ALGO_CHANNEL_LAYOUT),
      tmpPcmBuffer_(VM_ALGO_SAMPLE_RATE, VM_ALGO_CHANNEL_COUNT, VM_ALGO_CHANNEL_LAYOUT)
{}

AudioSuiteVoiceMorphingNode::~AudioSuiteVoiceMorphingNode()
{
    DeInit();
}

bool AudioSuiteVoiceMorphingNode::Reset()
{
}

int32_t AudioSuiteVoiceMorphingNode::Init()
{
    AUDIO_INFO_LOG("AudioSuiteVoiceMorphingNode Init begin");
    algoInterface_ = AudioSuiteAlgoInterface::CreateAlgoInterface(AlgoType::AUDIO_NODE_TYPE_VOICE_MORPHING);
    CHECK_AND_RETURN_RET_LOG(algoInterface_ != nullptr, ERROR, "Failed to create voice morphing algoInterface");

    int32_t ret = algoInterface_->Init();
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ERROR, "Failed to Init Voice Morphing Algo");

    uint32_t bufferSize = pcmBufferOutput_.GetFrameLen() * sizeof(short);
    algoInputBuffer_.resize(bufferSize);
    algoOutputBuffer_.resize(bufferSize);

    AUDIO_INFO_LOG("AudioSuiteVoiceMorphingNode Init end");
    return SUCCESS;
}

int32_t AudioSuiteVoiceMorphingNode::DeInit()
{
    AUDIO_INFO_LOG("AudioSuiteVoiceMorphingNode DeInit begin");
    if (voiceBeautifierNode_ != nullptr) {
        int32_t ret = goInterface_->Deinit();
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Failed to DeInit voice beautifier algorithm");
    }

    AUDIO_INFO_LOG("AudioSuiteVoiceMorphingNode DeInit end");
    return SUCCESS;
}

int32_t AudioSuiteVoiceMorphingNode::SetOptions(std::string name, std::string value)
{
    CHECK_AND_RETURN_RET_LOG(name == setVMMode, ERROR, "SetOptions Unknow Type %{public}s", name.c_str());
    CHECK_AND_RETURN_RET_LOG(algoInterface_ != nullptr, ERROR, "algoInterfaceImpl_ is nullptr");

    paraName_ = name;
    paraValue_ = value;

    int32_t ret = algoInterface_->SetParameter(name, value);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ERROR, "SetParameter failed");
    AUDIO_INFO_LOG("SetOptions SUCCESS");
    return SUCCESS;
}

int32_t AudioSuiteVoiceMorphingNode::GetOptions(std::string name, std::string &value)
{
    CHECK_AND_RETURN_RET_LOG(name == setVMMode, ERROR, "SetOptions Unknow Type %{public}s", name.c_str());
    CHECK_AND_RETURN_RET_LOG(paraValue_.empty(), ERROR, "paraValue_ is empty");
    
    value = paraValue_;
    AUDIO_INFO_LOG("GetOptions SUCCESS");
    return SUCCESS;
}

AudioSuitePcmBuffer *AudioSuiteVoiceMorphingNode::SignalProcess(const std::vector<AudioSuitePcmBuffer *> &inputs)
{
    CHECK_AND_RETURN_RET_LOG(!inputs.empty(), nullptr, "AudioSuiteVoiceMorphingNode SignalProcess inputs is empty");
    CHECK_AND_RETURN_RET_LOG(inputs[0] != nullptr, nullptr, "AudioSuiteVoiceMorphingNode SignalProcess inputs[0] is nullptr");

    // 声道转换及采样率转换
    int32_t ret = ConvertProcess(inputs[0], &pcmBufferOutput_, &tmpPcmBuffer_);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, nullptr, "AudioSuiteVoiceMorphingNode SignalProcess ConvertProcess failed");

    // 位深转换 float -> SAMPLE_S16LE
    ConvertFromFloat(VM_ALGO_SAMPLE_FORMAT,
        pcmBufferOutput_.GetFrameLen(),
        pcmBufferOutput_.GetPcmDataBuffer(),
        static_cast<void *>(algoInputBuffer_.data()));

    // 调算法
    std::vector<uint8_t *> vmAlgoInputs(1);
    std::vector<uint8_t *> vmAlgoOutputs(1);
    vmAlgoInputs[0] = algoInputBuffer_.data();
    vmAlgoOutputs[0] = algoOutputBuffer_.data();

    CHECK_AND_RETURN_RET_LOG(algoInterface_ != nullptr, nullptr, "algoInterfaceImpl_ is nullptr");
    ret = algoInterface_->Apply(vmAlgoInputs, vmAlgoOutputs);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, nullptr, "AudioSuiteVoiceMorphingNode SignalProcess Apply failed");

    // 位深转换 SAMPLE_S16LE -> float
    ConvertToFloat(VM_ALGO_SAMPLE_FORMAT,
        pcmBufferOutput_.GetFrameLen(),
        static_cast<void *>(algoOutputBuffer_.data()),
        pcmBufferOutput_.GetPcmDataBuffer());
    AUDIO_DEBUG_LOG("signalprocess end.");

    return &tmpPcmBuffer_;
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS