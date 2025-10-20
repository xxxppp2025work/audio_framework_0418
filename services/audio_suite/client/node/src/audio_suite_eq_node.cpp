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
#define LOG_TAG "AudioSuiteEqNode"
#endif

#include "audio_suite_eq_node.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

namespace {
static constexpr AudioSamplingRate EQ_ALGO_SAMPLE_RATE = SAMPLE_RATE_48000;
static constexpr AudioSampleFormat EQ_ALGO_SAMPLE_FORMAT = SAMPLE_S16LE;
static constexpr AudioChannel EQ_ALGO_CHANNEL_COUNT = STEREO;
static constexpr AudioChannelLayout EQ_ALGO_CHANNEL_LAYOUT = CH_LAYOUT_STEREO;
const std::string setBandGains = "AudioEqualizerFrequencyBandGains";
}  // namespace

AudioSuiteEqNode::AudioSuiteEqNode()
    : AudioSuiteProcessNode(NODE_TYPE_EQUALIZER,
          AudioFormat{{EQ_ALGO_CHANNEL_LAYOUT, EQ_ALGO_CHANNEL_COUNT}, EQ_ALGO_SAMPLE_FORMAT, EQ_ALGO_SAMPLE_RATE}),
      outPcmBuffer_(EQ_ALGO_SAMPLE_RATE, EQ_ALGO_CHANNEL_COUNT, EQ_ALGO_CHANNEL_LAYOUT),
      tmpPcmBuffer_(EQ_ALGO_SAMPLE_RATE, EQ_ALGO_CHANNEL_COUNT, EQ_ALGO_CHANNEL_LAYOUT)
{}

AudioSuiteEqNode::~AudioSuiteEqNode()
{
    if (IsEqNodeInit()) {
        DeInit();
    }
}

int32_t AudioSuiteEqNode::Init()
{
    if (IsEqNodeInit()) {
        AUDIO_ERR_LOG("AudioSuiteEqNode::Init failed, already inited");
        return ERROR;
    }
    eqAlgoInterfaceImpl_ = std::make_shared<AudioSuiteEqAlgoInterfaceImpl>();
    eqAlgoInterfaceImpl_->Init();
    isEqNodeInit_ = true;
    AUDIO_INFO_LOG("AudioSuiteEqNode::Init end");
    return SUCCESS;
}

int32_t AudioSuiteEqNode::DeInit()
{
    tmpin_.resize(0);
    tmpout_.resize(0);
    if (eqAlgoInterfaceImpl_ != nullptr) {
        eqAlgoInterfaceImpl_->Deinit();
        eqAlgoInterfaceImpl_ = nullptr;
    }

    if (IsEqNodeInit()) {
        isEqNodeInit_ = false;
        AUDIO_INFO_LOG("AudioSuiteEqNode::DeInit end");
        return SUCCESS;
    }
    return ERROR;
}

bool AudioSuiteEqNode::IsEqNodeInit()
{
    if (isEqNodeInit_) {
        return true;
    }
    return false;
}

bool AudioSuiteEqNode::Reset()
{
    return true;
}

AudioSuitePcmBuffer *AudioSuiteEqNode::SignalProcess(const std::vector<AudioSuitePcmBuffer *> &inputs)
{
    if (inputs.empty()) {
        AUDIO_ERR_LOG("AudioSuiteEqNode SignalProcess inputs is empty");
        return nullptr;
    }

    eqInputDataBuffer_.resize(outPcmBuffer_.GetFrameLen() * ALGO_BYTE_NUM);
    eqOutputDataBuffer_.resize(outPcmBuffer_.GetFrameLen() * ALGO_BYTE_NUM);
    int32_t ret = ConvertProcess(inputs[0], &outPcmBuffer_, &tmpPcmBuffer_);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("AudioSuiteEqNode SignalProcess ConvertProCess failed");
        return &outPcmBuffer_;
    }

    ConvertFromFloat(EQ_ALGO_SAMPLE_FORMAT,
        outPcmBuffer_.GetFrameLen(),
        outPcmBuffer_.GetPcmDataBuffer(),
        static_cast<void *>(eqInputDataBuffer_.data()));

    tmpin_.resize(1);
    tmpout_.resize(1);
    uint8_t *inputPointer = eqInputDataBuffer_.data();
    uint8_t *outputPointer = eqOutputDataBuffer_.data();

    tmpin_[0] = inputPointer;
    tmpout_[0] = outputPointer;
    CHECK_AND_RETURN_RET_LOG(eqAlgoInterfaceImpl_ != nullptr, &outPcmBuffer_, "eqAlgoInterfaceImpl_ is nullptr");
    eqAlgoInterfaceImpl_->Apply(tmpin_, tmpout_);
    ConvertToFloat(EQ_ALGO_SAMPLE_FORMAT,
        outPcmBuffer_.GetFrameLen(),
        eqOutputDataBuffer_.data(),
        outPcmBuffer_.GetPcmDataBuffer());
    return &outPcmBuffer_;
}

int32_t AudioSuiteEqNode::SetOptions(std::string name, std::string value)
{
    AUDIO_INFO_LOG("AudioSuiteEqNode::SetOptions Enter");
    CHECK_AND_RETURN_RET_LOG(name == setBandGains, ERROR, "SetOptions Unknow Type %{public}s", name.c_str());
    CHECK_AND_RETURN_RET_LOG(eqAlgoInterfaceImpl_ != nullptr, ERROR, "eqAlgoInterfaceImpl_ is nullptr");
    if (value < "1" || value > "9") {
        AUDIO_ERR_LOG("")
        return ERROR;
    }
    eqValue_ = value;
    int32_t ret = eqAlgoInterfaceImpl_->SetParameter(value, value);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ERROR, "SetParameter failed");
    AUDIO_INFO_LOG("SetOptions SUCCESS");
    return SUCCESS;
}

int32_t AudioSuiteEqNode::GetOptions(std::string name, std::string &value)
{
    AUDIO_INFO_LOG("AudioSuiteEqNode::GetOptions Enter");
    CHECK_AND_RETURN_RET_LOG(name == setBandGains, ERROR, "GetOptions Unknow Type %{public}s", name.c_str());
    CHECK_AND_RETURN_RET_LOG(!eqValue_.empty(), ERROR, "Eq BandGains is empty", name.c_str());
    value = eqValue_;
    AUDIO_INFO_LOG("GetOptions SUCCESS");
    return SUCCESS;
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS