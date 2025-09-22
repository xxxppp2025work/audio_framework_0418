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

#include <fuzzer/FuzzedDataProvider.h>
#include <cstddef>
#include <cstdint>
#include "securec.h"

#include "audio_effect.h"
#include "audio_effect_chain.h"
#include "audio_effect_log.h"
#include "audio_effect_chain_manager.h"
#ifdef SUPPORT_OLD_ENGINE
#include "audio_effect_chain_adapter.h"
#include "audio_enhance_chain_adapter.h"
#endif
#include "audio_enhance_chain_manager.h"
#include "audio_enhance_chain_manager_impl.h"
#include "audio_errors.h"
#include "audio_head_tracker.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

constexpr uint32_t INFOCHANNELS = 2;
constexpr uint64_t INFOCHANNELLAYOUT = 0x3;
const uint32_t AUDIOEFFECTSCENE_LENGTH = 6;
const int32_t DEFAULT_RATE = 48000;
const int32_t DEFAULT_CHANNEL = 4;
const int32_t DEFAULT_FORMAT = 1;
const int32_t MAX_EXTRA_NUM = 3;
static std::shared_ptr<FuzzedDataProvider> dataProvider = nullptr;
constexpr size_t STRING_MAX_LENGTH = 128;
const size_t THRESHOLD = 10;
const static int32_t NUM_TWO = 2;
const uint32_t MIN_CHANNEL = 1;
const uint32_t MAX_CHANNEL = 8;
const uint32_t MIN_CHANNELLAYOUT = 1;
const uint32_t MAX_CHANNELLAYOUT = 255;

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

vector<EffectChain> DEFAULT_EFFECT_CHAINS = {{"EFFECTCHAIN_SPK_MUSIC", {}, ""}, {"EFFECTCHAIN_BT_MUSIC", {}, ""}};
vector<shared_ptr<AudioEffectLibEntry>> DEFAULT_EFFECT_LIBRARY_LIST = {};
EffectChainManagerParam DEFAULT_MAP{
    3,
    "SCENE_DEFAULT",
    {},
    {{"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_SPEAKER", "EFFECTCHAIN_SPK_MUSIC"},
        {"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_BLUETOOTH_A2DP", "EFFECTCHAIN_BT_MUSIC"}},
    {{"effect1", "property1"}, {"effect4", "property5"}, {"effect1", "property4"}}
};

EffectChainManagerParam DEFAULT_EFFECT_CHAIN_MANAGER_PARAM{
    3,
    "SCENE_DEFAULT",
    {},
    {{"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_SPEAKER", "EFFECTCHAIN_SPK_MUSIC"},
        {"SCENE_MOVIE_&_EFFECT_DEFAULT_&_DEVICE_TYPE_BLUETOOTH_A2DP", "EFFECTCHAIN_BT_MUSIC"}},
    {{"effect1", "property1"}, {"effect4", "property5"}, {"effect1", "property4"}}
};

SessionEffectInfo DEFAULT_INFO = {
    "EFFECT_DEFAULT",
    "SCENE_MOVIE",
    INFOCHANNELS,
    INFOCHANNELLAYOUT,
};

std::string GenerateNumString()
{
    std::string numStr;
    size_t minNumStringLen = 1;
    size_t maxNumStringLen = 5;
    size_t len = dataProvider->ConsumeIntegralInRange<size_t>(minNumStringLen, maxNumStringLen);
    const std::string DIGITS = "0123456789";
    for (size_t i = 0; i < len; ++i) {
        size_t index = dataProvider->ConsumeIntegralInRange<size_t>(0, DIGITS.size() - 1);
        numStr += DIGITS[index];
    }
    return numStr;
}

#ifdef SUPPORT_OLD_ENGINE
void EffectChainManagerInitCbFuzzTest()
{
    AudioEffectChainManager::GetInstance()->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS, DEFAULT_MAP,
        DEFAULT_EFFECT_LIBRARY_LIST);

    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    EffectChainManagerInitCb(sceneType.c_str());
    std::string sessionid = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    EffectChainManagerCreateCb(sceneType.c_str(), sessionid.c_str());
    std::string sinkSceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    EffectChainManagerSceneCheck(sinkSceneType.c_str(), sceneType.c_str());
    EffectChainManagerCheckEffectOffload();
    EffectChainManagerReleaseCb(sceneType.c_str(), sessionid.c_str());
    EffectChainManagerVolumeUpdate(sessionid.c_str());
}

void EffectChainManagerSessionInfoFuzzTest()
{
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    EffectChainManagerInitCb(sceneType.c_str());

    uint32_t channels = dataProvider->ConsumeIntegral<uint32_t>();
    std::string channelLayout = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string sceneMode = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string spatializationEnabled = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string streamUsage = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string systemVolumeType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    SessionInfoPack pack = {
        channels,
        channelLayout.c_str(),
        sceneMode.c_str(),
        spatializationEnabled.c_str(),
        streamUsage.c_str(),
        systemVolumeType.c_str()
    };
    std::string sessionID = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    EffectChainManagerAddSessionInfo(sceneType.c_str(), sessionID.c_str(), pack);
    EffectChainManagerDeleteSessionInfo(sceneType.c_str(), sessionID.c_str());
    uint32_t processChannels = dataProvider->ConsumeIntegral<uint32_t>();
    uint64_t processChannelLayout = dataProvider->ConsumeIntegral<uint64_t>();
    EffectChainManagerReturnEffectChannelInfo(sceneType.c_str(), &processChannels, &processChannelLayout);
}

void EffectChainManagerMultiChannelFuzzTest()
{
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    EffectChainManagerInitCb(sceneType.c_str());

    uint32_t processChannels = dataProvider->ConsumeIntegral<uint32_t>();
    uint64_t processChannelLayout = dataProvider->ConsumeIntegral<uint64_t>();
    EffectChainManagerReturnMultiChannelInfo(&processChannels, &processChannelLayout);
    EffectChainManagerMultichannelUpdate(sceneType.c_str());
}

void AudioEnhanceChainManagerFuzzTest(AudioEnhanceChainManager *audioEnhanceChainMananger)
{
    AudioEnhancePropertyArray propertyArray;
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(STREAM_DEFAULT, STREAM_ALL));
    float systemVol = dataProvider->ConsumeFloatingPointInRange<float>(0.0f, 1.0f);
    audioEnhanceChainMananger->SetVolumeInfo(volumeType, systemVol);
    bool isMute = dataProvider->ConsumeBool();
    audioEnhanceChainMananger->SetMicrophoneMuteInfo(isMute);
    uint32_t renderId = dataProvider->ConsumeIntegral<uint32_t>();
    DeviceType newDeviceType = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    audioEnhanceChainMananger->SetOutputDevice(renderId, newDeviceType);
    audioEnhanceChainMananger->GetAudioEnhanceProperty(propertyArray);
    audioEnhanceChainMananger->ResetInfo();
    uint32_t captureId = dataProvider->ConsumeIntegral<uint32_t>();
    audioEnhanceChainMananger->SetInputDevice(captureId, newDeviceType);
    uint32_t sessionId = dataProvider->ConsumeIntegral<uint32_t>();
    float streamVol = dataProvider->ConsumeFloatingPointInRange<float>(0.0f, 1.0f);
    audioEnhanceChainMananger->SetStreamVolumeInfo(sessionId, streamVol);
    std::string mainKey = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string subKey = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string extraSceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEnhanceChainMananger->UpdateExtraSceneType(mainKey, subKey, extraSceneType);
    audioEnhanceChainMananger->SendInitCommand();
}

void AudioEnhanceChainManagerCreateFuzzTest(AudioEnhanceChainManager *manager)
{
    uint64_t sceneKeyCode = dataProvider->ConsumeIntegral<uint64_t>();
    AudioEnhanceDeviceAttr deviceAttr = {};
    manager->CreateAudioEnhanceChainDynamic(sceneKeyCode, deviceAttr);

    AudioBufferConfig micConfig = {};
    AudioBufferConfig ecConfig = {};
    AudioBufferConfig micRefConfig = {};
    manager->AudioEnhanceChainGetAlgoConfig(sceneKeyCode, micConfig, ecConfig, micRefConfig);

    const uint32_t bufLen = dataProvider->ConsumeIntegralInRange<uint32_t>(0, UINT8_MAX);
    std::vector<uint8_t> input(bufLen);
    std::vector<uint8_t> output(bufLen);
    EnhanceTransBuffer transBuf = {};
    transBuf.micData = input.data();
    transBuf.micDataLen = input.size();
    manager->ApplyEnhanceChainById(sceneKeyCode, transBuf);
    manager->GetChainOutputDataById(sceneKeyCode, output.data(), output.size());

    manager->ReleaseAudioEnhanceChainDynamic(sceneKeyCode);
}

void AudioEnhanceChainManagerPropertyFuzzTest(AudioEnhanceChainManager *manager)
{
    DeviceType deviceType = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));

    AudioEffectPropertyArrayV3 propV3Array = {};
    manager->SetAudioEnhanceProperty(propV3Array, deviceType);
    manager->GetAudioEnhanceProperty(propV3Array, deviceType);

    AudioEnhancePropertyArray propArray = {};
    manager->SetAudioEnhanceProperty(propArray, deviceType);
    manager->GetAudioEnhanceProperty(propArray, deviceType);
}

void AudioEnhanceChainFuzzTest()
{
    EffectChainManagerParam managerParam;
    managerParam.maxExtraNum = MAX_EXTRA_NUM;
    managerParam.defaultSceneName = "SCENE_DEFAULT";
    managerParam.priorSceneList = {};
    managerParam.sceneTypeToChainNameMap = {{"SCENE_RECORD_&_ENHANCE_DEFAULT_&_DEVICE_TYPE_MIC", "EFFECTCHAIN_RECORD"}};
    managerParam.effectDefaultProperty = {
        {"effect1", "property1"}, {"effect2", "property2"}, {"effect3", "property3"}
    };
    std::vector<std::shared_ptr<AudioEffectLibEntry>> enhanceLibraryList;
    enhanceLibraryList = {};
    AudioEnhanceChainManager *audioEnhanceChainMananger = AudioEnhanceChainManager::GetInstance();
    EffectChain testChain;
    testChain.name = "EFFECTCHAIN_RECORD";
    testChain.apply = {"record"};
    std::vector<EffectChain> enhanceChains;
    enhanceChains.emplace_back(testChain);
    audioEnhanceChainMananger->InitAudioEnhanceChainManager(enhanceChains, managerParam, enhanceLibraryList);
    DeviceAttrAdapter validAdapter = {DEFAULT_RATE, DEFAULT_CHANNEL, DEFAULT_FORMAT, true,
        DEFAULT_RATE, DEFAULT_CHANNEL, DEFAULT_FORMAT, true, DEFAULT_RATE, DEFAULT_CHANNEL, DEFAULT_FORMAT};
    EnhanceChainManagerCreateCb(AUDIOEFFECTSCENE_LENGTH, &validAdapter);
    EnhanceChainManagerReleaseCb(AUDIOEFFECTSCENE_LENGTH);
    EnhanceChainManagerExist(AUDIOEFFECTSCENE_LENGTH);
    pa_sample_spec micSpec;
    pa_sample_spec ecSpec;
    pa_sample_spec micRefSpec;
    pa_sample_spec_init(&micSpec);
    pa_sample_spec_init(&ecSpec);
    pa_sample_spec_init(&micRefSpec);
    EnhanceChainManagerCreateCb(AUDIOEFFECTSCENE_LENGTH, &validAdapter);
    EnhanceChainManagerGetAlgoConfig(AUDIOEFFECTSCENE_LENGTH, &micSpec, &ecSpec, &micRefSpec);
    EnhanceChainManagerIsEmptyEnhanceChain();
    EnhanceChainManagerInitEnhanceBuffer();
    EnhanceChainManagerSendInitCommand();
    const char *invalidScene = "SCENE_RECORD";
    uint64_t sceneTypeCode = dataProvider->ConsumeIntegral<uint64_t>();
    GetSceneTypeCode(invalidScene, &sceneTypeCode);
    AudioEnhanceChainManagerFuzzTest(audioEnhanceChainMananger);
    AudioEnhanceChainManagerCreateFuzzTest(audioEnhanceChainMananger);
    AudioEnhanceChainManagerPropertyFuzzTest(audioEnhanceChainMananger);
}
#endif // SUPPORT_OLD_ENGINE

void AudioEffectChainManagerFirst(std::shared_ptr<AudioEffectChain> audioEffectChain)
{
    audioEffectChain->IsEmptyEffectHandles();
    uint32_t channels = dataProvider->ConsumeIntegral<uint32_t>();
    uint64_t channelLayout = dataProvider->ConsumeIntegral<uint64_t>();
    audioEffectChain->UpdateBufferConfig(channels, channelLayout);
    audioEffectChain->UpdateMultichannelIoBufferConfig(channels, channelLayout);
    std::string sceneMode = "";
    AudioEffectConfig ioBufferConfig;
    audioEffectChain->StoreOldEffectChainInfo(sceneMode, ioBufferConfig);
}

void AudioEffectChainFuzzTest()
{
    std::shared_ptr<AudioEffectChain> audioEffectChain = nullptr;
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
#ifdef SENSOR_ENABLE
    std::shared_ptr<HeadTracker> headTracker = nullptr;
    headTracker = std::make_shared<HeadTracker>();
    CHECK_AND_RETURN(headTracker != nullptr);
    audioEffectChain = std::make_shared<AudioEffectChain>(sceneType, headTracker);
#else
    audioEffectChain = std::make_shared<AudioEffectChain>(sceneType);
#endif
    CHECK_AND_RETURN(audioEffectChain != nullptr);
    std::string mode = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEffectChain->SetEffectMode(mode);
    std::string extraSceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEffectChain->SetExtraSceneType(extraSceneType);
    AudioEffectScene currSceneType = static_cast<AudioEffectScene>(
        dataProvider->ConsumeIntegralInRange<int32_t>(SCENE_OTHERS, SCENE_COLLABORATIVE));
    audioEffectChain->SetEffectCurrSceneType(currSceneType);
    AudioEffectChainManagerFirst(audioEffectChain);
}

void AudioEffectChainGetOutputChannelInfoFuzzTest()
{
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string sceneTypeAndDeviceKey  = sceneType + "_&_" + "DEVICE_TYPE_SPEAKER";
    std::shared_ptr<AudioEffectChain> audioEffectChain = nullptr;
    #ifdef SENSOR_ENABLE
        std::shared_ptr<HeadTracker> headTracker = nullptr;
        headTracker = std::make_shared<HeadTracker>();
        CHECK_AND_RETURN(headTracker != nullptr);
        audioEffectChain = std::make_shared<AudioEffectChain>(sceneType, headTracker);
    #else
        audioEffectChain = std::make_shared<AudioEffectChain>(sceneType);
    #endif
    CHECK_AND_RETURN(audioEffectChain != nullptr);
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    uint32_t channels;
    uint64_t channelLayout;
    audioEffectChainManager->GetOutputChannelInfo(sceneType, channels, channelLayout);
}

void AudioEffectChainStreamVolumeUpdateFuzzTest()
{
    std::string sessionIDString = GenerateNumString();
    float streamVolume = dataProvider->ConsumeFloatingPointInRange<float>(0.0f, 1.0f);
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->StreamVolumeUpdate(sessionIDString, streamVolume);
}

void AudioEffectChainQueryHdiSupportedChannelInfoFuzzTest()
{
    uint32_t channels = dataProvider->ConsumeIntegral<uint32_t>();
    uint64_t channelLayout = dataProvider->ConsumeIntegral<uint64_t>();
    SessionEffectInfo sessionEffectInfo;
    sessionEffectInfo.channelLayout = dataProvider->ConsumeIntegral<uint64_t>();
    sessionEffectInfo.channels = dataProvider->ConsumeIntegral<uint32_t>();
    std::set<std::string> sceneType = {
        dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH)
    };
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->isInitialized_ = dataProvider->ConsumeBool();
    std::string sessionID = GenerateNumString();
    audioEffectChainManager->sceneTypeToSessionIDMap_.insert({sessionID, sceneType});
    audioEffectChainManager->sessionIDToEffectInfoMap_.insert({sessionID, sessionEffectInfo});

    audioEffectChainManager->QueryHdiSupportedChannelInfo(channels, channelLayout);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainUpdateEffectBtOffloadSupportedFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    audioEffectChainManager->btOffloadSupported_ = dataProvider->ConsumeBool();
    audioEffectChainManager->spatializationEnabled_ = dataProvider->ConsumeBool();
    bool isSupported = dataProvider->ConsumeBool();
    audioEffectChainManager->UpdateEffectBtOffloadSupported(isSupported);
    audioEffectChainManager->LoadEffectProperties();
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainSetAudioEffectPropertyFuzzTest()
{
    AudioEffectProperty  audioEffectProperty1 = {
        .effectClass = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH),
        .effectProp = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH),
    };
    AudioEffectProperty  audioEffectProperty2 = {
        .effectClass = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH),
        .effectProp = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH),
    };
    AudioEffectPropertyArray audioEffectPropertyArray = {};
    audioEffectPropertyArray.property.push_back(audioEffectProperty1);
    audioEffectPropertyArray.property.push_back(audioEffectProperty2);

    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string sceneTypeAndDeviceKey = sceneType + "_&_DEVICE_TYPE_SPEAKER";
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->InitAudioEffectChainDynamic(sceneType);
    audioEffectChainManager->SetAudioEffectProperty(audioEffectPropertyArray);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainGetAudioEffectPropertyFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    AudioEffectPropertyArrayV3 audioEffectPropertyArrayV3 = {};
    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string property = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string sceneTypeAndDeviceKey = sceneType + "_&_DEVICE_TYPE_SPEAKER";
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());

    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->InitAudioEffectChainDynamic(sceneType);
    audioEffectChainManager->effectPropertyMap_.insert(std::make_pair(sceneType, property));
    audioEffectChainManager->GetAudioEffectProperty(audioEffectPropertyArrayV3);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainWaitAndReleaseEffectChainFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string sceneTypeAndDeviceKey = sceneType + "_&_DEVICE_TYPE_SPEAKER";
    std::string defaultSceneTypeAndDeviceKey = "SCENE_DEFAULT_&_DEVICE_TYPE_SPEAKER";
    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->sceneTypeToEffectChainCountMap_.insert(
        {defaultSceneTypeAndDeviceKey, dataProvider->ConsumeIntegral<int32_t>()}
    );
    audioEffectChainManager->sceneTypeToEffectChainCountMap_.insert(
        {sceneTypeAndDeviceKey, dataProvider->ConsumeIntegral<int32_t>()}
    );
    int32_t ret = dataProvider->ConsumeIntegral<int32_t>();
    audioEffectChainManager->WaitAndReleaseEffectChain(sceneType, sceneTypeAndDeviceKey,
        defaultSceneTypeAndDeviceKey, ret);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainInitEffectBufferFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = "SCENE_MOVIE";
    std::string sceneTypeAndDeviceKey = "SCENE_MOVIE_&_DEVICE_TYPE_SPEAKER";
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());
    audioEffectChainManager->sessionIDToEffectInfoMap_.clear();
    std::string sessionID = GenerateNumString();
    audioEffectChainManager->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->SessionInfoMapAdd(sessionID, DEFAULT_INFO);
    audioEffectChainManager->InitEffectBuffer(sessionID);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainCheckProcessClusterInstancesFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string scene = "SCENE_DEFAULT";
    std::string effect = sceneType + "_&_" + audioEffectChainManager->GetDeviceTypeName();
    std::string defaultScene = scene + "_&_" + audioEffectChainManager->GetDeviceTypeName();
    auto headTracker = std::make_shared<HeadTracker>();
    std::shared_ptr<AudioEffectChain> audioEffectChain = std::make_shared<AudioEffectChain>(sceneType, headTracker);
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({effect, audioEffectChain});
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({defaultScene, audioEffectChain});

    audioEffectChainManager->maxEffectChainCount_ = dataProvider->ConsumeIntegral<int32_t>() / NUM_TWO;
    audioEffectChainManager->isDefaultEffectChainExisted_ = dataProvider->ConsumeBool();
    audioEffectChainManager->CheckProcessClusterInstances(sceneType);
}

void AudioEffectChainUpdateDeviceInfoFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    int32_t device = dataProvider->ConsumeIntegral<int32_t>();
    string sinkName = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    audioEffectChainManager->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    audioEffectChainManager->isInitialized_ = dataProvider->ConsumeBool();
    audioEffectChainManager->UpdateDeviceInfo(device, sinkName);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainInitHdiStateFuzzTest()
{
    AudioEffectChainManager audioEffectChainManager;

    audioEffectChainManager.deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    audioEffectChainManager.GetOffloadEnabled();
    audioEffectChainManager.audioEffectHdiParam_ = nullptr;
    audioEffectChainManager.InitHdiState();
}

void AudioEffectChainEffectDspVolumeUpdateFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    const char *sceneType = "SCENE_MUSIC";
    std::string sceneTypeAndDeviceKey = "SCENE_MUSIC_&_DEVICE_TYPE_SPEAKER";
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->InitAudioEffectChainDynamic(sceneType);
    const std::string sessionID = GenerateNumString();
    audioEffectChainManager->SessionInfoMapAdd(sessionID, DEFAULT_INFO);
    std::shared_ptr<AudioEffectVolume> audioEffectVolume = std::make_shared<AudioEffectVolume>();
    audioEffectChainManager->EffectDspVolumeUpdate(audioEffectVolume);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainEffectApVolumeUpdateFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    SessionEffectInfo sessionEffectInfo;
    std::string sessionID = GenerateNumString();
    audioEffectChainManager->sessionIDSet_.insert(sessionID);
    sessionID = GenerateNumString();
    audioEffectChainManager->sessionIDSet_.insert(sessionID);
    audioEffectChainManager->sessionIDToEffectInfoMap_.insert({sessionID, sessionEffectInfo});
    std::shared_ptr<AudioEffectVolume> audioEffectVolume = std::make_shared<AudioEffectVolume>();
    audioEffectChainManager->EffectApVolumeUpdate(audioEffectVolume);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainSendEffectApVolumeFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    std::string scene = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    auto headTracker = std::make_shared<HeadTracker>();
    auto audioEffectChain = std::make_shared<AudioEffectChain>(scene, headTracker);
    CHECK_AND_RETURN(audioEffectChain != nullptr);

    float volume = dataProvider->ConsumeFloatingPointInRange<float>(0.0f, 1.0f);
    audioEffectChain->SetCurrVolume(volume);
    volume = dataProvider->ConsumeFloatingPointInRange<float>(0.0f, 1.0f);
    audioEffectChain->SetFinalVolume(volume);

    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({scene, nullptr});
    scene = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({scene, audioEffectChain});
    std::shared_ptr<AudioEffectVolume> audioEffectVolume = std::make_shared<AudioEffectVolume>();
    audioEffectChainManager->SendEffectApVolume(audioEffectVolume);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainEffectRotationUpdateFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    uint32_t rotationState = dataProvider->ConsumeIntegral<uint32_t>();
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::set<std::string> sessionID = { GenerateNumString() };
    audioEffectChainManager->sceneTypeToSessionIDMap_.insert({sceneType, sessionID});

    audioEffectChainManager->EffectRotationUpdate(rotationState);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainUpdateSensorStateFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    audioEffectChainManager->headTrackingEnabled_ = dataProvider->ConsumeBool();
    audioEffectChainManager->btOffloadEnabled_ = dataProvider->ConsumeBool();
    audioEffectChainManager->btOffloadEnabled_ = dataProvider->ConsumeBool();
    audioEffectChainManager->UpdateSensorState();
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainSetSpatializationSceneTypeFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    AudioSpatializationSceneType spatializationSceneType = static_cast<AudioSpatializationSceneType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(SPATIALIZATION_SCENE_TYPE_DEFAULT,
        SPATIALIZATION_SCENE_TYPE_MAX)
    );

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    audioEffectChainManager->spatializationEnabled_ = dataProvider->ConsumeBool();
    audioEffectChainManager->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    audioEffectChainManager->SetSpatializationSceneType(spatializationSceneType);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainSendAudioParamToARMFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    HdiSetParamCommandCode code = static_cast<HdiSetParamCommandCode>(
        dataProvider->ConsumeIntegralInRange<int32_t>(HDI_INIT, HDI_ABS_VOLUME_STATE)
    );
    std::string value = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string scene = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    auto headTracker = std::make_shared<HeadTracker>();
    std::shared_ptr<AudioEffectChain> audioEffectChain = std::make_shared<AudioEffectChain>(scene, headTracker);

    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({scene, audioEffectChain});
    audioEffectChainManager->SendAudioParamToARM(code, value);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainUpdateParamExtraFuzzTest()
{
    static const vector<std::string> testSubKeys = {
        "update_audio_effect_type",
        "fold_state",
        "lid_state",
    };
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    bool mainKeyType = dataProvider->ConsumeBool();
    std::string mainkey = "audio_effect";
    std::string subkey = testSubKeys[dataProvider->ConsumeIntegral<uint32_t>() % testSubKeys.size()];
    if (mainKeyType) {
        mainkey = "device_status";
    }
    std::string value = "test";
    audioEffectChainManager->UpdateParamExtra(mainkey, subkey, value);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainSetSpatializationSceneTypeToChainsFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    const char *sceneType = "SCENE_MUSIC";
    std::string sceneTypeAndDeviceKey = "SCENE_MUSIC_&_DEVICE_TYPE_SPEAKER";
    std::shared_ptr<AudioEffectChain> audioEffectChain =
    audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());

    audioEffectChainManager->sceneTypeToEffectChainMap_[sceneTypeAndDeviceKey] = audioEffectChain;
    audioEffectChainManager->InitAudioEffectChainDynamic(sceneType);
    audioEffectChainManager->SetSpatializationSceneTypeToChains();
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainUpdateDefaultAudioEffectFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::set<std::string> sessionID = { GenerateNumString() };
    audioEffectChainManager->sceneTypeToSessionIDMap_.insert({sceneType, sessionID});
    audioEffectChainManager->UpdateDefaultAudioEffect();
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainUpdateStreamUsageFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    const std::string sessionID = GenerateNumString();
    audioEffectChainManager->SessionInfoMapAdd(sessionID, DEFAULT_INFO);
    const char *sceneType = "SCENE_MUSIC";
    std::string sceneTypeAndDeviceKey = "SCENE_MUSIC_&_DEVICE_TYPE_SPEAKER";
    audioEffectChainManager->sceneTypeToSpecialEffectSet_.insert(sceneType);
    audioEffectChainManager->isDefaultEffectChainExisted_ = dataProvider->ConsumeBool();
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->InitAudioEffectChainDynamic(sceneType);
    audioEffectChainManager->UpdateStreamUsage();
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainCheckSceneTypeMatchFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    const std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    const std::string sinkSceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);

    audioEffectChainManager->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    std::string deviceTypeName = audioEffectChainManager->GetDeviceTypeName();
    std::string sceneTypeAndDeviceKey = sceneType + "_&_" + deviceTypeName;
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->sceneTypeToSpecialEffectSet_.insert(sceneType);
    audioEffectChainManager->CheckSceneTypeMatch(sinkSceneType, sceneType);
}

void AudioEffectChainCheckAndReleaseCommonEffectChainFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string  scene = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEffectChainManager->isDefaultEffectChainExisted_ = dataProvider->ConsumeBool();

    std::string deviceTypeName = audioEffectChainManager->GetDeviceTypeName();
    std::string effectChain0 = scene + "_&_" + deviceTypeName;
    std::string effectChain1 = sceneType + "_&_" + deviceTypeName;
    auto headTracker = std::make_shared<HeadTracker>();
    std::shared_ptr<AudioEffectChain> audioEffectChain = std::make_shared<AudioEffectChain>(scene, headTracker);
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({effectChain0, audioEffectChain});
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({effectChain1, audioEffectChain});

    audioEffectChainManager->defaultEffectChainCount_ = dataProvider->ConsumeIntegral<int32_t>();
    audioEffectChainManager->CheckAndReleaseCommonEffectChain(sceneType);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainNotifyAndCreateAudioEffectChainFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    std::string sceneType = "SCENE_MUSIC";
    std::string sceneTypeAndDeviceKey = "SCENE_MUSIC_&_DEVICE_TYPE_SPEAKER";
    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    int32_t count = dataProvider->ConsumeIntegral<int32_t>();
    audioEffectChainManager->sceneTypeToEffectChainCountMap_.insert({sceneTypeAndDeviceKey, count});
    audioEffectChainManager->NotifyAndCreateAudioEffectChain(sceneType);
    audioEffectChainManager->ResetInfo();
}

void AudioEffectChainCreateAudioEffectChainDynamicInnerFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);

    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = "SCENE_MOVIE";
    std::string sceneTypeAndDeviceKey = "SCENE_MOVIE_&_DEVICE_TYPE_SPEAKER";
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());
    audioEffectChainManager->sessionIDToEffectInfoMap_.clear();
    std::string sessionID = GenerateNumString();
    audioEffectChainManager->deviceType_ = DeviceType::DEVICE_TYPE_SPEAKER;
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({sceneTypeAndDeviceKey, audioEffectChain});
    audioEffectChainManager->SessionInfoMapAdd(sessionID, DEFAULT_INFO);
    audioEffectChainManager->CreateAudioEffectChainDynamicInner(sceneType);
    audioEffectChainManager->ResetInfo();
}

void AudioEnhanceChainSetRelateWithDevicePropForEnhanceFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    std::string sceneAndMode = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    EnhanceChainConfigInfo enhanceChainConfigInfo;
    enhanceChainConfigInfo.chainName = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    enhanceChainConfigInfo.chainLabel = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEnhanceChainManagerImpl.chainConfigInfoMap_.insert({sceneAndMode, enhanceChainConfigInfo});
    audioEnhanceChainManagerImpl.SetRelateWithDevicePropForEnhance();
}

void AudioEnhanceChainUpdateEnhancePropertyMapFromDbFuzzTest()
{
    DeviceType deviceType = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX)
    );
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    audioEnhanceChainManagerImpl.enhancePropertyMap_.insert({
        dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH),
        dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH)});
    audioEnhanceChainManagerImpl.UpdateEnhancePropertyMapFromDb(deviceType);
}

void AudioEnhanceChainGetThreadHandlerBySceneFuzzTest()
{
    AudioEnhanceScene scene = static_cast<AudioEnhanceScene>(
        dataProvider->ConsumeIntegralInRange<uint32_t>(SCENE_VOIP_UP, SCENE_NONE)
    );
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    std::string threadName = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::shared_ptr<ThreadHandler> threadHandler = ThreadHandler::NewInstance(threadName);
    std::pair<std::shared_ptr<ThreadHandler>, uint32_t> threadHandlerPair =
        std::make_pair(threadHandler, dataProvider->ConsumeIntegral<uint32_t>());
    auto sceneIndex = [](AudioEnhanceScene scene) {
        switch (scene) {
            case SCENE_VOIP_UP:
                return 1;
            case SCENE_RECORD:
                return 2;
            case SCENE_PRE_ENHANCE:
                return 3;
            default:
                return 4;
        }
    }(scene);
    audioEnhanceChainManagerImpl.threadHandlerMap_.insert({sceneIndex, threadHandlerPair});
    audioEnhanceChainManagerImpl.threadHandlerMap_.insert({sceneIndex, threadHandlerPair});
    audioEnhanceChainManagerImpl.GetThreadHandlerByScene(scene);
}

void AudioEnhanceChainCreateAudioEnhanceChainDynamicFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    AudioEnhanceDeviceAttr deviceAttr;
    uint64_t sceneKeyCode = dataProvider->ConsumeIntegral<uint64_t>();
    audioEnhanceChainManagerImpl.CreateAudioEnhanceChainDynamic(sceneKeyCode, deviceAttr);
}

void AudioEnhanceChainGetEnhanceNamesBySceneCodeFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    uint64_t sceneKeyCode = dataProvider->ConsumeIntegral<uint64_t>();
    bool defaultFlag = dataProvider->ConsumeBool();
    audioEnhanceChainManagerImpl.GetEnhanceNamesBySceneCode(sceneKeyCode, defaultFlag);
}

void AudioEnhanceChainCreateEnhanceChainInnerFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    AudioEnhanceDeviceAttr deviceAttr;
    deviceAttr.ecChannels = dataProvider->ConsumeIntegral<uint32_t>();
    deviceAttr.micRate = dataProvider->ConsumeIntegral<uint32_t>();
    deviceAttr.needEc = dataProvider->ConsumeBool();
    deviceAttr.needMicRef = dataProvider->ConsumeBool();
    uint64_t sceneKeyCode = dataProvider->ConsumeIntegral<uint64_t>();
    audioEnhanceChainManagerImpl.CreateEnhanceChainInner(sceneKeyCode, deviceAttr);
}

void AudioEnhanceChainAddAudioEnhanceChainHandlesFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    std::string scene = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    AudioEnhanceParamAdapter algoParam;
    AudioEnhanceDeviceAttr deviceAttr;
    uint64_t chainId = dataProvider->ConsumeIntegral<uint64_t>();
    std::shared_ptr<AudioEnhanceChain> audioEnhanceChain =
        std::make_shared<AudioEnhanceChain>(chainId, scene, ScenePriority::PRIOR_SCENE, algoParam, deviceAttr);
    CHECK_AND_RETURN(audioEnhanceChain != nullptr);
    std::vector<std::string> enhanceNames;
    enhanceNames.push_back(dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH));
    enhanceNames.push_back(dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH));
    audioEnhanceChainManagerImpl.AddAudioEnhanceChainHandles(audioEnhanceChain, enhanceNames);
}

void AudioEnhanceChainSetAudioEnhancePropertyToChainsFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    AudioEffectPropertyV3 property;
    property.name = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    property.category = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEnhanceChainManagerImpl.SetAudioEnhancePropertyToChains(property);
}

void AudioEnhanceChainApplyEnhanceChainByIdFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    uint64_t sceneKeyCode = dataProvider->ConsumeIntegral<uint64_t>();
    EnhanceTransBuffer transBuf;
    audioEnhanceChainManagerImpl.ApplyEnhanceChainById(sceneKeyCode, transBuf);
}

void AudioEnhanceChainUpdateExtraSceneTypeFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    std::string mainkey = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string subkey = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string extraSceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEnhanceChainManagerImpl.UpdateExtraSceneType(mainkey, subkey, extraSceneType);
}

void SetAbsVolumeStateToEffectFuzzTest()
{
    std::string scene = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    auto headTracker = std::make_shared<HeadTracker>();
    std::shared_ptr<AudioEffectChain> audioEffectChain = std::make_shared<AudioEffectChain>(scene, headTracker);
    AudioEffectChainManager *audioEffectChainManager = AudioEffectChainManager::GetInstance();
    if (audioEffectChain == nullptr || audioEffectChainManager == nullptr) {
        return;
    }
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({scene, audioEffectChain});
    scene = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEffectChainManager->sceneTypeToEffectChainMap_.insert({scene, nullptr});
    bool absVolumeState = dataProvider->ConsumeBool();
    audioEffectChainManager->SetAbsVolumeStateToEffect(absVolumeState);
    audioEffectChainManager->EffectDspAbsVolumeStateUpdate(absVolumeState);
    audioEffectChainManager->EffectApAbsVolumeStateUpdate(absVolumeState);
}

void ReleaseAudioEffectChainDynamicInnerFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->ResetInfo();
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string deviceKey = sceneType + "_&_" + audioEffectChainManager->GetDeviceTypeName();
    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, dataProvider->ConsumeBool());

    audioEffectChainManager->sceneTypeToEffectChainMap_[deviceKey] = audioEffectChain;
    audioEffectChainManager->sceneTypeToEffectChainCountMap_[deviceKey] =
        dataProvider->ConsumeIntegral<int32_t>();

    audioEffectChainManager->isInitialized_ = dataProvider->ConsumeBool();
    audioEffectChainManager->ReleaseAudioEffectChainDynamicInner(sceneType);
}

void QueryEffectChannelInfoInnerFuzzTest()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = "SCENE_MOVIE";
    uint32_t channels = dataProvider->ConsumeIntegralInRange<uint32_t>(MIN_CHANNEL, MAX_CHANNEL);
    uint64_t channelLayout = dataProvider->ConsumeIntegralInRange<uint64_t>(MIN_CHANNELLAYOUT, MAX_CHANNELLAYOUT);
    audioEffectChainManager->QueryEffectChannelInfoInner(sceneType, channels, channelLayout);
    audioEffectChainManager->ResetInfo();
}

void EffectChainManagerExistAudioEffectChainInnerFuzzTest1()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    audioEffectChainManager->InitAudioEffectChainManager(DEFAULT_EFFECT_CHAINS,
        DEFAULT_EFFECT_CHAIN_MANAGER_PARAM, DEFAULT_EFFECT_LIBRARY_LIST);
    std::string sceneType = "SCENE_MOVIE";
    std::string effectMode = "EFFECT_MODE_NORMAL";
    audioEffectChainManager->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    audioEffectChainManager->ExistAudioEffectChainInner(sceneType, effectMode);
    audioEffectChainManager->ResetInfo();
}

void EffectChainManagerExistAudioEffectChainInnerFuzzTest2()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string effectMode = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);

    audioEffectChainManager->ResetInfo();
    audioEffectChainManager->isInitialized_ = true;
    audioEffectChainManager->ExistAudioEffectChainInner(sceneType, effectMode);

    std::string sceneTypeAndMode = sceneType + "_&_" + effectMode + "_&_" +
        audioEffectChainManager->GetDeviceTypeName();
    audioEffectChainManager->sceneTypeAndModeToEffectChainNameMap_[sceneTypeAndMode] =
        dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);

    std::shared_ptr<AudioEffectChain> audioEffectChain =
        audioEffectChainManager->CreateAudioEffectChain(sceneType, true);
    CHECK_AND_RETURN(audioEffectChain != nullptr);
    std::string sceneTypeAndDeviceKey = sceneType + "_&_" + audioEffectChainManager->GetDeviceTypeName();
    audioEffectChainManager->sceneTypeToEffectChainMap_[sceneTypeAndDeviceKey] = audioEffectChain;
    audioEffectChainManager->ExistAudioEffectChainInner(sceneType, effectMode);
}

void EffectChainManagerExistAudioEffectChainInnerFuzzTest3()
{
    auto audioEffectChainManager = AudioEffectChainManager::GetInstance();
    CHECK_AND_RETURN(audioEffectChainManager != nullptr);
    std::string sceneType = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    std::string effectMode = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);

    audioEffectChainManager->ResetInfo();
    audioEffectChainManager->isInitialized_ = true;
    std::string sceneTypeAndMode = sceneType + "_&_" + effectMode + "_&_" +
        audioEffectChainManager->GetDeviceTypeName();
    audioEffectChainManager->sceneTypeAndModeToEffectChainNameMap_[sceneTypeAndMode] =
        dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    audioEffectChainManager->ExistAudioEffectChainInner(sceneType, effectMode);

    std::string sceneTypeAndDeviceKey = sceneType + "_&_" + audioEffectChainManager->GetDeviceTypeName();
    audioEffectChainManager->sceneTypeToEffectChainMap_[sceneTypeAndDeviceKey] = nullptr;
    audioEffectChainManager->ExistAudioEffectChainInner(sceneType, effectMode);
}

void EnhanceChainManagerUpdatePropertyAndSendToAlgoFuzzTest()
{
    AudioEnhanceChainManagerImpl audioEnhanceChainManagerImpl;
    audioEnhanceChainManagerImpl.enhancePropertyMap_.insert({"SCENE_VOIP_UP_&_DEVICE_TYPE_MIC", "ENHANCE_DEFAULT"});
    DeviceType deviceType = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    audioEnhanceChainManagerImpl.UpdatePropertyAndSendToAlgo(deviceType);
}

typedef void (*TestFuncs[58])();

TestFuncs g_testFuncs = {
#ifdef SUPPORT_OLD_ENGINE
    EffectChainManagerInitCbFuzzTest,
    EffectChainManagerSessionInfoFuzzTest,
    EffectChainManagerMultiChannelFuzzTest,
    AudioEnhanceChainFuzzTest,
#endif // SUPPORT_OLD_ENGINE
    AudioEffectChainFuzzTest,
    AudioEffectChainGetOutputChannelInfoFuzzTest,
    AudioEffectChainStreamVolumeUpdateFuzzTest,
    AudioEffectChainQueryHdiSupportedChannelInfoFuzzTest,
    AudioEffectChainUpdateEffectBtOffloadSupportedFuzzTest,
    AudioEffectChainSetAudioEffectPropertyFuzzTest,
    AudioEffectChainGetAudioEffectPropertyFuzzTest,
    AudioEffectChainWaitAndReleaseEffectChainFuzzTest,
    AudioEffectChainInitEffectBufferFuzzTest,
    AudioEffectChainCheckProcessClusterInstancesFuzzTest,
    AudioEffectChainUpdateDeviceInfoFuzzTest,
    AudioEffectChainInitHdiStateFuzzTest,
    AudioEffectChainEffectDspVolumeUpdateFuzzTest,
    AudioEffectChainEffectApVolumeUpdateFuzzTest,
    AudioEffectChainSendEffectApVolumeFuzzTest,
    AudioEffectChainEffectRotationUpdateFuzzTest,
    AudioEffectChainUpdateSensorStateFuzzTest,
    AudioEffectChainSetSpatializationSceneTypeFuzzTest,
    AudioEffectChainSendAudioParamToARMFuzzTest,
    AudioEffectChainUpdateParamExtraFuzzTest,
    AudioEffectChainSetSpatializationSceneTypeToChainsFuzzTest,
    AudioEffectChainUpdateDefaultAudioEffectFuzzTest,
    AudioEffectChainUpdateStreamUsageFuzzTest,
    AudioEffectChainCheckSceneTypeMatchFuzzTest,
    AudioEffectChainCheckAndReleaseCommonEffectChainFuzzTest,
    AudioEffectChainNotifyAndCreateAudioEffectChainFuzzTest,
    AudioEffectChainCreateAudioEffectChainDynamicInnerFuzzTest,
    AudioEnhanceChainSetRelateWithDevicePropForEnhanceFuzzTest,
    AudioEnhanceChainUpdateEnhancePropertyMapFromDbFuzzTest,
    AudioEnhanceChainGetThreadHandlerBySceneFuzzTest,
    AudioEnhanceChainCreateAudioEnhanceChainDynamicFuzzTest,
    AudioEnhanceChainGetEnhanceNamesBySceneCodeFuzzTest,
    AudioEnhanceChainCreateEnhanceChainInnerFuzzTest,
    AudioEnhanceChainAddAudioEnhanceChainHandlesFuzzTest,
    AudioEnhanceChainSetAudioEnhancePropertyToChainsFuzzTest,
    AudioEnhanceChainApplyEnhanceChainByIdFuzzTest,
    AudioEnhanceChainUpdateExtraSceneTypeFuzzTest,
    SetAbsVolumeStateToEffectFuzzTest,
    ReleaseAudioEffectChainDynamicInnerFuzzTest,
    QueryEffectChannelInfoInnerFuzzTest,
    EffectChainManagerExistAudioEffectChainInnerFuzzTest1,
    EffectChainManagerExistAudioEffectChainInnerFuzzTest2,
    EffectChainManagerExistAudioEffectChainInnerFuzzTest3,
    EnhanceChainManagerUpdatePropertyAndSendToAlgoFuzzTest,
};

void FuzzTest(const uint8_t* rawData, size_t size)
{
    CHECK_AND_RETURN(rawData != nullptr);

    dataProvider = std::make_shared<FuzzedDataProvider>(rawData, size);
    CHECK_AND_RETURN(dataProvider != nullptr);

    uint32_t code = dataProvider->ConsumeIntegral<uint32_t>();
    uint32_t len = GetArrLength(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return;
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
