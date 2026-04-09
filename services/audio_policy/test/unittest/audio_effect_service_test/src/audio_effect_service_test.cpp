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
#include "audio_effect.h"
#include "audio_effect_service_test.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

namespace {
std::shared_ptr<AudioDeviceDescriptor> BuildMicInputDevice()
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    if (device == nullptr) {
        return nullptr;
    }
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_MIC;
    device->macAddress_ = "11:22:33:44:55:66";
    device->networkId_ = LOCAL_NETWORK_ID;
    return device;
}

std::shared_ptr<AudioDeviceDescriptor> BuildRemoteMicInputDevice()
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    if (device == nullptr) {
        return nullptr;
    }
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_MIC;
    device->macAddress_ = "22:33:44:55:66:77";
    device->networkId_ = "remote_device";
    return device;
}

std::shared_ptr<AudioCapturerChangeInfo> BuildCapturerInfo(
    int32_t uid, int32_t sessionId, CapturerState state, SourceType sourceType,
    const std::shared_ptr<AudioDeviceDescriptor> &device = nullptr)
{
    auto info = std::make_shared<AudioCapturerChangeInfo>();
    if (info == nullptr) {
        return nullptr;
    }
    info->clientUID = uid;
    info->sessionId = sessionId;
    info->capturerState = state;
    info->capturerInfo.sourceType = sourceType;
    auto targetDevice = device == nullptr ? BuildMicInputDevice() : device;
    if (targetDevice != nullptr) {
        info->inputDeviceInfo = *targetDevice;
    }
    return info;
}

std::shared_ptr<AudioCapturerChangeInfo> BuildLiveCapturerInfo(int32_t uid, int32_t sessionId, CapturerState state)
{
    return BuildCapturerInfo(uid, sessionId, state, SOURCE_TYPE_LIVE);
}
} // namespace

void AudioEffectServiceTest::SetUpTestCase(void) {}
void AudioEffectServiceTest::TearDownTestCase(void) {}
void AudioEffectServiceTest::SetUp(void) {}
void AudioEffectServiceTest::TearDown(void) {}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: AudioEffectService_001.
* @tc.desc  : Test EffectServiceInit interfaces.
*/
HWTEST(AudioEffectServiceTest, AudioEffectService_001, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->EffectServiceInit();
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_002.
* @tc.desc  : Test VerifySceneMappingItem interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_002, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    SceneMappingItem item;
    audioEffectService_->VerifySceneMappingItem(item);
    EXPECT_NE(audioEffectService_, nullptr);

    item.name = "STREAM_USAGE_UNKNOWN";
    audioEffectService_->VerifySceneMappingItem(item);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_003.
* @tc.desc  : Test UpdateEffectChains interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_003, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::vector<std::string> availableLayout;
    audioEffectService_->UpdateEffectChains(availableLayout);
    EXPECT_NE(audioEffectService_, nullptr);

    EffectChain effectChain = {};
    audioEffectService_->supportedEffectConfig_.effectChains.push_back(effectChain);
    for (auto it = audioEffectService_->supportedEffectConfig_.effectChains.begin();
        it != audioEffectService_->supportedEffectConfig_.effectChains.end(); ++it) {
            it->apply.push_back("test");
    }
    audioEffectService_->UpdateEffectChains(availableLayout);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_004.
* @tc.desc  : Test UpdateAvailableAEConfig interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_004, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    OriginalEffectConfig aeConfig;
    SceneMappingItem sceneMappingItem;
    aeConfig.postProcess.sceneMap.push_back(sceneMappingItem);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);

    Stream newStream;
    audioEffectService_->supportedEffectConfig_.postProcessNew.stream.push_back(newStream);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_005.
* @tc.desc  : Test UpdateUnsupportedModePre interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_005, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PreStreamScene preStreamScene;
    OriginalEffectConfig aeConfig;
    aeConfig.preProcess.defaultScenes.push_back(preStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_006.
* @tc.desc  : Test UpdateUnsupportedModePre/UpdateUnsupportedDevicePre interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_006, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PreStreamScene preStreamScene;
    preStreamScene.mode.push_back("ENHANCE");
    preStreamScene.stream = "SCENE_VOIP_UP";
    OriginalEffectConfig aeConfig;
    aeConfig.preProcess.defaultScenes.push_back(preStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_007.
* @tc.desc  : Test UpdateUnsupportedModePre/UpdateUnsupportedDevicePre interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_007, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PreStreamScene preStreamScene;
    preStreamScene.mode.push_back("ENHANCE_NONE");
    preStreamScene.stream = "SCENE_VOIP_UP";
    OriginalEffectConfig aeConfig;
    aeConfig.preProcess.defaultScenes.push_back(preStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_008.
* @tc.desc  : Test UpdateUnsupportedModePre/UpdateUnsupportedDevicePre interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_008, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PreStreamScene preStreamScene;
    preStreamScene.mode.push_back("ENHANCE_DEFAULT");
    preStreamScene.stream = "SCENE_VOIP_UP";
    OriginalEffectConfig aeConfig;
    Device device;
    std::vector<Device> newDevice;
    newDevice.push_back(device);
    preStreamScene.device.push_back(newDevice);
    aeConfig.preProcess.defaultScenes.push_back(preStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_009.
* @tc.desc  : Test UpdateUnsupportedModePost interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_009, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PostStreamScene postStreamScene;
    OriginalEffectConfig aeConfig;
    aeConfig.postProcess.defaultScenes.push_back(postStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_010.
* @tc.desc  : Test UpdateUnsupportedModePost/UpdateUnsupportedDevicePost interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_010, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PostStreamScene postStreamScene;
    postStreamScene.mode.push_back("EFFECT");
    postStreamScene.stream = "SCENE_OTHERS";
    OriginalEffectConfig aeConfig;
    aeConfig.postProcess.defaultScenes.push_back(postStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_011.
* @tc.desc  : Test UpdateUnsupportedModePost/UpdateUnsupportedDevicePost interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_011, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PostStreamScene postStreamScene;
    postStreamScene.mode.push_back("EFFECT_NONE");
    postStreamScene.stream = "SCENE_OTHERS";
    OriginalEffectConfig aeConfig;
    aeConfig.postProcess.defaultScenes.push_back(postStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_012.
* @tc.desc  : Test UpdateUnsupportedModePost/UpdateUnsupportedDevicePost interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_012, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    PostStreamScene postStreamScene;
    postStreamScene.mode.push_back("EFFECT_DEFAULT");
    postStreamScene.stream = "SCENE_OTHERS";
    OriginalEffectConfig aeConfig;
    Device device;
    std::vector<Device> newDevice;
    newDevice.push_back(device);
    postStreamScene.device.push_back(newDevice);
    aeConfig.postProcess.defaultScenes.push_back(postStreamScene);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_013.
* @tc.desc  : Test UpdateAvailableSceneMapPost interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_013, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    OriginalEffectConfig aeConfig;
    SceneMappingItem sceneMappingItem;
    sceneMappingItem.name = "STREAM_USAGE_MEDIA";
    sceneMappingItem.sceneType = "sceneType";
    audioEffectService_->postSceneTypeSet_.push_back("sceneType");
    aeConfig.postProcess.sceneMap.push_back(sceneMappingItem);
    audioEffectService_->UpdateAvailableAEConfig(aeConfig);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_014.
* @tc.desc  : Test UpdateDuplicateBypassMode interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_014, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Stream newStream1;
    Stream newStream2;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    processNew.stream.push_back(newStream1);
    streamEffect.mode = "EFFECT_NONE";
    newStream2.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream2);
    audioEffectService_->UpdateDuplicateBypassMode(processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_015.
* @tc.desc  : Test UpdateDuplicateMode interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_015, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Stream newStream;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    newStream.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream);
    audioEffectService_->UpdateDuplicateMode(processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_016.
* @tc.desc  : Test UpdateDuplicateDevice interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_016, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Device device1;
    Device device2;
    Stream newStream;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    device1.type = "test";
    device2.type = "test";
    streamEffect.devicePort.push_back(device1);
    streamEffect.devicePort.push_back(device2);
    newStream.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream);
    audioEffectService_->UpdateDuplicateDevice(processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_017.
* @tc.desc  : Test UpdateDuplicateScene interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_017, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Stream newStream1;
    Stream newStream2;
    newStream1.scene = "test";
    newStream1.priority = NORMAL_SCENE;
    newStream2.scene = "test";
    newStream2.priority = NORMAL_SCENE;
    ProcessNew processNew;
    processNew.stream.push_back(newStream1);
    processNew.stream.push_back(newStream2);
    audioEffectService_->UpdateDuplicateScene(processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_018.
* @tc.desc  : Test UpdateDuplicateDefaultScene interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_018, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    ProcessNew processNew;
    Stream newStream0;
    Stream newStream1;
    Stream newStream2;
    newStream0.priority = NORMAL_SCENE;
    newStream1.priority = DEFAULT_SCENE;
    newStream2.priority = DEFAULT_SCENE;
    processNew.stream.push_back(newStream0);
    audioEffectService_->UpdateDuplicateDefaultScene(processNew);
    EXPECT_NE(audioEffectService_, nullptr);

    processNew.stream.push_back(newStream1);
    processNew.stream.push_back(newStream2);
    audioEffectService_->UpdateDuplicateDefaultScene(processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_019.
* @tc.desc  : Test UpdateUnavailableEffectChains/UpdateUnavailableEffectChainsRecord interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_019, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Stream newStream;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    newStream.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream);
    std::vector<std::string> availableLayout;
    audioEffectService_->UpdateUnavailableEffectChains(availableLayout, processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_020.
* @tc.desc  : Test UpdateUnavailableEffectChains/UpdateUnavailableEffectChainsRecord interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_020, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Device device1;
    Device device2;
    device1.chain = "test";
    device2.chain = "test";
    Stream newStream;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    streamEffect.devicePort.push_back(device1);
    streamEffect.devicePort.push_back(device2);
    newStream.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream);
    std::vector<std::string> availableLayout;
    audioEffectService_->UpdateUnavailableEffectChains(availableLayout, processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_021.
* @tc.desc  : Test UpdateUnavailableEffectChains/UpdateUnavailableEffectChainsRecord interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_021, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Device device1;
    Device device2;
    device1.chain = "test1";
    device2.chain = "test2";
    Stream newStream;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    streamEffect.devicePort.push_back(device1);
    streamEffect.devicePort.push_back(device2);
    newStream.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream);
    std::vector<std::string> availableLayout;
    availableLayout.push_back("test1");
    audioEffectService_->UpdateUnavailableEffectChains(availableLayout, processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_022.
* @tc.desc  : Test UpdateSupportedEffectProperty interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_022, TestSize.Level1)
{
    Device device;
    Effect effect;
    EffectChain effectChain = {};
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;
    audioEffectService_->UpdateSupportedEffectProperty(device, device2PropertySet);
    EXPECT_NE(audioEffectService_, nullptr);

    device.chain = "test";
    effectChain.name = "test";
    effectChain.apply.push_back("test");
    audioEffectService_->supportedEffectConfig_.effectChains.push_back(effectChain);
    audioEffectService_->UpdateSupportedEffectProperty(device, device2PropertySet);
    EXPECT_NE(audioEffectService_, nullptr);

    effect.name = "test";
    device.type = "test";
    effect.effectProperty.push_back("test1");
    audioEffectService_->availableEffects_.push_back(effect);
    audioEffectService_->UpdateSupportedEffectProperty(device, device2PropertySet);
    EXPECT_NE(audioEffectService_, nullptr);

    std::set<std::pair<std::string, std::string>> deviceSet = {{"test1", "value1"}, {"test2", "value2"}};
    device2PropertySet.insert({"test", deviceSet});
    audioEffectService_->UpdateSupportedEffectProperty(device, device2PropertySet);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_023.
* @tc.desc  : Test UpdateDuplicateProcessNew interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_023, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Stream newStream;
    ProcessNew processNew;
    StreamEffectMode streamEffect;
    newStream.streamEffectMode.push_back(streamEffect);
    processNew.stream.push_back(newStream);
    std::vector<std::string> availableLayout;
    audioEffectService_->UpdateDuplicateProcessNew(availableLayout, processNew);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_024.
* @tc.desc  : Test BuildAvailableAEConfig interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_024, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->BuildAvailableAEConfig();
    EXPECT_NE(audioEffectService_, nullptr);

    EffectChain effectChain = {};
    PreStreamScene preStreamScene;
    PostStreamScene postStreamScene;
    audioEffectService_->oriEffectConfig_.effectChains.push_back(effectChain);
    audioEffectService_->oriEffectConfig_.preProcess.defaultScenes.push_back(preStreamScene);
    audioEffectService_->oriEffectConfig_.preProcess.normalScenes.push_back(preStreamScene);
    audioEffectService_->oriEffectConfig_.postProcess.defaultScenes.push_back(postStreamScene);
    audioEffectService_->oriEffectConfig_.postProcess.normalScenes.push_back(postStreamScene);
    audioEffectService_->BuildAvailableAEConfig();
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_025.
* @tc.desc  : Test ConstructEffectChainMode interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_025, TestSize.Level1)
{
    Device device1;
    Device device2;
    device2.chain = "chain";
    device2.type = "DEVICE_TYPE_DEFAULT";
    StreamEffectMode mode;
    mode.mode = "mode";
    mode.devicePort.push_back(device1);
    mode.devicePort.push_back(device2);
    std::string sceneType = "sceneType";
    EffectChainManagerParam effectChainMgrParam;
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->ConstructEffectChainMode(mode, sceneType, effectChainMgrParam);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_026.
* @tc.desc  : Test ConstructDefaultEffectProperty interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_026, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    EffectChain effectChain = {};
    std::string chainName = "chainName";
    std::unordered_map<std::string, std::string> effectDefaultProperty;
    audioEffectService_->supportedEffectConfig_.effectChains.push_back(effectChain);
    audioEffectService_->ConstructDefaultEffectProperty(chainName, effectDefaultProperty);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_027.
* @tc.desc  : Test ConstructDefaultEffectProperty interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_027, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    EffectChain effectChain = {};
    effectChain.name = "chainName";
    effectChain.apply.push_back("test");
    std::string chainName = "chainName";
    Effect effect;
    audioEffectService_->availableEffects_.push_back(effect);
    std::unordered_map<std::string, std::string> effectDefaultProperty;
    audioEffectService_->supportedEffectConfig_.effectChains.push_back(effectChain);
    audioEffectService_->ConstructDefaultEffectProperty(chainName, effectDefaultProperty);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_028.
* @tc.desc  : Test ConstructDefaultEffectProperty interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_028, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    EffectChain effectChain = {};
    effectChain.name = "chainName";
    effectChain.apply.push_back("test");
    effectChain.apply.push_back("test");
    std::string chainName = "chainName";
    Effect effect;
    effect.name = "test";
    effect.effectProperty.push_back("test");
    audioEffectService_->availableEffects_.push_back(effect);
    std::unordered_map<std::string, std::string> effectDefaultProperty;
    audioEffectService_->supportedEffectConfig_.effectChains.push_back(effectChain);
    audioEffectService_->ConstructDefaultEffectProperty(chainName, effectDefaultProperty);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_029.
* @tc.desc  : Test ConstructDefaultEffectProperty interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_029, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    EffectChain effectChain = {};
    effectChain.name = "chainName";
    effectChain.apply.push_back("test");
    std::string chainName = "chainName";
    Effect effect;
    effect.name = "test";
    audioEffectService_->availableEffects_.push_back(effect);
    std::unordered_map<std::string, std::string> effectDefaultProperty;
    audioEffectService_->supportedEffectConfig_.effectChains.push_back(effectChain);
    audioEffectService_->ConstructDefaultEffectProperty(chainName, effectDefaultProperty);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_030.
* @tc.desc  : Test ConstructEffectChainManagerParam interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_030, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Stream stream1;
    Stream stream2;
    stream1.scene = "test";
    stream1.priority = PRIOR_SCENE;
    stream2.scene = "test";
    stream2.priority = DEFAULT_SCENE;
    EffectChainManagerParam effectChainManagerParam;
    audioEffectService_->supportedEffectConfig_.postProcessNew.stream.push_back(stream1);
    audioEffectService_->supportedEffectConfig_.postProcessNew.stream.push_back(stream2);
    audioEffectService_->ConstructEffectChainManagerParam(effectChainManagerParam);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_031.
* @tc.desc  : Test ConstructEnhanceChainManagerParam interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_031, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Stream stream1;
    Stream stream2;
    stream1.scene = "test";
    stream1.priority = PRIOR_SCENE;
    stream2.scene = "test";
    stream2.priority = DEFAULT_SCENE;
    EffectChainManagerParam effectChainManagerParam;
    audioEffectService_->supportedEffectConfig_.preProcessNew.stream.push_back(stream1);
    audioEffectService_->supportedEffectConfig_.preProcessNew.stream.push_back(stream2);
    audioEffectService_->ConstructEnhanceChainManagerParam(effectChainManagerParam);
    EXPECT_NE(audioEffectService_, nullptr);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_032.
* @tc.desc  : Test AddSupportedPropertyByDeviceInner interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_032, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::set<std::pair<std::string, std::string>> mergedSet;
    const std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;
    int32_t result = audioEffectService_->AddSupportedPropertyByDeviceInner(DeviceType::DEVICE_TYPE_MAX,
        mergedSet, device2PropertySet);
    EXPECT_EQ(result, -1);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_033.
* @tc.desc  : Test AddSupportedPropertyByDeviceInner interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_033, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::set<std::pair<std::string, std::string>> mergedSet;
    std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;
    std::set<std::pair<std::string, std::string>> device2Property;
    device2PropertySet.insert({"DEVICE_TYPE_DEFAULT", device2Property});
    int32_t result = audioEffectService_->AddSupportedPropertyByDeviceInner(DeviceType::DEVICE_TYPE_INVALID,
        mergedSet, device2PropertySet);
    EXPECT_EQ(result, AUDIO_OK);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: audioEffectService_034.
* @tc.desc  : Test AddSupportedPropertyByDeviceInner interfaces.
*/
HWTEST(AudioEffectServiceTest, audioEffectService_034, TestSize.Level1)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::set<std::pair<std::string, std::string>> mergedSet;
    std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;
    std::set<std::pair<std::string, std::string>> device2Property;
    device2PropertySet.insert({"DEVICE_TYPE_DEFAULT", device2Property});
    int32_t result = audioEffectService_->AddSupportedPropertyByDeviceInner(DeviceType::DEVICE_TYPE_NONE,
        mergedSet, device2PropertySet);
    EXPECT_EQ(result, AUDIO_OK);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: GetOriginalEffectConfig.
* @tc.desc  : Test GetOriginalEffectConfig.
*/
HWTEST(AudioEffectServiceTest, GetOriginalEffectConfig, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->oriEffectConfig_.version = "v1.1.1";
    OriginalEffectConfig oriEffectConfig;
    std::string configVersion = "v1.1.1";
    audioEffectService_->GetOriginalEffectConfig(oriEffectConfig);
    EXPECT_EQ(oriEffectConfig.version, configVersion);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: GetAvailableEffects.
* @tc.desc  : Test GetAvailableEffects.
*/
HWTEST(AudioEffectServiceTest, GetAvailableEffects, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    Effect effect = {};
    audioEffectService_->availableEffects_.emplace_back(effect);
    std::vector<Effect> availableEffects;
    audioEffectService_->GetAvailableEffects(availableEffects);
    EXPECT_NE(availableEffects.size(), 0);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: UpdateAvailableEffects.
* @tc.desc  : Test UpdateAvailableEffects.
*/
HWTEST(AudioEffectServiceTest, UpdateAvailableEffects, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::vector<Effect> newAvailableEffects;
    audioEffectService_->UpdateAvailableEffects(newAvailableEffects);
    EXPECT_EQ(audioEffectService_->availableEffects_.size(), 0);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: GetSupportedEffectConfig.
* @tc.desc  : Test GetSupportedEffectConfig.
*/
HWTEST(AudioEffectServiceTest, GetSupportedEffectConfig, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    SupportedEffectConfig supportedEffectConfig;
    audioEffectService_->GetSupportedEffectConfig(supportedEffectConfig);
    EXPECT_EQ(supportedEffectConfig.effectChains.size(), 0);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: SetMasterSinkAvailable.
* @tc.desc  : Test SetMasterSinkAvailable.
*/
HWTEST(AudioEffectServiceTest, SetMasterSinkAvailable, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->SetMasterSinkAvailable();
    EXPECT_TRUE(audioEffectService_->isMasterSinkAvailable_);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: SetEffectChainManagerAvailable.
* @tc.desc  : Test SetEffectChainManagerAvailable.
*/
HWTEST(AudioEffectServiceTest, SetEffectChainManagerAvailable, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->SetEffectChainManagerAvailable();
    EXPECT_TRUE(audioEffectService_->isEffectChainManagerAvailable_);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: CanLoadEffectSinks.
* @tc.desc  : Test CanLoadEffectSinks.
*/
HWTEST(AudioEffectServiceTest, CanLoadEffectSinks, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->SetMasterSinkAvailable();
    audioEffectService_->SetEffectChainManagerAvailable();
    bool ret = audioEffectService_->CanLoadEffectSinks();
    EXPECT_TRUE(ret);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: QueryEffectManagerSceneMode.
* @tc.desc  : Test QueryEffectManagerSceneMode.
*/
HWTEST(AudioEffectServiceTest, QueryEffectManagerSceneMode, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    SupportedEffectConfig supportedEffectConfig;
    int32_t ret = audioEffectService_->QueryEffectManagerSceneMode(supportedEffectConfig);
    EXPECT_EQ(ret, 0);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: AddSupportedAudioEffectPropertyByDevice.
* @tc.desc  : Test AddSupportedAudioEffectPropertyByDevice.
*/
HWTEST(AudioEffectServiceTest, AddSupportedAudioEffectPropertyByDevice, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::set<std::pair<std::string, std::string>> mergedSet;
    std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;
    std::set<std::pair<std::string, std::string>> device2Property;
    device2PropertySet.insert({"DEVICE_TYPE_DEFAULT", device2Property});
    audioEffectService_->device2EffectPropertySet_ = device2PropertySet;
    int32_t result = audioEffectService_->AddSupportedAudioEffectPropertyByDevice(DeviceType::DEVICE_TYPE_NONE,
        mergedSet);
    EXPECT_EQ(result, AUDIO_OK);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: AddSupportedAudioEnhancePropertyByDevice.
* @tc.desc  : Test AddSupportedAudioEnhancePropertyByDevice.
*/
HWTEST(AudioEffectServiceTest, AddSupportedAudioEnhancePropertyByDevice, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    std::set<std::pair<std::string, std::string>> mergedSet;
    std::unordered_map<std::string, std::set<std::pair<std::string, std::string>>> device2PropertySet;
    std::set<std::pair<std::string, std::string>> device2Property;
    device2PropertySet.insert({"DEVICE_TYPE_DEFAULT", device2Property});
    audioEffectService_->device2EnhancePropertySet_ = device2PropertySet;
    int32_t result = audioEffectService_->AddSupportedAudioEnhancePropertyByDevice(DeviceType::DEVICE_TYPE_NONE,
        mergedSet);
    EXPECT_EQ(result, AUDIO_OK);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: MuteHintPriority_001.
* @tc.desc  : Capturer-level mute hint should override session-level mute hint.
*/
HWTEST(AudioEffectServiceTest, MuteHintPriority_001, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    uint32_t streamId = 1001;

    audioEffectService_->SetAppConfiguredCapturerMuteHint(streamId, false);
    bool applied = audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(streamId, true);
    EXPECT_FALSE(applied);
    EXPECT_FALSE(audioEffectService_->GetEffectiveAppMuteHint(streamId));
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: MuteHintPriority_002.
* @tc.desc  : Session-level mute hint should work when no capturer-level override exists.
*/
HWTEST(AudioEffectServiceTest, MuteHintPriority_002, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    uint32_t streamId = 1002;

    bool applied = audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(streamId, true);
    EXPECT_TRUE(applied);
    EXPECT_TRUE(audioEffectService_->GetEffectiveAppMuteHint(streamId));
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: EvaluateVoipBypassByAppMuteHint_001.
* @tc.desc  : Bypass decision should be based on all running voip streams.
*/
HWTEST(AudioEffectServiceTest, EvaluateVoipBypassByAppMuteHint_001, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();

    auto voipInfo1 = std::make_shared<AudioCapturerChangeInfo>();
    voipInfo1->sessionId = 2001;
    voipInfo1->capturerState = CAPTURER_RUNNING;
    voipInfo1->capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;

    auto voipInfo2 = std::make_shared<AudioCapturerChangeInfo>();
    voipInfo2->sessionId = 2002;
    voipInfo2->capturerState = CAPTURER_RUNNING;
    voipInfo2->capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;

    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { voipInfo1, voipInfo2 };
    audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(2001, true);
    audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(2002, true);
    audioEffectService_->EvaluateVoipBypassByAppMuteHint(capturerInfos);
    EXPECT_TRUE(audioEffectService_->isVoipBypassByAppMuteHintStateValid_);
    EXPECT_TRUE(audioEffectService_->currentVoipBypassByAppMuteHint_);
    EXPECT_EQ(audioEffectService_->lastVoipBypassTriggerSessionId_, 2001);

    audioEffectService_->SetAppConfiguredCapturerMuteHint(2002, false);
    audioEffectService_->EvaluateVoipBypassByAppMuteHint(capturerInfos);
    EXPECT_TRUE(audioEffectService_->isVoipBypassByAppMuteHintStateValid_);
    EXPECT_FALSE(audioEffectService_->currentVoipBypassByAppMuteHint_);
    EXPECT_EQ(audioEffectService_->lastVoipBypassTriggerSessionId_, 2002);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: EvaluateVoipBypassByAppMuteHint_002.
* @tc.desc  : Bypass should be disabled if any running voip stream has no mute hint config.
*/
HWTEST(AudioEffectServiceTest, EvaluateVoipBypassByAppMuteHint_002, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();

    auto voipInfo1 = std::make_shared<AudioCapturerChangeInfo>();
    voipInfo1->sessionId = 2101;
    voipInfo1->capturerState = CAPTURER_RUNNING;
    voipInfo1->capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;

    auto voipInfo2 = std::make_shared<AudioCapturerChangeInfo>();
    voipInfo2->sessionId = 2102;
    voipInfo2->capturerState = CAPTURER_RUNNING;
    voipInfo2->capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;

    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { voipInfo1, voipInfo2 };
    audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(2101, true);
    audioEffectService_->EvaluateVoipBypassByAppMuteHint(capturerInfos);
    EXPECT_TRUE(audioEffectService_->isVoipBypassByAppMuteHintStateValid_);
    EXPECT_FALSE(audioEffectService_->currentVoipBypassByAppMuteHint_);
    EXPECT_EQ(audioEffectService_->lastVoipBypassTriggerSessionId_, 2102);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: EvaluateVoipBypassByAppMuteHint_003.
* @tc.desc  : Bypass should be disabled when a voip stream turns from non-running to running without app mute hint.
*/
HWTEST(AudioEffectServiceTest, EvaluateVoipBypassByAppMuteHint_003, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();

    auto voipInfo1 = std::make_shared<AudioCapturerChangeInfo>();
    voipInfo1->sessionId = 2201;
    voipInfo1->capturerState = CAPTURER_RUNNING;
    voipInfo1->capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;

    auto voipInfo2 = std::make_shared<AudioCapturerChangeInfo>();
    voipInfo2->sessionId = 2202;
    voipInfo2->capturerState = CAPTURER_STOPPED;
    voipInfo2->capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;

    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { voipInfo1, voipInfo2 };
    audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(2201, true);
    audioEffectService_->EvaluateVoipBypassByAppMuteHint(capturerInfos);
    EXPECT_TRUE(audioEffectService_->currentVoipBypassByAppMuteHint_);
    EXPECT_EQ(audioEffectService_->lastVoipBypassTriggerSessionId_, 2201);

    voipInfo2->capturerState = CAPTURER_RUNNING;
    audioEffectService_->EvaluateVoipBypassByAppMuteHint(capturerInfos);
    EXPECT_FALSE(audioEffectService_->currentVoipBypassByAppMuteHint_);
    EXPECT_EQ(audioEffectService_->lastVoipBypassTriggerSessionId_, 2202);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: EvaluateVoipBypassByAppMuteHint_004.
* @tc.desc  : Bypass should be disabled when muted voip stream is removed from snapshot.
*/
HWTEST(AudioEffectServiceTest, EvaluateVoipBypassByAppMuteHint_004, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();

    auto voipInfo = std::make_shared<AudioCapturerChangeInfo>();
    voipInfo->sessionId = 2301;
    voipInfo->capturerState = CAPTURER_RUNNING;
    voipInfo->capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;

    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { voipInfo };
    audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(2301, true);
    audioEffectService_->EvaluateVoipBypassByAppMuteHint(capturerInfos);
    EXPECT_TRUE(audioEffectService_->currentVoipBypassByAppMuteHint_);
    EXPECT_EQ(audioEffectService_->lastVoipBypassTriggerSessionId_, 2301);

    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> emptyCapturerInfos;
    audioEffectService_->PruneInvalidAppMuteHintState(emptyCapturerInfos);
    audioEffectService_->EvaluateVoipBypassByAppMuteHint(emptyCapturerInfos);
    EXPECT_FALSE(audioEffectService_->currentVoipBypassByAppMuteHint_);
    EXPECT_EQ(audioEffectService_->lastVoipBypassTriggerSessionId_, 2301);
    EXPECT_FALSE(audioEffectService_->GetEffectiveAppMuteHint(2301));
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: PruneInvalidAppMuteHintState_001.
* @tc.desc  : Mute hint states should be removed when stream disappears from collector snapshot.
*/
HWTEST(AudioEffectServiceTest, PruneInvalidAppMuteHintState_001, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    audioEffectService_->SetAppConfiguredCapturerMuteHint(3001, true);
    audioEffectService_->SetAppConfiguredSessionMuteHintIfNoCapturerOverride(3002, true);

    auto activeInfo = std::make_shared<AudioCapturerChangeInfo>();
    activeInfo->sessionId = 3001;
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { activeInfo };

    audioEffectService_->PruneInvalidAppMuteHintState(capturerInfos);
    EXPECT_TRUE(audioEffectService_->GetEffectiveAppMuteHint(3001));
    EXPECT_FALSE(audioEffectService_->GetEffectiveAppMuteHint(3002));
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_001.
* @tc.desc  : Last running LIVE stream should win when multiple LIVE streams are active.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_001, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1001, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1002, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1001, 4001, CAPTURER_RUNNING);
    auto liveB = BuildLiveCapturerInfo(1002, 4002, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA, liveB };
    audioEffectService_->EvaluateLiveNoiseReductionMode(capturerInfos);

    EXPECT_TRUE(audioEffectService_->isLiveWinnerValid_);
    EXPECT_EQ(audioEffectService_->liveWinnerSessionId_, 4002);
    EXPECT_EQ(audioEffectService_->liveWinnerUid_, 1002);
    EXPECT_EQ(audioEffectService_->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_002.
* @tc.desc  : When latest LIVE stream stops, mode should switch back to the remaining LIVE stream.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_002, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1101, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1102, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1101, 4101, CAPTURER_RUNNING);
    auto liveB = BuildLiveCapturerInfo(1102, 4102, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA, liveB };
    audioEffectService_->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_EQ(audioEffectService_->liveWinnerSessionId_, 4102);

    liveB->capturerState = CAPTURER_STOPPED;
    audioEffectService_->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_TRUE(audioEffectService_->isLiveWinnerValid_);
    EXPECT_EQ(audioEffectService_->liveWinnerSessionId_, 4101);
    EXPECT_EQ(audioEffectService_->liveWinnerUid_, 1101);
    EXPECT_EQ(audioEffectService_->liveWinnerMode_, NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_003.
* @tc.desc  : When no LIVE stream is running, LIVE winner should be cleared.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_003, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1201, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1201, 4201, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA };
    audioEffectService_->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_TRUE(audioEffectService_->isLiveWinnerValid_);

    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> emptyInfos;
    audioEffectService_->EvaluateLiveNoiseReductionMode(emptyInfos);
    EXPECT_FALSE(audioEffectService_->isLiveWinnerValid_);
    EXPECT_FALSE(audioEffectService_->isLiveNoiseReductionApplied_);
    EXPECT_TRUE(audioEffectService_->liveSessionOrderMap_.empty());
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_004.
* @tc.desc  : Non-winner LIVE app setting should not override current winner mode.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_004, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1301, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1302, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1301, 4301, CAPTURER_RUNNING);
    auto liveB = BuildLiveCapturerInfo(1302, 4302, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA, liveB };
    audioEffectService_->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_EQ(audioEffectService_->liveWinnerUid_, 1302);
    EXPECT_EQ(audioEffectService_->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);

    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1301, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioEffectService_->liveWinnerUid_, 1302);
    EXPECT_EQ(audioEffectService_->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_005.
* @tc.desc  : LIVE winner and mode update should still work with high-priority non-LIVE stream running.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_005, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1401, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1402, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto voiceMsg = BuildCapturerInfo(1402, 4401, CAPTURER_RUNNING, SOURCE_TYPE_VOICE_MESSAGE);
    auto live = BuildLiveCapturerInfo(1401, 4402, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { voiceMsg, live };
    audioEffectService_->EvaluateLiveNoiseReductionMode(capturerInfos);

    EXPECT_TRUE(audioEffectService_->isLiveWinnerValid_);
    EXPECT_EQ(audioEffectService_->liveWinnerUid_, 1401);
    EXPECT_EQ(audioEffectService_->liveWinnerSessionId_, 4402);
    EXPECT_EQ(audioEffectService_->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);

    // Panel operation for LIVE should take effect even when a higher-priority non-LIVE stream is running.
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1401, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioEffectService_->liveWinnerUid_, 1401);
    EXPECT_EQ(audioEffectService_->liveWinnerMode_, NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_006.
* @tc.desc  : Noise reduction should only support local MIC device.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_006, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto localMic = BuildMicInputDevice();
    auto remoteMic = BuildRemoteMicInputDevice();
    ASSERT_NE(localMic, nullptr);
    ASSERT_NE(remoteMic, nullptr);

    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1501, localMic, NOISE_REDUCTION_MODE_FIDELITY), 0);
    EXPECT_NE(audioEffectService_->SetNoiseReductionMode(1501, remoteMic, NOISE_REDUCTION_MODE_FIDELITY), 0);

    NoiseReductionMode mode = NOISE_REDUCTION_MODE_FIDELITY;
    EXPECT_EQ(audioEffectService_->GetNoiseReductionMode(1501, localMic, mode), 0);
    EXPECT_EQ(mode, NOISE_REDUCTION_MODE_FIDELITY);
    EXPECT_NE(audioEffectService_->GetNoiseReductionMode(1501, remoteMic, mode), 0);

    std::vector<NoiseReductionMode> modes;
    EXPECT_EQ(audioEffectService_->GetSupportedNoiseReductionModes(localMic, modes), 0);
    EXPECT_EQ(modes.size(), 2);
    EXPECT_EQ(modes[0], NOISE_REDUCTION_MODE_FIDELITY);
    EXPECT_EQ(modes[1], NOISE_REDUCTION_MODE_PURE_VOCALS);
    EXPECT_NE(audioEffectService_->GetSupportedNoiseReductionModes(remoteMic, modes), 0);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_007.
* @tc.desc  : SetNoiseReductionMode should record mode by uid and device.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_007, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    NoiseReductionMode mode = NOISE_REDUCTION_MODE_FIDELITY;
    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1601, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioEffectService_->GetNoiseReductionMode(1601, micDevice, mode), 0);
    EXPECT_EQ(mode, NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_008.
* @tc.desc  : Update capability should normalize and expose supported modes for the device.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_008, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    NoiseReductionCapability capability;
    capability.device = micDevice;
    capability.supportedModes = {
        NOISE_REDUCTION_MODE_PURE_VOCALS,
        NOISE_REDUCTION_MODE_FIDELITY,
        NOISE_REDUCTION_MODE_PURE_VOCALS
    };

    EXPECT_EQ(audioEffectService_->UpdateDeviceNoiseReductionCapability(capability), 0);

    std::vector<NoiseReductionMode> modes;
    EXPECT_EQ(audioEffectService_->GetSupportedNoiseReductionModes(micDevice, modes), 0);
    ASSERT_EQ(modes.size(), 2);
    EXPECT_EQ(modes[0], NOISE_REDUCTION_MODE_FIDELITY);
    EXPECT_EQ(modes[1], NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_009.
* @tc.desc  : Update capability should reset recorded mode if the current mode is no longer supported.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_009, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    EXPECT_EQ(audioEffectService_->SetNoiseReductionMode(1701, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);

    NoiseReductionCapability capability;
    capability.device = micDevice;
    capability.supportedModes = { NOISE_REDUCTION_MODE_FIDELITY };
    EXPECT_EQ(audioEffectService_->UpdateDeviceNoiseReductionCapability(capability), 0);

    NoiseReductionMode mode = NOISE_REDUCTION_MODE_PURE_VOCALS;
    EXPECT_EQ(audioEffectService_->GetNoiseReductionMode(1701, micDevice, mode), 0);
    EXPECT_EQ(mode, NOISE_REDUCTION_MODE_FIDELITY);

    std::vector<NoiseReductionMode> modes;
    EXPECT_EQ(audioEffectService_->GetSupportedNoiseReductionModes(micDevice, modes), 0);
    ASSERT_EQ(modes.size(), 1);
    EXPECT_EQ(modes[0], NOISE_REDUCTION_MODE_FIDELITY);
}

/**
* @tc.name  : Test AudioEffectService.
* @tc.number: LiveNoiseReductionPriority_010.
* @tc.desc  : Update capability should fail when supportedModes becomes empty after normalization.
*/
HWTEST(AudioEffectServiceTest, LiveNoiseReductionPriority_010, TestSize.Level4)
{
    auto audioEffectService_ = std::make_shared<AudioEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    NoiseReductionCapability capability;
    capability.device = micDevice;
    capability.supportedModes = {};
    EXPECT_NE(audioEffectService_->UpdateDeviceNoiseReductionCapability(capability), 0);

    // NOISE_REDUCTION_MODE_MAX follows the previous enum item value.
    // Because NOISE_REDUCTION_MODE_ORIGINAL is an alias of FIDELITY, MAX is not an invalid mode here.
    capability.supportedModes = {
        static_cast<NoiseReductionMode>(static_cast<int32_t>(NOISE_REDUCTION_MODE_MAX) + 1)
    };
    EXPECT_NE(audioEffectService_->UpdateDeviceNoiseReductionCapability(capability), 0);
}
} // namespace AudioStandard
} // namespace OHOS
