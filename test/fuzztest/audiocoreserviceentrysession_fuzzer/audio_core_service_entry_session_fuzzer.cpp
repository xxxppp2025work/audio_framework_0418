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

void OnServiceConnectedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    int32_t serviceIndexCount = static_cast<int32_t>(AudioServiceIndex::AUDIO_SERVICE_INDEX) + 1;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    AudioServiceIndex serviceIndex =
        static_cast<AudioServiceIndex>(provider.ConsumeIntegral<uint8_t>() % serviceIndexCount);
    eventEntry->OnServiceConnected(serviceIndex);
}

void OnServiceDisconnectedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    int32_t serviceIndexCount = static_cast<int32_t>(AudioServiceIndex::AUDIO_SERVICE_INDEX) + 1;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    AudioServiceIndex serviceIndex =
        static_cast<AudioServiceIndex>(provider.ConsumeIntegral<uint8_t>() % serviceIndexCount);
    eventEntry->OnServiceDisconnected(serviceIndex);
}

void CreateRendererClientFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t audioFlag = provider.ConsumeIntegral<uint32_t>();
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->CreateRendererClient(streamDesc, audioFlag, sessionId, networkId);
}

void CreateCapturerClientFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t audioFlag = provider.ConsumeIntegralInRange<uint32_t>(0, MAX_FLAG);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    eventEntry->CreateCapturerClient(streamDesc, audioFlag, sessionId);
}

void AudioCoreServiceEventEntryReloadCaptureSessionFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    constexpr int32_t operationCount = static_cast<int32_t>(SessionOperation::SESSION_OPERATION_RELEASE) + 1;
    SessionOperation operation = static_cast<SessionOperation>(provider.ConsumeIntegral<uint8_t>() % operationCount);
    eventEntry->ReloadCaptureSession(sessionId, operation);
}

void AudioCoreServiceEventEntryLoadSplitModuleFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string splitArgs = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->LoadSplitModule(splitArgs, networkId);
}

void AudioCoreServiceEventEntryOnDeviceConfigurationChangedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t deviceTypeCount = provider.ConsumeIntegral<uint32_t>() % DeviceTypeVec.size();
    DeviceType deviceType = DeviceTypeVec[deviceTypeCount];
    std::string macAddress = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    AudioStreamInfo streamInfo;
    eventEntry->OnDeviceConfigurationChanged(deviceType, macAddress, deviceName, streamInfo);
}

void AudioCoreServiceEventEntryRegisterTrackerFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t modeCount = provider.ConsumeIntegral<uint32_t>() % audioModeVec.size();
    AudioMode mode = audioModeVec[modeCount];
    AudioStreamChangeInfo streamChangeInfo;
    sptr<IRemoteObject> object = nullptr;
    int32_t apiVersion = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    eventEntry->RegisterTracker(mode, streamChangeInfo, object, apiVersion);
}

void AudioCoreServiceEventEntryUpdateTrackerFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t modeCount = provider.ConsumeIntegral<uint32_t>() % audioModeVec.size();
    AudioMode mode = audioModeVec[modeCount];
    AudioStreamChangeInfo streamChangeInfo;
    eventEntry->UpdateTracker(mode, streamChangeInfo);
}

void AudioCoreServiceEventEntryRegisteredTrackerClientDiedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    pid_t uid = provider.ConsumeIntegral<uint32_t>();
    pid_t pid = provider.ConsumeIntegral<uint32_t>();
    eventEntry->RegisteredTrackerClientDied(uid, pid);
}

void AudioCoreServiceEventEntryGetAudioCapturerMicrophoneDescriptorsFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    eventEntry->GetAudioCapturerMicrophoneDescriptors(sessionId);
}

void AudioCoreServiceEventEntryOnReceiveUpdateDeviceNameEventFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string macAddress = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->OnReceiveUpdateDeviceNameEvent(macAddress, deviceName);
}

void AudioCoreServiceEventEntryGetCurrentRendererChangeInfosFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    vector<shared_ptr<AudioRendererChangeInfo>> audioRendererChangeInfos;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool hasBTPermission = provider.ConsumeBool();
    bool hasSystemPermission = provider.ConsumeBool();
    eventEntry->GetCurrentRendererChangeInfos(audioRendererChangeInfos, hasBTPermission, hasSystemPermission);
}

void AudioCoreServiceEventEntryGetCurrentCapturerChangeInfosFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    vector<shared_ptr<AudioCapturerChangeInfo>> audioCapturerChangeInfos;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool hasBTPermission = provider.ConsumeBool();
    bool hasSystemPermission = provider.ConsumeBool();
    eventEntry->GetCurrentCapturerChangeInfos(audioCapturerChangeInfos, hasBTPermission, hasSystemPermission);
}

void AudioCoreServiceEventEntryNotifyRemoteRenderStateFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string condition = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string value = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    eventEntry->NotifyRemoteRenderState(networkId, condition, value);
}

void AudioCoreServiceEventEntryOnCapturerSessionAddedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint64_t sessionID = provider.ConsumeIntegral<uint64_t>();
    SessionInfo sessionInfo;
    uint32_t sourceTypeCount = provider.ConsumeIntegral<uint32_t>() % sourceTypeVec.size();
    sessionInfo.sourceType = sourceTypeVec[sourceTypeCount];
    sessionInfo.rate = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    sessionInfo.channels = provider.ConsumeIntegral<uint32_t>() % NUM_2;
    AudioStreamInfo streamInfo;
    eventEntry->OnCapturerSessionAdded(sessionID, sessionInfo, streamInfo);
}

void AudioCoreServiceEventEntryOnCapturerSessionRemovedFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint64_t sessionID = provider.ConsumeIntegral<uint64_t>();
    eventEntry->OnCapturerSessionRemoved(sessionID);
}

void AudioCoreServiceEventEntryTriggerFetchDeviceFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t extEnumCount = provider.ConsumeIntegral<uint32_t>() % extEnumVec.size();
    AudioStreamDeviceChangeReasonExt::ExtEnum extEnum = extEnumVec[extEnumCount];
    AudioStreamDeviceChangeReasonExt reason(extEnum);
    audioCoreService->Init();
    eventEntry->TriggerFetchDevice(reason);
}

void AudioCoreServiceEventEntryFetchInputDeviceForTrackFuzzTest()
{
    auto audioCoreService = std::make_shared<AudioCoreService>();
    auto eventEntry = std::make_shared<AudioCoreService::EventEntry>(audioCoreService);
    if (audioCoreService == nullptr || eventEntry == nullptr) {
        return;
    }
    AudioStreamChangeInfo streamChangeInfo;
    eventEntry->FetchInputDeviceForTrack(streamChangeInfo);
}

TestFuncs g_testFuncs[] = {
    OnServiceConnectedFuzzTest,
    OnServiceDisconnectedFuzzTest,
    CreateRendererClientFuzzTest,
    CreateCapturerClientFuzzTest,
    AudioCoreServiceEventEntryReloadCaptureSessionFuzzTest,
    AudioCoreServiceEventEntryLoadSplitModuleFuzzTest,
    AudioCoreServiceEventEntryOnDeviceConfigurationChangedFuzzTest,
    AudioCoreServiceEventEntryRegisterTrackerFuzzTest,
    AudioCoreServiceEventEntryUpdateTrackerFuzzTest,
    AudioCoreServiceEventEntryRegisteredTrackerClientDiedFuzzTest,
    AudioCoreServiceEventEntryGetAudioCapturerMicrophoneDescriptorsFuzzTest,
    AudioCoreServiceEventEntryOnReceiveUpdateDeviceNameEventFuzzTest,
    AudioCoreServiceEventEntryGetCurrentRendererChangeInfosFuzzTest,
    AudioCoreServiceEventEntryGetCurrentCapturerChangeInfosFuzzTest,
    AudioCoreServiceEventEntryNotifyRemoteRenderStateFuzzTest,
    AudioCoreServiceEventEntryOnCapturerSessionAddedFuzzTest,
    AudioCoreServiceEventEntryOnCapturerSessionRemovedFuzzTest,
    AudioCoreServiceEventEntryTriggerFetchDeviceFuzzTest,
    AudioCoreServiceEventEntryFetchInputDeviceForTrackFuzzTest,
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

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
