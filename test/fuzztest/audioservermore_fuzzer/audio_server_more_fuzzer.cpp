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
#include <string>
#include <fuzzer/FuzzedDataProvider.h>

#include "audio_manager_base.h"
#include "audio_policy_manager_listener_stub_impl.h"
#include "audio_server.h"
#include "message_parcel.h"
#include "audio_process_in_client.h"
#include "audio_param_parser.h"
#include "audio_process_config.h"
#include "ipc_stream_in_server.h"
#include "pulseaudio_ipc_interface_code.h"
#include "audio_server_hpae_dump.h"
#include "audio_info.h"
#include "hpae_info.h"
using namespace std;

namespace OHOS {
namespace AudioStandard {
const std::u16string FORMMGR_INTERFACE_TOKEN = u"OHOS.AudioStandard.IAudioPolicy";
const int32_t SYSTEM_ABILITY_ID = 3001;
const bool RUN_ON_CREATE = false;
const uint32_t COMMON_SIZE = 2;
const int32_t COMMON_INT = 2;
const std::u16string COMMONU16STRTEST = u"Test";
const uint32_t IOPERTAION_LENGTH = 13;
const uint32_t ENUM_LENGTH = 15;
const uint32_t ENUM_LENGTH_1 = 6;
const uint32_t ENUM_LENGTH_2 = 1;
const uint32_t APPID_LENGTH = 10;
const uint64_t COMMON_UINT64_NUM = 2;
const uint32_t RES_TYPE_AUDIO_RENDERER_STANDBY = 119;
static const uint8_t *RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
const size_t THRESHOLD = 10;
const size_t MAX_BUNDLE_NAME_LENGTH = 64;
typedef void (*TestFuncs)();

const vector<AudioSampleFormat> validFormats = {
    SAMPLE_U8,
    SAMPLE_S16LE,
    SAMPLE_S24LE,
    SAMPLE_S32LE,
    SAMPLE_F32LE,
    INVALID_WIDTH
};

const vector<AudioSamplingRate> validRates = {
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
    SAMPLE_RATE_384000
};

const vector<AudioChannel> validChannels = {
    CHANNEL_UNKNOW,
    MONO,
    STEREO,
    CHANNEL_3,
    CHANNEL_4,
    CHANNEL_5,
    CHANNEL_6,
    CHANNEL_7,
    CHANNEL_8,
    CHANNEL_9,
    CHANNEL_10,
    CHANNEL_11,
    CHANNEL_12,
    CHANNEL_13,
    CHANNEL_14,
    CHANNEL_15,
    CHANNEL_16
};

const std::vector<AudioChannelLayout> validLayouts = {
    CH_LAYOUT_MONO,
    CH_LAYOUT_STEREO,
    CH_LAYOUT_5POINT1,
    CH_LAYOUT_7POINT1,
    CH_LAYOUT_5POINT1POINT2,
    CH_LAYOUT_7POINT1POINT4,
    CH_LAYOUT_HOA_ORDER1_ACN_N3D,
    CH_LAYOUT_10POINT2
};

const std::vector<AudioMode> validModes = {
    AUDIO_MODE_PLAYBACK,
    AUDIO_MODE_RECORD
};

const std::vector<AudioStreamType> validStreamTypes = {
    STREAM_DEFAULT,
    STREAM_VOICE_CALL,
    STREAM_MUSIC,
    STREAM_RING,
    STREAM_VOICE_ASSISTANT,
    STREAM_SYSTEM,
    STREAM_ALARM,
    STREAM_NOTIFICATION,
    STREAM_ENFORCED_AUDIBLE,
    STREAM_DTMF,
    STREAM_ACCESSIBILITY,
    STREAM_MOVIE,
    STREAM_GAME,
    STREAM_SPEECH,
    STREAM_SYSTEM_ENFORCED,
    STREAM_ULTRASONIC,
    STREAM_WAKEUP,
    STREAM_VOICE_MESSAGE,
    STREAM_NAVIGATION,
    STREAM_INTERNAL_FORCE_STOP,
    STREAM_SOURCE_VOICE_CALL,
    STREAM_VOICE_COMMUNICATION,
    STREAM_VOICE_RING,
    STREAM_VOICE_CALL_ASSISTANT,
    STREAM_CAMCORDER,
    STREAM_APP,
    STREAM_ALL
};

const std::vector<DeviceType> validDeviceTypes = {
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
    DEVICE_TYPE_HEARING_AID,
    DEVICE_TYPE_HDMI,
    DEVICE_TYPE_LINE_DIGITAL,
    DEVICE_TYPE_NEARLINK,
    DEVICE_TYPE_NEARLINK_IN,
    DEVICE_TYPE_BT_SPP,
    DEVICE_TYPE_NEARLINK_PORT,
    DEVICE_TYPE_FILE_SINK,
    DEVICE_TYPE_FILE_SOURCE,
    DEVICE_TYPE_EXTERN_CABLE,
    DEVICE_TYPE_SYSTEM_PRIVATE,
    DEVICE_TYPE_DEFAULT,
    DEVICE_TYPE_USB_ARM_HEADSET
};

const std::vector<DeviceFlag> validDeviceFlags = {
    NONE_DEVICES_FLAG,
    OUTPUT_DEVICES_FLAG,
    INPUT_DEVICES_FLAG,
    ALL_DEVICES_FLAG,
    DISTRIBUTED_OUTPUT_DEVICES_FLAG,
    DISTRIBUTED_INPUT_DEVICES_FLAG,
    ALL_DISTRIBUTED_DEVICES_FLAG,
    ALL_L_D_DEVICES_FLAG,
    DEVICE_FLAG_MAX
};

const std::vector<BluetoothOffloadState> validBluetoothOffloadStates = {
    NO_A2DP_DEVICE,
    A2DP_NOT_OFFLOAD,
    A2DP_OFFLOAD
};

const std::vector<DeviceRole> validDeviceRoles = {
    DEVICE_ROLE_NONE,
    INPUT_DEVICE,
    OUTPUT_DEVICE
};

const std::vector<AudioParamKey> validAudioParamKeys = {
    NONE,
    VOLUME,
    INTERRUPT,
    PARAM_KEY_STATE,
    A2DP_SUSPEND_STATE,
    BT_HEADSET_NREC,
    BT_WBS,
    A2DP_OFFLOAD_STATE,
    GET_DP_DEVICE_INFO,
    GET_PENCIL_INFO,
    GET_UWB_INFO,
    USB_DEVICE,
    PERF_INFO,
    MMI,
    PARAM_KEY_LOWPOWER
};

/*
* describe: get data from outside untrusted data(RAW_DATA) which size is according to sizeof(T)
* tips: only support basic type
*/

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

void AudioServerSetSpatializationSceneTypeTest()
{
    MessageParcel reply;
    MessageOption option;
    MessageParcel data;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    uint32_t sizeMs = provider.ConsumeIntegral<uint32_t>();
    data.WriteUint32(sizeMs);
    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    if (AudioServerPtr == nullptr) {
        return;
    }
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::SET_SPATIALIZATION_SCENE_TYPE),
        data, reply, option);
}

void AudioServerUpdateSpatialDeviceTypeTest()
{
    MessageParcel reply;
    MessageOption option;
    MessageParcel data;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    uint32_t sizeMs = provider.ConsumeIntegral<uint32_t>();
    data.WriteUint32(sizeMs);
    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    if (AudioServerPtr == nullptr) {
        return;
    }
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::UPDATE_SPATIAL_DEVICE_TYPE),
        data, reply, option);
}

void AudioServerLoadConfigurationTest()
{
    std::unordered_map<std::string, std::unordered_map<std::string, std::set<std::string>>> audioParameterKeys = {};
    std::unordered_map<std::string, std::set<std::string>> audioParameterKey = {};
    std::set<std::string> audioParameterValue = {};
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string audioParameterKeyStr1 = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string audioParameterKeyStr2 = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string audioParameterKeyValueStr1 = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string audioParameterKeyValueStr2 = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    audioParameterValue.insert(audioParameterKeyValueStr1);
    audioParameterValue.insert(audioParameterKeyValueStr2);
    audioParameterKey.insert(std::make_pair(audioParameterKeyStr1, audioParameterValue));
    audioParameterKey.insert(std::make_pair(audioParameterKeyStr2, audioParameterValue));
    audioParameterKeys.insert(std::make_pair(audioParameterKeyStr1, audioParameterKey));
    audioParameterKeys.insert(std::make_pair(audioParameterKeyStr2, audioParameterKey));

    std::shared_ptr<AudioParamParser> audioParamParser = std::make_shared<AudioParamParser>();
    audioParamParser->LoadConfiguration(audioParameterKeys);
}

void AudioServerGetExtarAudioParametersTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string mainKey = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string value1 = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string value2 = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::vector<std::string> subkeys = {};
    subkeys.push_back(value1);
    subkeys.push_back(value2);

    data.WriteString(static_cast<std::string>(mainKey));
    data.WriteInt32(subkeys.size());
    for (std::string subKey : subkeys) {
        data.WriteString(static_cast<std::string>(subKey));
    }

    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::GET_EXTRA_AUDIO_PARAMETERS),
        data, reply, option);
}

void AudioServerSetExtraAudioParametersTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string mainKey = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::vector<std::pair<std::string, std::string>> kvpairs;
    for (uint32_t i = 0; i < COMMON_SIZE; i++) {
        std::string subKey = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH) + std::to_string(i);
        std::string subValue = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH) + std::to_string(i);
        kvpairs.push_back(std::make_pair(subKey, subValue));
    }

    data.WriteString(mainKey);
    data.WriteInt32(static_cast<int32_t>(kvpairs.size()));
    for (auto it = kvpairs.begin(); it != kvpairs.end(); it++) {
        data.WriteString(static_cast<std::string>(it->first));
        data.WriteString(static_cast<std::string>(it->second));
    }

    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::SET_EXTRA_AUDIO_PARAMETERS),
        data, reply, option);
}

void AudioServerUpdateRouteReqTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    DeviceType type = validDeviceTypes[provider.ConsumeIntegral<uint32_t>() % validDeviceTypes.size()];
    DeviceFlag flag = validDeviceFlags[provider.ConsumeIntegral<uint32_t>() % validDeviceFlags.size()];
    BluetoothOffloadState a2dpOffloadFlag = validBluetoothOffloadStates[provider.ConsumeIntegral<uint32_t>() %
        validBluetoothOffloadStates.size()];
    data.WriteInt32(type);
    data.WriteInt32(flag);
    data.WriteInt32(static_cast<int32_t>(a2dpOffloadFlag));

    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::UPDATE_ROUTE_REQ),
        data, reply, option);
}

void AudioServerUpdateActiveDevicesRouteTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    std::vector<std::pair<DeviceType, DeviceFlag>> activeDevices;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    for (uint32_t i = 0; i < COMMON_SIZE; i++) {
        DeviceType deviceType = validDeviceTypes[provider.ConsumeIntegral<uint32_t>() % validDeviceTypes.size()];
        DeviceFlag deviceFlag = validDeviceFlags[provider.ConsumeIntegral<uint32_t>() % validDeviceFlags.size()];
        activeDevices.push_back(std::make_pair(deviceType, deviceFlag));
    }
    data.WriteInt32(static_cast<int32_t>(activeDevices.size()));
    for (auto it = activeDevices.begin(); it != activeDevices.end(); it++) {
        data.WriteInt32(static_cast<int32_t>(it->first));
        data.WriteInt32(static_cast<int32_t>(it->second));
    }

    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::UPDATE_ROUTES_REQ),
        data, reply, option);
}

void AudioServerUpdateDualToneStateTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool enable = provider.ConsumeBool();
    int32_t sessionId = provider.ConsumeIntegral<int32_t>();

    data.WriteBool(enable);
    data.WriteInt32(sessionId);

    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::UPDATE_DUAL_TONE_REQ),
        data, reply, option);
}

void AudioServerGetTransactionIdTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    DeviceType deviceType = validDeviceTypes[provider.ConsumeIntegral<uint32_t>() % validDeviceTypes.size()];
    DeviceRole deviceRole = validDeviceRoles[provider.ConsumeIntegral<uint32_t>() % validDeviceRoles.size()];
    data.WriteInt32(deviceType);
    data.WriteInt32(deviceRole);
    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::GET_TRANSACTION_ID),
        data, reply, option);
}

void AudioGetAudioParameterTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string condition = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    AudioParamKey key = validAudioParamKeys[provider.ConsumeIntegral<uint32_t>() % validAudioParamKeys.size()];
    data.WriteString(networkId);
    data.WriteInt32(static_cast<int32_t>(key));
    data.WriteString(condition);

    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::GET_REMOTE_AUDIO_PARAMETER),
        data, reply, option);
}

void AudioSetAudioParameterTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string networkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string condition = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string value = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    AudioParamKey key = validAudioParamKeys[provider.ConsumeIntegral<uint32_t>() % validAudioParamKeys.size()];
    data.WriteString(networkId);
    data.WriteInt32(static_cast<uint32_t>(key));
    data.WriteString(condition);
    data.WriteString(value);

    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::SET_REMOTE_AUDIO_PARAMETER),
        data, reply, option);
}

void AudioCreateAudioProcessTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    AudioProcessConfig config;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    config.appInfo.appUid = provider.ConsumeIntegralInRange<int32_t>(0, APPID_LENGTH);
    config.appInfo.appPid = provider.ConsumeIntegralInRange<int32_t>(0, APPID_LENGTH);
    config.streamInfo.format = validFormats[provider.ConsumeIntegral<uint32_t>() % validFormats.size()];
    config.streamInfo.samplingRate = validRates[provider.ConsumeIntegral<uint32_t>() % validRates.size()];
    config.streamInfo.channels = validChannels[provider.ConsumeIntegral<uint32_t>() % validChannels.size()];
    config.streamInfo.channelLayout = validLayouts[provider.ConsumeIntegral<uint32_t>() % validLayouts.size()];
    config.audioMode = validModes[provider.ConsumeIntegral<uint32_t>() % validModes.size()];
    config.streamType = validStreamTypes[provider.ConsumeIntegral<uint32_t>() % validStreamTypes.size()];
    config.deviceType = validDeviceTypes[provider.ConsumeIntegral<uint32_t>() % validDeviceTypes.size()];

    config.Marshalling(data);

    sptr<AudioServer> audioServer = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    audioServer->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::CREATE_AUDIOPROCESS),
        data, reply, option);
}

void AudioLoadAudioEffectLibrariesTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    data.WriteInt32(COMMON_INT);
    data.WriteInt32(COMMON_INT);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    for (int32_t i = 0; i < COMMON_INT; i++) {
        std::string libName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
        std::string libPath = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
        data.WriteString(libName);
        data.WriteString(libPath);
    }

    for (int32_t i = 0; i < COMMON_INT; i++) {
        std::string effectName = "effectName" + std::to_string(i);
        std::string libName = "libName" + std::to_string(i);
        data.WriteString(effectName);
        data.WriteString(libName);
    }

    sptr<AudioServer> audioServer = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    audioServer->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::LOAD_AUDIO_EFFECT_LIBRARIES),
        data, reply, option);
}

void AudioCapturerInServerNormalProcessTest(std::shared_ptr<CapturerInServer> capturerInServer)
{
    capturerInServer->Init();
    capturerInServer->Start();
    capturerInServer->ConfigServerBuffer();
    if (capturerInServer->isInited_ == true) {
        capturerInServer->InitBufferStatus();
        capturerInServer->UpdateReadIndex();
    }
    uint32_t sessionId;
    capturerInServer->GetSessionId(sessionId);
    capturerInServer->DrainAudioBuffer();
    capturerInServer->Pause();
    capturerInServer->Flush();
    capturerInServer->Stop();
    capturerInServer->Release();
}

void AudioCapturerInServerOnStatusUpdateAndResolveBufferFuzzTest()
{
    AudioProcessConfig config;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    config.appInfo.appUid = provider.ConsumeIntegral<uint32_t>();
    config.appInfo.appPid = provider.ConsumeIntegral<uint32_t>();
    config.streamInfo.format = validFormats[provider.ConsumeIntegral<uint32_t>() % validFormats.size()];
    config.streamInfo.samplingRate = validRates[provider.ConsumeIntegral<uint32_t>() % validRates.size()];
    config.streamInfo.channels = validChannels[provider.ConsumeIntegral<uint32_t>() % validChannels.size()];
    config.streamInfo.channelLayout = validLayouts[provider.ConsumeIntegral<uint32_t>() % validLayouts.size()];
    config.audioMode = validModes[provider.ConsumeIntegral<uint32_t>() % validModes.size()];
    config.streamType = validStreamTypes[provider.ConsumeIntegral<uint32_t>() % validStreamTypes.size()];
    config.deviceType = validDeviceTypes[provider.ConsumeIntegral<uint32_t>() % validDeviceTypes.size()];
    std::weak_ptr<IStreamListener> innerListener;
    auto capturerInServer = std::make_shared<CapturerInServer>(config, innerListener);
    if (!capturerInServer) {
        return;
    }
    uint32_t operationCode = provider.ConsumeIntegral<uint32_t>();
    operationCode = (operationCode % IOPERTAION_LENGTH) + 1;
    IOperation operation = static_cast<IOperation>(operationCode);
    capturerInServer->OnStatusUpdate(operation);
    std::shared_ptr<OHAudioBuffer> buffer = nullptr;
    capturerInServer->ResolveBuffer(buffer);
    AudioCapturerInServerNormalProcessTest(capturerInServer);
}

void AudioCapturerInServerGetSessionIdFuzzTest()
{
    AudioProcessConfig config;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    config.appInfo.appUid = provider.ConsumeIntegral<uint32_t>();
    config.appInfo.appPid = provider.ConsumeIntegral<uint32_t>();
    config.streamInfo.format = validFormats[provider.ConsumeIntegral<uint32_t>() % validFormats.size()];
    config.streamInfo.samplingRate = validRates[provider.ConsumeIntegral<uint32_t>() % validRates.size()];
    config.streamInfo.channels = validChannels[provider.ConsumeIntegral<uint32_t>() % validChannels.size()];
    config.streamInfo.channelLayout = validLayouts[provider.ConsumeIntegral<uint32_t>() % validLayouts.size()];
    config.audioMode = validModes[provider.ConsumeIntegral<uint32_t>() % validModes.size()];
    config.streamType = validStreamTypes[provider.ConsumeIntegral<uint32_t>() % validStreamTypes.size()];
    config.deviceType = validDeviceTypes[provider.ConsumeIntegral<uint32_t>() % validDeviceTypes.size()];
    std::weak_ptr<IStreamListener> innerListener;
    auto capturerInServer = std::make_shared<CapturerInServer>(config, innerListener);
    if (!capturerInServer) {
        return;
    }
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    capturerInServer->GetSessionId(sessionId);
    AudioCapturerInServerNormalProcessTest(capturerInServer);
}

void AudioCapturerInServerRendererControlFlowTest(std::shared_ptr<RendererInServer> renderer)
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t operationCode = provider.ConsumeIntegral<uint32_t>();
    operationCode = (operationCode % IOPERTAION_LENGTH) - 1;
    IOperation operation = static_cast<IOperation>(operationCode);
    renderer->OnStatusUpdate(operation);
    renderer->HandleOperationFlushed();
    std::shared_ptr<OHAudioBuffer> buffer = nullptr;
    renderer->ResolveBuffer(buffer);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    renderer->GetSessionId(sessionId);
    uint64_t framePos = COMMON_UINT64_NUM;
    uint64_t timeStamp = COMMON_UINT64_NUM;
    uint64_t latency = COMMON_UINT64_NUM;
    int32_t base = provider.ConsumeIntegral<int32_t>();
    renderer->GetAudioTime(framePos, timeStamp);
    renderer->GetAudioPosition(framePos, timeStamp, latency, base);
    renderer->GetLatency(latency);
    int32_t rate = provider.ConsumeIntegral<int32_t>();
    renderer->SetRate(rate);
    float volume = provider.ConsumeFloatingPoint<float>();
    renderer->SetLowPowerVolume(volume);
    renderer->GetLowPowerVolume(volume);
    int32_t effectMode = provider.ConsumeIntegral<int32_t>();
    renderer->SetAudioEffectMode(effectMode);
    renderer->GetAudioEffectMode(effectMode);
    int32_t privacyType = provider.ConsumeIntegral<int32_t>();
    renderer->SetPrivacyType(privacyType);
    renderer->GetPrivacyType(privacyType);
    int32_t state = provider.ConsumeIntegral<int32_t>();
    bool isAppBack = provider.ConsumeBool();
    renderer->SetOffloadMode(state, isAppBack);
    renderer->UnsetOffloadMode();
}

void AudioCapturerInServerRendererFullControlTest(std::shared_ptr<RendererInServer> renderer)
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    bool isAppBack = provider.ConsumeIntegral<bool>();
    bool headTrackingEnabled = provider.ConsumeIntegral<bool>();
    RestoreInfo restoreInfo;
    restoreInfo.restoreReason = static_cast<RestoreReason>(provider.ConsumeIntegral<int32_t>());
    restoreInfo.targetStreamFlag = provider.ConsumeIntegral<int32_t>();
    renderer->UpdateSpatializationState(isAppBack, headTrackingEnabled);
    renderer->CheckAndWriterRenderStreamStandbySysEvent(provider.ConsumeBool());
    uint64_t timeStamp = COMMON_UINT64_NUM;
    renderer->GetOffloadApproximatelyCacheTime(timeStamp, timeStamp, timeStamp, timeStamp);
    BufferDesc desc;
    desc.buffer = nullptr;
    desc.bufLength = 0;
    desc.dataLength =0;
    renderer->VolumeHandle(desc);
    renderer->WriteData();
    renderer->WriteEmptyData();
    renderer->DrainAudioBuffer();
    renderer->EnableInnerCap(1);
    renderer->DisableInnerCap(1);
    renderer->InitDupStream(1);
    renderer->EnableDualTone("Speaker");
    renderer->DisableDualTone();
    renderer->InitDualToneStream("Speaker");
    renderer->GetStreamManagerType();
    renderer->SetSilentModeAndMixWithOthers(isAppBack);
    renderer->SetClientVolume();
    uint32_t operationCode = provider.ConsumeIntegral<uint32_t>();
    operationCode = (operationCode % IOPERTAION_LENGTH) - 1;
    IOperation operation = static_cast<IOperation>(operationCode);
    renderer->OnDataLinkConnectionUpdate(operation);
    std::string dumpString = "";
    renderer->managerType_ = DIRECT_PLAYBACK;
    renderer->Dump(dumpString);
    bool muteFlag = false;
    renderer->SetNonInterruptMute(muteFlag);
    renderer->RestoreSession(restoreInfo);
    renderer->Pause();
    renderer->Flush();
    renderer->Drain(headTrackingEnabled);
    renderer->Stop();
    renderer->Release();
}

void AudioRendererInServerTest()
{
    AudioProcessConfig config;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    config.appInfo.appUid = provider.ConsumeIntegral<uint32_t>();
    config.appInfo.appPid = provider.ConsumeIntegral<uint32_t>();
    config.streamInfo.format = validFormats[provider.ConsumeIntegral<uint32_t>() % validFormats.size()];
    config.streamInfo.samplingRate = validRates[provider.ConsumeIntegral<uint32_t>() % validRates.size()];
    config.streamInfo.channels = validChannels[provider.ConsumeIntegral<uint32_t>() % validChannels.size()];
    config.streamInfo.channelLayout = validLayouts[provider.ConsumeIntegral<uint32_t>() % validLayouts.size()];
    config.audioMode = validModes[provider.ConsumeIntegral<uint32_t>() % validModes.size()];
    config.streamType = validStreamTypes[provider.ConsumeIntegral<uint32_t>() % validStreamTypes.size()];
    config.deviceType = validDeviceTypes[provider.ConsumeIntegral<uint32_t>() % validDeviceTypes.size()];
    int32_t ret = 0;
    sptr<IpcStreamInServer> ipcStreamInServer = IpcStreamInServer::Create(config, ret);
    if (ipcStreamInServer == nullptr) {
        return;
    }
    std::shared_ptr<RendererInServer> renderer = ipcStreamInServer->GetRenderer();
    renderer->Init();
    renderer->Start();
    renderer->ConfigServerBuffer();
    renderer->InitBufferStatus();
    renderer->UpdateWriteIndex();
    uint32_t statusInt = provider.ConsumeIntegral<uint32_t>();
    statusInt = (statusInt % ENUM_LENGTH) -ENUM_LENGTH_2;
    IStatus status = static_cast<IStatus>(statusInt);
    uint32_t typeInt = provider.ConsumeIntegral<uint32_t>();
    typeInt = typeInt % ENUM_LENGTH_1;
    ManagerType type = static_cast<ManagerType>(typeInt);
    renderer->managerType_ = type;
    renderer->status_ = status;
    std::string dumpString = "";
    renderer->Dump(dumpString);
    renderer->SetStreamVolumeInfoForEnhanceChain();
    std::unordered_map<std::string, std::string> payload;
    renderer->ReportDataToResSched(payload, RES_TYPE_AUDIO_RENDERER_STANDBY);
    AudioCapturerInServerRendererControlFlowTest(renderer);
    AudioCapturerInServerRendererFullControlTest(renderer);
}

void AudioMicroPhoneFuzzTest()
{
    sptr<MicrophoneDescriptor> micDesc = new (std::nothrow) MicrophoneDescriptor();
    MicrophoneDescriptor micDescs;
    Vector3D vector3d;
    vector3d.x = 0.0f;
    vector3d.y = 0.0f;
    vector3d.z = 0.0f;
    micDesc->SetMicPositionInfo(vector3d);
    micDesc->SetMicOrientationInfo(vector3d);
}

void AudioServerSetAsrAecModeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t asrAecMode = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    if (audioServerPtr == nullptr) {
        return;
    }
    audioServerPtr->SetAsrAecMode(asrAecMode);
}

void AudioServerGetAsrAecModeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t asrAecMode = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->GetAsrAecMode(asrAecMode);
}

void AudioServerGetAsrNoiseSuppressionModeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t asrNoiseSuppressionMode = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->GetAsrNoiseSuppressionMode(asrNoiseSuppressionMode);
}

void AudioServerSetAsrWhisperDetectionModeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t asrNoiseSuppressionMode = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->SetAsrWhisperDetectionMode(asrNoiseSuppressionMode);
}

void AudioServerGetAsrWhisperDetectionModeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t asrNoiseSuppressionMode = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->GetAsrWhisperDetectionMode(asrNoiseSuppressionMode);
}

void AudioServerSetAsrVoiceSuppressionControlModeFuzzTest()
{
    vector<AudioParamKey> audioParamKey {
        NONE,
        VOLUME,
        INTERRUPT,
        PARAM_KEY_STATE,
        A2DP_SUSPEND_STATE,
        BT_HEADSET_NREC,
        BT_WBS,
        A2DP_OFFLOAD_STATE,
        GET_DP_DEVICE_INFO,
        GET_PENCIL_INFO,
        GET_UWB_INFO,
        USB_DEVICE,
        PERF_INFO,
        MMI,
        PARAM_KEY_LOWPOWER,
    };
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t keyId = provider.ConsumeIntegral<uint32_t>() % audioParamKey.size();
    AudioParamKey paramKey = static_cast<AudioParamKey>(audioParamKey[keyId]);
    AsrVoiceControlMode asrVoiceControlMode = AsrVoiceControlMode::AUDIO_SUPPRESSION_OPPOSITE;
    bool on = provider.ConsumeBool();
    int32_t modifyVolume = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->SetAsrVoiceSuppressionControlMode(paramKey, asrVoiceControlMode, on, modifyVolume);
}

void AudioServerSetAsrVoiceControlModeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t asrVoiceControlMode = provider.ConsumeIntegral<int32_t>();
    bool on = provider.ConsumeBool();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->SetAsrVoiceControlMode(asrVoiceControlMode, on);
}

void AudioServerSetAsrVoiceMuteModeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t asrVoiceControlMode = provider.ConsumeIntegral<int32_t>();
    bool on = provider.ConsumeBool();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->SetAsrVoiceMuteMode(asrVoiceControlMode, on);
}

void AudioServerIsWhisperingFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t whisperRes = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->IsWhispering(whisperRes);
}

void AudioServerHpaeDumpServerDataDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->ServerDataDump(dumpString);
}

void AudioServerHpaeDumpGetDeviceSinkInfoFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->GetDeviceSinkInfo(dumpString, deviceName);
}

void AudioServerHpaeDumpPlaybackSinkDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->PlaybackSinkDump(dumpString);
}

void AudioServerHpaeDumpOnDumpSinkInfoCbFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpStr = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    int32_t result = provider.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->OnDumpSinkInfoCb(dumpStr, result);
}

void AudioServerHpaeDumpGetDeviceSourceInfoFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->GetDeviceSourceInfo(dumpString, deviceName);
}

void AudioServerHpaeDumpRecordSourceDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->RecordSourceDump(dumpString);
}

void AudioServerHpaeDumpOnDumpSourceInfoCbFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpStr = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    int32_t result = provider.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->OnDumpSourceInfoCb(dumpStr, result);
}

void AudioServerHpaeDumpHelpInfoDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->HelpInfoDump(dumpString);
}

void AudioServerHpaeDumpHDFModulesDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->HDFModulesDump(dumpString);
}

void AudioServerHpaeDumpOnDumpAllAvailableDeviceCbFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t result = provider.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->OnDumpAllAvailableDeviceCb(result);
}

void AudioServerHpaeDumpPolicyHandlerDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->PolicyHandlerDump(dumpString);
}

void AudioServerHpaeDumpAudioCacheMemoryDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->AudioCacheMemoryDump(dumpString);
}

void AudioServerHpaeDumpAudioPerformMonitorDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->AudioPerformMonitorDump(dumpString);
}

void AudioServerHpaeDumpHdiAdapterDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->HdiAdapterDump(dumpString);
}

void AudioServerHpaeDumpPlaybackSinkInputDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->PlaybackSinkInputDump(dumpString);
}

void AudioServerHpaeDumpRecordSourceOutputDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string dumpString = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->RecordSourceOutputDump(dumpString);
}

void AudioServerHpaeDumpOnDumpSinkInputsInfoCbFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::vector<HpaeInputOutputInfo> sinkInputs;
    sinkInputs.push_back({0, "", 0, 0, 0, false, PRIVACY_TYPE_PUBLIC, "", HPAE::HPAE_SESSION_NEW, 0});
    int32_t result = provider.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->OnDumpSinkInputsInfoCb(sinkInputs, result);
}

void AudioServerHpaeDumpSourceOutputsInfoCbFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::vector<HpaeInputOutputInfo> sourceOutputs;
    sourceOutputs.push_back({0, "", 0, 0, 0, false, PRIVACY_TYPE_PUBLIC, "", HPAE::HPAE_SESSION_NEW, 0});
    int32_t result = provider.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioServerHpaeDump> audioServerHpaeDumpPtr = std::make_shared<AudioServerHpaeDump>();
    audioServerHpaeDumpPtr->OnDumpSourceOutputsInfoCb(sourceOutputs, result);
}
void AudioServerRemoveThreadFromGroupFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t pid = provider.ConsumeIntegral<int32_t>();
    int32_t workgroupId = provider.ConsumeIntegral<int32_t>();
    int32_t tokenId = provider.ConsumeIntegral<int32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->RemoveThreadFromGroup(pid, workgroupId, tokenId);
}

void AudioServerGetVolumeBySessionIdFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    float volume = provider.ConsumeFloatingPoint<float>();
    AudioRendererDataTransferStateChangeInfo info;
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    CHECK_AND_RETURN(audioServerPtr != nullptr);
    audioServerPtr->GetVolumeBySessionId(sessionId, volume);
}

void AudioServerImproveAudioWorkgroupPrioFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t pid = provider.ConsumeIntegral<int32_t>();
    int32_t value1 = provider.ConsumeIntegral<int32_t>();
    unordered_map<int32_t, bool> threads = {{value1, true}};
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->ImproveAudioWorkgroupPrio(pid, threads);
}

void AudioServerRestoreAudioWorkgroupPrioFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t pid = provider.ConsumeIntegral<int32_t>();
    int32_t value1 = provider.ConsumeIntegral<int32_t>();
    int32_t value2 = provider.ConsumeIntegral<int32_t>();
    unordered_map<int32_t, int32_t> threads = {{value1, value2}};
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    audioServerPtr->RestoreAudioWorkgroupPrio(pid, threads);
}

void AudioServerGetPrivacyTypeAudioServerFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    sptr<AudioServer> audioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    CHECK_AND_RETURN(audioServerPtr != nullptr);
    int32_t privacyType;
    int32_t ret;
    audioServerPtr->GetPrivacyTypeAudioServer(sessionId, privacyType, ret);
}

TestFuncs g_testFuncs[] = {
    AudioCapturerInServerOnStatusUpdateAndResolveBufferFuzzTest,
    AudioCapturerInServerGetSessionIdFuzzTest,
    AudioRendererInServerTest,
    AudioMicroPhoneFuzzTest,
    AudioServerSetSpatializationSceneTypeTest,
    AudioServerUpdateSpatialDeviceTypeTest,
    AudioServerLoadConfigurationTest,
    AudioServerGetExtarAudioParametersTest,
    AudioServerSetExtraAudioParametersTest,
    AudioServerUpdateRouteReqTest,
    AudioServerUpdateActiveDevicesRouteTest,
    AudioServerUpdateDualToneStateTest,
    AudioServerGetTransactionIdTest,
    AudioSetAudioParameterTest,
    AudioGetAudioParameterTest,
    AudioCreateAudioProcessTest,
    AudioLoadAudioEffectLibrariesTest,
    AudioServerSetAsrAecModeFuzzTest,
    AudioServerGetAsrAecModeFuzzTest,
    AudioServerGetAsrNoiseSuppressionModeFuzzTest,
    AudioServerSetAsrWhisperDetectionModeFuzzTest,
    AudioServerGetAsrWhisperDetectionModeFuzzTest,
    AudioServerSetAsrVoiceSuppressionControlModeFuzzTest,
    AudioServerSetAsrVoiceControlModeFuzzTest,
    AudioServerSetAsrVoiceMuteModeFuzzTest,
    AudioServerIsWhisperingFuzzTest,
    AudioServerHpaeDumpServerDataDumpFuzzTest,
    AudioServerHpaeDumpGetDeviceSinkInfoFuzzTest,
    AudioServerHpaeDumpPlaybackSinkDumpFuzzTest,
    AudioServerHpaeDumpOnDumpSinkInfoCbFuzzTest,
    AudioServerHpaeDumpGetDeviceSourceInfoFuzzTest,
    AudioServerHpaeDumpRecordSourceDumpFuzzTest,
    AudioServerHpaeDumpOnDumpSourceInfoCbFuzzTest,
    AudioServerHpaeDumpHelpInfoDumpFuzzTest,
    AudioServerHpaeDumpHDFModulesDumpFuzzTest,
    AudioServerHpaeDumpOnDumpAllAvailableDeviceCbFuzzTest,
    AudioServerHpaeDumpPolicyHandlerDumpFuzzTest,
    AudioServerHpaeDumpAudioCacheMemoryDumpFuzzTest,
    AudioServerHpaeDumpAudioPerformMonitorDumpFuzzTest,
    AudioServerHpaeDumpHdiAdapterDumpFuzzTest,
    AudioServerHpaeDumpPlaybackSinkInputDumpFuzzTest,
    AudioServerHpaeDumpRecordSourceOutputDumpFuzzTest,
    AudioServerHpaeDumpOnDumpSinkInputsInfoCbFuzzTest,
    AudioServerHpaeDumpSourceOutputsInfoCbFuzzTest,
    AudioServerRemoveThreadFromGroupFuzzTest,
    AudioServerGetVolumeBySessionIdFuzzTest,
    AudioServerImproveAudioWorkgroupPrioFuzzTest,
    AudioServerRestoreAudioWorkgroupPrioFuzzTest,
    AudioServerGetPrivacyTypeAudioServerFuzzTest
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
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
