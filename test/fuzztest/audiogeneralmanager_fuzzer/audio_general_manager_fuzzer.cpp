/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <vector>

#include "audio_general_manager.h"
#include "../fuzz_utils.h"

namespace OHOS {
namespace AudioStandard {

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();

constexpr size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
constexpr int32_t INVALID_UID_VALUE = -1;
constexpr int32_t MIN_DEVICE_INFO_UPDATE_COMMAND = CATEGORY_UPDATE;
constexpr uint32_t DEVICE_FLAG_RANGE = DEVICE_FLAG_MAX;
constexpr uint32_t DEVICE_TYPE_RANGE = DEVICE_TYPE_MAX;
constexpr uint32_t CONTENT_TYPE_RANGE = CONTENT_TYPE_ULTRASONIC + 1;
constexpr uint32_t STREAM_USAGE_RANGE = STREAM_USAGE_MAX + 1;
constexpr uint32_t SOURCE_TYPE_RANGE = SOURCE_TYPE_MAX + 1;
constexpr uint32_t AUDIO_VOLUME_TYPE_RANGE = STREAM_ALL + 1;
constexpr uint32_t API_VERSION_RANGE = API_11 - API_9 + 1;
constexpr uint32_t PREFERRED_TYPE_RANGE = AUDIO_RECOGNITION_CAPTURE + 1;
constexpr uint32_t AUDIO_REASON_CASE_COUNT = 8;
constexpr uint32_t KEY_VALUE_PAIR_COUNT = 2;
constexpr uint32_t MAC_ADDRESS_RANGE = 100;
constexpr uint32_t ASR_MUTE_MODE_RANGE = 5;
constexpr uint32_t DEVICE_INFO_UPDATE_COMMAND_RANGE = EXCEPTION_FLAG_UPDATE;

const std::string NETWORK_ID = "LocalDevice";
const std::string MAC_ADDRESS_PREFIX = "AA:BB:CC:DD:EE:";
const std::string EXTRA_PARAMETER_KEY = "fuzz_key";
const std::string PRIVATE_DEVICE_ADDRESS = "11:22:33:44:55:66";

typedef void (*TestFuncs)();

class FocusInfoChangeCallbackFuzz : public AudioFocusInfoChangeCallback {
public:
    void OnAudioFocusInfoChange(const std::list<std::pair<AudioInterrupt, AudioFocuState>> &focusInfoList) override
    {
        if (focusInfoList.empty()) {
            return;
        }
    }
};

class PreferredOutputDeviceChangeCallbackFuzz : public AudioPreferredOutputDeviceChangeCallback {
public:
    void OnPreferredOutputDeviceUpdated(const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc) override
    {
        if (desc.empty()) {
            return;
        }
    }
};

class PreferredInputDeviceChangeCallbackFuzz : public AudioPreferredInputDeviceChangeCallback {
public:
    void OnPreferredInputDeviceUpdated(const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc) override
    {
        if (desc.empty()) {
            return;
        }
    }
};

class DeviceChangeCallbackFuzz : public AudioManagerDeviceChangeCallback {
public:
    void OnDeviceChange(const DeviceChangeAction &deviceChangeAction) override
    {
        if (deviceChangeAction.deviceDescriptors.empty()) {
            return;
        }
    }
};

class DeviceInfoUpdateCallbackFuzz : public AudioManagerDeviceInfoUpdateCallback {
public:
    void OnDeviceInfoUpdate(const DeviceChangeAction &deviceChangeAction) override
    {
        if (deviceChangeAction.deviceDescriptors.empty()) {
            return;
        }
    }
};

class QueryClientTypeCallbackFuzz : public AudioQueryClientTypeCallback {
public:
    bool OnQueryClientType(const std::string &bundleName, uint32_t uid) override
    {
        return !bundleName.empty() && uid != 0;
    }
};

class QueryDeviceVolumeBehaviorCallbackFuzz : public AudioQueryDeviceVolumeBehaviorCallback {
public:
    VolumeBehavior OnQueryDeviceVolumeBehavior() override
    {
        VolumeBehavior behavior;
        behavior.isReady = true;
        behavior.isVolumeControlDisabled = false;
        behavior.databaseVolumeName = "fuzz_volume";
        return behavior;
    }
};

class VolumeKeyEventCallbackFuzz : public VolumeKeyEventCallback {
public:
    void OnVolumeKeyEvent(VolumeEvent volumeEvent) override
    {
        if (volumeEvent.volume == 0) {
            return;
        }
    }
};

class CapturerStateChangeCallbackFuzz : public AudioCapturerStateChangeCallback {
public:
    void OnCapturerStateChange(
        const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &audioCapturerChangeInfos) override
    {
        if (audioCapturerChangeInfos.empty()) {
            return;
        }
    }
};

class RendererStateChangeCallbackFuzz : public AudioRendererStateChangeCallback {
public:
    void OnRendererStateChange(
        const std::vector<std::shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos) override
    {
        if (audioRendererChangeInfos.empty()) {
            return;
        }
    }
};

class AudioSceneChangedCallbackFuzz : public AudioManagerAudioSceneChangedCallback {
public:
    void OnAudioSceneChange(const AudioScene audioScene) override
    {
        if (audioScene == AUDIO_SCENE_INVALID) {
            return;
        }
    }
};

class PreferredDeviceSetCallbackFuzz : public PreferredDeviceSetCallback {
public:
    void OnPreferredDeviceSet(PreferredType preferredType, const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc,
        int32_t uid, const std::string &caller) override
    {
        if (deviceDesc == nullptr || caller.empty() || uid < INVALID_UID_VALUE ||
            preferredType < AUDIO_MEDIA_RENDER) {
            return;
        }
    }
};

AudioRendererInfo CreateRendererInfo()
{
    AudioRendererInfo rendererInfo;
    rendererInfo.contentType = static_cast<ContentType>(
        g_fuzzUtils.GetData<uint32_t>() % CONTENT_TYPE_RANGE);
    rendererInfo.streamUsage = static_cast<StreamUsage>(
        g_fuzzUtils.GetData<uint32_t>() % STREAM_USAGE_RANGE);
    rendererInfo.rendererFlags = g_fuzzUtils.GetData<int32_t>();
    return rendererInfo;
}

AudioCapturerInfo CreateCapturerInfo()
{
    AudioCapturerInfo capturerInfo;
    capturerInfo.sourceType = static_cast<SourceType>(
        g_fuzzUtils.GetData<uint32_t>() % SOURCE_TYPE_RANGE);
    capturerInfo.capturerFlags = g_fuzzUtils.GetData<int32_t>();
    return capturerInfo;
}

std::shared_ptr<AudioDeviceDescriptor> CreateDeviceDescriptor(DeviceRole deviceRole)
{
    std::shared_ptr<AudioDeviceDescriptor> descriptor = std::make_shared<AudioDeviceDescriptor>();
    if (descriptor == nullptr) {
        return nullptr;
    }

    descriptor->deviceRole_ = deviceRole;
    descriptor->deviceType_ = static_cast<DeviceType>(g_fuzzUtils.GetData<uint32_t>() % DEVICE_TYPE_RANGE);
    descriptor->networkId_ = NETWORK_ID;
    descriptor->macAddress_ = MAC_ADDRESS_PREFIX +
        std::to_string(g_fuzzUtils.GetData<uint32_t>() % MAC_ADDRESS_RANGE);
    return descriptor;
}

AudioStreamDeviceChangeReasonExt CreateChangeReason()
{
    const AudioStreamDeviceChangeReasonExt::ExtEnum reasons[AUDIO_REASON_CASE_COUNT] = {
        AudioStreamDeviceChangeReasonExt::ExtEnum::UNKNOWN,
        AudioStreamDeviceChangeReasonExt::ExtEnum::NEW_DEVICE_AVAILABLE,
        AudioStreamDeviceChangeReasonExt::ExtEnum::OLD_DEVICE_UNAVALIABLE,
        AudioStreamDeviceChangeReasonExt::ExtEnum::OVERRODE,
        AudioStreamDeviceChangeReasonExt::ExtEnum::AUDIO_SESSION_ACTIVATE,
        AudioStreamDeviceChangeReasonExt::ExtEnum::SET_AUDIO_SCENE,
        AudioStreamDeviceChangeReasonExt::ExtEnum::CALL_OR_RING_TO_DEFAULT,
        AudioStreamDeviceChangeReasonExt::ExtEnum::SELECTED_DEVICE_CONNECT_FAILED,
    };
    uint32_t reasonIndex = g_fuzzUtils.GetData<uint32_t>() % AUDIO_REASON_CASE_COUNT;
    return AudioStreamDeviceChangeReasonExt(reasons[reasonIndex]);
}

DeviceFlag CreateDeviceFlag()
{
    return static_cast<DeviceFlag>(g_fuzzUtils.GetData<uint32_t>() % DEVICE_FLAG_RANGE);
}

PreferredType CreatePreferredType()
{
    return static_cast<PreferredType>(g_fuzzUtils.GetData<uint32_t>() % PREFERRED_TYPE_RANGE);
}

DeviceInfoUpdateCommand CreateDeviceInfoUpdateCommand()
{
    uint32_t command = g_fuzzUtils.GetData<uint32_t>() % DEVICE_INFO_UPDATE_COMMAND_RANGE;
    return static_cast<DeviceInfoUpdateCommand>(command + MIN_DEVICE_INFO_UPDATE_COMMAND);
}

AudioVolumeType CreateAudioVolumeType()
{
    return static_cast<AudioVolumeType>(g_fuzzUtils.GetData<uint32_t>() % AUDIO_VOLUME_TYPE_RANGE);
}

API_VERSION CreateApiVersion()
{
    uint32_t apiVersionIndex = g_fuzzUtils.GetData<uint32_t>() % API_VERSION_RANGE;
    return static_cast<API_VERSION>(API_9 + apiVersionIndex);
}

std::vector<std::pair<std::string, std::string>> CreateExtraParameters()
{
    std::vector<std::pair<std::string, std::string>> kvpairs;
    for (uint32_t index = 0; index < KEY_VALUE_PAIR_COUNT; index++) {
        std::string key = "k_" + std::to_string(g_fuzzUtils.GetData<uint32_t>());
        std::string value = "v_" + std::to_string(g_fuzzUtils.GetData<uint32_t>());
        kvpairs.emplace_back(key, value);
    }
    return kvpairs;
}

sptr<AudioRendererFilter> CreateRendererFilter()
{
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    if (audioRendererFilter != nullptr) {
        audioRendererFilter->uid = g_fuzzUtils.GetData<int32_t>();
    }
    return audioRendererFilter;
}

void RunDevicePreferenceTests(AudioGeneralManager *audioGeneralManager,
    const std::shared_ptr<AudioDeviceDescriptor> &outputDevice, const AudioRendererInfo &rendererInfo,
    const AudioCapturerInfo &capturerInfo)
{
    VolumeBehavior volumeBehavior;
    volumeBehavior.isReady = g_fuzzUtils.GetData<bool>();
    volumeBehavior.isVolumeControlDisabled = g_fuzzUtils.GetData<bool>();
    volumeBehavior.databaseVolumeName = "db_" + std::to_string(g_fuzzUtils.GetData<uint32_t>());
    audioGeneralManager->SetDeviceVolumeBehavior(NETWORK_ID, outputDevice->deviceType_, volumeBehavior);

    audioGeneralManager->TriggerFetchDevice(CreateChangeReason());
    audioGeneralManager->SetPreferredDevice(
        CreatePreferredType(), outputDevice, g_fuzzUtils.GetData<int32_t>());
    audioGeneralManager->SetPreferredDevice(CreatePreferredType(), nullptr, INVALID_UID_VALUE);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> preferredOutputDevices;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> preferredInputDevices;
    audioGeneralManager->GetPreferredOutputDeviceForRendererInfo(rendererInfo, preferredOutputDevices);
    audioGeneralManager->GetPreferredInputDeviceForCapturerInfo(capturerInfo, preferredInputDevices);
}

void RunSelectOutputDeviceTests(AudioGeneralManager *audioGeneralManager,
    const std::shared_ptr<AudioDeviceDescriptor> &outputDevice,
    const std::shared_ptr<AudioDeviceDescriptor> &inputDevice,
    const sptr<AudioRendererFilter> &audioRendererFilter)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDevices;
    selectedDevices.push_back(outputDevice);
    audioGeneralManager->SelectOutputDevice(selectedDevices);

    selectedDevices.clear();
    selectedDevices.push_back(inputDevice);
    audioGeneralManager->SelectOutputDevice(selectedDevices);

    selectedDevices.clear();
    selectedDevices.push_back(nullptr);
    audioGeneralManager->SelectOutputDevice(selectedDevices);

    selectedDevices.clear();
    selectedDevices.push_back(outputDevice);
    audioGeneralManager->SelectOutputDevice(audioRendererFilter, selectedDevices);
    audioGeneralManager->SelectOutputDevice(nullptr, selectedDevices);
}

void RunDeviceStateControlTests(AudioGeneralManager *audioGeneralManager,
    const std::shared_ptr<AudioDeviceDescriptor> &outputDevice,
    const std::shared_ptr<AudioDeviceDescriptor> &nullDevice,
    const sptr<AudioRendererFilter> &audioRendererFilter)
{
    std::shared_ptr<AudioDeviceDescriptor> mutableOutputDevice(outputDevice);
    std::shared_ptr<AudioDeviceDescriptor> mutableNullDevice(nullDevice);
    audioGeneralManager->SetDeviceConnectionStatus(mutableOutputDevice, g_fuzzUtils.GetData<bool>());
    audioGeneralManager->SetDeviceConnectionStatus(mutableNullDevice, g_fuzzUtils.GetData<bool>());
    audioGeneralManager->UpdateDeviceInfo(mutableOutputDevice, CreateDeviceInfoUpdateCommand());
    audioGeneralManager->UpdateDeviceInfo(mutableNullDevice, CreateDeviceInfoUpdateCommand());

    audioGeneralManager->SetAsrVoiceMuteMode(
        static_cast<AsrVoiceMuteMode>(g_fuzzUtils.GetData<uint32_t>() % ASR_MUTE_MODE_RANGE),
        g_fuzzUtils.GetData<bool>());

    audioGeneralManager->SelectPrivateDevice(outputDevice->deviceType_, PRIVATE_DEVICE_ADDRESS);
    audioGeneralManager->ForceSelectDevice(
        outputDevice->deviceType_, PRIVATE_DEVICE_ADDRESS, audioRendererFilter);
    audioGeneralManager->SetActiveHfpDevice(PRIVATE_DEVICE_ADDRESS);
    audioGeneralManager->GetDevicesInner(CreateDeviceFlag());
}

void AudioGeneralManagerBasicFuzzTest()
{
    AudioGeneralManager *audioGeneralManager = AudioGeneralManager::GetInstance();
    if (audioGeneralManager == nullptr) {
        return;
    }

    audioGeneralManager->GetCallingPid();
    audioGeneralManager->GetAudioGeneralManagerProxy();
    audioGeneralManager->GetAudioScene();
    audioGeneralManager->GetActiveOutputDevice();
    audioGeneralManager->RestoreDistributedDeviceInfo();
}

void AudioGeneralManagerCallbackFuzzTest()
{
    AudioGeneralManager *audioGeneralManager = AudioGeneralManager::GetInstance();
    if (audioGeneralManager == nullptr) {
        return;
    }

    std::shared_ptr<AudioFocusInfoChangeCallback> focusInfoCallback =
        std::make_shared<FocusInfoChangeCallbackFuzz>();
    std::shared_ptr<AudioManagerDeviceChangeCallback> deviceChangeCallback =
        std::make_shared<DeviceChangeCallbackFuzz>();
    std::shared_ptr<AudioManagerDeviceInfoUpdateCallback> deviceInfoUpdateCallback =
        std::make_shared<DeviceInfoUpdateCallbackFuzz>();
    std::shared_ptr<AudioQueryClientTypeCallback> queryClientTypeCallback =
        std::make_shared<QueryClientTypeCallbackFuzz>();
    std::shared_ptr<AudioQueryDeviceVolumeBehaviorCallback> queryVolumeBehaviorCallback =
        std::make_shared<QueryDeviceVolumeBehaviorCallbackFuzz>();
    std::shared_ptr<AudioManagerAudioSceneChangedCallback> sceneChangedCallback =
        std::make_shared<AudioSceneChangedCallbackFuzz>();
    std::shared_ptr<PreferredDeviceSetCallback> preferredDeviceSetCallback =
        std::make_shared<PreferredDeviceSetCallbackFuzz>();

    audioGeneralManager->SetAudioDeviceRefinerCallback(nullptr);
    audioGeneralManager->UnsetAudioDeviceRefinerCallback();
    audioGeneralManager->SetAudioClientInfoMgrCallback(nullptr);
    audioGeneralManager->SetSleAudioOperationCallback(nullptr);

    audioGeneralManager->RegisterFocusInfoChangeCallback(focusInfoCallback);
    audioGeneralManager->UnregisterFocusInfoChangeCallback(focusInfoCallback);
    audioGeneralManager->RegisterFocusInfoChangeCallback(nullptr);
    audioGeneralManager->UnregisterFocusInfoChangeCallback(nullptr);

    audioGeneralManager->SetDeviceChangeCallback(CreateDeviceFlag(), deviceChangeCallback);
    audioGeneralManager->SetDeviceChangeCallback(CreateDeviceFlag(), nullptr);
    audioGeneralManager->SetDeviceInfoUpdateCallback(deviceInfoUpdateCallback);
    audioGeneralManager->SetDeviceInfoUpdateCallback(nullptr);
    audioGeneralManager->SetQueryClientTypeCallback(queryClientTypeCallback);
    audioGeneralManager->SetQueryClientTypeCallback(nullptr);
    audioGeneralManager->SetQueryDeviceVolumeBehaviorCallback(queryVolumeBehaviorCallback);
    audioGeneralManager->SetQueryDeviceVolumeBehaviorCallback(nullptr);
    audioGeneralManager->SetAudioSceneChangeCallback(sceneChangedCallback);
    audioGeneralManager->SetAudioSceneChangeCallback(nullptr);

    audioGeneralManager->RegisterPreferredDeviceSetCallback(preferredDeviceSetCallback);
    audioGeneralManager->UnregisterPreferredDeviceSetCallback(preferredDeviceSetCallback);
    audioGeneralManager->RegisterPreferredDeviceSetCallback(nullptr);
    audioGeneralManager->UnregisterPreferredDeviceSetCallback(nullptr);
}

void AudioGeneralManagerDeviceFuzzTest()
{
    AudioGeneralManager *audioGeneralManager = AudioGeneralManager::GetInstance();
    if (audioGeneralManager == nullptr) {
        return;
    }

    AudioRendererInfo rendererInfo = CreateRendererInfo();
    AudioCapturerInfo capturerInfo = CreateCapturerInfo();

    std::shared_ptr<AudioDeviceDescriptor> outputDevice = CreateDeviceDescriptor(OUTPUT_DEVICE);
    std::shared_ptr<AudioDeviceDescriptor> inputDevice = CreateDeviceDescriptor(INPUT_DEVICE);
    std::shared_ptr<AudioDeviceDescriptor> nullDevice = nullptr;
    if (outputDevice == nullptr || inputDevice == nullptr) {
        return;
    }
    sptr<AudioRendererFilter> audioRendererFilter = CreateRendererFilter();
    RunDevicePreferenceTests(audioGeneralManager, outputDevice, rendererInfo, capturerInfo);
    RunSelectOutputDeviceTests(audioGeneralManager, outputDevice, inputDevice, audioRendererFilter);
    RunDeviceStateControlTests(audioGeneralManager, outputDevice, nullDevice, audioRendererFilter);
}

void AudioGeneralManagerStreamStateFuzzTest()
{
    AudioGeneralManager *audioGeneralManager = AudioGeneralManager::GetInstance();
    if (audioGeneralManager == nullptr) {
        return;
    }

    AudioRendererInfo rendererInfo = CreateRendererInfo();
    AudioCapturerInfo capturerInfo = CreateCapturerInfo();

    std::shared_ptr<AudioPreferredOutputDeviceChangeCallback> preferredOutputCallback =
        std::make_shared<PreferredOutputDeviceChangeCallbackFuzz>();
    std::shared_ptr<AudioPreferredInputDeviceChangeCallback> preferredInputCallback =
        std::make_shared<PreferredInputDeviceChangeCallbackFuzz>();
    std::shared_ptr<VolumeKeyEventCallback> volumeKeyEventCallback = std::make_shared<VolumeKeyEventCallbackFuzz>();
    std::shared_ptr<AudioCapturerStateChangeCallback> capturerStateChangeCallback =
        std::make_shared<CapturerStateChangeCallbackFuzz>();
    std::shared_ptr<AudioRendererStateChangeCallback> rendererStateChangeCallback =
        std::make_shared<RendererStateChangeCallbackFuzz>();

    audioGeneralManager->SetPreferredOutputDeviceChangeCallback(rendererInfo, preferredOutputCallback);
    audioGeneralManager->SetPreferredOutputDeviceChangeCallback(rendererInfo, nullptr);
    audioGeneralManager->SetPreferredInputDeviceChangeCallback(capturerInfo, preferredInputCallback);
    audioGeneralManager->SetPreferredInputDeviceChangeCallback(capturerInfo, nullptr);

    int32_t clientPid = g_fuzzUtils.GetData<int32_t>();
    audioGeneralManager->RegisterVolumeKeyEventCallback(clientPid, volumeKeyEventCallback, CreateApiVersion());
    audioGeneralManager->RegisterVolumeKeyEventCallback(clientPid, nullptr, CreateApiVersion());
    audioGeneralManager->UnregisterVolumeKeyEventCallback(clientPid, volumeKeyEventCallback);
    audioGeneralManager->UnregisterVolumeKeyEventCallback(clientPid, nullptr);

    audioGeneralManager->RegisterAudioCapturerEventListener(clientPid, capturerStateChangeCallback);
    audioGeneralManager->RegisterAudioCapturerEventListener(clientPid, nullptr);
    audioGeneralManager->RegisterAudioRendererEventListener(rendererStateChangeCallback);
    audioGeneralManager->RegisterAudioRendererEventListener(nullptr);

    std::vector<std::shared_ptr<AudioRendererChangeInfo>> rendererChangeInfos;
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerChangeInfos;
    std::list<std::pair<AudioInterrupt, AudioFocuState>> focusInfoList;
    audioGeneralManager->GetCurrentRendererChangeInfos(rendererChangeInfos);
    audioGeneralManager->GetCurrentCapturerChangeInfos(capturerChangeInfos);
    audioGeneralManager->GetAudioFocusInfoList(focusInfoList);
}

void AudioGeneralManagerVolumeAndExtraParamFuzzTest()
{
    AudioGeneralManager *audioGeneralManager = AudioGeneralManager::GetInstance();
    if (audioGeneralManager == nullptr) {
        return;
    }

    audioGeneralManager->GetVolume(CreateAudioVolumeType());
    audioGeneralManager->GetMaxVolume(CreateAudioVolumeType());
    audioGeneralManager->SetExtraParameters(EXTRA_PARAMETER_KEY, CreateExtraParameters());
    audioGeneralManager->SetAudioSceneChangeCallback(nullptr);
    audioGeneralManager->GetAudioScene();
    audioGeneralManager->SetAudioSceneChangeCallback(std::make_shared<AudioSceneChangedCallbackFuzz>());
    audioGeneralManager->SetAudioSceneChangeCallback(nullptr);
    audioGeneralManager->TriggerFetchDevice(CreateChangeReason());
    audioGeneralManager->TriggerFetchDevice(
        AudioStreamDeviceChangeReasonExt(AudioStreamDeviceChangeReasonExt::ExtEnum::SET_AUDIO_SCENE));
}

std::vector<TestFuncs> g_testFuncs = {
    AudioGeneralManagerBasicFuzzTest,
    AudioGeneralManagerCallbackFuzzTest,
    AudioGeneralManagerDeviceFuzzTest,
    AudioGeneralManagerStreamStateFuzzTest,
    AudioGeneralManagerVolumeAndExtraParamFuzzTest,
};

} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::g_fuzzUtils.fuzzTest(data, size, OHOS::AudioStandard::g_testFuncs);
    return 0;
}
