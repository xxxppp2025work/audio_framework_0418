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
#define LOG_TAG "AudioSuitePureVoiceChangeAlgoInterfaceImpl"
#endif

#include <dlfcn.h>
#include <vector>
#include <sstream>
#include <iostream>
#include "audio_suite_log.h"
#include "audio_suite_pure_voice_change_algo_interface_impl.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {
namespace {
// xxxxxxxxxxxxxx.so 算法so名
const std::string ALGO_SO_PATH = "/system/lib64/xxxxxxxxxxxxxx.so";
}

AudioSuitePureVoiceChangeAlgoInterfaceImpl::AudioSuitePureVoiceChangeAlgoInterfaceImpl()
{}

AudioSuitePureVoiceChangeAlgoInterfaceImpl::~AudioSuitePureVoiceChangeAlgoInterfaceImpl()
{
    if (isAlgoInit_) {
        Deinit();
    }
}

int32_t AudioSuitePureVoiceChangeAlgoInterfaceImpl::Init()
{
    if (isAlgoInit_) {
        AUDIO_ERR_LOG("AudioSuitePureVoiceChangeAlgoInterfaceImpl already inited");
        return ERROR;
    }
    std::string soPath = ALGO_SO_PATH;
    libHandle_ = dlopen(soPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    CHECK_AND_RETURN_RET_LOG(libHandle_ != nullptr, ERROR, "dlopen algo: %{private}s so fail", soPath.c_str());

    algoApi_.getSize = reinterpret_cast<FunAudioVoiceMphGetSize>(dlsym(libHandle_, "AudioVoiceMphGetSize"));
    CHECK_AND_RETURN_RET_LOG(algoApi_.getSize != nullptr, ERROR, "Failed to get symbol AudioVoiceMphGetSize");
    algoApi_.initAlgo = reinterpret_cast<FunAudioVoiceMphInit>(dlsym(libHandle_, "AudioVoiceMphInit"));
    CHECK_AND_RETURN_RET_LOG(algoApi_.initAlgo != nullptr, ERROR, "Failed to get symbol AudioVoiceMphInit");
    algoApi_.applyAlgo = reinterpret_cast<FunAudioVoiceMphApply>(dlsym(libHandle_, "AudioVoiceMphApply"));
    CHECK_AND_RETURN_RET_LOG(algoApi_.applyAlgo != nullptr, ERROR, "Failed to get symbol AudioVoiceMphApply");
    algoApi_.setPara = reinterpret_cast<FunAudioVoiceMphSetPara>(dlsym(libHandle_, "AudioVoiceMphSetPara"));
    CHECK_AND_RETURN_RET_LOG(algoApi_.setPara != nullptr, ERROR, "Failed to get symbol AudioVoiceMphSetPara");

    // 算法提供demo后对照修改

    // int32_t ret = algoApi_.getSize(&stSize_);
    // CHECK_AND_RETURN_RET_LOG(ret == IMEDIA_SWS_EOK, ret, "AudioVoiceMphGetSize ERROR: %{public}d", ret);

    // runBuf_.resize(stSize_.iStrSize);
    // scratchBuf_.resize(stSize_.iScracthSize);
    // AUDIO_INFO_LOG("ALGO Init End, size of runBuf: %{public}d, size of scratchBuf: %{public}d",
    //     stSize_.iStrSize,
    //     stSize_.iScracthSize);

    isAlgoInit_ = true;
    return SUCCESS;
}

int32_t AudioSuitePureVoiceChangeAlgoInterfaceImpl::Deinit()
{
    isAlgoInit_ = false;
    if (libHandle_ != nullptr) {
        int32_t ret = dlclose(libHandle_);
        CHECK_AND_RETURN_RET_LOG(ret == 0, ret, "dlclose failed: %{public}s", dlerror());
        libHandle_ = nullptr;
    }
    static_cast<void>(memset_s(&algoApi_, sizeof(algoApi_), 0, sizeof(algoApi_)));
    AUDIO_INFO_LOG("AudioSuitePureVoiceChangeAlgoInterfaceImpl::Deinit end");
    return SUCCESS;
}

int32_t AudioSuitePureVoiceChangeAlgoInterfaceImpl::SetParameter(const std::string &paramType, const std::string &paramValue)
{
    auto typePtr = typeMap.find(paramValue);
    CHECK_AND_RETURN_RET_LOG(typePtr != type.end(), ERROR, "Unknow type %{public}s", paramValue);
    para_ = typePtr->second;
    AUDIO_INFO_LOG("Set VoiceMph to %{public}s", to_string(para_).c_str()); 

    int32_t ret = algoApi_.initAlgo(runBuf_.data(), scratchBuf_.data(), stSize_.iScracthSize, para_);

    // IMEDIA_SWS_EOK需要替换为变声算法的成功码

    if (IMEDIA_SWS_EOK != ret) {
        AUDIO_ERR_LOG("FunAudioVoiceMphInit ERROR: %{public}d", ret);
        runBuf_.clear();
        scratchBuf_.clear();
        return ERROR;
    } else {
        AUDIO_INFO_LOG("FunAudioVoiceMphInit Success");
    }

    ret = algoApi_.setPara(runBuf_.data(), scratchBuf_.data(), stSize_.iScracthSize, para_);
    if (IMEDIA_SWS_EOK != ret) {
        AUDIO_ERR_LOG("AudioVoiceMphSetPara ERROR: %{public}d", ret);
        runBuf_.clear();
        scratchBuf_.clear();
        return ERROR;
    }

    frameLen_ = IMEDIA_SWS_FRAME_LEN * ALGO_CHANNEL_NUM;
    inputSamples_ = frameLen_ * AUDIO_DURATION;
    dataIn_.resize(frameLen_);
    dataOut_.resize(frameLen_);

    // 结构体的值等算法demo提供后再修改 不需要的宏定义到audio_suite_voice_mph_algo_interface_impl.h中删除
    
    // stData_.piDataIn = reinterpret_cast<IMEDIA_INT32 *>(dataIn_.data());
    // stData_.piDataOut = reinterpret_cast<IMEDIA_INT32 *>(dataOut_.data());
    // stData_.iSize = IMEDIA_SWS_FRAME_LEN;
    // stData_.iEnable_SWS = 1;
    // stData_.iData_Format16 = 1;
    // stData_.iData_Channel = ALGO_CHANNEL_NUM;
    // stData_.iMasterVolume = MASTERVOLUME;

    AUDIO_INFO_LOG("Set Parameter Success");
    return SUCCESS;
}

int32_t AudioSuitePureVoiceChangeAlgoInterfaceImpl::GetParameter(const std::string &paramType, std::string &paramValue)
{
    return SUCCESS;
}

int32_t AudioSuitePureVoiceChangeAlgoInterfaceImpl::Apply(std::vector<uint8_t *> &pcmInBuf, std::vector<uint8_t *> &pcmOutBuf)
{
    CHECK_AND_RETURN_RET_LOG(!pcmInBuf.empty(), ERROR, "pcmInBuf is empty");
    CHECK_AND_RETURN_RET_LOG(pcmInBuf[0] != nullptr, ERROR, "pcmInBuf[0] is empty");
    CHECK_AND_RETURN_RET_LOG(!pcmOutBuf.empty(), ERROR, "pcmOutBuf is empty");
    CHECK_AND_RETURN_RET_LOG(pcmOutBuf[0] != nullptr, ERROR, "pcmOutBuf[0] is empty");

    int32_t ret = -1;
    size_t start = 0;
    size_t i = 0;

    IMEDIA_INT16 *bufIn = reinterpret_cast<IMEDIA_INT16 *>(pcmInBuf[0]);
    IMEDIA_INT16 *pcmOut = reinterpret_cast<IMEDIA_INT16 *>(pcmOutBuf[0]);
    if (libHandle_ == nullptr) {
        AUDIO_INFO_LOG("Apply: libHandle_ == nullptr");
    }
    AUDIO_DEBUG_LOG("FunAudioVoiceMphApply Start");

    while (inputSamples_ >= start + frameLen_) {
        frameLen_ = frameLen_ < inputSamples_ - start ? frameLen_ : inputSamples_ - start;
        for (i = 0; i < frameLen_; i++) {
            dataIn_[i] = static_cast<uint32_t>(bufIn[start + i]);
            dataIn_[i] <<= TWO_BYTES_WIDTH;
        }

        ret = algoApi_.applyAlgo(runBuf_.data(), scratchBuf_.data(), scratchBuf_.size(), &stData_);
        AUDIO_DEBUG_LOG("applyAlgo end");
        CHECK_AND_RETURN_RET_LOG(ret == IMEDIA_SWS_EOK, ret, "FunAudioVoiceMphApply ERROR:%{public}d", ret);
        for (i = 0; i < frameLen_; i++) {
            pcmOut[start + i] = ((unsigned int)dataOut_[i] >> TWO_BYTES_WIDTH);
        }
        start = start + frameLen_ < inputSamples_ ? start + frameLen_ : inputSamples_;
    }
    AUDIO_DEBUG_LOG("FunAudioVoiceMphApply End");
    return ret;
}
}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS