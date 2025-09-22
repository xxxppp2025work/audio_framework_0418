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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fuzzer/FuzzedDataProvider.h>
#include "audio_info.h"
#include "audio_policy_server.h"
#include "audio_policy_service.h"
#include "audio_device_info.h"
#include "audio_utils.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include "access_token.h"
#include "audio_channel_blend.h"
#include "volume_ramp.h"
#include "audio_speed.h"

#include "audio_policy_utils.h"
#include "audio_stream_descriptor.h"
#include "audio_limiter_manager.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
const size_t THRESHOLD = 10;
const size_t MAX_FLAG = 1025;
const size_t MAX_BUNDLE_NAME_LENGTH = 64;
static int32_t NUM_2 = 2;

typedef void (*TestFuncs)();

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

vector<DeviceType> DeviceTypeVec = {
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
    DEVICE_TYPE_MAX,
};

vector<StreamUsage> StreamUsageVec = {
    STREAM_USAGE_INVALID,
    STREAM_USAGE_UNKNOWN,
    STREAM_USAGE_MEDIA,
    STREAM_USAGE_MUSIC,
    STREAM_USAGE_VOICE_COMMUNICATION,
    STREAM_USAGE_VOICE_ASSISTANT,
    STREAM_USAGE_ALARM,
    STREAM_USAGE_VOICE_MESSAGE,
    STREAM_USAGE_NOTIFICATION_RINGTONE,
    STREAM_USAGE_RINGTONE,
    STREAM_USAGE_NOTIFICATION,
    STREAM_USAGE_ACCESSIBILITY,
    STREAM_USAGE_SYSTEM,
    STREAM_USAGE_MOVIE,
    STREAM_USAGE_GAME,
    STREAM_USAGE_AUDIOBOOK,
    STREAM_USAGE_NAVIGATION,
    STREAM_USAGE_DTMF,
    STREAM_USAGE_ENFORCED_TONE,
    STREAM_USAGE_ULTRASONIC,
    STREAM_USAGE_VIDEO_COMMUNICATION,
    STREAM_USAGE_RANGING,
    STREAM_USAGE_VOICE_MODEM_COMMUNICATION,
    STREAM_USAGE_VOICE_RINGTONE,
    STREAM_USAGE_VOICE_CALL_ASSISTANT,
    STREAM_USAGE_MAX,
};

vector<DeviceFlag> validFlagVec = {
    NONE_DEVICES_FLAG,
    OUTPUT_DEVICES_FLAG,
    INPUT_DEVICES_FLAG,
    ALL_DEVICES_FLAG,
    DISTRIBUTED_OUTPUT_DEVICES_FLAG,
    DISTRIBUTED_INPUT_DEVICES_FLAG,
    ALL_DISTRIBUTED_DEVICES_FLAG,
    ALL_L_D_DEVICES_FLAG
};

vector<ContentType> contentTypeVec = {
    CONTENT_TYPE_UNKNOWN,
    CONTENT_TYPE_SPEECH,
    CONTENT_TYPE_MUSIC,
    CONTENT_TYPE_MOVIE,
    CONTENT_TYPE_SONIFICATION,
    CONTENT_TYPE_RINGTONE,
    // other ContentType
    CONTENT_TYPE_PROMPT,
    CONTENT_TYPE_GAME,
    CONTENT_TYPE_DTMF,
    CONTENT_TYPE_ULTRASONIC
};

vector<SourceType> sourceTypeVec = {
    SOURCE_TYPE_INVALID,
    SOURCE_TYPE_MIC,
    SOURCE_TYPE_VOICE_RECOGNITION,
    SOURCE_TYPE_PLAYBACK_CAPTURE,
    SOURCE_TYPE_WAKEUP,
    SOURCE_TYPE_VOICE_CALL,
    SOURCE_TYPE_VOICE_COMMUNICATION,
    SOURCE_TYPE_ULTRASONIC,
    SOURCE_TYPE_VIRTUAL_CAPTURE,
    SOURCE_TYPE_VOICE_MESSAGE,
    SOURCE_TYPE_REMOTE_CAST,
    SOURCE_TYPE_VOICE_TRANSCRIPTION,
    SOURCE_TYPE_CAMCORDER,
    SOURCE_TYPE_UNPROCESSED,
    SOURCE_TYPE_EC,
    SOURCE_TYPE_MIC_REF,
    SOURCE_TYPE_LIVE,
    SOURCE_TYPE_OFFLOAD_CAPTURE,
    SOURCE_TYPE_MAX
};

vector<AudioMode> audioModeVec = {
    AUDIO_MODE_PLAYBACK,
    AUDIO_MODE_RECORD
};

vector<AudioStreamDeviceChangeReasonExt::ExtEnum> extEnumVec = {
    AudioStreamDeviceChangeReasonExt::ExtEnum::UNKNOWN,
    AudioStreamDeviceChangeReasonExt::ExtEnum::NEW_DEVICE_AVAILABLE,
    AudioStreamDeviceChangeReasonExt::ExtEnum::OLD_DEVICE_UNAVALIABLE,
    AudioStreamDeviceChangeReasonExt::ExtEnum::OVERRODE,
    AudioStreamDeviceChangeReasonExt::ExtEnum::AUDIO_SESSION_ACTIVATE,
    AudioStreamDeviceChangeReasonExt::ExtEnum::STREAM_PRIORITY_CHANGED,
    AudioStreamDeviceChangeReasonExt::ExtEnum::OLD_DEVICE_UNAVALIABLE_EXT,
    AudioStreamDeviceChangeReasonExt::ExtEnum::SET_AUDIO_SCENE,
    AudioStreamDeviceChangeReasonExt::ExtEnum::SET_DEFAULT_OUTPUT_DEVICE,
    AudioStreamDeviceChangeReasonExt::ExtEnum::DISTRIBUTED_DEVICE_UNAVAILABLE,
    AudioStreamDeviceChangeReasonExt::ExtEnum::SET_INPUT_DEVICE
};

vector<DeviceRole> deviceRoleVec = {
    DEVICE_ROLE_NONE,
    INPUT_DEVICE,
    OUTPUT_DEVICE,
    DEVICE_ROLE_MAX
};

vector<AudioDeviceUsage> audioDeviceUsageVec = {
    MEDIA_OUTPUT_DEVICES,
    MEDIA_INPUT_DEVICES,
    ALL_MEDIA_DEVICES,
    CALL_OUTPUT_DEVICES,
    CALL_INPUT_DEVICES,
    ALL_CALL_DEVICES,
    D_ALL_DEVICES
};

void AudioCoreServiceEventEntryQueryNoParamFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    auto ret = eventEntry->GenerateSessionId();
    eventEntry->GetActiveBluetoothDevice();
    eventEntry->GetAvailableMicrophones();
    eventEntry->GetVolumeGroupInfos();
}

void UpdateSessionOperationFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    uint32_t sessionId = 0;
    constexpr int32_t operationCount = static_cast<int32_t>(SessionOperation::SESSION_OPERATION_RELEASE) + 1;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    SessionOperation operation = static_cast<SessionOperation>(provider.ConsumeIntegral<uint8_t>() % operationCount);
    eventEntry->UpdateSessionOperation(sessionId, operation);
}

void SetDefaultOutputDeviceFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    DeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    uint32_t sessionID = provider.ConsumeIntegral<uint32_t>();
    uint32_t streamUsageCount = provider.ConsumeIntegral<uint32_t>() % StreamUsageVec.size();
    StreamUsage streamUsage = StreamUsageVec[streamUsageCount];
    bool isRunning = true;
    eventEntry->SetDefaultOutputDevice(deviceType, sessionID, streamUsage, isRunning);
}

void GetAdapterNameBySessionIdFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    eventEntry->GetAdapterNameBySessionId(sessionId);
}

void GetProcessDeviceInfoBySessionIdFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    AudioDeviceDescriptor deviceInfo;
    AudioStreamInfo info;
    auto ret = eventEntry->GetProcessDeviceInfoBySessionId(sessionId, deviceInfo, info);
}

void OnDeviceInfoUpdatedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    AudioDeviceDescriptor desc;
    desc.isEnable_ = provider.ConsumeBool();
    int32_t commandCount = static_cast<int32_t>(DeviceInfoUpdateCommand::EXCEPTION_FLAG_UPDATE
                                                - DeviceInfoUpdateCommand::CATEGORY_UPDATE) + 1;
    DeviceInfoUpdateCommand command =
        static_cast<DeviceInfoUpdateCommand>(provider.ConsumeIntegral<uint8_t>() % commandCount + 1);
    eventEntry->OnDeviceInfoUpdated(desc, command);
}

void SetAudioSceneFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    int32_t audioSceneCount = static_cast<int32_t>(AudioScene::AUDIO_SCENE_MAX - AudioScene::AUDIO_SCENE_INVALID) + 1;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    AudioScene audioScene = static_cast<AudioScene>(provider.ConsumeIntegral<uint8_t>() % audioSceneCount - 1);
    eventEntry->SetAudioScene(audioScene);
}

void OnDeviceStatusUpdatedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioDeviceDescriptor desc;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool isConnected = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    eventEntry->OnDeviceStatusUpdated(desc, isConnected);
}

void OnMicrophoneBlockedUpdateFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    DeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    int32_t statusCount = static_cast<int32_t>(DeviceBlockStatus::DEVICE_BLOCKED) + 1;
    DeviceBlockStatus status = static_cast<DeviceBlockStatus>(provider.ConsumeIntegral<uint8_t>() % statusCount);
    eventEntry->OnMicrophoneBlockedUpdate(deviceType, status);
}

void OnPnpDeviceStatusUpdatedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioDeviceDescriptor desc;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    desc.deviceType_ = DeviceTypeVec[deviceTypeCount];
    bool isConnected = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    eventEntry->OnPnpDeviceStatusUpdated(desc, isConnected);
}

void AudioCoreServiceEventEntryOnForcedDeviceSelectedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    DeviceType devType = DeviceTypeVec[deviceTypeCount];
    std::string macAddress = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->OnForcedDeviceSelected(devType, macAddress);
}

void AudioCoreServiceEventEntryIsArmUsbDeviceFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioDeviceDescriptor deviceDesc;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    deviceDesc.deviceType_ = DeviceTypeVec[deviceTypeCount];
    eventEntry->IsArmUsbDevice(deviceDesc);
}

void AudioCoreServiceEventEntryGetDevicesFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceFlagCount = provider.ConsumeIntegral<uint32_t>() % validFlagVec.size();
    DeviceFlag deviceFlag = validFlagVec[deviceFlagCount];
    eventEntry->GetDevices(deviceFlag);
}

void AudioCoreServiceEventEntrySetDeviceActiveFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    InternalDeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    bool active = provider.ConsumeBool();
    int32_t uid = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    eventEntry->SetDeviceActive(deviceType, active, uid);
}

void AudioCoreServiceEventEntryGetPreferredOutputDeviceDescriptorsFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioRendererInfo rendererInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t contentTypeCount = provider.ConsumeIntegral<uint32_t>() % contentTypeVec.size();
    rendererInfo.contentType = contentTypeVec[contentTypeCount];
    uint32_t streamUsageCount = provider.ConsumeIntegral<uint32_t>() % StreamUsageVec.size();
    rendererInfo.streamUsage = StreamUsageVec[streamUsageCount];
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->GetPreferredOutputDeviceDescriptors(rendererInfo, networkId);
}

void AudioCoreServiceEventEntryGetPreferredInputDeviceDescriptorsFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioCapturerInfo capturerInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sourceTypeCount = provider.ConsumeIntegral<uint32_t>() % sourceTypeVec.size();
    capturerInfo.sourceType = sourceTypeVec[sourceTypeCount];
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->GetPreferredInputDeviceDescriptors(capturerInfo, INVALID_UID, networkId);
}

void AudioCoreServiceEventEntrySetCallDeviceActiveFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    InternalDeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    bool active = provider.ConsumeBool();
    std::string address = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    int32_t uid = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    eventEntry->SetCallDeviceActive(deviceType, active, address, uid);
}

void AudioCoreServiceEventEntrySelectOutputDeviceFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    audioRendererFilter->uid = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    uint32_t contentTypeCount = provider.ConsumeIntegral<uint32_t>() % contentTypeVec.size();
    audioRendererFilter->rendererInfo.contentType = contentTypeVec[contentTypeCount];
    uint32_t streamUsageCount = provider.ConsumeIntegral<uint32_t>() % StreamUsageVec.size();
    audioRendererFilter->rendererInfo.streamUsage = StreamUsageVec[streamUsageCount];
    audioRendererFilter->rendererInfo.rendererFlags = provider.ConsumeIntegralInRange<uint32_t>(0, MAX_FLAG);
    audioRendererFilter->streamId = provider.ConsumeIntegral<int32_t>();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc;
    std::shared_ptr<AudioDeviceDescriptor> audioDevDesc = std::make_shared<AudioDeviceDescriptor>();
    if (audioDevDesc == nullptr) {
        return;
    }
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    audioDevDesc->deviceType_ = DeviceTypeVec[deviceTypeCount];
    audioDevDesc->networkId_ = LOCAL_NETWORK_ID;
    uint32_t deviceRoleCount = provider.ConsumeIntegral<uint32_t>() % deviceRoleVec.size();
    audioDevDesc->deviceRole_ = deviceRoleVec[deviceRoleCount];
    audioDevDesc->macAddress_ = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    selectedDesc.push_back(audioDevDesc);
    eventEntry->SelectOutputDevice(audioRendererFilter, selectedDesc);
}

void AudioCoreServiceEventEntrySelectInputDeviceFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc;
    std::shared_ptr<AudioDeviceDescriptor> audioDevDesc = std::make_shared<AudioDeviceDescriptor>();
    if (audioDevDesc == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    audioDevDesc->deviceType_ = DeviceTypeVec[deviceTypeCount];
    audioDevDesc->networkId_ = LOCAL_NETWORK_ID;
    uint32_t deviceRoleCount = provider.ConsumeIntegral<uint32_t>() % deviceRoleVec.size();
    audioDevDesc->deviceRole_ = deviceRoleVec[deviceRoleCount];
    audioDevDesc->macAddress_ = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    selectedDesc.push_back(audioDevDesc);
    sptr<AudioCapturerFilter> audioCapturerFilter = new(std::nothrow) AudioCapturerFilter();
    audioCapturerFilter->uid = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    audioCoreService->Init();
    eventEntry->SelectInputDevice(audioCapturerFilter, selectedDesc);
}

void AudioCoreServiceEventEntryExcludeOutputDevicesFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t audioDevUsageCount = provider.ConsumeIntegral<uint32_t>() % audioDeviceUsageVec.size();
    AudioDeviceUsage audioDevUsage = audioDeviceUsageVec[audioDevUsageCount];
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;
    std::shared_ptr<AudioDeviceDescriptor> audioDevDesc = std::make_shared<AudioDeviceDescriptor>();
    if (audioDevDesc == nullptr) {
        return;
    }
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    audioDevDesc->deviceType_ = DeviceTypeVec[deviceTypeCount];
    audioDevDesc->networkId_ = LOCAL_NETWORK_ID;
    uint32_t deviceRoleCount = provider.ConsumeIntegral<uint32_t>() % deviceRoleVec.size();
    audioDevDesc->deviceRole_ = deviceRoleVec[deviceRoleCount];
    audioDeviceDescriptors.push_back(audioDevDesc);
    audioCoreService->Init();
    eventEntry->ExcludeOutputDevices(audioDevUsage, audioDeviceDescriptors);
}

void AudioCoreServiceEventEntryUnexcludeOutputDevicesFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t audioDevUsageCount = provider.ConsumeIntegral<uint32_t>() % audioDeviceUsageVec.size();
    AudioDeviceUsage audioDevUsage = audioDeviceUsageVec[audioDevUsageCount];
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;
    std::shared_ptr<AudioDeviceDescriptor> audioDevDesc = std::make_shared<AudioDeviceDescriptor>();
    if (audioDevDesc == nullptr) {
        return;
    }
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    audioDevDesc->deviceType_ = DeviceTypeVec[deviceTypeCount];
    audioDevDesc->networkId_ = LOCAL_NETWORK_ID;
    uint32_t deviceRoleCount = provider.ConsumeIntegral<uint32_t>() % deviceRoleVec.size();
    audioDeviceDescriptors.push_back(audioDevDesc);
    audioCoreService->Init();
    eventEntry->UnexcludeOutputDevices(audioDevUsage, audioDeviceDescriptors);
}

void AudioCoreServiceEventEntryGetExcludedDevicesFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t audioDevUsageCount = provider.ConsumeIntegral<uint32_t>() % audioDeviceUsageVec.size();
    AudioDeviceUsage audioDevUsage = audioDeviceUsageVec[audioDevUsageCount];
    eventEntry->GetExcludedDevices(audioDevUsage);
}

void AudioCoreServiceEventEntryGetPreferredOutputStreamTypeFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioRendererInfo rendererInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string bundleName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->GetPreferredOutputStreamType(rendererInfo, bundleName);
}

void AudioCoreServiceEventEntrySetSessionDefaultOutputDeviceFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    DeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    int32_t callerPid = provider.ConsumeIntegral<int32_t>();
    eventEntry->SetSessionDefaultOutputDevice(callerPid, deviceType);
}

void AudioCoreServiceEventEntryGetSessionDefaultOutputDeviceFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    DeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    int32_t callerPid = provider.ConsumeIntegral<int32_t>();
    eventEntry->GetSessionDefaultOutputDevice(callerPid, deviceType);
}

void AudioCoreServiceEventEntryGetPreferredInputStreamTypeFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioCapturerInfo capturerInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sourceTypeCount = provider.ConsumeIntegral<uint32_t>() % sourceTypeVec.size();
    capturerInfo.sourceType = sourceTypeVec[sourceTypeCount];
    eventEntry->GetPreferredInputStreamType(capturerInfo);
}

TestFuncs g_testFuncs[] = {
    UpdateSessionOperationFuzzTest,
    SetDefaultOutputDeviceFuzzTest,
    GetAdapterNameBySessionIdFuzzTest,
    GetProcessDeviceInfoBySessionIdFuzzTest,
    OnDeviceInfoUpdatedFuzzTest,
    SetAudioSceneFuzzTest,
    OnDeviceStatusUpdatedFuzzTest,
    OnMicrophoneBlockedUpdateFuzzTest,
    OnPnpDeviceStatusUpdatedFuzzTest,
    AudioCoreServiceEventEntryOnForcedDeviceSelectedFuzzTest,
    AudioCoreServiceEventEntryIsArmUsbDeviceFuzzTest,
    AudioCoreServiceEventEntryGetDevicesFuzzTest,
    AudioCoreServiceEventEntrySetDeviceActiveFuzzTest,
    AudioCoreServiceEventEntryGetPreferredOutputDeviceDescriptorsFuzzTest,
    AudioCoreServiceEventEntryGetPreferredInputDeviceDescriptorsFuzzTest,
    AudioCoreServiceEventEntrySetCallDeviceActiveFuzzTest,
    AudioCoreServiceEventEntrySelectOutputDeviceFuzzTest,
    AudioCoreServiceEventEntrySelectInputDeviceFuzzTest,
    AudioCoreServiceEventEntryExcludeOutputDevicesFuzzTest,
    AudioCoreServiceEventEntryUnexcludeOutputDevicesFuzzTest,
    AudioCoreServiceEventEntryGetExcludedDevicesFuzzTest,
    AudioCoreServiceEventEntryGetPreferredOutputStreamTypeFuzzTest,
    AudioCoreServiceEventEntrySetSessionDefaultOutputDeviceFuzzTest,
    AudioCoreServiceEventEntryGetSessionDefaultOutputDeviceFuzzTest,
    AudioCoreServiceEventEntryGetPreferredInputStreamTypeFuzzTest,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }

    // initialize data
    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t code = provider.ConsumeIntegral<uint32_t>();
    uint32_t len = GetArrLength(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return true;
}
} // namespace AudioStandard
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    OHOS::AudioStandard::AudioCoreServiceEventEntryQueryNoParamFuzzTest;
    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
