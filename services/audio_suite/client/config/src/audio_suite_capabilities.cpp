/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioSuiteCapabilities"
#endif

#include <audio_suite_capabilities.h>

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

AudioSuiteCapabilities::AudioSuiteCapabilities()
{
    audioSuiteCapabilitiesParser.LoadConfiguration(audioSuiteCapabilities);
    loadSWSCapability();
    loadAinrCapability();
    loadVbCapability();
    loadAissCapability();
}

int32_t AudioSuiteCapabilities::loadSWSCapability()
{
    AUDIO_INFO_LOG("loadSWSCapability start.");
    auto eqIt = audioSuiteCapabilities.find(NODE_TYPE_EQUALIZER);
    CHECK_AND_RETURN_RET_LOG(
        eqIt != audioSuiteCapabilities.end(), ERROR, "no such nodeType: %{public}d configured.", NODE_TYPE_EQUALIZER);
    NodeCapability &eqNc = eqIt->second;
    std::string algoSoPath = eqNc.soPath + eqNc.soName;
    void *libHandle = dlopen(algoSoPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    CHECK_AND_RETURN_RET_LOG(libHandle != nullptr,
        ERROR, "dlopen algo: %{private}s so fail, error: %{public}s", algoSoPath.c_str(), dlerror());
    FunGetSWSSpecs getEqSpecsFunc = reinterpret_cast<FunGetSWSSpecs>(dlsym(libHandle, GET_EQ_SPECS_FUNC_NAME));
    CHECK_AND_RETURN_RET_LOG(getEqSpecsFunc != nullptr,
        ERROR, "dlsym algo: %{private}s so fail, function name: %{public}s", algoSoPath.c_str(),
        GET_EQ_SPECS_FUNC_NAME);
    iMedia_Support_SPECS eqSpecs = getEqSpecsFunc();
    eqNc.supportedOnThisDevice = static_cast<bool>(eqSpecs.currentDeviceSupport);
    eqNc.isSupportRealtime = static_cast<bool>(eqSpecs.realTimeSupport);

    auto sfIt = audioSuiteCapabilities.find(NODE_TYPE_SOUND_FIELD);
    CHECK_AND_RETURN_RET_LOG(
        sfIt != audioSuiteCapabilities.end(), ERROR, "no such nodeType: %{public}d configured.", NODE_TYPE_SOUND_FIELD);
    NodeCapability &sfNc = sfIt->second;
    FunGetSWSSpecs getSfSpecsFunc = reinterpret_cast<FunGetSWSSpecs>(dlsym(libHandle, GET_SF_SPECS_FUNC_NAME));
    CHECK_AND_RETURN_RET_LOG(getSfSpecsFunc != nullptr,
        ERROR, "dlsym algo: %{private}s so fail, function name: %{public}s", algoSoPath.c_str(),
        GET_SF_SPECS_FUNC_NAME);
    iMedia_Support_SPECS sfSpecs = getSfSpecsFunc();
    sfNc.supportedOnThisDevice = static_cast<bool>(sfSpecs.currentDeviceSupport);
    sfNc.isSupportRealtime = static_cast<bool>(sfSpecs.realTimeSupport);

    auto envIt = audioSuiteCapabilities.find(NODE_TYPE_ENVIRONMENT_EFFECT);
    CHECK_AND_RETURN_RET_LOG(
        envIt != audioSuiteCapabilities.end(), ERROR, "no such nodeType: %{public}d configured.", NODE_TYPE_ENVIRONMENT_EFFECT);
    NodeCapability &envNc = envIt->second;
    FunGetSWSSpecs getEnvSpecsFunc = reinterpret_cast<FunGetSWSSpecs>(dlsym(libHandle, GET_ENV_SPECS_FUNC_NAME));
    CHECK_AND_RETURN_RET_LOG(getEnvSpecsFunc != nullptr,
        ERROR, "dlsym algo: %{private}s so fail, function name: %{public}s", algoSoPath.c_str(),
        GET_ENV_SPECS_FUNC_NAME);
    iMedia_Support_SPECS envSpecs = getEnvSpecsFunc();
    envNc.supportedOnThisDevice = static_cast<bool>(envSpecs.currentDeviceSupport);
    envNc.isSupportRealtime = static_cast<bool>(envSpecs.realTimeSupport);

    dlclose(libHandle);
    libHandle = nullptr;
    AUDIO_INFO_LOG("loadSWSCapability end.");
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadAinrCapability()
{
    AUDIO_INFO_LOG("loadAinrCapability start.");
    auto ainrIt = audioSuiteCapabilities.find(NODE_TYPE_NOISE_REDUCTION);
    CHECK_AND_RETURN_RET_LOG(
        ainrIt != audioSuiteCapabilities.end(), ERROR, "no such nodeType: %{public}d configured.", NODE_TYPE_NOISE_REDUCTION);
    NodeCapability &ainrNc = ainrIt->second;
    std::string algoSoPath = ainrNc.soPath + ainrNc.soName;
    void *libHandle = dlopen(algoSoPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    CHECK_AND_RETURN_RET_LOG(libHandle != nullptr, ERROR,
        "dlopen algo: %{private}s so fail, error: %{public}s",
        algoSoPath.c_str(), dlerror());
    FunGetAinrSpecs getAinrSpecsFunc = reinterpret_cast<FunGetAinrSpecs>(dlsym(libHandle, GET_AINR_SPECS_FUNC_NAME));
    CHECK_AND_RETURN_RET_LOG(getAinrSpecsFunc != nullptr,
        ERROR, "dlsym algo: %{private}s so fail, function name: %{public}s",
        algoSoPath.c_str(), GET_AINR_SPECS_FUNC_NAME);
    AudioAinrSpecPointer ainrSpecs = getAinrSpecsFunc();
    ainrNc.supportedOnThisDevice = ainrSpecs->supportCurrdevice;
    ainrNc.isSupportRealtime = ainrSpecs->supportRealtimeProc;

    dlclose(libHandle);
    libHandle = nullptr;
    AUDIO_INFO_LOG("loadAinrCapability end.");
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadVbCapability()
{
    AUDIO_INFO_LOG("loadVbCapability start.");
    auto vbIt = audioSuiteCapabilities.find(NODE_TYPE_VOICE_BEAUTIFIER);
    CHECK_AND_RETURN_RET_LOG(
        vbIt != audioSuiteCapabilities.end(), ERROR, "no such nodeType: %{public}d configured.", NODE_TYPE_VOICE_BEAUTIFIER);
    NodeCapability &vbNc = vbIt->second;
    std::string algoSoPath = vbNc.soPath + vbNc.soName;
    void *libHandle = dlopen(algoSoPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    CHECK_AND_RETURN_RET_LOG(libHandle != nullptr,
        ERROR, "dlopen algo: %{private}s so fail, error: %{public}s",
        algoSoPath.c_str(), dlerror());
    FunGetVBSpecs getVbSpecsFunc = reinterpret_cast<FunGetVBSpecs>(dlsym(libHandle, GET_VB_SPECS_FUNC_NAME));
    CHECK_AND_RETURN_RET_LOG(getVbSpecsFunc != nullptr,
        ERROR, "dlsym algo: %{private}s so fail, function name: %{public}s",
        algoSoPath.c_str(), GET_VB_SPECS_FUNC_NAME);
    AudioVoiceMorhpingSpec vbSpecs = getVbSpecsFunc();
    vbNc.supportedOnThisDevice = vbSpecs.currentDeviceSupport;
    vbNc.isSupportRealtime = vbSpecs.realTimeSupport;

    dlclose(libHandle);
    libHandle = nullptr;
    AUDIO_INFO_LOG("loadVbCapability end.");
    return SUCCESS;
}
// 在外部获取nc，传入路径，传入外部初始化的结构体引用，进来后赋值，在外部将结构体中的值赋值到nc。
template <typename T>
int32_t AudioSuiteCapabilities::loadVbCapability(AudioNodeType nodeType, std::string functionName, std::string algoSoPath, T &specs)
{
    AUDIO_INFO_LOG("loadCapability start.");
    void *libHandle = dlopen(algoSoPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    CHECK_AND_RETURN_RET_LOG(libHandle != nullptr,
        ERROR, "dlopen algo: %{private}s so fail, error: %{public}s",
        algoSoPath.c_str(), dlerror());
    using GetFunc = T (*)();
    GetFunc getSpecsFunc = reinterpret_cast<GetFunc>(dlsym(libHandle, functionName.c_str()));
    CHECK_AND_RETURN_RET_LOG(getSpecsFunc != nullptr,
        ERROR, "dlsym algo: %{private}s so fail, function name: %{public}s",
        algoSoPath.c_str(), functionName.c_str());
    specs = getSpecsFunc();
    dlclose(libHandle);
    libHandle = nullptr;
    AUDIO_INFO_LOG("loadCapability end.");
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadAissCapability()
{
    AUDIO_INFO_LOG("loadAissCapability start.");
    auto aissIt = audioSuiteCapabilities.find(NODE_TYPE_AUDIO_SEPARATION);
    CHECK_AND_RETURN_RET_LOG(
        aissIt != audioSuiteCapabilities.end(), ERROR, "no such nodeType: %{public}d configured.", NODE_TYPE_AUDIO_SEPARATION);
    NodeCapability &aissNc = aissIt->second;
    std::string algoSoPath = aissNc.soPath + aissNc.soName;
    void *libHandle = dlopen(algoSoPath.c_str(), RTLD_LAZY | RTLD_GLOBAL);
    CHECK_AND_RETURN_RET_LOG(libHandle != nullptr,
        ERROR, "dlopen algo: %{private}s so fail, error: %{public}s",
        algoSoPath.c_str(), dlerror());
    AudioEffectLibrary *audioEffectLibHandle =
        static_cast<AudioEffectLibrary *>(dlsym(libHandle, AISS_LIBRARY_INFO_SYM_AS_STR.c_str()));
    CHECK_AND_RETURN_RET_LOG(audioEffectLibHandle != nullptr,
        ERROR, "dlsym algo: %{private}s so fail, function name: %{public}s",
        algoSoPath.c_str(), AISS_LIBRARY_INFO_SYM_AS_STR.c_str());
    struct AlgoSupportConfig supportConfig = {};
    audioEffectLibHandle->supportEffect(&supportConfig);
    aissNc.supportedOnThisDevice = supportConfig.isSupport;
    aissNc.isSupportRealtime = supportConfig.isRealTime;

    dlclose(libHandle);
    libHandle = nullptr;
    AUDIO_INFO_LOG("loadAissCapability end.");
    return SUCCESS;
}

// This function is only provided for effect node without mixerNode.
CheckAndGetResultEnum AudioSuiteCapabilities::checkAndGetEffectNodeCapability(
    AudioNodeType nodeType, NodeCapability &nodeCapability)
{
    auto it = audioSuiteCapabilities.find(nodeType);
    if (it != audioSuiteCapabilities.end()) {
        NodeCapability nc = it->second;
        if (nc.general != "yes" && !nc.supportedOnThisDevice) {
            AUDIO_INFO_LOG("nodeType: %{public}d is not supported on this device.", nodeType);
            return UNSUPPORTED;
        }
        AUDIO_INFO_LOG("nodeType: %{public}d is supported on this device.", nodeType);
        nodeCapability = nc;
        return SUPPORTED;
    } else {
        // For normal case, this nodeType must exist in audioSuiteCapabilities.
        AUDIO_ERR_LOG("checkAndGetEffectNodeCapability failed for unconfigured node type: %{public}d.", nodeType);
        return UNCONFIGURED;
    }
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS
