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
}

int32_t AudioSuiteCapabilities::loadVbCapability(NodeCapability &nc)
{
    AudioVoiceMorhpingSpec spec;
    CHECK_AND_RETURN_RET_LOG(
        loadCapability("AudioVoiceMorphingGetSpec", nc.soPath + nc.soName, spec) == SUCCESS,
        ERROR, "loadVbCapability failed.");
    nc.supportedOnThisDevice = specs.currentDeviceSupport;
    nc.isSupportRealtime = specs.realTimeSupport;
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadEqCapability(NodeCapability &nc)
{
    iMedia_Support_SPECS spec;
    CHECK_AND_RETURN_RET_LOG(
        loadCapability("iMedia_Eq_GetSPECS", nc.soPath + nc.soName, spec) == SUCCESS,
        ERROR, "loadEqCapability failed.");
    nc.supportedOnThisDevice = specs.currentDeviceSupport;
    nc.isSupportRealtime = specs.realTimeSupport;
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadSfCapability(NodeCapability &nc)
{
    iMedia_Support_SPECS spec;
    CHECK_AND_RETURN_RET_LOG(
        loadCapability("iMedia_Surround_GetSPECS", nc.soPath + nc.soName, spec) == SUCCESS,
        ERROR, "loadSfCapability failed.");
    nc.supportedOnThisDevice = specs.currentDeviceSupport;
    nc.isSupportRealtime = specs.realTimeSupport;
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadEnvCapability(NodeCapability &nc)
{
    iMedia_Support_SPECS spec;
    CHECK_AND_RETURN_RET_LOG(
        loadCapability("iMedia_Env_GetSPECS", nc.soPath + nc.soName, spec) == SUCCESS,
        ERROR, "loadEnvCapability failed.");
    nc.supportedOnThisDevice = specs.currentDeviceSupport;
    nc.isSupportRealtime = specs.realTimeSupport;
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadAinrCapability(NodeCapability &nc)
{
    AudioAinrSpecPointer spec;
    CHECK_AND_RETURN_RET_LOG(
        loadCapability("AudioAinrGetSpec", nc.soPath + nc.soName, spec) == SUCCESS,
        ERROR, "loadAinrCapability failed.");
    nc.supportedOnThisDevice = specs->supportCurrdevice;
    nc.isSupportRealtime = specs->supportRealtimeProc;
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::loadAissCapability(NodeCapability &nc)
{
    AUDIO_INFO_LOG("loadAissCapability start.");
    std::string algoSoPath = nc.soPath + nc.soName;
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
    nc.supportedOnThisDevice = supportConfig.isSupport;
    nc.isSupportRealtime = supportConfig.isRealTime;

    dlclose(libHandle);
    libHandle = nullptr;
    AUDIO_INFO_LOG("loadAissCapability end.");
    return SUCCESS;
}

int32_t AudioSuiteCapabilities::isNodeTypeSupported(AudioNodeType nodeType, bool* isSupported)
{
    if (!isSupported) {
        AUDIO_ERR_LOG("isNodeTypeSupported isSupported is nullptr, nodeType: %{public}d.", nodeType);
        return ERR_INVALID_PARAM;
    }
    if (nodeType == NODE_TYPE_INPUT || nodeType == NODE_TYPE_OUTPUT || nodeType == NODE_TYPE_AUDIO_MIXER) {
        *isSupported = true;
        return SUCCESS;
    }
    auto it = audioSuiteCapabilities.find(nodeType);
    if (it != audioSuiteCapabilities.end()) {
        NodeCapability &nc = it->second;
        if (nc.general == "yes") {
            AUDIO_INFO_LOG("nodeType: %{public}d is general on all device.", nodeType);
            *isSupported = true;
            return SUCCESS;
        } else {
            if (getNodeCapability(nodeType, nc) == SUCCESS) {
                AUDIO_INFO_LOG("nodeType: %{public}d isSupported status is %{public}d on this device.",
                    nodeType, nc.supportedOnThisDevice);
                *isSupported = nc.supportedOnThisDevice;
                return SUCCESS;
            } else {
                AUDIO_ERR_LOG("getNodeCapability failed for node type: %{public}d.", nodeType);
                return ERR_INVALID_PARAM;
            }
        }
    } else {
        // For normal case, this nodeType must exist in audioSuiteCapabilities.
        AUDIO_ERR_LOG("unconfigured node type: %{public}d.", nodeType);
        return ERR_INVALID_PARAM;
    }
}

// This function is only provided for effect node without mixerNode.
int32_t AudioSuiteCapabilities::getNodeCapability(AudioNodeType nodeType, NodeCapability &nodeCapability)
{
    auto it = audioSuiteCapabilities.find(nodeType);
    CHECK_AND_RETURN_RET_LOG(
        it != audioSuiteCapabilities.end(), ERROR, "no such nodeType: %{public}d configured.", nodeType);
    NodeCapability &nc = it->second;
    if (!(nc.isLoaded)) {
        switch (nodeType) {
            case NODE_TYPE_AUDIO_SEPARATION:
                CHECK_AND_RETURN_RET_LOG(loadAissCapability(nc) == SUCCESS, ERROR, "loadAissCapability failed.");
                break;
            case NODE_TYPE_VOICE_BEAUTIFIER:
                CHECK_AND_RETURN_RET_LOG(loadVbCapability(nc) == SUCCESS, ERROR, "loadVbCapability failed.");
                break;
            case NODE_TYPE_EQUALIZER:
                CHECK_AND_RETURN_RET_LOG(loadEqCapability(nc) == SUCCESS, ERROR, "loadEqCapability failed.");
                break;
            case NODE_TYPE_SOUND_FIELD:
                CHECK_AND_RETURN_RET_LOG(loadSfCapability(nc) == SUCCESS, ERROR, "loadSfCapability failed.");
                break;
            case NODE_TYPE_ENVIRONMENT_EFFECT:
                CHECK_AND_RETURN_RET_LOG(loadEnvCapability(nc) == SUCCESS, ERROR, "loadEnvCapability failed.");
                break;
            case NODE_TYPE_NOISE_REDUCTION:
                CHECK_AND_RETURN_RET_LOG(loadAinrCapability(nc) == SUCCESS, ERROR, "loadAinrCapability failed.");
                break;
            default:
                AUDIO_ERR_LOG("no such nodeType: %{public}d configured.", nodeType);
                return ERROR;
        }
        nc.isLoaded = true;
    }
    nodeCapability = nc;
    return SUCCESS;
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS
