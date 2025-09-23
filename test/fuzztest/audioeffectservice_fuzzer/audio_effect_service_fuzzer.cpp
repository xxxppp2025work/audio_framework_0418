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
#include <fuzzer/FuzzedDataProvider.h>
#include "audio_effect_service.h"
#include "audio_inner_call.h"
using namespace std;

namespace OHOS {
namespace AudioStandard {
using namespace std;
using TestPtr = void (*)(FuzzedDataProvider&);
const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
const size_t STR_MAX = 64;

const vector<DeviceType> g_testDeviceTypes = {
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_INVALID,
    DEVICE_TYPE_EARPIECE,
    DEVICE_TYPE_SPEAKER,
    DEVICE_TYPE_WIRED_HEADSET,
    DEVICE_TYPE_WIRED_HEADPHONES,
    DEVICE_TYPE_BLUETOOTH_SCO,
    DEVICE_TYPE_BLUETOOTH_A2DP,
    DEVICE_TYPE_BLUETOOTH_A2DP_IN,
    DEVICE_TYPE_MIC,
    DEVICE_TYPE_WAKEUP,
    DEVICE_TYPE_USB_HEADSET,
    DEVICE_TYPE_DP,
    DEVICE_TYPE_REMOTE_CAST,
    DEVICE_TYPE_USB_DEVICE,
    DEVICE_TYPE_ACCESSORY,
    DEVICE_TYPE_REMOTE_DAUDIO,
    DEVICE_TYPE_HDMI,
    DEVICE_TYPE_LINE_DIGITAL,
    DEVICE_TYPE_NEARLINK,
    DEVICE_TYPE_NEARLINK_IN,
    DEVICE_TYPE_FILE_SINK,
    DEVICE_TYPE_FILE_SOURCE,
    DEVICE_TYPE_EXTERN_CABLE,
    DEVICE_TYPE_DEFAULT,
    DEVICE_TYPE_USB_ARM_HEADSET,
    DEVICE_TYPE_MAX
};

void AudioEffectServiceFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }
    audioEffectService->EffectServiceInit();
    audioEffectService->BuildAvailableAEConfig();
}

void AudioEffectServiceGetAvailableEffectsFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }

    std::vector<Effect> availableEffects;
    audioEffectService->GetAvailableEffects(availableEffects);
}

void AudioEffectServiceGetOriginalEffectConfigFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }

    OriginalEffectConfig oriEffectConfig;
    audioEffectService->GetOriginalEffectConfig(oriEffectConfig);
}

void AudioEffectServiceUpdateAvailableEffectsFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }

    std::vector<Effect> newAvailableEffects;
    audioEffectService->UpdateAvailableEffects(newAvailableEffects);
}

void AudioEffectServiceQueryEffectManagerSceneModeFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }

    SupportedEffectConfig supportedEffectConfig;
    audioEffectService->QueryEffectManagerSceneMode(supportedEffectConfig);
}

void AudioEffectServiceGetSupportedEffectConfigFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }

    SupportedEffectConfig supportedEffectConfig;
    audioEffectService->GetSupportedEffectConfig(supportedEffectConfig);
}

void AudioEffectServiceSetMasterSinkAvailableFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }

    audioEffectService->SetMasterSinkAvailable();
    audioEffectService->SetEffectChainManagerAvailable();
    audioEffectService->CanLoadEffectSinks();
}

void AudioEffectServiceConstructEffectChainModeFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }

    Device device1;
    device1.chain = fdp.ConsumeRandomLengthString(STR_MAX);
    device1.type = fdp.ConsumeRandomLengthString(STR_MAX);

    Device device2;
    device2.chain = fdp.ConsumeRandomLengthString(STR_MAX);
    device2.type = fdp.ConsumeRandomLengthString(STR_MAX);

    StreamEffectMode mode;
    mode.mode = fdp.ConsumeRandomLengthString(STR_MAX);
    mode.devicePort.push_back(device1);
    mode.devicePort.push_back(device2);
    std::string sceneType = fdp.ConsumeRandomLengthString(STR_MAX);
    EffectChainManagerParam effectChainMgrParam;
    audioEffectService->ConstructEffectChainMode(mode, sceneType, effectChainMgrParam);
}

void AudioEffectServiceConstructEffectChainManagerParamFuzzTest(FuzzedDataProvider& fdp)
{
    static const vector<ScenePriority> testScenePriorities = {
        DEFAULT_SCENE,
        PRIOR_SCENE,
        NORMAL_SCENE,
    };
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr || testScenePriorities.empty()) {
        return;
    }

    Stream stream1;
    Stream stream2;
    stream1.scene = fdp.ConsumeRandomLengthString(STR_MAX);
    stream2.scene = fdp.ConsumeRandomLengthString(STR_MAX);
    stream1.priority = testScenePriorities[fdp.ConsumeIntegralInRange<size_t>(0, testScenePriorities.size() - 1)];
    stream2.priority = testScenePriorities[fdp.ConsumeIntegralInRange<size_t>(0, testScenePriorities.size() - 1)];
    EffectChainManagerParam effectChainManagerParam;
    audioEffectService->supportedEffectConfig_.postProcessNew.stream.push_back(stream1);
    audioEffectService->supportedEffectConfig_.postProcessNew.stream.push_back(stream2);
    audioEffectService->ConstructEffectChainManagerParam(effectChainManagerParam);
}

void AudioEffectServiceConstructEnhanceChainManagerParamFuzzTest(FuzzedDataProvider& fdp)
{
    static const vector<ScenePriority> testScenePriorities = {
        DEFAULT_SCENE,
        PRIOR_SCENE,
        NORMAL_SCENE,
    };
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr || testScenePriorities.empty()) {
        return;
    }

    Stream stream1;
    Stream stream2;
    stream1.scene = fdp.ConsumeRandomLengthString(STR_MAX);
    stream2.scene = fdp.ConsumeRandomLengthString(STR_MAX);
    stream1.priority = testScenePriorities[fdp.ConsumeIntegralInRange<size_t>(0, testScenePriorities.size() - 1)];
    stream2.priority = testScenePriorities[fdp.ConsumeIntegralInRange<size_t>(0, testScenePriorities.size() - 1)];
    EffectChainManagerParam effectChainManagerParam;
    audioEffectService->supportedEffectConfig_.preProcessNew.stream.push_back(stream1);
    audioEffectService->supportedEffectConfig_.preProcessNew.stream.push_back(stream2);
    audioEffectService->ConstructEnhanceChainManagerParam(effectChainManagerParam);
}

void AudioEffectServiceAddSupportedPropertyByDeviceInnerFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr || g_testDeviceTypes.empty()) {
        return;
    }

    std::set<std::pair<std::string, std::string>> mergedSet;
    std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;
    std::set<std::pair<std::string, std::string>> device2Property;
    std::string key = fdp.ConsumeBool() ? std::string("DEVICE_TYPE_DEFAULT") : fdp.ConsumeRandomLengthString(STR_MAX);
    device2PropertySet.insert({ key, device2Property });
    DeviceType deviceType = g_testDeviceTypes[fdp.ConsumeIntegralInRange<size_t>(0, g_testDeviceTypes.size() - 1)];
    audioEffectService->AddSupportedPropertyByDeviceInner(deviceType, mergedSet, device2PropertySet);
}

void AudioEffectServiceAddSupportedAudioEffectPropertyByDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr || g_testDeviceTypes.empty()) {
        return;
    }

    std::set<std::pair<std::string, std::string>> mergedSet;
    DeviceType deviceType = g_testDeviceTypes[fdp.ConsumeIntegralInRange<size_t>(0, g_testDeviceTypes.size() - 1)];
    audioEffectService->AddSupportedAudioEffectPropertyByDevice(deviceType, mergedSet);
}

void AudioEffectServiceAddSupportedAudioEnhancePropertyByDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr || g_testDeviceTypes.empty()) {
        return;
    }

    std::set<std::pair<std::string, std::string>> mergedSet;
    DeviceType deviceType = g_testDeviceTypes[fdp.ConsumeIntegralInRange<size_t>(0, g_testDeviceTypes.size() - 1)];
    audioEffectService->AddSupportedAudioEnhancePropertyByDevice(deviceType, mergedSet);
}

void AudioEffectServiceUpdateUnavailableEffectChainsFuzzTest()
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr || g_testDeviceTypes.empty()) {
        return;
    }

    Stream newStream;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    newStream.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream);
    std::vector<std::string> availableLayout;
    audioEffectService->UpdateUnavailableEffectChains(availableLayout, processNew);
}

void AudioEffectServiceUpdateSupportedEffectPropertyFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr || g_testDeviceTypes.empty()) {
        return;
    }

    Device device;
    Effect effect;
    EffectChain effectChain;
    std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;

    device.chain = fdp.ConsumeRandomLengthString(STR_MAX);
    effectChain.name = fdp.ConsumeRandomLengthString(STR_MAX);
    effectChain.apply.push_back(fdp.ConsumeRandomLengthString(STR_MAX));
    effect.name = fdp.ConsumeRandomLengthString(STR_MAX);
    effect.effectProperty.push_back(fdp.ConsumeRandomLengthString(STR_MAX));

    std::set<std::pair<std::string, std::string>> deviceSet = {
        { fdp.ConsumeRandomLengthString(STR_MAX), fdp.ConsumeRandomLengthString(STR_MAX) },
        { fdp.ConsumeRandomLengthString(STR_MAX), fdp.ConsumeRandomLengthString(STR_MAX) },
    };
    device2PropertySet.insert({ fdp.ConsumeRandomLengthString(STR_MAX), deviceSet });

    audioEffectService->supportedEffectConfig_.effectChains.push_back(effectChain);
    audioEffectService->UpdateSupportedEffectProperty(device, device2PropertySet);
}

void AudioEffectServiceUpdateAvailableAEConfigFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioEffectService> audioEffectService = std::make_shared<AudioEffectService>();
    if (audioEffectService == nullptr) {
        return;
    }
    OriginalEffectConfig aeConfig;
    PreStreamScene preStreamScene;
    preStreamScene.stream = fdp.ConsumeRandomLengthString(STR_MAX);
    preStreamScene.mode.push_back(fdp.ConsumeRandomLengthString(STR_MAX));
    aeConfig.preProcess.defaultScenes.push_back(preStreamScene);
    aeConfig.preProcess.priorScenes.push_back(preStreamScene);
    aeConfig.preProcess.normalScenes.push_back(preStreamScene);

    SceneMappingItem sceneMappingItem;
    sceneMappingItem.name = fdp.ConsumeRandomLengthString(STR_MAX);
    sceneMappingItem.sceneType = fdp.ConsumeRandomLengthString(STR_MAX);
    aeConfig.postProcess.sceneMap.push_back(sceneMappingItem);
    audioEffectService->UpdateAvailableAEConfig(aeConfig);
}

TestPtr g_testPtrs[] = {
    AudioEffectServiceConstructEffectChainModeFuzzTest,
    AudioEffectServiceConstructEffectChainManagerParamFuzzTest,
    AudioEffectServiceConstructEnhanceChainManagerParamFuzzTest,
    AudioEffectServiceAddSupportedPropertyByDeviceInnerFuzzTest,
    AudioEffectServiceAddSupportedAudioEffectPropertyByDeviceFuzzTest,
    AudioEffectServiceAddSupportedAudioEnhancePropertyByDeviceFuzzTest,
    AudioEffectServiceUpdateSupportedEffectPropertyFuzzTest,
    AudioEffectServiceUpdateAvailableAEConfigFuzzTest,
};

void FuzzTest(const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr) {
        return;
    }

    FuzzedDataProvider fdp(rawData, size);

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    const uint32_t len  = std::size(g_testPtrs);
    if (len > 0) {
        g_testPtrs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }
    return;
}
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::AudioEffectServiceFuzzTest();
    OHOS::AudioStandard::AudioEffectServiceGetAvailableEffectsFuzzTest();
    OHOS::AudioStandard::AudioEffectServiceGetOriginalEffectConfigFuzzTest();
    OHOS::AudioStandard::AudioEffectServiceUpdateAvailableEffectsFuzzTest();
    OHOS::AudioStandard::AudioEffectServiceQueryEffectManagerSceneModeFuzzTest();
    OHOS::AudioStandard::AudioEffectServiceGetSupportedEffectConfigFuzzTest();
    OHOS::AudioStandard::AudioEffectServiceSetMasterSinkAvailableFuzzTest();
    OHOS::AudioStandard::AudioEffectServiceUpdateUnavailableEffectChainsFuzzTest();
    return 0;
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }
    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}