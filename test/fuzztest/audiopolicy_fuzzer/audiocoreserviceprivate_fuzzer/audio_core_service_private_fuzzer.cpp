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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <cstring>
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
#include "dfx_msg_manager.h"

#include "audio_source_clock.h"
#include "capturer_clock_manager.h"
#include "hpae_policy_manager.h"
#include "audio_policy_state_monitor.h"
#include "audio_device_info.h"
#include <fuzzer/FuzzedDataProvider.h>

namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
static const uint8_t* RAW_DATA = nullptr;
static int32_t NUM_2 = 2;
static size_t g_dataSize = 0;
static size_t g_pos;

typedef void (*TestFuncs)();

vector<AudioSampleFormat> AudioSampleFormatVec = {
    SAMPLE_U8,
    SAMPLE_S16LE,
    SAMPLE_S24LE,
    SAMPLE_S32LE,
    SAMPLE_F32LE,
    INVALID_WIDTH,
};

vector<AudioSamplingRate> AudioSamplingRateVec = {
    SAMPLE_RATE_8000,
    SAMPLE_RATE_11025,
    SAMPLE_RATE_12000,
    SAMPLE_RATE_16000,
    SAMPLE_RATE_22050,
    SAMPLE_RATE_24000,
    SAMPLE_RATE_32000,
    SAMPLE_RATE_44100,
    SAMPLE_RATE_48000,
    SAMPLE_RATE_64000,
    SAMPLE_RATE_88200,
    SAMPLE_RATE_96000,
    SAMPLE_RATE_176400,
    SAMPLE_RATE_192000,
};

vector<DeviceType> DeviceTypeVec = {
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_SPEAKER,
    DEVICE_TYPE_EARPIECE,
    DEVICE_TYPE_WIRED_HEADSET,
    DEVICE_TYPE_WIRED_HEADPHONES,
    DEVICE_TYPE_BLUETOOTH_A2DP,
    DEVICE_TYPE_BLUETOOTH_SCO,
    DEVICE_TYPE_USB_HEADSET,
    DEVICE_TYPE_USB_ARM_HEADSET,
    DEVICE_TYPE_MIC,
    DEVICE_TYPE_FM,
    DEVICE_TYPE_FILE_SINK,
    DEVICE_TYPE_FILE_SOURCE,
};

vector<StreamUsage> StreamUsageVec = {
    STREAM_USAGE_MEDIA,
    STREAM_USAGE_VOICE_COMMUNICATION,
    STREAM_USAGE_VOICE_MODEM_COMMUNICATION,
    STREAM_USAGE_NOTIFICATION_RINGTONE,
    STREAM_USAGE_ALARM,
    STREAM_USAGE_ACCESSIBILITY,
    STREAM_USAGE_SYSTEM,
    STREAM_USAGE_ASSISTANT,
    STREAM_USAGE_GAME,
    STREAM_USAGE_MOVIE,
    STREAM_USAGE_MUSIC,
    STREAM_USAGE_AUDIOBOOK,
    STREAM_USAGE_VOICE_ASSISTANT,
    STREAM_USAGE_NAVIGATION,
    STREAM_USAGE_NOTIFICATION,
    STREAM_USAGE_CALL_ASSISTANT,
    STREAM_USAGE_EMERGENCY,
    STREAM_USAGE_BOOT_COMPLETE,
    STREAM_USAGE_ULTRASONIC_DEMO,
};

vector<SourceType> SourceTypeVec = {
    SOURCE_TYPE_INVALID,
    SOURCE_TYPE_MIC,
    SOURCE_TYPE_VOICE_RECOGNITION,
    SOURCE_TYPE_VOICE_COMMUNICATION,
    SOURCE_TYPE_WAKEUP,
    SOURCE_TYPE_ULTRASONIC,
    SOURCE_TYPE_PLAYBACK_CAPTURE,
    SOURCE_TYPE_REMOTE_CAST,
};

vector<AudioStreamType> AudioStreamTypeVec = {
    STREAM_MEDIA,
    STREAM_VOICE_CALL,
    STREAM_RING,
    STREAM_VOICE_COMMUNICATION,
    STREAM_SYSTEM,
    STREAM_NOTIFICATION,
    STREAM_BOOT,
    STREAM_ALARM,
    STREAM_ACCESSIBILITY,
    STREAM_ULTRASONIC,
    STREAM_VOICE_RING,
};

vector<AudioScene> AudioSceneVec = {
    AUDIO_SCENE_DEFAULT,
    AUDIO_SCENE_RINGING,
    AUDIO_SCENE_VOICE_RINGING,
    AUDIO_SCENE_PHONE_CALL,
    AUDIO_SCENE_PHONE_CHAT,
};

template<class T>
T GetData()
{
    T object {};
    size_t objectSize = sizeof(object);
    if (RAW_DATA == nullptr || objectSize > g_dataSize - g_pos) {
        return object;
    }
    errno_t ret = memcpy_s(&object, objectSize, RAW_DATA + g_pos, objectSize);
    if (ret != EOK) {
        return {};
    }
    g_pos += objectSize;
    return object;
}

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

void GetEncryptAddrFuzzTest(FuzzedDataProvider& fdp)
{
    std::string addr = fdp.ConsumeRandomLengthString(20);
    AudioCoreService service;
    service.GetEncryptAddr(addr);
}

void HandleA2dpSuspendFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.HandleA2dpSuspend();
}

void UpdateActiveDeviceAndVolumeBeforeMoveSessionFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t>();
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        streamDescs.push_back(streamDesc);
    }
    AudioStreamDeviceChangeReasonExt reason;
    service.UpdateActiveDeviceAndVolumeBeforeMoveSession(streamDescs, reason);
}

void UpdateOffloadStateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->moduleInfo_.name = fdp.ConsumeRandomLengthString(10);
        pipeInfo->moduleInfo_.className = fdp.ConsumeRandomLengthString(10);
        pipeInfo->streamDescriptors_.push_back(std::make_shared<AudioStreamDescriptor>());
        service.UpdateOffloadState(pipeInfo);
    }
}

void CheckAndUpdateOffloadEnableForStreamFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t>();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        streamDesc->rendererInfo_.isOffloadAllowed = GetData<uint32_t>() % NUM_2;
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        OffloadAction action = static_cast<OffloadAction>(GetData<int32_t>() % 4);
        service.CheckAndUpdateOffloadEnableForStream(action, streamDesc);
    }
}

void NotifyRouteUpdateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t>();
        streamDesc->routeFlag_ = GetData<uint32_t>();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        streamDescs.push_back(streamDesc);
    }
    service.NotifyRouteUpdate(streamDescs);
}

void CheckModemSceneFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        descs.push_back(desc);
    }
    AudioStreamDeviceChangeReasonExt reason;
    service.CheckModemScene(descs, reason);
}

void CheckRingAndVoipSceneFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioStreamDeviceChangeReasonExt reason;
    service.CheckRingAndVoipScene(reason);
}

void CheckRingAndVoipStreamRunningFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.CheckRingAndVoipStreamRunning();
}

void UpdateModemRouteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        descs.push_back(desc);
    }
    service.UpdateModemRoute(descs);
}

void GetVoiceCallMuteDurationFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioDeviceDescriptor curDesc;
    AudioDeviceDescriptor newDesc;
    curDesc.deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    newDesc.deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.GetVoiceCallMuteDuration(curDesc, newDesc);
}

void CheckCloseHearingAidCallFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    bool isModemCallRunning = GetData<uint32_t>() % NUM_2;
    DeviceType type = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.CheckCloseHearingAidCall(isModemCallRunning, type);
}

void CheckOpenHearingAidCallFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    bool isModemCallRunning = GetData<uint32_t>() % NUM_2;
    DeviceType type = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.CheckOpenHearingAidCall(isModemCallRunning, type);
}

void CheckAndUpdateHearingAidCallFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType type = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.CheckAndUpdateHearingAidCall(type);
}

void UpdateDefaultOutputDeviceWhenStoppingFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    int32_t uid = GetData<int32_t>();
    service.UpdateDefaultOutputDeviceWhenStopping(uid);
}

void UpdateInputDeviceWhenStoppingFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    int32_t uid = GetData<int32_t>();
    service.UpdateInputDeviceWhenStopping(uid);
}

void BluetoothDeviceFetchOutputHandleFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        auto desc = std::make_shared<AudioDeviceDescriptor>();
        if (desc != nullptr) {
            desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            desc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            desc->isEnable_ = GetData<uint32_t>() % NUM_2;
            streamDesc->newDeviceDescs_.push_back(desc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        std::string encryptMacAddr = fdp.ConsumeRandomLengthString(20);
        service.BluetoothDeviceFetchOutputHandle(streamDesc, reason, encryptMacAddr);
    }
}

void ActivateA2dpDeviceWhenDescEnabledFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        desc->isEnable_ = GetData<uint32_t>() % NUM_2;
        AudioStreamDeviceChangeReasonExt reason;
        service.ActivateA2dpDeviceWhenDescEnabled(desc, reason);
    }
}

void ActivateA2dpDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        desc->macAddress_ = fdp.ConsumeRandomLengthString(20);
        AudioStreamDeviceChangeReasonExt reason;
        service.ActivateA2dpDevice(desc, reason);
    }
}

void SwitchActiveA2dpDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto deviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (deviceDescriptor != nullptr) {
        deviceDescriptor->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        deviceDescriptor->macAddress_ = fdp.ConsumeRandomLengthString(20);
        service.SwitchActiveA2dpDevice(deviceDescriptor);
    }
}

void LoadA2dpModuleFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    AudioStreamInfo audioStreamInfo;
    audioStreamInfo.samplingRate = AudioSamplingRateVec[GetData<uint32_t>() % AudioSamplingRateVec.size()];
    audioStreamInfo.format = AudioSampleFormatVec[GetData<uint32_t>() % AudioSampleFormatVec.size()];
    audioStreamInfo.channels = AudioChannel::MONO;
    audioStreamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    std::string networkId = fdp.ConsumeRandomLengthString(10);
    std::string sinkName = fdp.ConsumeRandomLengthString(10);
    SourceType sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
    service.LoadA2dpModule(deviceType, audioStreamInfo, networkId, sinkName, sourceType);
}

void ReloadA2dpAudioPortFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioModuleInfo moduleInfo;
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    AudioStreamInfo audioStreamInfo;
    audioStreamInfo.samplingRate = AudioSamplingRateVec[GetData<uint32_t>() % AudioSamplingRateVec.size()];
    audioStreamInfo.format = AudioSampleFormatVec[GetData<uint32_t>() % AudioSampleFormatVec.size()];
    audioStreamInfo.channels = AudioChannel::MONO;
    std::string networkId = fdp.ConsumeRandomLengthString(10);
    std::string sinkName = fdp.ConsumeRandomLengthString(10);
    SourceType sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
    service.ReloadA2dpAudioPort(moduleInfo, deviceType, audioStreamInfo, networkId, sinkName, sourceType);
}

void ReloadOrOpenAudioPortFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    int32_t engineFlag = GetData<int32_t>();
    AudioModuleInfo moduleInfo;
    uint32_t paIndex = 0;
    service.ReloadOrOpenAudioPort(engineFlag, moduleInfo, paIndex);
}

void GetA2dpModuleInfoFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioModuleInfo moduleInfo;
    AudioStreamInfo audioStreamInfo;
    audioStreamInfo.samplingRate = AudioSamplingRateVec[GetData<uint32_t>() % AudioSamplingRateVec.size()];
    audioStreamInfo.format = AudioSampleFormatVec[GetData<uint32_t>() % AudioSampleFormatVec.size()];
    audioStreamInfo.channels = AudioChannel::MONO;
    SourceType sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
    service.GetA2dpModuleInfo(moduleInfo, audioStreamInfo, sourceType);
}

void LoadSplitModuleFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::string splitArgs = fdp.ConsumeRandomLengthString(20);
    std::string networkId = fdp.ConsumeRandomLengthString(10);
    service.LoadSplitModule(splitArgs, networkId);
}

void FetchDeviceAndRouteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::string caller = fdp.ConsumeRandomLengthString(10);
    AudioStreamDeviceChangeReasonExt reason;
    service.FetchDeviceAndRoute(caller, reason);
}

void FetchRendererPipeAndExecuteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    AudioStreamDeviceChangeReasonExt reason;
    service.FetchRendererPipesAndExecute(streamDescs, reason);
}

void FetchCapturerPipeAndExecuteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    service.FetchCapturerPipesAndExecute(streamDescs);
}

void ScoInputDeviceFetchedForRecongnitionFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    bool handleFlag = GetData<uint32_t>() % NUM_2;
    std::string address = fdp.ConsumeRandomLengthString(20);
    ConnectState connectState = static_cast<ConnectState>(GetData<int32_t>() % 3);
    bool isVrSupported = GetData<uint32_t>() % NUM_2;
    service.ScoInputDeviceFetchedForRecongnition(handleFlag, address, connectState, isVrSupported);
}

void BluetoothScoFetchFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->capturerInfo_.sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
        auto desc = std::make_shared<AudioDeviceDescriptor>();
        if (desc != nullptr) {
            desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            desc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            desc->connectState_ = static_cast<ConnectState>(GetData<int32_t>() % 3);
            desc->isVrSupported_ = GetData<uint32_t>() % NUM_2;
            streamDesc->newDeviceDescs_.push_back(desc);
        }
        service.BluetoothScoFetch(streamDesc);
    }
}

void ProcessOutputPipeNewFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->pipeAction_ = PIPE_ACTION_NEW;
        pipeInfo->routeFlag_ = GetData<uint32_t>();
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        if (streamDesc != nullptr) {
            streamDesc->sessionId_ = GetData<uint32_t>();
            streamDesc->streamAction_ = static_cast<AudioStreamAction>(GetData<int32_t>() % 4);
            streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
            streamDesc->routeFlag_ = GetData<uint32_t>();
            auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
            if (deviceDesc != nullptr) {
                deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
                deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
                streamDesc->newDeviceDescs_.push_back(deviceDesc);
            }
            pipeInfo->streamDescriptors_.push_back(streamDesc);
        }
        uint32_t flag = GetData<uint32_t>();
        AudioStreamDeviceChangeReasonExt reason;
        service.ProcessOutputPipeNew(pipeInfo, flag, reason);
    }
}

void ProcessOutputPipeUpdateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->pipeAction_ = PIPE_ACTION_UPDATE;
        pipeInfo->routeFlag_ = GetData<uint32_t>();
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        if (streamDesc != nullptr) {
            streamDesc->sessionId_ = GetData<uint32_t>();
            streamDesc->streamAction_ = static_cast<AudioStreamAction>(GetData<int32_t>() % 4);
            streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
            streamDesc->routeFlag_ = GetData<uint32_t>();
            auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
            if (deviceDesc != nullptr) {
                deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
                deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
                streamDesc->newDeviceDescs_.push_back(deviceDesc);
            }
            pipeInfo->streamDescriptors_.push_back(streamDesc);
        }
        uint32_t flag = GetData<uint32_t>();
        AudioStreamDeviceChangeReasonExt reason;
        service.ProcessOutputPipeUpdate(pipeInfo, flag, reason);
    }
}

void ProcessOutputPipeReloadFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->pipeAction_ = PIPE_ACTION_RELOAD;
        pipeInfo->routeFlag_ = GetData<uint32_t();
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        if (streamDesc != nullptr) {
            streamDesc->sessionId_ = GetData<uint32_t>();
            streamDesc->->streamAction_ = static_cast<AudioStreamAction>(GetData<int32_t>() % 4);
            streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
            streamDesc->routeFlag_ = GetData<uint32_t();
            auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
            if (deviceDesc != nullptr) {
                deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
                deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
                streamDesc->newDeviceDescs_.push_back(deviceDesc);
            }
            pipeInfo->streamDescriptors_.push_back(streamDesc);
        }
        uint32_t flag = GetData<uint32_t();
        AudioStreamDeviceChangeReasonExt reason;
        service.ProcessOutputPipeReload(pipeInfo, flag, reason);
    }
}

void ProcessInputPipeNewFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->pipeAction_ = PIPE_ACTION_NEW;
        pipeInfo->routeFlag_ = GetData<uint32_t>();
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        if (streamDesc != nullptr) {
            streamDesc->sessionId_ = GetData<uint32_t>();
            streamDesc->streamAction_ = static_cast<AudioStreamAction>(GetData<int32_t>() % 4);
            streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
            streamDesc->routeFlag_ = GetData<uint32_t();
            auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
            if (deviceDesc != nullptr) {
                deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
                deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
                streamDesc->newDeviceDescs_.push_back(deviceDesc);
            }
            pipeInfo->streamDescriptors_.push_back(streamDesc);
        }
        uint32_t flag = GetData<uint32_t();
        service.ProcessInputPipeNew(pipeInfo, flag);
    }
}

void ProcessInputPipeUpdateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->pipeAction_ = PIPE_ACTION_UPDATE;
        pipeInfo->routeFlag_ = GetData<uint32_t();
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        if (streamDesc != nullptr) {
            streamDesc->sessionId_ = GetData<uint32_t>();
            streamDesc->streamAction_ = static_cast<AudioStreamAction>(GetData<int32_t>() % 4);
            streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
            streamDesc->routeFlag_ = GetData<uint32_t();
            auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
            if (deviceDesc != nullptr) {
                deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            }
            pipeInfo->streamDescriptors_.push_back(streamDesc);
        }
        uint32_t flag = GetData<uint32_t();
        service.ProcessInputPipeUpdate(pipeInfo, flag);
    }
}

void RemoveUnusedPipeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.RemoveUnusedPipe();
}

void RemoveUnusedRecordPipeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.RemoveUnusedRecordPipe();
}

void GetAdapterNameBySessionIdFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uint32_t sessionId = GetData<uint32_t>();
    service.GetAdapterNameBySessionId(sessionId);
}

void GetModuleNameBySessionIdFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uint32_t sessionId = GetData<uint32_t>();
    service.GetModuleNameBySessionId(sessionId);
}

void GetProcessDeviceInfoBySessionIdFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uint32_t sessionId = GetData<uint32_t>();
    AudioDeviceDescriptor deviceInfo;
    AudioStreamInfo streamInfo;
    bool isUltraFast = false;
    service.GetProcessDeviceInfoBySessionId(sessionId, deviceInfo, streamInfo, isUltraFast);
}

void GenerateSessionIdFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.GenerateSessionId();
}

void AddSessionIdFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uint32_t sessionId = GetData<uint32_t>();
    service.AddSessionId(sessionId);
}

void DeleteSessionIdFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uint32_t sessionId = GetData<uint32_t>();
    service.DeleteSessionId(sessionId);
}

void IsStreamBelongToUidFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uid_t uid = GetData<uid_t>();
    uint32_t sessionId = GetData<uint32_t>();
    service.IsStreamBelongToUid(uid, sessionId);
}

void OnDeviceStatusUpdatedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType devType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    bool isConnected = GetData<uint32_t>() % NUM_2;
    std::string macAddress = fdp.ConsumeRandomLengthString(20);
    std::string deviceName = fdp.ConsumeRandomLengthString(20);
    AudioStreamInfo streamInfo;
    streamInfo.samplingRate = AudioSamplingRateVec[GetData<uint32_t>() % AudioSamplingRateVec.size()];
    streamInfo.format = AudioSampleFormatVec[GetData<uint32_t>() % AudioSampleFormatVec.size()];
    streamInfo.channels = AudioChannel::MONO;
    DeviceRole role = static_cast<DeviceRole>(GetData<int32_t>() % 2);
    bool hasPair = GetData<uint32_t>() % NUM_2;
    service.OnDeviceStatusUpdated(devType, isConnected, macAddress, deviceName, streamInfo, role, hasPair);
}

void OnDeviceStatusUpdatedDescFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioDeviceDescriptor updatedDesc;
    updatedDesc.deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    updatedDesc.macAddress_ = fdp.ConsumeRandomLengthString(20);
    updatedDesc.deviceName_ = fdp.ConsumeRandomLengthString(20);
    updatedDesc.connectState_ = static_cast<ConnectState>(GetData<int32_t>() % 3);
    bool isConnected = GetData<uint32_t>() % NUM_2;
    service.OnDeviceStatusUpdated(updatedDesc, isConnected);
}

void OnDeviceStatusUpdatedDStatusInfoFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DStatusInfo statusInfo;
    bool isStop = GetData<uint32_t>() % NUM_2;
    service.OnDeviceStatusUpdated(statusInfo, isStop);
}

void MoveStreamSinkFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t>();
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        auto newDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (newDeviceDesc != nullptr) {
            newDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            newDeviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            newDeviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(newDeviceDesc);
        }
        auto pipeInfo = std::make_shared<AudioPipeInfo>();
        if (pipeInfo != nullptr) {
            AudioStreamDeviceChangeReasonExt reason;
            service.MoveStreamSink(streamDesc, pipeInfo, reason);
        }
    }
}

void IsNewDevicePlaybackSupportedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamInfo_.encoding = AudioEncodingType::ENCODING_PCM;
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.IsNewDevicePlaybackSupported(streamDesc);
    }
}

void MoveToNewOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t>();
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->callerPid_ = GetData<int32_t>();
        auto newDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (newDeviceDesc != nullptr) {
            newDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            newDeviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            newDeviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(newDeviceDesc);
        }
        auto oldDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (oldDeviceDesc != nullptr) {
            oldDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);
        }
        auto pipeInfo = std::make_shared<AudioPipeInfo>();
        if (pipeInfo != nullptr) {
            AudioStreamDeviceChangeReasonExt reason;
            service.MoveToNewOutputDevice(streamDesc, pipeInfo, reason);
        }
    }
}

void OnMicrophoneBlockedUpdateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType devType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    DeviceBlockStatus status = static_cast<DeviceBlockStatus>(GetData<int32_t>() % 3);
    service.OnMicrophoneBlockedUpdate(devType, status);
}

void OnPnpDeviceStatusUpdatedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioDeviceDescriptor desc;
    desc.deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    bool isConnected = GetData<uint32_t>() % NUM_2;
    service.OnPnpDeviceStatusUpdated(desc, isConnected);
}

void OnDeviceConfigurationChangedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    std::string macAddress = fdp.ConsumeRandomLengthString(20);
    std::string deviceName = fdp.ConsumeRandomLengthString(20);
    AudioStreamInfo streamInfo;
    streamInfo.samplingRate = AudioSamplingRateVec[GetData<uint32_t>() % AudioSamplingRateVec.size()];
    streamInfo.format = AudioSampleFormatVec[GetData<uint32_t>() % AudioSampleFormatVec.size()];
    streamInfo.channels = AudioChannel::MONO;
    service.OnDeviceConfigurationChanged(deviceType, macAddress, deviceName, streamInfo);
}

void OnServiceConnectedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioServiceIndex serviceIndex = static_cast<AudioServiceIndex>(GetData<int32_t>() % 3);
    service.OnServiceConnected(serviceIndex);
}

void OnForcedDeviceSelectedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType devType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    std::string macAddress = fdp.ConsumeRandomLengthString(20);
    sptr<AudioRendererFilter> filter = nullptr;
    service.OnForcedDeviceSelected(devType, macAddress, filter);
}

void OnPrivacyDeviceSelectedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType devType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    std::string macAddress = fdp.ConsumeRandomLengthString(20);
    service.OnPrivacyDeviceSelected(devType, macAddress);
}

void OnConnectFailedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioDeviceDescriptor desc;
    desc.deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.OnConnectFailed(desc);
}

void UpdateRemoteOffloadModuleNameFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->moduleInfo_.className = "remote_offload";
        pipeInfo->moduleInfo_.name = fdp.ConsumeRandomLengthString(20);
        std::string moduleName = fdp.ConsumeRandomLengthString(20);
        service.UpdateRemoteOffloadModuleName(pipeInfo, moduleName);
    }
}

void MoveToRemoteOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<SinkInput> sinkInputIds;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->moduleInfo_.className = fdp.ConsumeRandomLengthString(10);
    }
    auto remoteDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (remoteDeviceDescriptor != nullptr) {
        remoteDeviceDescriptor->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        remoteDeviceDescriptor->networkId_ = "RemoteDevice";
        remoteDeviceDescriptor->deviceRole_ = OUTPUT_DEVICE;
        service.MoveToRemoteOutputDevice(sinkInputIds, pipeInfo, remoteDeviceDescriptor);
    }
}

void MoveStreamSourceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t>();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(device deviceDesc);
        }
        std::vector<SourceOutput> sourceOutputs;
        service.MoveStreamSource(streamDesc, sourceOutputs);
    }
}

void MoveToNewInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->routeFlag_ = GetData<uint32_t();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDescDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            deviceDesc->deviceName_ = fdp.ConsumeRandomLengthString(20);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        auto oldDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (oldDeviceDesc != nullptr) {
            oldDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);
        }
        std::vector<SourceOutput> sourceOutputs;
        service.MoveToNewInputDevice(streamDesc, sourceOutputs);
    }
}

void MoveToLocalInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<SourceOutput> sourceOutputs;
    auto localDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (localDeviceDescriptor != nullptr) {
        localDeviceDescriptor->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        localDeviceDescriptor->networkId_ = LOCAL_NETWORK_ID;
        localDeviceDescriptor->deviceName_ = fdp.ConsumeRandomLengthString(20);
        uint32_t routeFlag = GetData<uint32_t>();
        service.MoveToLocalInputDevice(sourceOutputs, localDeviceDescriptor, routeFlag);
    }
}

void MoveToRemoteInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<SourceOutput> sourceOutputs;
    auto remoteDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (remoteDeviceDescriptor != nullptr) {
        remoteDeviceDescriptor->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        remoteDeviceDescriptor->networkId_ = "RemoteDevice";
        remoteDeviceDescriptor->deviceRole_ = INPUT_DEVICE;
        service.MoveToRemoteInputDevice(sourceOutputs, remoteDeviceDescriptor);
    }
}

void OpenRemoteAudioDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::string networkId = "RemoteDevice";
    DeviceRole deviceRole = static_cast<DeviceRole>(GetData<int32_t>() % 2);
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    auto remoteDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (remoteDeviceDescriptor != nullptr) {
        remoteDeviceDescriptor->deviceType_ = deviceType;
        remoteDeviceDescriptor->networkId_ = networkId;
        remoteDeviceDescriptor->deviceRole_ = deviceRole;
        service.OpenRemoteAudioDevice(networkId, deviceRole, deviceType, remoteDeviceDescriptor);
    }
}

void FilterSourceOutputsFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    int32_t sessionId = GetData<int32_t>();
    std::vector<SourceOutput> sourceOutputs;
    SourceOutput output;
    output.streamId = sessionId;
    sourceOutputs.push_back(output);
    service.FilterSourceOutputs(sessionId, sourceOutputs);
}

void GetSourceOutputsFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.GetSourceOutputs();
}

void UpdateRingerOrAlarmerDualDeviceOutputRouterFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->deviceName_ = fdp.ConsumeRandomLengthString(20);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.UpdateRingerOrAlarmerDualDeviceOutputRouter(streamDesc);
    }
}

void IsDupDeviceChangeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDupDeviceDescs_.push_back(deviceDesc);
            streamDesc->oldDupDeviceDescs_.push_back(deviceDesc);
        }
        service.IsDupDeviceChange(streamDesc);
    }
}

void UpdateDupDeviceOutputRouteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDupDeviceDescs_.push_back(deviceDesc);
        }
        service.UpdateDupDeviceOutputRoute(streamDesc);
    }
}

void UpdateOutputRouteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->deviceName_ = fdp.ConsumeRandomLengthString(20);
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.UpdateOutputRoute(streamDesc);
    }
}

void OnPreferredOutputDeviceUpdatedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioDeviceDescriptor deviceDescriptor;
    deviceDescriptor.deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    deviceDescriptor.macAddress_ = fdp.ConsumeRandomLengthString(20);
    AudioStreamDeviceChangeReason reason = AudioStreamDeviceChangeReason::OLD_DEVICE_UNAVAILABLE;
    service.OnPreferredOutputDeviceUpdated(deviceDescriptor, reason);
}

void OnPreferredInputDeviceUpdatedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    std::string networkId = fdp.ConsumeRandomLengthString(10);
    AudioStreamDeviceChangeReason reason = AudioStreamDeviceChangeReason::OLD_DEVICE_UNAVAILABLE;
    service.OnPreferredInputDeviceUpdated(deviceType, networkId, reason);
}

void IsRingerOrAlarmerDualDevicesRangeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    InternalDeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.IsRingerOrAlarmerDualDevicesRange(deviceType);
}

void ClearRingMuteWhenCallStartFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    bool pre = GetData<uint32_t>() % NUM_2;
    bool after = GetData<uint32_t>() % NUM_2;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        service.ClearRingMuteWhenCallStart(pre, after, streamDesc);
    }
}

void GetRingerOrAlarmerDualDevicesFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        std::vector<std::pair<InternalDeviceType, DeviceFlag>> activeDevices;
        service.GetRingerOrAlarmerDualDevices(streamDesc, activeDevices);
    }
}

void SelectRingerOrAlarmDevicesFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.SelectRingerOrAlarmDevices(streamDesc);
    }
}

void UpdateDualToneStateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    bool enable = GetData<uint32_t>() % NUM_2;
    int32_t sessionId = GetData<int32_t();
    std::string dupSinkName = fdp.ConsumeRandomLengthString(20);
    service.UpdateDualToneState(enable, sessionId, dupSinkName);
}

void MoveToLocalOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<SinkInput> sinkInputIds;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->moduleInfo_.name = fdp.ConsumeRandomLengthString(20);
    }
    auto localDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (localDeviceDescriptor != nullptr) {
        localDeviceDescriptor->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        localDeviceDescriptor->networkId_ = LOCAL_NETWORK_ID;
        localDeviceDescriptor->deviceName_ = fdp.ConsumeRandomLengthString(20);
        service.MoveToLocalOutputDevice(sinkInputIds, pipeInfo, localDeviceDescriptor);
    }
}

void HasLowLatencyCapabilityFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    bool isRemote = GetData<uint32_t>() % NUM_2;
    service.HasLowLatencyCapability(deviceType, isRemote);
}

void TriggerRecreateRendererStreamCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->callerPid_ = GetData<int32_t();
        streamDesc->routeFlag_ = GetData<uint32_t();
        auto newDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (newDeviceDesc != nullptr) {
            newDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            newDeviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(newDeviceDesc);
        }
        auto oldDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (oldDeviceDesc != nullptr) {
            oldDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.TriggerRecreateRendererStreamCallback(streamDesc, reason);
    }
}

void TriggerRecreateRendererStreamCallbackEntryFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->callerPid_ = GetData<int32_t>();
        streamDesc->routeFlag_ = GetData<uint32_t();
        auto newDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (newDeviceDesc != nullptr) {
            newDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(newDeviceDesc);
        }
        auto oldDeviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (oldDeviceDesc != nullptr) {
            oldDeviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.TriggerRecreateRendererStreamCallbackEntry(streamDesc, reason);
    }
}

void HandleStreamStatusToCapturerStateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioMode mode = static_cast<AudioMode>(GetData<int32_t>() % 2);
    AudioStreamChangeInfo streamChangeInfo;
    streamChangeInfo.audioCapturerChangeInfo.capturerState = 
        static_cast<CapturerState>(GetData<int32_t>() % 6);
    streamChangeInfo.audioCapturerChangeInfo.capturerInfo.sourceType = 
        SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
    streamChangeInfo.audioCapturerChangeInfo.sessionId = GetData<uint32_t();
    service.HandleStreamStatusToCapturerState(mode, streamChangeInfo);
}

void TriggerRecreateCapturerStreamCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->callerPid_ = GetData<int32_t();
        streamDesc->routeFlag_ = GetData<uint32_t();
        streamDesc->appInfo_.appPid = GetData<int32_t>();
        service.TriggerRecreateCapturerStreamCallback(streamDesc);
    }
}

void OpenNewAudioPortAndRouteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    if (pipeInfo != nullptr) {
        pipeInfo->moduleInfo_.name = fdp.ConsumeRandomLengthString(20);
        pipeInfo->moduleInfo_.role = "sink";
        pipeInfo->routeFlag_ = GetData<uint32_t();
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        if (streamDesc != nullptr) {
            streamDesc->sessionId_ = GetData<uint32_t();
            streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
            streamDesc->routeFlag_ = GetData<uint32_t();
            streamDesc->streamInfo_.samplingRate = AudioSamplingRateVec[GetData<uint32_t>() % AudioSamplingRateVec.size()];
            streamDesc->streamInfo_.format = AudioSampleFormatVec[GetData<uint32_t>() % AudioSampleFormatVec.size()];
            streamDesc->streamInfo_.channels = AudioChannel::MONO;
            streamDesc->streamInfo_.encoding = AudioEncodingType::ENCODING_PCM;
            streamDesc->capturerInfo_.sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
            auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
            if (deviceDesc != nullptr) {
                deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
                deviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
                deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
                streamDesc->newDeviceDescs_.push_back(deviceDesc);
            }
            pipeInfo->streamDescriptors_.push_back(streamDesc);
        }
        uint32_t paIndex = 0;
        service.OpenNewAudioPortAndRoute(pipeInfo, paIndex);
    }
}

void RecoverFetchedDescsFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
            streamDesc->oldDeviceDescs_.push_back(deviceDesc);
        }
        streamDescs.push_back(streamDesc);
    }
    service.RecoverFetchedDescs(streamDescs);
}

void HandleScoOutputDeviceFetchedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        desc->macAddress_ = fdp.ConsumeRandomLengthString(20);
        AudioStreamDeviceChangeReasonExt reason;
        service.HandleScoOutputDeviceFetched(desc, reason);
    }
}

void HandleScoOutputDeviceFetchedStreamDescFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        auto desc = std::make_shared<AudioDeviceDescriptor>();
        if (desc != nullptr) {
            desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            desc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            streamDesc->newDeviceDescs_.push_back(desc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.HandleScoOutputDeviceFetched(streamDesc, reason);
    }
}

void GetRealUidFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->callerUid_ = GetData<int32_t>();
        streamDesc->appInfo_.appUid = GetData<int32_t>();
        service.GetRealUid(streamDesc);
    }
}

void GetRealPidFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->callerUid_ = GetData<int32_t>();
        streamDesc->callerPid_ = GetData<int32_t();
        streamDesc->appInfo_.appPid = GetData<int32_t>();
        service.GetRealPid(streamDesc);
    }
}

void UpdateRendererInfoWhenNoPermissionFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto audioRendererChangeInfos = std::make_shared<AudioRendererChangeInfo>();
    if (audioRendererChangeInfos != nullptr) {
        bool hasSystemPermission = GetData<uint32_t>() % NUM_2;
        service.UpdateRendererInfoWhenNoPermission(audioRendererChangeInfos, hasSystemPermission);
    }
}

void UpdateCapturerInfoWhenNoPermissionFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto audioCapturerChangeInfos = std::make_shared<AudioCapturerChangeInfo>();
    if (audioCapturerChangeInfos != nullptr) {
        bool hasSystemPermission = GetData<uint32_t>() % NUM_2;
        service.UpdateCapturerInfoWhenNoPermission(audioCapturerChangeInfos, hasSystemPermission);
    }
}

void SendA2dpConnectedWhileRunningFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    RendererState rendererState = static_cast<RendererState>(GetData<int32_t>() % 6);
    uint32_t sessionId = GetData<uint32_t>();
    service.SendA2dpConnectedWhileRunning(rendererState, sessionId);
}

void UpdateSessionConnectionStateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    int32_t sessionID = GetData<int32_t();
    int32_t state = GetData<int32_t();
    service.UpdateSessionConnectionState(sessionID, state);
}

void UpdateTrackerDeviceChangeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    if (deviceDesc != nullptr) {
        deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        deviceDesc->deviceRole_ = static_cast<DeviceRole>(GetData<int32_t>() % 2);
        desc.push_back(deviceDesc);
    }
    service.UpdateTrackerDeviceChange(desc);
}

void GetFastControlParamFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.GetFastControlParam();
}

void StoreDistributedRoutingRoleInfoFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto descriptor = std::make_shared<AudioDeviceDescriptor>();
    if (descriptor != nullptr) {
        descriptor->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        CastType type = static_cast<CastType>(GetData<int32_t>() % 3);
        service.StoreDistributedRoutingRoleInfo(descriptor, type);
    }
}

void GetSystemVolumeLevelFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioStreamType streamType = AudioStreamTypeVec[GetData<uint32_t>() % AudioStreamTypeVec.size()];
    service.GetSystemVolumeLevel(streamType);
}

void GetSystemVolumeInDbFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(GetData<int32_t>() % 2);
    int32_t volumeLevel = GetData<int32_t();
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.GetSystemVolumeInDb(volumeType, volumeLevel, deviceType);
}

void IsStreamSupportLowpowerFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->rendererInfo_.isOffloadAllowed = GetData<uint32_t>() % NUM_2;
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        streamDesc->rendererInfo_.playerType = static_cast<PlayerType>(GetData<int32_t>() % 3);
        streamDesc->streamInfo_.channels = AudioChannel::MONO;
        streamDesc->rendererInfo_.originalFlag = GetData<uint32_t();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->a2dpOffloadFlag_ = static_cast<BluetoothOffloadState>(GetData<int32_t>() % 2);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.IsStreamSupportLowpower(streamDesc);
    }
}

void SetDefaultOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    uint32_t sessionID = GetData<uint32_t();
    StreamUsage streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
    bool isRunning = GetData<uint32_t>() % NUM_2;
    bool skipForce = GetData<uint32_t>() % NUM_2;
    service.SetDefaultOutputDevice(deviceType, sessionID, streamUsage, isRunning, skipForce);
}

void HandleFetchOutputWhenNoRunningStreamFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioStreamDeviceChangeReasonExt reason;
    service.HandleFetchOutputWhenNoRunningStream(reason);
}

void HandleFetchInputWhenNoRunningStreamFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.HandleFetchInputWhenNoRunningStream();
}

void UpdateOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        desc->deviceName_ = fdp.ConsumeRandomLengthString(20);
        desc->networkId_ = fdp.ConsumeRandomLengthString(10);
        int32_t uid = GetData<int32_t();
        AudioStreamDeviceChangeReasonExt reason;
        service.UpdateOutputDevice(desc, uid, reason);
    }
}

void UpdateInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        desc->deviceName_ = fdp.ConsumeRandomLengthString(20);
        desc->networkId_ = fdp.ConsumeRandomLengthString(10);
        desc->macAddress_ = fdp.ConsumeRandomLengthString(20);
        int32_t uid = GetData<int32_t();
        AudioStreamDeviceChangeReasonExt reason;
        service.UpdateInputDevice(desc, uid, reason);
    }
}

void WriteOutputRouteChangeEventFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        desc->routerType_ = static_cast<RouterType>(GetData<int32_t>() % 3);
        AudioStreamDeviceChangeReason reason = AudioStreamDeviceChangeReason::OLD_DEVICE_UNAVAILABLE;
        service.WriteOutputRouteChangeEvent(desc, reason);
    }
}

void WriteInputRouteChangeEventFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        desc->routerType_ = static_cast<RouterType>(GetData<int32_t>() % 3);
        AudioStreamDeviceChangeReason reason = AudioStreamDeviceChangeReason::OLD_DEVICE_UNAVAILABLE;
        service.WriteInputRouteChangeEvent(desc, reason);
    }
}

void HandleDeviceChangeForFetchOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            deviceDesc->connectState_ = static_cast<ConnectState>(GetData<int32_t>() % 3);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
            streamDesc->oldDeviceDescs_.push_back(deviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.HandleDeviceChangeForFetchOutputDevice(streamDesc, reason);
    }
}

void HandleDeviceChangeForFetchInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            deviceDesc->connectState_ = static_cast<ConnectState>(GetData<int32_t>() % 3);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
            streamDesc->oldDeviceDescs_.push_back(deviceDesc);
        }
        service.HandleDeviceChangeForFetchInputDevice(streamDesc);
    }
}

void NeedRehandleA2DPDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    if (desc != nullptr) {
        desc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        service.NeedRehandleA2DPDevice(desc);
    }
}

void IsDeviceSwitchingFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioStreamDeviceChangeReasonExt reason;
    service.IsDeviceSwitching(reason);
}

void HandleMuteBeforeDeviceSwitchFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        streamDescs.push_back(streamDesc);
    }
    AudioStreamDeviceChangeReasonExt reason;
    service.HandleMuteBeforeDeviceSwitch(streamDescs, reason);
}

void MuteSinkPortForSwitchDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->routeFlag_ = GetData<uint32_t();
        streamDesc->oldRouteFlag_ = GetData<uint32_t();
        auto newDesc = std::make_shared<AudioDeviceDescriptor>();
        if (newDesc != nullptr) {
            newDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            newDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(newDesc);
        }
        auto oldDesc = std::make_shared<AudioDeviceDescriptor>();
        if (oldDesc != nullptr) {
            oldDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->oldDeviceDescs_.push_back(oldDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.MuteSinkPortForSwitchDevice(streamDesc, reason);
    }
}

void CheckAndSleepBeforeVoiceCallDeviceSetFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioStreamDeviceChangeReasonExt reason;
    service.CheckAndSleepBeforeVoiceCallDeviceSet(reason);
}

void HandlePrimaryMediaMuteForDualRingFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.HandlePrimaryMediaMuteForDualRing(streamDesc);
    }
}

void CheckAndSleepBeforeRingDualDeviceSetFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.CheckAndSleepBeforeRingDualDeviceSet(streamDesc);
    }
}

void SleepForSwitchDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->routeFlag_ = GetData<uint32_t();
        streamDesc->oldRouteFlag_ = GetData<uint32_t();
        auto newDesc = std::make_shared<AudioDeviceDescriptor>();
        if (newDesc != nullptr) {
            newDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            newDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            streamDesc->newDeviceDescs_.push_back(newDesc);
        }
        auto oldDesc = std::make_shared<AudioDeviceDescriptor>();
        if (oldDesc != nullptr) {
            oldDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->oldDeviceDescs_.push_back(oldDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.SleepForSwitchDevice(streamDesc, reason);
    }
}

void IsHeadsetToSpkOrEpFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto oldDesc = std::make_shared<AudioDeviceDescriptor>();
    auto newDesc = std::make_shared<AudioDeviceDescriptor>();
    if (oldDesc != nullptr && newDesc != nullptr) {
        oldDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        newDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        service.IsHeadsetToSpkOrEp(oldDesc, newDesc);
    }
}

void IsSceneRequireMuteAndSleepFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.IsSceneRequireMuteAndSleep();
}

void SetVoiceCallMuteForSwitchDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.SetVoiceCallMuteForSwitchDevice();
}

void MuteSinkPortFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::string oldSinkName = fdp.ConsumeRandomLengthString(20);
    std::string newSinkName = fdp.ConsumeRandomLengthString(20);
    AudioStreamDeviceChangeReasonExt reason;
    service.MuteSinkPort(oldSinkName, newSinkName, reason);
}

void MutePrimaryOrOffloadSinkFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::string sinkName = fdp.ConsumeRandomLengthString(20);
    int64_t muteTime = GetData<int64_t>();
    service.MutePrimaryOrOffloadSink(sinkName, muteTime);
}

void MuteSinkPortLogicFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::string oldSinkName = fdp.ConsumeRandomLengthString(20);
    std::string newSinkName = fdp.ConsumeRandomLengthString(20);
    AudioStreamDeviceChangeReasonExt reason;
    service.MuteSinkPortLogic(oldSinkName, newSinkName, reason);
}

void ActivateOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            deviceDesc->isEnable_ = GetData<uint32_t>() % NUM_2;
            deviceDesc->deviceRole_ = OUTPUT_DEVICE;
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.ActivateOutputDevice(streamDesc, reason);
    }
}

void ActivateInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->capturerInfo_.sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            deviceDesc->isEnable_ = GetData<uint32_t>() % NUM_2;
            deviceDesc->deviceRole_ = INPUT_DEVICE;
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.ActivateInputDevice(streamDesc, reason);
    }
}

void OnAudioSceneChangeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioScene audioScene = AudioSceneVec[GetData<uint32_t>() % AudioSceneVec.size()];
    service.OnAudioSceneChange(audioScene);
}

void HandleOutputStreamInRunningFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.HandleOutputStreamInRunning(streamDesc, reason);
    }
}

void HandleInputStreamInRunningFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.HandleInputStreamInRunning(streamDesc);
    }
}

void HandleDualStartClientFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::vector<std::pair<DeviceType, DeviceFlag>> activeDevices;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        auto deviceDesc1 = std::make_shared<AudioDeviceDescriptor>();
        auto deviceDesc2 = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc1 != nullptr && deviceDesc2 != nullptr) {
            deviceDesc1->deviceType_ = DeviceType:Vec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc2->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc1);
            streamDesc->newDeviceDescs_.push_back(deviceDesc2);
        }
        service.HandleDualStartClient(activeDevices, streamDesc);
    }
}

void ResetOriginalFlagForRemoteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->rendererInfo_.originalFlag = GetData<uint32_t();
        streamDesc->oldOriginalFlag_ = GetData<uint32_t();
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->networkId_ = "RemoteDevice";
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.ResetOriginalFlagForRemote(streamDesc);
    }
}

void UpdateStreamDevicesForStartFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->callerUid_ = GetData<int32_t>();
        streamDesc->callerPid_ = GetData<int32_t();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        streamDesc->rendererTarget_ = static_cast<RendererTarget>(GetData<int32_t>() % 2);
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        std::string caller = fdp.ConsumeRandomLengthString(20);
        service.UpdateStreamDevicesForStart(streamDesc, caller);
    }
}

void UpdateStreamDevicesForCreateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->callerUid_ = GetData<int32_t();
        streamDesc->callerPid_ = GetData<int32_t();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        std::string caller = fdp.ConsumeRandomLengthString(20);
        service.UpdateStreamDevicesForCreate(streamDesc, caller);
    }
}

void SelectA2dpTypeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
            deviceDesc->a2dpOffloadFlag_ = static_cast<BluetoothOffloadState>(GetData<int32_t>() % 2);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        bool isCreateProcess = GetData<uint32_t>() % NUM_2;
        service.SelectA2dpType(streamDesc, isCreateProcess);
    }
    void GetDisableFastStreamParamFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.GetDisableFastStreamParam();
}

void IsFastAllowedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    std::string bundleName = fdp.ConsumeRandomLengthString(20);
    service.IsFastAllowed(bundleName);
}

void ForceRemoveSleStreamTypeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        service.ForceRemoveSleStreamType(streamDesc);
    }
}

void ResetNearlinkDeviceStateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    if (deviceDesc != nullptr) {
        deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        deviceDesc->networkId_ = LOCAL_NETWORK_ID;
        deviceDesc->deviceRole_ = static_cast<DeviceRole>(GetData<int32_t>() % 2);
        bool isRunning = GetData<uint32_t>() % NUM_2;
        service.ResetNearlinkDeviceState(deviceDesc, isRunning);
    }
}

void DeactivateBluetoothDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    bool isRunning = GetData<uint32_t>() % NUM_2;
    service.DeactivateBluetoothDevice(isRunning);
}

void ActivateNearlinkDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->callerUid_ = GetData<int32_t();
        streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(GetData<int32_t>() % 5);
        streamDesc->audioMode_ = static_cast<AudioMode>(GetData<int32_t>() % 2);
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        streamDesc->capturerInfo_.sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
            deviceDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
            deviceDesc->deviceRole_ = static_cast<DeviceRole>(GetData<int32_t>() % 2);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.ActivateNearlinkDevice(streamDesc, reason);
    }
}

void HandleNearlinkErrResultFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    int32_t result = GetData<int32_t();
    auto devDesc = std::make_shared<AudioDeviceDescriptor>();
    if (devDesc != nullptr) {
        devDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        devDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
        devDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
        devDesc->deviceUsage_ = static_cast<DeviceUsage>(GetData<int32_t>() % 3);
        bool isVoiceType = GetData<uint32_t>() % NUM_2;
        service.HandleNearlinkErrResult(result, devDesc, isVoiceType);
    }
}

void SwitchActiveHearingAidDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto deviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (deviceDescriptor != nullptr) {
        deviceDescriptor->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        deviceDescriptor->macAddress_ = fdp.ConsumeRandomLengthString(20);
        service.SwitchActiveHearingAidDevice(deviceDescriptor);
    }
}

void LoadHearingAidModuleFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    DeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    AudioStreamInfo audioStreamInfo;
    audioStreamInfo.samplingRate = AudioSamplingRateVec[GetData<uint32_t>() % AudioSamplingRateVec.size()];
    audioStreamInfo.format = AudioSampleFormatVec[GetData<uint32_t>() % AudioSampleFormatVec.size()];
    audioStreamInfo.channels = AudioChannel::MONO;
    std::string networkId = fdp.ConsumeRandomLengthString(10);
    std::string sinkName = fdp.ConsumeRandomLengthString(10);
    SourceType sourceType = SourceTypeVec[GetData<uint32_t>() % SourceTypeVec.size()];
    service.LoadHearingAidModule(deviceType, audioStreamInfo, networkId, sinkName, sourceType);
}

void SetWakeUpAudioCapturerFromAudioServerFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioProcessConfig config;
    service.SetWakeUpAudioCapturerFromAudioServer(config);
}

void UpdateRouteForCollaborationFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    InternalDeviceType deviceType = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
    service.UpdateRouteForCollaboration(deviceType);
}

void SetSleVoiceStatusFlagFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioScene audioScene = AudioSceneVec[GetData<uint32_t>() % AudioSceneVec.size()];
    service.SetSleVoiceStatusFlag(audioScene);
}

void PlayBackToInjectionFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uint32_t sessionId = GetData<uint32_t();
    service.PlayBackToInjection(sessionId);
}

void InjectionToPlayBackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    uint32_t sessionId = GetData<uint32_t();
    service.InjectionToPlayBack(sessionId);
}

void WriteScoStateFaultEventFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto devDesc = std::make_shared<AudioDeviceDescriptor>();
    if (devDesc != nullptr) {
        devDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        devDesc->dmDeviceType_ = static_cast<DMDeviceType>(GetData<int32_t>() % 10);
        service.WriteScoStateFaultEvent(devDesc);
    }
}

void FetchOutputDevicesForDescsFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        streamDesc->sessionId_ = GetData<uint32_t();
        streamDesc->callerUid_ = GetData<int32_t();
        streamDesc->rendererInfo_.streamUsage = StreamUsageVec[GetData<uint32_t>() % StreamUsageVec.size()];
        streamDesc->rendererInfo_.privacyType = static_cast<PrivacyType>(GetData<int32_t>() % 2);
        std::vector<std::shared_ptr<AudioStreamDescriptor>> outputDescs;
        outputDescs.push_back(streamDesc);
        service.FetchOutputDevicesForDescs(streamDesc, outputDescs);
    }
}

void HandleNearlinkErrResultAsyncFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    int32_t result = GetData<int32_t();
    auto devDesc = std::make_shared<AudioDeviceDescriptor>();
    if (devDesc != nullptr) {
        devDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        devDesc->networkId_ = fdp.ConsumeRandomLengthString(10);
        devDesc->macAddress_ = fdp.ConsumeRandomLengthString(20);
        devDesc->deviceUsage_ = static_cast<DeviceUsage>(GetData<int32_t>() % 3);
        service.HandleNearlinkErrResultAsync(result, devDesc);
    }
}

void HandleRingToNonRingSceneChangeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioScene lastAudioScene = AudioSceneVec[GetData<uint32_t>() % AudioSceneVec.size()];
    AudioScene audioScene = AudioSceneVec[GetData<uint32_t>() % AudioSceneVec.size()];
    service.HandleRingToNonRingSceneChange(lastAudioScene, audioScene);
}

void IsCallOrRingToDefaultFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    AudioScene lastAudioScene = AudioSceneVec[GetData<uint32_t>() % AudioSceneVec.size()];
    AudioScene audioScene = AudioSceneVec[GetData<uint32_t>() % AudioSceneVec.size()];
    service.IsCallOrRingToDefault(lastAudioScene, audioScene);
}

void UpdateRemoteDeviceChangeReasonFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            deviceDesc->dmDeviceType_ = static_cast<DMDeviceType>(GetData<int32_t>() % 10);
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
            streamDesc->oldDeviceDescs_.push_back(deviceDesc);
        }
        AudioStreamDeviceChangeReasonExt reason;
        service.UpdateRemoteDeviceChangeReason(streamDesc, reason);
    }
}

void OnRemoteDeviceStatusUpdatedWhenNoRunningStreamFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto newDesc = std::make_shared<AudioDeviceDescriptor>();
    if (newDesc != nullptr) {
        newDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
        newDesc->dmDeviceType_ = static_cast<DMDeviceType>(GetData<int32_t>() % 10);
        service.OnRemoteDeviceStatusUpdatedWhenNoRunningStream(newDesc);
    }
}

void OnRemoteDeviceStatusUpdatedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    service.OnRemoteDeviceStatusUpdated();
}

void IsSupportUltraFastFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCoreService service;
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    if (streamDesc != nullptr) {
        auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
        if (deviceDesc != nullptr) {
            deviceDesc->deviceType_ = DeviceTypeVec[GetData<uint32_t>() % DeviceTypeVec.size()];
            streamDesc->newDeviceDescs_.push_back(deviceDesc);
        }
        service.IsSupportUltraFast(streamDesc);
    }
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    GetEncryptAddrFuzzTest,
    HandleA2dpSuspendFuzzTest,
    UpdateActiveDeviceAndVolumeBeforeMoveSessionFuzzTest,
    UpdateOffloadStateFuzzTest,
    CheckAndUpdateOffloadEnableForStreamFuzzTest,
    NotifyRouteUpdateFuzzTest,
    CheckModemSceneFuzzTest,
    CheckRingAndVoipSceneFuzzTest,
    CheckRingAndVoipStreamRunningFuzzTest,
    UpdateModemRouteFuzzTest,
    GetVoiceCallMuteDurationFuzzTest,
    CheckCloseHearingAidCallFuzzTest,
    CheckOpenHearingAidCallAuzzTest,
    CheckAndUpdateHearingAidCallFuzzTest,
    UpdateDefaultOutputDeviceWhenStoppingFuzzTest,
    UpdateInputDeviceWhenStoppingFuzzTest,
    BluetoothDeviceFetchOutputHandleFuzzTest,
    ActivateA2dpDeviceWhenDescEnabledFuzzTest,
    ActivateA2dpDeviceFuzzTest,
    SwitchActiveA2dpDeviceFuzzTest,
    LoadA2dpModuleFuzzTest,
    ReloadA2dpAudioPortFuzzTest,
    ReloadOrOpenAudioPortFuzzTest,
    GetA2dpModuleInfoFuzzTest,
    LoadSplitModuleFuzzTest,
    FetchDeviceAndRouteFuzzTest,
    FetchRendererPipeAndExecuteFuzzTest,
    FetchCapturerPipeAndExecuteFuzzTest,
    ScoInputDeviceFetchedForRecongnitionFuzzTest,
    BluetoothScoFetchFuzzTest,
    ProcessOutputPipeNewFuzzTest,
    ProcessOutputPipeUpdateFuzzTest,
    ProcessOutputPipeReloadFuzzTest,
    ProcessInputPipeNewFuzzTest,
    ProcessInputPipeUpdateFuzzTest,
    RemoveUnusedPipeFuzzTest,
    RemoveUnusedRecordPipeFuzzTest,
    GetAdapterNameBySessionIdFuzzTest,
    GetModuleNameBySessionIdFuzzTest,
    GetProcessDeviceInfoBySessionIdFuzzTest,
    GenerateSessionIdFuzzTest,
    AddSessionIdFuzzTest,
    DeleteSessionIdFuzzTest,
    IsStreamBelongToUidFuzzTest,
    OnDeviceStatusUpdatedFuzzTest,
    OnDeviceStatusUpdatedDescFuzzTest,
    OnDeviceStatusUpdatedDStatusInfoFuzzTest,
    MoveStreamSinkFuzzTest,
    IsNewDevicePlaybackSupportedFuzzTest,
    MoveToNewOutputDeviceFuzzTest,
    OnMicrophoneBlockedUpdateFuzzTest,
    OnPnpDeviceStatusUpdatedFuzzTest,
    OnDeviceConfigurationChangedFuzzTest,
    OnServiceConnectedFuzzTest,
    OnForcedDeviceSelectedFuzzTest,
    OnPrivacyDeviceSelectedFuzzTest,
    OnConnectFailedFuzzTest,
    UpdateRemoteOffloadModuleNameFuzzTest,
    MoveToRemoteOutputDeviceFuzzTest,
    MoveStreamSourceFuzzTest,
    MoveToNewInputDeviceFuzzTest,
    MoveToLocalInputDeviceFuzzTest,
    MoveToRemoteInputDeviceFuzzTest,
    OpenRemoteAudioDeviceFuzzTest,
    FilterSourceOutputsFuzzTest,
    GetSourceOutputsFuzzTest,
    UpdateRingerOrAlarmerDualDeviceOutputRouterFuzzTest,
    IsDupDeviceChangeFuzzTest,
    UpdateDupDeviceOutputRouteFuzzTest,
    UpdateOutputRouteFuzzTest,
    OnPreferredOutputDeviceUpdatedFuzzTest,
    OnPreferredInputDeviceUpdatedFuzzTest,
    IsRingerOrAlarmerDualDevicesRangeFuzzTest,
    ClearRingMuteWhenCallStartFuzzTest,
    GetRingerOrAlarmerDualDevicesFuzzTest,
    SelectRingerOrAlarmDevicesFuzzTest,
    UpdateDualToneStateFuzzTest,
    MoveToLocalOutputDeviceFuzzTest,
    HasLowLatencyCapabilityFuzzTest,
    TriggerRecreateRendererStreamCallbackFuzzTest,
    TriggerRecreateRendererStreamCallbackEntryFuzzTest,
    HandleStreamStatusToCapturerStateFuzzTest,
    TriggerRecreateCapturerStreamCallbackFuzzTest,
    OpenNewAudioPortAndRouteFuzzTest,
    RecoverFetchedDescsFuzzTest,
    HandleScoOutputDeviceFetchedFuzzTest,
    HandleScoOutputDeviceFetchedStreamDescFuzzTest,
    GetRealUidFuzzTest,
    GetRealPidFuzzTest,
    UpdateRendererInfoWhenNoPermissionFuzzTest,
    UpdateCapturerInfoWhenNoPermissionFuzzTest,
    SendA2dpConnectedWhileRunningFuzzTest,
    UpdateSessionConnectionStateFuzzTest,
    UpdateTrackerDeviceChangeFuzzTest,
    GetFastControlParamFuzzTest,
    StoreDistributedRoutingRoleInfoFuzzTest,
    GetSystemVolumeLevelFuzzTest,
    GetSystemVolumeInDbFuzzTest,
    IsStreamSupportLowpowerFuzzTest,
    SetDefaultOutputDeviceFuzzTest,
    HandleFetchOutputWhenNoRunningStreamFuzzTest,
    HandleFetchInputWhenNoRunningStreamFuzzTest,
    UpdateOutputDeviceFuzzTest,
    UpdateInputDeviceFuzzTest,
    WriteOutputRouteChangeEventFuzzTest,
    WriteInputRouteChangeEventFuzzTest,
    HandleDeviceChangeForFetchOutputDeviceFuzzTest,
    HandleDeviceChangeForFetchInputDeviceFuzzTest,
    NeedRehandleA2DPDeviceFuzzTest,
    IsDeviceSwitchingFuzzTest,
    HandleMuteBeforeDeviceSwitchFuzzTest,
    MuteSinkPortForSwitchDeviceFuzzTest,
    CheckAndSleepBeforeVoiceCallDeviceSetFuzzTest,
    HandlePrimaryMediaMuteForDualRingFuzzTest,
    CheckAndSleepBeforeRingDualDeviceSetFuzzTest,
    SleepForSwitchDeviceFuzzTest,
    IsHeadsetToSpkOrEpFuzzTest,
    IsSceneRequireMuteAndSleepFuzzTest,
    SetVoiceCallMuteForSwitchDeviceFuzzTest,
    MuteSinkPortFuzzTest,
    MutePrimaryOrOffloadSinkFuzzTest,
    MuteSinkPortLogicFuzzTest,
    ActivateOutputDeviceFuzzTest,
    ActivateInputDeviceFuzzTest,
    OnAudioSceneChangeFuzzTest,
    HandleOutputStreamInRunningFuzzTest,
    HandleInputStreamInRunningFuzzTest,
    HandleDualStartClientFuzzTest,
    ResetOriginalFlagForRemoteFuzzTest,
    UpdateStreamDevicesForStartFuzzTest,
    UpdateStreamDevicesForCreateFuzzTest,
    SelectA2dpTypeFuzzTest,
    GetDisableFastStreamParamFuzzTest,
    IsFastAllowedFuzzTest,
    ForceRemoveSleStreamTypeFuzzTest,
    ResetNearlinkDeviceStateFuzzTest,
    DeactivateBluetoothDeviceFuzzTest,
    ActivateNearlinkDeviceFuzzTest,
    HandleNearlinkErrResultFuzzTest,
    SwitchActiveHearingAidDeviceFuzzTest,
    LoadHearingAidModuleFuzzTest,
    SetWakeUpAudioCapturerFromAudioServerFuzzTest,
    UpdateRouteForCollaborationFuzzTest,
    SetSleVoiceStatusFlagFuzzTest,
    PlayBackToInjectionFuzzTest,
    InjectionToPlayBackFuzzTest,
    WriteScoStateFaultEventFuzzTest,
    FetchOutputDevicesForDescsFuzzTest,
    HandleNearlinkErrResultAsyncFuzzTest,
    HandleRingToNonRingSceneChangeFuzzTest,
    IsCallOrRingToDefaultFuzzTest,
    UpdateRemoteDeviceChangeReasonFuzzTest,
    OnRemoteDeviceStatusUpdatedWhenNoRunningStreamFuzzTest,
    OnRemoteDeviceStatusUpdatedFuzzTest,
    IsSupportUltraFastFuzzTest,
    });
    func(fdp);
}

void Init(const uint8_t* data, size_t size)
{
    if (data == nullptr) {
        return;
    }
    RAW_DATA = data;
    g_dataSize = size;
    g_pos = 0;
}

void Init()
{
}

} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    OHOS::AudioStandard::Init(data, size);
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}

extern "C" int LLVMFuzzerInitialize(const uint8_t* data, size_t size)
{
    OHOS::AudioStandard::Init();
    return 0;
}
