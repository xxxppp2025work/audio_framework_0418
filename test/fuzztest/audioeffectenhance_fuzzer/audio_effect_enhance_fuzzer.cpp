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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <fuzzer/FuzzedDataProvider.h>
#include "securec.h"

#include "audio_effect_log.h"
#include "audio_effect_chain.h"
#ifdef SUPPORT_OLD_ENGINE
#include "audio_effect_chain_adapter.h"
#include "audio_enhance_chain_adapter.h"
#endif
#include "audio_effect_chain_manager.h"
#include "audio_enhance_chain.h"
#include "audio_enhance_chain_manager.h"
#include "chain_pool.h"
#include "thread_handler.h"
using namespace std;

namespace OHOS {
namespace AudioStandard {
constexpr uint32_t INFOCHANNELS = 2;
constexpr uint64_t INFOCHANNELLAYOUT = 0x3;
const size_t THRESHOLD = 10;
const int32_t LIMITSIZE = 4;
const uint32_t CHANNEL_NUM = 10;
constexpr size_t MAX_LEN = 32;
constexpr const char* DEFAULT_SCENE_MOVIE = "SCENE_MOVIE";
constexpr const char* DEFAULT_SCENE_MUSIC = "SCENE_MUSIC";
constexpr const char* DEFAULT_EFFECT_MODE = "EFFECT_DEFAULT";
constexpr const char* DEFAULT_SESSION_ID  = "123456";
constexpr const char* DEFAULT_SINK_NAME   = "Speaker";

vector<EffectChain> DEFAULT_EFFECT_CHAINS = {{"EFFECTCHAIN_SPK_MUSIC", {}, ""}, {"EFFECTCHAIN_BT_MUSIC", {}, ""}};
vector<shared_ptr<AudioEffectLibEntry>> DEFAULT_EFFECT_LIBRARY_LIST = {};

EffectChainManagerParam DEFAULT_EFFECT_CHAIN_MANAGER_PARAM{
    3,
    "SCENE_DEFAULT",
    {},
    {{"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_SPEAKER", "EFFECTCHAIN_SPK_MUSIC"},
     {"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_BLUETOOTH_A2DP", "EFFECTCHAIN_BT_MUSIC"}},
    {{"effect1", "property1"}, {"effect4", "property5"}, {"effect1", "property4"}}
};

SessionEffectInfo DEFAULT_INFO = {
    DEFAULT_EFFECT_MODE,
    DEFAULT_SCENE_MOVIE,
    INFOCHANNELS,
    INFOCHANNELLAYOUT,
};

void AudioEffectChainEnhance(FuzzedDataProvider& fdp, std::shared_ptr<AudioEffectChain> audioEffectChain)
{
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MUSIC;
    }
#ifdef SENSOR_ENABLE
    std::shared_ptr<HeadTracker> headTracker = nullptr;
    headTracker = std::make_shared<HeadTracker>();
    audioEffectChain = std::make_shared<AudioEffectChain>(sceneType, headTracker);
#else
    audioEffectChain = std::make_shared<AudioEffectChain>(sceneType);
#endif

    int32_t streamUsage = fdp.ConsumeIntegral<int32_t>();
    audioEffectChain->SetStreamUsage(streamUsage);

    std::string effect = fdp.ConsumeRandomLengthString(MAX_LEN);
    std::string property = fdp.ConsumeRandomLengthString(MAX_LEN);
    audioEffectChain->SetEffectProperty(effect, property);

    audioEffectChain->UpdateEffectParam();
    audioEffectChain->UpdateMultichannelIoBufferConfigInner();

    float volume = fdp.ConsumeFloatingPoint<float>();
    audioEffectChain->GetFinalVolume();
    audioEffectChain->SetFinalVolume(volume);
}

void AudioEffectChainEnhanceFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioEffectChain> audioEffectChain = nullptr;
    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = DEFAULT_SCENE_MUSIC;
    }

#ifdef SENSOR_ENABLE
    std::shared_ptr<HeadTracker> headTracker = nullptr;
    headTracker = std::make_shared<HeadTracker>();
    audioEffectChain = std::make_shared<AudioEffectChain>(sceneType, headTracker);
#else
    audioEffectChain = std::make_shared<AudioEffectChain>(sceneType);
#endif
    std::string effectMode = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (effectMode.empty()) {
        effectMode = DEFAULT_EFFECT_MODE;
    }
    audioEffectChain->SetEffectMode(effectMode);

    std::string extraSceneType = fdp.ConsumeRandomLengthString(8);
    audioEffectChain->SetExtraSceneType(extraSceneType);

    auto sceneMin = static_cast<int>(SCENE_OTHERS);
    auto sceneMax = static_cast<int>(SCENE_COLLABORATIVE);
    AudioEffectScene currSceneType = static_cast<AudioEffectScene>(fdp.ConsumeIntegralInRange<int>(sceneMin, sceneMax));
    audioEffectChain->SetEffectCurrSceneType(currSceneType);
    AudioEffectChainEnhance(fdp, audioEffectChain);
}

void AudioEffectChainManagerEnhanceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(
        DEFAULT_EFFECT_CHAINS, DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);

    std::shared_ptr<AudioEffectVolume> audioEffectVolume = std::make_shared<AudioEffectVolume>();
    AudioEffectChainManager::GetInstance()->EffectDspVolumeUpdate(audioEffectVolume);

    std::string mainkey = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (mainkey.empty()) {
        mainkey = "audio_effect";
    }
    std::string subkey = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (subkey.empty()) {
        subkey = "update_audio_effect_type";
    }
    std::string extraSceneType = fdp.ConsumeRandomLengthString(8);
    AudioEffectChainManager::GetInstance()->UpdateParamExtra(mainkey, subkey, extraSceneType);
    AudioEffectChainManager::GetInstance()->SetSpatializationSceneTypeToChains();
    AudioEffectChainManager::GetInstance()->UpdateStreamUsage();
    AudioEffectChainManager::GetInstance()->UpdateCurrSceneTypeAndStreamUsageForDsp();

    std::string sceneType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneType.empty()) {
        sceneType = "SCENE_DEFAULT";
    }
    AudioEffectChainManager::GetInstance()->GetSceneTypeToChainCount(sceneType);

    std::set<std::string> sessions;
    size_t sessCnt = fdp.ConsumeIntegralInRange<size_t>(0, 5);
    for (size_t i = 0; i < sessCnt; ++i) {
        uint32_t sidNum = fdp.ConsumeIntegral<uint32_t>();
        sessions.insert(std::to_string(sidNum));
    }
    uint32_t maxSessionID = fdp.ConsumeIntegral<uint32_t>();
    std::string sessionID = std::to_string(fdp.ConsumeIntegral<uint32_t>());
    std::string sceneTypeMax = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneTypeMax.empty()) {
        sceneTypeMax = "EFFECT_NONE";
    }
    SessionEffectInfo sessionEffectInfo = {
        DEFAULT_EFFECT_MODE,
        DEFAULT_SCENE_MOVIE,
        INFOCHANNELS,
        INFOCHANNELLAYOUT,
    };

    AudioEffectChainManager::GetInstance()->sessionIDToEffectInfoMap_[sessionID] = sessionEffectInfo;
    std::string scenePairType = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (scenePairType.empty()) {
        scenePairType = "SCENE_MUSIC_&_DEVICE_TYPE_SPEAKER";
    }
    AudioEffectChainManager::GetInstance()->FindMaxSessionID(maxSessionID, sceneTypeMax, scenePairType, sessions);
}

void AudioEffectChainAdapterFuzzTest(FuzzedDataProvider& fdp)
{
#ifdef SUPPORT_OLD_ENGINE
    struct BufferAttr bufferAttr;
    std::string sceneTypeStr = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneTypeStr.empty()) {
        sceneTypeStr = DEFAULT_SCENE_MUSIC;
    }
    std::vector<char> sceneTypeBuf(sceneTypeStr.begin(), sceneTypeStr.end());
    sceneTypeBuf.push_back('\0');
    EffectChainManagerProcess(sceneTypeBuf.data(), &bufferAttr);

    const char* sceneTypeExist = sceneTypeStr.c_str();
    EffectChainManagerGetSceneCount(sceneTypeExist);

    std::string effectModeStr = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (effectModeStr.empty()) {
        effectModeStr = DEFAULT_EFFECT_MODE;
    }
    EffectChainManagerExist(sceneTypeExist, effectModeStr.c_str());

    const uint64_t layouts[] = { CH_LAYOUT_MONO, CH_LAYOUT_STEREO };
    auto pick = [&](void) -> uint64_t {
        size_t index = fdp.ConsumeIntegralInRange<size_t>(0, std::size(layouts) - 1);
        return layouts[index];
    };

    pa_channel_map processCm;
    uint64_t channelLayout = pick();
    ConvertChLayoutToPaChMap(channelLayout, &processCm);
    pa_channel_map processCm2;
    uint64_t channelLayout2 = pick();
    ConvertChLayoutToPaChMap(channelLayout2, &processCm2);
#endif
}

void ConvertChLayoutToPaChMapFuzzTest(FuzzedDataProvider& fdp)
{
#ifdef SUPPORT_OLD_ENGINE
    std::string sceneTypeStr = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneTypeStr.empty()) {
        sceneTypeStr = DEFAULT_SCENE_MUSIC;
    }
    const char* sceneType = sceneTypeStr.c_str();
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    EffectChainManagerInitCb(sceneType);

    const uint64_t layouts[] = {
        CH_LAYOUT_MONO,
        CH_LAYOUT_STEREO,
    };
    auto pick = [&](void) -> uint64_t {
        size_t index = fdp.ConsumeIntegralInRange<size_t>(0, std::size(layouts) - 1);
        return layouts[index];
    };

    uint64_t channelLayout = pick();
    pa_channel_map processCm;
    ConvertChLayoutToPaChMap(channelLayout, &processCm);

    uint64_t channelLayout2 = pick();
    pa_channel_map processCm2;
    ConvertChLayoutToPaChMap(channelLayout2, &processCm2);

    AudioEffectChainManager::GetInstance()->ResetInfo();
#endif
}

void EffectChainManagerDeleteSessionInfoFuzzTest(FuzzedDataProvider& fdp)
{
#ifdef SUPPORT_OLD_ENGINE
    std::string sceneTypeStr = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneTypeStr.empty()) {
        sceneTypeStr = DEFAULT_SCENE_MUSIC;
    }
    const char* sceneType = sceneTypeStr.c_str();

    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    EffectChainManagerInitCb(sceneType);

    std::string sessionStr = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sessionStr.empty()) {
        sessionStr = DEFAULT_SESSION_ID;
    }
    const char* sessionid = sessionStr.c_str();

    uint32_t packNum = fdp.ConsumeIntegral<uint32_t>();
    std::string packStr2 = fdp.ConsumeRandomLengthString(8);
    std::string packStr3 = fdp.ConsumeRandomLengthString(MAX_LEN);
    std::string packStr4 = fdp.ConsumeBool() ? "true" : "false";
    std::string packStr5 = fdp.ConsumeRandomLengthString(8);
    std::string packStr6 = fdp.ConsumeRandomLengthString(8);

    SessionInfoPack pack = {
        packNum,
        packStr2.c_str(),
        packStr3.c_str(),
        packStr4.c_str(),
        packStr5.c_str(),
        packStr6.c_str()
    };

    EffectChainManagerAddSessionInfo(sceneType, sessionid, pack);

    sceneType = nullptr;
    // Intentionally test with nullptr for fuzzing
    EffectChainManagerDeleteSessionInfo(sceneType, sessionid);
    AudioEffectChainManager::GetInstance()->ResetInfo();
#endif
}

void EffectChainManagerReturnEffectChannelInfoFuzzTest(FuzzedDataProvider& fdp)
{
#ifdef SUPPORT_OLD_ENGINE
    std::string sceneTypeStr = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (sceneTypeStr.empty()) {
        sceneTypeStr = "test_scene";
    }
    const char* sceneType = sceneTypeStr.c_str();

    uint32_t channels = fdp.ConsumeIntegral<uint32_t>();
    EffectChainManagerReturnEffectChannelInfo(sceneType, &channels, nullptr);
#endif
}

void EffectChainManagerQueryHdiSupportedChannelLayoutFuzzTest(FuzzedDataProvider& fdp)
{
#ifdef SUPPORT_OLD_ENGINE
    uint32_t channels = fdp.ConsumeIntegral<uint32_t>();
    uint64_t channelLayout = fdp.ConsumeIntegral<uint64_t>();
    // Intentionally test with nullptr for fuzzing
    EffectChainManagerQueryHdiSupportedChannelLayout(nullptr, nullptr);
    EffectChainManagerQueryHdiSupportedChannelLayout(&channels, &channelLayout);
#endif
}

void EffectChainManagerNoArgStatusFuzzTest()
{
#ifdef SUPPORT_OLD_ENGINE
    EffectChainManagerSceneCheck(nullptr, nullptr);
    EffectChainManagerGetSceneCount(nullptr);
    EffectChainManagerEffectUpdate();
    EffectChainManagerStreamUsageUpdate();
#endif
}

void AudioEnhanceChainMoreFuzzTest(FuzzedDataProvider& fdp)
{
    std::string scene = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (scene.empty()) {
        scene = "scene";
    }
    AudioEnhanceParamAdapter algoParam;
    AudioEnhanceDeviceAttr deviceAttr;
    uint64_t chainId = fdp.ConsumeIntegral<uint64_t>();
    std::shared_ptr<AudioEnhanceChain> audioEnhanceChain =
        std::make_shared<AudioEnhanceChain>(chainId, scene, ScenePriority::PRIOR_SCENE, algoParam, deviceAttr);
    if (audioEnhanceChain == nullptr) {
        return;
    }

    std::vector<uint8_t> src(LIMITSIZE);
    std::vector<uint8_t> dst(LIMITSIZE);
    uint32_t channel = CHANNEL_NUM;
    uint32_t offset = 0;
    audioEnhanceChain->DeinterleaverData(src.data(), channel, dst.data(), offset);

    EnhanceTransBuffer transBuf = {};
    transBuf.micData = dst.data();
    transBuf.micDataLen = dst.size();
    audioEnhanceChain->ApplyEnhanceChain(transBuf);

    std::vector<uint8_t> outBuf(LIMITSIZE);
    audioEnhanceChain->GetOutputDataFromChain(outBuf.data(), outBuf.size());
}

void AudioEnhanceChainSetParaFuzzTest(FuzzedDataProvider& fdp)
{
    std::string scene = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (scene.empty()) {
        scene = "RECORD";
    }
    AudioEnhanceParamAdapter algoParam = {};
    AudioEnhanceDeviceAttr deviceAttr = {};
    uint64_t chainId = fdp.ConsumeIntegral<uint64_t>();
    std::shared_ptr<AudioEnhanceChain> audioEnhanceChain =
        std::make_shared<AudioEnhanceChain>(chainId, scene, ScenePriority::NORMAL_SCENE, algoParam, deviceAttr);
    if (audioEnhanceChain == nullptr) {
        return;
    }

    std::vector<EnhanceModulePara> moduleParas;
    audioEnhanceChain->CreateAllEnhanceModule(moduleParas);

    std::string inputDevice = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (inputDevice.empty()) {
        inputDevice = "inputDevice";
    }
    std::string deviceName = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (deviceName.empty()) {
        deviceName = "deviceName";
    }
    audioEnhanceChain->SetInputDevice(inputDevice, deviceName);

    std::string effect = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (effect.empty()) {
        effect = "voip_up";
    }
    std::string prop = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (prop.empty()) {
        prop = "test_prop";
    }
    audioEnhanceChain->SetEnhanceProperty(effect, prop);

    bool isMute = fdp.ConsumeBool();
    uint32_t systemVol = fdp.ConsumeIntegral<uint32_t>();
    audioEnhanceChain->SetEnhanceParam(isMute, systemVol);

    uint32_t foldState = fdp.ConsumeIntegral<uint32_t>();
    audioEnhanceChain->SetFoldState(foldState);

    audioEnhanceChain->SetThreadHandler(nullptr);
    audioEnhanceChain->InitCommand();
}

void AudioEnhanceChainGetParaFuzzTest(FuzzedDataProvider& fdp)
{
    std::string scene = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (scene.empty()) {
        scene = "VOIP_UP";
    }
    AudioEnhanceParamAdapter algoParam = {};
    AudioEnhanceDeviceAttr deviceAttr = {};
    uint64_t chainId = fdp.ConsumeIntegral<uint64_t>();
    std::shared_ptr<AudioEnhanceChain> audioEnhanceChain =
        std::make_shared<AudioEnhanceChain>(chainId, scene, ScenePriority::NORMAL_SCENE, algoParam, deviceAttr);
    if (audioEnhanceChain == nullptr) {
        return;
    }

    audioEnhanceChain->IsEmptyEnhanceHandles();
    audioEnhanceChain->GetChainId();
    audioEnhanceChain->GetScenePriority();

    AudioBufferConfig micConfig = {};
    AudioBufferConfig ecConfig = {};
    AudioBufferConfig micRefConfig = {};
    audioEnhanceChain->GetAlgoConfig(micConfig, ecConfig, micRefConfig);
}

void ChainPoolFuzzTest(FuzzedDataProvider& fdp)
{
    ChainPool::GetInstance().AddChain(nullptr);

    std::string scene = fdp.ConsumeRandomLengthString(MAX_LEN);
    if (scene.empty()) {
        scene = "TRANS";
    }
    AudioEnhanceParamAdapter algoParam = {};
    AudioEnhanceDeviceAttr deviceAttr = {};
    uint64_t chainId = fdp.ConsumeIntegral<uint64_t>();
    std::shared_ptr<AudioEnhanceChain> audioEnhanceChain =
        std::make_shared<AudioEnhanceChain>(chainId, scene, ScenePriority::NORMAL_SCENE, algoParam, deviceAttr);

    ChainPool::GetInstance().AddChain(audioEnhanceChain);
    ChainPool::GetInstance().GetChainById(chainId);
    ChainPool::GetInstance().GetAllChain();
    ChainPool::GetInstance().DeleteChain(chainId);
}

void ThreadHandlerFuzzTest(FuzzedDataProvider& fdp)
{
    std::string name = fdp.ConsumeRandomLengthString(16);
    if (name.empty()) {
        name = "test_thread";
    }
    auto handler = ThreadHandler::NewInstance(name);
    if (handler == nullptr) {
        return;
    }

    auto task1 = []() {
        AUDIO_INFO_LOG("execute task 1");
    };
    handler->PostTask(task1);

    auto task2 = []() {
        AUDIO_INFO_LOG("execute task 2");
    };
    handler->EnsureTask(task2);
}

void AudioEnhanceChainManagerMoreFuzzTest(FuzzedDataProvider& fdp)
{
    AudioEnhanceChainManager *audioEnhanceChainMananger = AudioEnhanceChainManager::GetInstance();

    const uint32_t bufferLen = fdp.ConsumeIntegralInRange<uint32_t>(0, 2048);
    std::vector<uint8_t> dummyData(bufferLen, 0x08);
    EnhanceTransBuffer transBuf = {};
    transBuf.micData = dummyData.data();
    transBuf.micDataLen = dummyData.size();

    uint64_t sceneKeyCode = fdp.ConsumeIntegral<uint64_t>();
    audioEnhanceChainMananger->ApplyEnhanceChainById(sceneKeyCode, transBuf);

    std::vector<uint8_t> output(bufferLen);
    audioEnhanceChainMananger->GetChainOutputDataById(sceneKeyCode, output.data(), output.size());
}

void AudioEnhanceChainAdapterMoreFuzzTest(FuzzedDataProvider& fdp)
{
#ifdef SUPPORT_OLD_ENGINE
    void *data = nullptr;
    uint32_t length = fdp.ConsumeIntegral<uint32_t>();
    CopyToEnhanceBufferAdapter(data, length);
    CopyEcdataToEnhanceBufferAdapter(data, length);
    CopyMicRefdataToEnhanceBufferAdapter(data, length);
    CopyFromEnhanceBufferAdapter(data, length);

    uint64_t sceneKeyCode = fdp.ConsumeIntegral<uint64_t>();
    EnhanceChainManagerProcess(sceneKeyCode, length);

    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    EnhanceChainManagerProcessDefault(captureId, length);
#endif
}

using FuzzFunc = void (*)(FuzzedDataProvider&);

FuzzFunc g_fuzzFuncs[] = {
    AudioEffectChainEnhanceFuzzTest,
    AudioEffectChainManagerEnhanceFuzzTest,
    AudioEffectChainAdapterFuzzTest,
    ConvertChLayoutToPaChMapFuzzTest,
    EffectChainManagerDeleteSessionInfoFuzzTest,
    EffectChainManagerReturnEffectChannelInfoFuzzTest,
    EffectChainManagerQueryHdiSupportedChannelLayoutFuzzTest,
    AudioEnhanceChainMoreFuzzTest,
    AudioEnhanceChainManagerMoreFuzzTest,
    AudioEnhanceChainAdapterMoreFuzzTest,
    AudioEnhanceChainSetParaFuzzTest,
    AudioEnhanceChainGetParaFuzzTest,
    ChainPoolFuzzTest,
    ThreadHandlerFuzzTest,
};


bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }
    FuzzedDataProvider fdp(rawData, size);

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    const uint32_t len = std::size(g_fuzzFuncs);
    if (len > 0) {
        g_fuzzFuncs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }
    return true;
}
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::EffectChainManagerNoArgStatusFuzzTest();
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
