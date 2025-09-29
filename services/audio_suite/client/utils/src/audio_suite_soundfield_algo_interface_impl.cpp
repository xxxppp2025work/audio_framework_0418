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
#define LOG_TAG "AudioSuiteSoundFieldAlgoInterfaceImpl"
#endif

#include <dlfcn.h>
#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_suite_soundfield_algo_interface_impl.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {
namespace {
const std::string ALGO_PATH_BASE = "/system/lib64/";
const std::string ALGO_SO_NAME = "libimedia_sws.z.so";
}  // namespace

AudioSuiteSoundFieldAlgoInterfaceImpl::AudioSuiteSoundFieldAlgoInterfaceImpl()
{
    AUDIO_INFO_LOG("AudioSuiteSoundFieldAlgoInterfaceImpl::AudioSuiteSoundFieldAlgoInterfaceImpl()");
}

AudioSuiteSoundFieldAlgoInterfaceImpl::~AudioSuiteSoundFieldAlgoInterfaceImpl()
{
    AUDIO_INFO_LOG("AudioSuiteSoundFieldAlgoInterfaceImpl::~AudioSuiteSoundFieldAlgoInterfaceImpl()");
}

int32_t AudioSuiteEqAlgoInterfaceImpl::Init()
{
    std::string soPath = "/system/lib64/libimedia_sws.z.so";
    libHandle_ = dlopen(soPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    if (libHandle_ == nullptr) {
        AUDIO_ERR_LOG("dlopen algo: %{private}s so fail", soPath.c_str());
        return ERROR;
    }
    algoApi_.getSize = reinterpret_cast<FuniMedia_Eq_GetSize>(dlsym(libHandle_, "iMedia_Eq_GetSize"));
    algoApi_.initAlgo = reinterpret_cast<FuniMedia_Eq_Init>(dlsym(libHandle_, "iMedia_Eq_Init"));
    algoApi_.applyAlgo = reinterpret_cast<FuniMedia_Eq_Apply>(dlsym(libHandle_, "iMedia_Eq_Apply"));
    algoApi_.setPara = reinterpret_cast<FuniMedia_Eq_SetParams>(dlsym(libHandle_, "iMedia_Eq_SetParams"));
    algoApi_.getPara = reinterpret_cast<FuniMedia_Eq_GetParams>(dlsym(libHandle_, "iMedia_Eq_GetParams"));

    if (algoApi_.getSize == nullptr) {
        AUDIO_ERR_LOG("Failed to get symbol iMedia_Eq_GetSize");
        return ERROR;
    }
    int32_t result = algoApi_.getSize(&stSize);
    if (IMEDIA_SWS_EOK != result) {
        AUDIO_ERR_LOG("iMedia_Eq_GetSize ERROR: %{public}d", result);
        return result;
    }

    runBuf_.resize(stSize.iStrSize);
    scratchBuf_.resize(stSize.iScracthSize);
    isEqAlgoInit_ = true;
    AUDIO_INFO_LOG("ALGO Init End, size of runBuf: %{public}d, size of scratchBuf: %{public}d",
        stSize.iStrSize,
        stSize.iScracthSize);
    return SUCCESS;
}

int32_t AudioSuiteSoundFieldAlgoInterfaceImpl::Init()
{
    AUDIO_INFO_LOG("start init SoundField algorithm");

    // load algorithm so
    std::string soPath = ALGO_PATH_BASE + ALGO_SO_NAME;
    libHandle_ = dlopen(soPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    CHECK_AND_RETURN_RET_LOG(libHandle_ != nullptr, ERROR, "dlopen algo: %{private}s so fail, error: %{public}s",
        soPath.c_str(), dlerror());

    // load functions in SoundField algorithm so
    algoApi_.getSize = reinterpret_cast<Fun_iMedia_Surround_GetSize>(dlsym(libHandle_, "iMedia_Surround_GetSize"));
    algoApi_.initAlgo = reinterpret_cast<Fun_iMedia_Surround_Init>(dlsym(libHandle_, "iMedia_Surround_Init"));
    algoApi_.applyAlgo = reinterpret_cast<Fun_iMedia_Surround_Apply>(dlsym(libHandle_, "iMedia_Surround_Apply"));
    algoApi_.setPara = reinterpret_cast<Fun_iMedia_Surround_SetParams>(dlsym(libHandle_, "iMedia_Surround_SetParams"));
    algoApi_.getPara = reinterpret_cast<Fun_iMedia_Surround_GetParams>(dlsym(libHandle_, "iMedia_Surround_GetParams"));
    algoApi_.getVersion = reinterpret_cast<Fun_iMedia_Surround_GetVer>(dlsym(libHandle_, "iMedia_Surround_GetVersion"));

    bool loadAlgoApiFail =
        algoApi_.getVersion == nullptr || algoApi_.getSize == nullptr || algoApi_.initAlgo == nullptr ||
        algoApi_.applyAlgo == nullptr || algoApi_.setPara == nullptr || algoApi_.getPara == nullptr;

    CHECK_AND_RETURN_RET_LOG(!loadAlgoApiFail, ERROR, "load SoundField algorithm function fail");

    // allocate memory for SoundField algorithm
    
    int32_t ret = algoApi_.getSize(&stSize_);
    CHECK_AND_RETURN_RET_LOG(ret == IMEDIA_SWS_EOK, ERROR, "SoundField algorithm GetSize error, ret: %{public}d", ret);

    algoHandle_ = std::make_unique<uint8_t[]>(stSize_.iStrSize);
    algoScratchBuf_ = std::make_unique<uint8_t[]>(stSize_.iScracthSize);

    AUDIO_INFO_LOG("Init SoundField algorithm, size of runBuf: %{public}d, size of scratchBuf: %{public}d",
        stSize_.iStrSize, stSize_.iScracthSize);
    
    // init SoundField algorithm
    ret = algoApi_.initAlgo(algoHandle_.get(), stSize_.iScracthSize, IMEDIA_SWS_SOUROUND_BROAD);
    CHECK_AND_RETURN_RET_LOG(ret == IMEDIA_SWS_EOK, ERROR, "Init SoundField algorithm fail, ret: %{public}d", ret);

    AUDIO_INFO_LOG("end init SoundField algorithm");
    return SUCCESS;
}

int32_t AudioSuiteSoundFieldAlgoInterfaceImpl::Deinit()
{
    AUDIO_INFO_LOG("start deinit SoundField algorithm");

    if (libHandle_ != nullptr) {
        static_cast<void>(dlclose(libHandle_));
        libHandle_ = nullptr;
    }

    static_cast<void>(memset_s(&algoApi_, sizeof(algoApi_), 0, sizeof(algoApi_)));

    algoHandle_.reset();
    algoScratchBuf_.reset();
    
    AUDIO_INFO_LOG("end deinit SoundField algorithm");
    return SUCCESS;
}

int32_t AudioSuiteSoundFieldAlgoInterfaceImpl::Apply(std::vector<uint8_t *> &audioInputs, std::vector<uint8_t *> &audioOutputs)
{
    AUDIO_DEBUG_LOG("Apply SoundField algorithm");
    
    CHECK_AND_RETURN_RET_LOG(
        !audioInputs.empty() && !audioOutputs.empty(), ERROR, "Invalid audioInputs or audioOutputs");

    CHECK_AND_RETURN_RET_LOG(
        audioInputs[0] != nullptr && audioOutputs[0] != nullptr, ERROR, "Apply input para is nullptr");

    CHECK_AND_RETURN_RET_LOG(algoHandle_ != nullptr, ERROR, "Apply para algoHandle_ is nullptr, need init first");

    AudioAinrDataTransferStruct audioData = AudioAinrDataTransferStruct();
    audioData.dataIn = reinterpret_cast<int16_t *>(audioInputs[0]);
    audioData.dataOut = reinterpret_cast<int16_t *>(audioOutputs[0]);

    int32_t ret = algoApi_.applyAlgo(algoHandle_.get(), algoScratchBuf_.get(), stSize_.iScracthSize, &audioData);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_AINR_EOK, ret, "Apply SoundField algorithm fail, ret: %{public}d", ret);

    return SUCCESS;
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS