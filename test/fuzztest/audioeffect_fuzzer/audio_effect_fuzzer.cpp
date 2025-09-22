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

#include <chrono>
#include <thread>
#include <fstream>
#include <fuzzer/FuzzedDataProvider.h>
#include "audio_effect.h"
#include "audio_utils.h"
#include "audio_effect_log.h"
#include "audio_effect_chain_manager.h"
#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

constexpr uint32_t INFOCHANNELS = 2;
constexpr uint64_t INFOCHANNELLAYOUT = 0x3;
const size_t THRESHOLD = 10;
constexpr size_t MAX_LEN = 32;
constexpr const char* DEFAULT_SCENE_MOVIE = "SCENE_MOVIE";
constexpr const char* DEFAULT_SCENE_MUSIC = "SCENE_MUSIC";
constexpr const char* DEFAULT_EFFECT_MODE = "EFFECT_DEFAULT";
constexpr const char* DEFAULT_SESSION_ID = "123456";
constexpr const char* DEFAULT_SINK_NAME = "Speaker";

vector<EffectChain> DEFAULT_EFFECT_CHAINS = {{"EFFECTCHAIN_SPK_MUSIC", {}, ""}, {"EFFECTCHAIN_BT_MUSIC", {}, ""}};
EffectChainManagerParam DEFAULT_MAP{
    3,
    "SCENE_DEFAULT",
    {},
    {{"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_SPEAKER", "EFFECTCHAIN_SPK_MUSIC"},
        {"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_BLUETOOTH_A2DP", "EFFECTCHAIN_BT_MUSIC"}},
    {{"effect1", "property1"}, {"effect4", "property5"}, {"effect1", "property4"}}
};

vector<shared_ptr<AudioEffectLibEntry>> DEFAULT_EFFECT_LIBRARY_LIST = {};
SessionEffectInfo DEFAULT_INFO = {
    DEFAULT_EFFECT_MODE,
    DEFAULT_SCENE_MOVIE,
    INFOCHANNELS,
    INFOCHANNELLAYOUT,
};

using TestFuncs = void (*)(FuzzedDataProvider&);

void InitAudioEffectChainManagerFuzzTest(FuzzedDataProvider& fdp)
{
    std::string effectMode = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (effectMode.empty()) {
        effectMode = DEFAULT_EFFECT_MODE;
    }
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MOVIE;
    }

    auto sceneMin = static_cast<int>(SCENE_OTHERS);
    auto sceneMax = static_cast<int>(SCENE_COLLABORATIVE);
    AudioEffectScene currSceneType = static_cast<AudioEffectScene>(fdp.ConsumeIntegralInRange<int>(sceneMin, sceneMax));

    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->CreateAudioEffectChainDynamic(sceneType);
    AudioEffectChainManager::GetInstance()->ExistAudioEffectChain(sceneType, effectMode);
    AudioEffectChainManager::GetInstance()->SetHdiParam(currSceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void CheckAndAddSessionIDFuzzTest(FuzzedDataProvider& fdp)
{
    std::string sessionID = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionID.empty()) {
        sessionID = DEFAULT_SESSION_ID;
    }

    AudioEffectChainManager::GetInstance()->CheckAndAddSessionID(sessionID);
    AudioEffectChainManager::GetInstance()->CheckAndRemoveSessionID(sessionID);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void CheckAndRemoveSessionIDFuzzTest(FuzzedDataProvider& fdp)
{
    std::string sessionID = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionID.empty()) {
        sessionID = DEFAULT_SESSION_ID;
    }

    AudioEffectChainManager::GetInstance()->CheckAndRemoveSessionID(sessionID);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void ReleaseAudioEffectChainDynamicFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(
        DEFAULT_EFFECT_CHAINS, DEFAULT_MAP, DEFAULT_EFFECT_LIBRARY_LIST);

    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MOVIE;
    }

    AudioEffectChainManager::GetInstance()->CreateAudioEffectChainDynamic(sceneType);
    AudioEffectChainManager::GetInstance()->ReleaseAudioEffectChainDynamic(sceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void ApplyAudioEffectChainFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(
        DEFAULT_EFFECT_CHAINS, DEFAULT_MAP, DEFAULT_EFFECT_LIBRARY_LIST);

    int numChans = fdp.ConsumeIntegral<int>();
    int frameLen = fdp.ConsumeIntegral<int>();

    size_t inCount = fdp.ConsumeIntegralInRange<size_t>(0, 1024);
    size_t outCount = fdp.ConsumeIntegralInRange<size_t>(0, 1024);
    std::vector<float> inVec(inCount);
    std::vector<float> outVec(outCount);
    float* bufIn = inVec.empty() ? nullptr : inVec.data();
    float* bufOut = outVec.empty() ? nullptr : outVec.data();

    uint32_t outChannels = INFOCHANNELS;
    uint64_t outChannelLayout = INFOCHANNELLAYOUT;

    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MOVIE;
    }

    AudioEffectChainManager::GetInstance()->CreateAudioEffectChainDynamic(sceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void SetOutputDeviceSinkFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    int32_t device = fdp.ConsumeIntegral<int32_t>();
    std::string sinkName = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sinkName.empty()) {
        sinkName = DEFAULT_SINK_NAME;
    }

    AudioEffectChainManager::GetInstance()->SetOutputDeviceSink(device, sinkName);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void CombinedStatusQueryFuzzTest()
{
    AudioEffectChainManager::GetInstance()->GetDeviceTypeName();
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->deviceType_ = DEVICE_TYPE_SPEAKER;

    AudioEffectChainManager::GetInstance()->spkOffloadEnabled_ = false;
    AudioEffectChainManager::GetInstance()->SetSpkOffloadState();
    AudioEffectChainManager::GetInstance()->GetOffloadEnabled();
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void UpdateMultichannelConfigFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    std::string scene1 = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (scene1.empty()) {
        scene1 = DEFAULT_SCENE_MOVIE;
    }
    AudioEffectChainManager::GetInstance()->CreateAudioEffectChainDynamic(scene1);
    std::string scene2 = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (scene2.empty()) {
        scene2 = DEFAULT_SCENE_MOVIE;
    }
    AudioEffectChainManager::GetInstance()->UpdateMultichannelConfig(scene2);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void UpdateSpatializationStateFuzzTest(FuzzedDataProvider& fdp)
{
    bool spatializationEnabled = fdp.ConsumeBool();
    bool headTrackingEnabled = fdp.ConsumeBool();
    AudioSpatializationState spatializationState = { spatializationEnabled, headTrackingEnabled };
    AudioEffectChainManager::GetInstance()->headTrackingEnabled_ = true;
    AudioEffectChainManager::GetInstance()->btOffloadEnabled_ = true;
    AudioEffectChainManager::GetInstance()->UpdateSpatializationState(spatializationState);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void SetHdiParamFuzzTest(FuzzedDataProvider& fdp)
{
    auto sceneMin = static_cast<int>(SCENE_OTHERS);
    auto sceneMax = static_cast<int>(SCENE_COLLABORATIVE);
    AudioEffectScene currSceneType = static_cast<AudioEffectScene>(fdp.ConsumeIntegralInRange<int>(sceneMin, sceneMax));

    AudioEffectChainManager::GetInstance()->SetHdiParam(currSceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void SessionInfoMapAddFuzzTest(FuzzedDataProvider& fdp)
{
    std::string sessionID = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionID.empty()) {
        sessionID = DEFAULT_SESSION_ID;
    }
    AudioEffectChainManager::GetInstance()->SessionInfoMapAdd(sessionID, DEFAULT_INFO);
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MOVIE;
    }
    AudioEffectChainManager::GetInstance()->SessionInfoMapDelete(sceneType, sessionID);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void SessionInfoMapDeleteFuzzTest(FuzzedDataProvider& fdp)
{
    std::string sessionID = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionID.empty()) {
        sessionID = DEFAULT_SESSION_ID;
    }
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MOVIE;
    }

    AudioEffectChainManager::GetInstance()->SessionInfoMapDelete(sceneType, sessionID);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void ReturnEffectChannelInfoFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t channels = fdp.ConsumeIntegral<uint32_t>();
    uint64_t channelLayout = fdp.ConsumeIntegral<uint64_t>();
    std::string sessionID = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionID.empty()) {
        sessionID = DEFAULT_SESSION_ID;
    }
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(
        DEFAULT_EFFECT_CHAINS, DEFAULT_MAP, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MOVIE;
    }
    AudioEffectChainManager::GetInstance()->CreateAudioEffectChainDynamic(sceneType);
    AudioEffectChainManager::GetInstance()->SessionInfoMapAdd(sessionID, DEFAULT_INFO);

    AudioEffectChainManager::GetInstance()->ReturnEffectChannelInfo(DEFAULT_SCENE_MOVIE, channels,
        channelLayout);

    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void ReturnMultiChannelInfoFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t channels = fdp.ConsumeIntegral<uint32_t>();
    uint64_t channelLayout = fdp.ConsumeIntegral<uint64_t>();
    std::string sessionID = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionID.empty()) {
        sessionID = DEFAULT_SESSION_ID;
    }

    AudioEffectChainManager::GetInstance()->SessionInfoMapAdd(sessionID, DEFAULT_INFO);
    AudioEffectChainManager::GetInstance()->ReturnMultiChannelInfo(&channels, &channelLayout);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void EffectRotationUpdateFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t rotationState = fdp.ConsumeIntegral<uint32_t>();
    AudioEffectChainManager::GetInstance()->EffectRotationUpdate(rotationState);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void GetLatencyFuzzTest(FuzzedDataProvider& fdp)
{
    std::string sessionID = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionID.empty()) {
        sessionID = DEFAULT_SESSION_ID;
    }
    AudioEffectChainManager::GetInstance()->SessionInfoMapAdd(sessionID, DEFAULT_INFO);
    AudioEffectChainManager::GetInstance()->GetLatency(sessionID);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void SetSpatializationSceneTypeFuzzTest(FuzzedDataProvider& fdp)
{
    auto minV = static_cast<int>(SPATIALIZATION_SCENE_TYPE_DEFAULT);
    auto maxV = static_cast<int>(SPATIALIZATION_SCENE_TYPE_MAX);
    AudioSpatializationSceneType spatializationSceneType =
        static_cast<AudioSpatializationSceneType>(fdp.ConsumeIntegralInRange<int>(minV, maxV));

    AudioEffectChainManager::GetInstance()->SetSpatializationSceneType(spatializationSceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void UpdateSpkOffloadEnabledFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->spkOffloadEnabled_ = fdp.ConsumeBool();
    AudioEffectChainManager::GetInstance()->UpdateDefaultAudioEffect();
    AudioEffectChainManager::GetInstance()->deviceType_ = DEVICE_TYPE_SPEAKER;
    AudioEffectChainManager::GetInstance()->GetOffloadEnabled();
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void UpdateDeviceInfoFuzzTest(FuzzedDataProvider& fdp)
{
    int32_t device = fdp.ConsumeIntegral<int32_t>();
    std::string sinkName = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sinkName.empty()) {
        sinkName = DEFAULT_SINK_NAME;
    }

    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->isInitialized_ = fdp.ConsumeBool();
    AudioEffectChainManager::GetInstance()->deviceType_ = DEVICE_TYPE_SPEAKER;
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->UpdateDeviceInfo(device, sinkName);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void CheckAndReleaseCommonEffectChainFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->isDefaultEffectChainExisted_ = fdp.ConsumeBool();
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MUSIC;
    }

    AudioEffectChainManager::GetInstance()->CheckAndReleaseCommonEffectChain(sceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void UpdateCurrSceneTypeFuzzTest(FuzzedDataProvider& fdp)
{
    auto sceneMin = static_cast<int>(SCENE_OTHERS);
    auto sceneMax = static_cast<int>(SCENE_COLLABORATIVE);
    AudioEffectScene currSceneType = static_cast<AudioEffectScene>(fdp.ConsumeIntegralInRange<int>(sceneMin, sceneMax));

    bool spatializationEnabled = fdp.ConsumeBool();
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MUSIC;
    }
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(
        DEFAULT_EFFECT_CHAINS, DEFAULT_MAP, DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->spatializationEnabled_ = spatializationEnabled;
    AudioEffectChainManager::GetInstance()->UpdateCurrSceneType(currSceneType, sceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void CheckSceneTypeMatchFuzzTest(FuzzedDataProvider& fdp)
{
    std::string sinkSceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sinkSceneType.empty()) {
        sinkSceneType = DEFAULT_SCENE_MUSIC;
    }
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MUSIC;
    }

    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->CheckSceneTypeMatch(sinkSceneType, sceneType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

void UpdateSpatialDeviceTypeFuzzTest(FuzzedDataProvider& fdp)
{
    auto minV = static_cast<int>(EARPHONE_TYPE_NONE);
    auto maxV = static_cast<int>(EARPHONE_TYPE_OTHERS);
    AudioSpatialDeviceType spatialDeviceType =
        static_cast<AudioSpatialDeviceType>(fdp.ConsumeIntegralInRange<int>(minV, maxV));

    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);
    AudioEffectChainManager::GetInstance()->UpdateSpatialDeviceType(spatialDeviceType);
    AudioEffectChainManager::GetInstance()->ResetInfo();
}

TestFuncs g_testFuncs[] = {
    InitAudioEffectChainManagerFuzzTest,
    CheckAndAddSessionIDFuzzTest,
    CheckAndRemoveSessionIDFuzzTest,
    ApplyAudioEffectChainFuzzTest,
    SetOutputDeviceSinkFuzzTest,
    UpdateMultichannelConfigFuzzTest,
    UpdateSpatializationStateFuzzTest,
    SetHdiParamFuzzTest,
    SessionInfoMapAddFuzzTest,
    SessionInfoMapDeleteFuzzTest,
    ReturnEffectChannelInfoFuzzTest,
    ReturnMultiChannelInfoFuzzTest,
    EffectRotationUpdateFuzzTest,
    GetLatencyFuzzTest,
    SetSpatializationSceneTypeFuzzTest,
    UpdateSpkOffloadEnabledFuzzTest,
    UpdateDeviceInfoFuzzTest,
    CheckAndReleaseCommonEffectChainFuzzTest,
    UpdateCurrSceneTypeFuzzTest,
    CheckSceneTypeMatchFuzzTest,
    UpdateSpatialDeviceTypeFuzzTest
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }
    FuzzedDataProvider fdp(rawData, size);

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    const uint32_t len = std::size(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }
    return true;
}
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::CombinedStatusQueryFuzzTest();
    return 0;
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
