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
#include "audio_iohandle_map.h"
#include "audio_module_info.h"
#include "audio_pipe_info.h"
#include "async_action_handler.h"
#include <fuzzer/FuzzedDataProvider.h>
namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
static const uint8_t* RAW_DATA = nullptr;
static int32_t NUM_2 = 2;
static size_t g_dataSize = 0;
static size_t g_pos;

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

std::string GetStringFromData(FuzzedDataProvider& fdp, size_t maxLen = 50)
{
    return fdp.ConsumeRandomLengthString(maxLen);
}

void GetCopyFuzzTest(FuzzedDataProvider& fdp)
{
    auto copy = AudioIOHandleMap::GetInstance().GetCopy();
}

void GetModuleIdByKeyFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioIOHandle moduleId = 0;
    AudioIOHandleMap::GetInstance().GetModuleIdByKey(moduleName, moduleId);
}

void AddIOHandleInfoFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioIOHandle moduleId = GetData<AudioIOHandle>();
    AudioIOHandleMap::GetInstance().AddIOHandleInfo(moduleName, moduleId);
}

void DelIOHandleInfoFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioIOHandleMap::GetInstance().AddIOHandleInfo(moduleName, 1);
    AudioIOHandleMap::GetInstance().DelIOHandleInfo(moduleName);
}

void CheckIOHandleExistFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioIOHandleMap::GetInstance().AddIOHandleInfo(moduleName, 1);
    AudioIOHandleMap::GetInstance().CheckIOHandleExist(moduleName);
    AudioIOHandleMap::GetInstance().DelIOHandleInfo(moduleName);
}

void GetSinkIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<DeviceType> deviceTypes = {
        DeviceType::DEVICE_TYPE_WIRED_HEADSET,
        DeviceType::DEVICE_TYPE_WIRED_HEADPHONES,
        DeviceType::DEVICE_TYPE_USB_HEADSET,
        DeviceType::DEVICE_TYPE_EARPIECE,
        DeviceType::DEVICE_TYPE_SPEAKER,
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO,
        DeviceType::DEVICE_TYPE_HDMI,
        DeviceType::DEVICE_TYPE_USB_ARM_HEADSET,
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP,
        DeviceType::DEVICE_TYPE_FILE_SINK,
        DeviceType::DEVICE_TYPE_DP,
    };
    uint32_t index = GetData<uint32_t>() % deviceTypes.size();
    DeviceType deviceType = deviceTypes[index];
    AudioIOHandle handle = AudioIOHandleMap::GetInstance().GetSinkIOHandle(deviceType);
}

void GetSourceIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<DeviceType> deviceTypes = {
        DeviceType::DEVICE_TYPE_USB_ARM_HEADSET,
        DeviceType::DEVICE_TYPE_MIC,
        DeviceType::DEVICE_TYPE_FILE_SOURCE,
        DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP_IN,
        DeviceType::DEVICE_TYPE_ACCESSORY,
    };
    uint32_t index = GetData<uint32_t>() % deviceTypes.size();
    DeviceType deviceType = deviceTypes[index];
    AudioIOHandle handle = AudioIOHandleMap::GetInstance().GetSourceIOHandle(deviceType);
}

void SetMoveFinishFuzzTest(FuzzedDataProvider& fdp)
{
    bool flag = GetData<uint32_t>() % NUM_2;
    AudioIOHandleMap::GetInstance().SetMoveFinish(flag);
}

void NotifyUnmutePortFuzzTest(FuzzedDataProvider& fdp)
{
    AudioIOHandleMap::GetInstance().NotifyUnmutePort();
}

void MuteSinkPortFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<std::string> portNames = {
        "primary",
        "a2dp",
        "usb",
        "dp",
        "offload",
        "direct",
        "mmap",
        "direct_voip",
        "mmap_voip",
        "mch_primary",
    };
    uint32_t index = GetData<uint32_t>() % portNames.size();
    std::string portName = portNames[index];
    int32_t duration = GetData<int32_t>();
    bool isSync = GetData<uint32_t>() % NUM_2;
    bool isSleepEnabled = GetData<uint32_t>() % NUM_2;
    AudioIOHandleMap::GetInstance().MuteSinkPort(portName, duration, isSync, isSleepEnabled);
}

void MuteDefaultSinkPortFuzzTest(FuzzedDataProvider& fdp)
{
    std::string networkID = GetStringFromData(fdp);
    std::string sinkName = GetStringFromData(fdp);
    AudioIOHandleMap::GetInstance().MuteDefaultSinkPort(networkID, sinkName);
}

void DoUnmutePortFuzzTest(FuzzedDataProvider& fdp)
{
    std::string portName = GetStringFromData(fdp);
    int32_t muteDuration = GetData<int32_t>();
    AudioIOHandleMap::GetInstance().DoUnmutePort(muteDuration, portName);
}

void UnmutePortAfterMuteDurationFuzzTest(FuzzedDataProvider& fdp)
{
    std::string portName = GetStringFromData(fdp);
    int32_t muteDuration = GetData<int32_t>();
    AudioIOHandleMap::GetInstance().UnmutePortAfterMuteDuration(muteDuration, portName);
}

void DeInitFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioIOHandleMap::GetInstance().AddIOHandleInfo(moduleName, 1);
    AudioIOHandleMap::GetInstance().DeInit();
}

AudioModuleInfo CreateAudioModuleInfo(FuzzedDataProvider& fdp)
{
    AudioModuleInfo moduleInfo;
    moduleInfo.className = GetStringFromData(fdp);
    moduleInfo.name = GetStringFromData(fdp);
    moduleInfo.adapterName = GetStringFromData(fdp);
    moduleInfo.id = GetStringFromData(fdp);
    moduleInfo.lib = GetStringFromData(fdp);
    moduleInfo.role = fdp.PickValueInArray({ "sink", "source" });
    moduleInfo.rate = std::to_string(fdp.ConsumeIntegralInRange<uint32_t>(8000, 192000));
    moduleInfo.format = "S16LE";
    moduleInfo.channels = fdp.PickValueInArray({ "mono", "stereo" });
    moduleInfo.channelLayout = "CH_LAYOUT_STEREO";
    moduleInfo.networkId = "LocalDevice";
    moduleInfo.deviceType = std::to_string(fdp.ConsumeIntegralInRange<int32_t>(0, 20));
    moduleInfo.sourceType = std::to_string(fdp.ConsumeIntegralInRange<int32_t>(1, 10));
    return moduleInfo;
}

void SetAsyncActionHandlerFuzzTest(FuzzedDataProvider& fdp)
{
    auto handler = std::make_shared<AsyncActionHandler>("test_handler");
    AudioIOHandleMap::GetInstance().SetAsyncActionHandler(handler);
}

void OpenPortAndInsertIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioModuleInfo moduleInfo = CreateAudioModuleInfo(fdp);
    AudioIOHandleMap::GetInstance().OpenPortAndInsertIOHandle(moduleName, moduleInfo);
    AudioIOHandleMap::GetInstance().DeInit();
}

void ClosePortAndEraseIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioIOHandle moduleId = 1;
    AudioIOHandleMap::GetInstance().AddIOHandleInfo(moduleName, moduleId);
    AudioIOHandleMap::GetInstance().ClosePortAndEraseIOHandle(moduleName);
}

void ReloadPortAndUpdateIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    std::string moduleName = GetStringFromData(fdp);
    AudioModuleInfo moduleInfo = CreateAudioModuleInfo(fdp);
    
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->id_ = 1;
    pipeInfo->name_ = moduleName;
    pipeInfo->moduleInfo_.name = moduleName;
    pipeInfo->pipeRole_ = PIPE_ROLE_OUTPUT;
    
    bool softLinkFlag = GetData<uint32_t>() % NUM_2;
    AudioIOHandleMap::GetInstance().AddIOHandleInfo(moduleName, 1);
    AudioIOHandleMap::GetInstance().ReloadPortAndUpdateIOHandle(pipeInfo, moduleInfo, softLinkFlag);
    AudioIOHandleMap::GetInstance().DeInit();
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
        GetCopyFuzzTest,
        GetModuleIdByKeyFuzzTest,
        AddIOHandleInfoFuzzTest,
        DelIOHandleInfoFuzzTest,
        CheckIOHandleExistFuzzTest,
        GetSinkIOHandleFuzzTest,
        GetSourceIOHandleFuzzTest,
        SetMoveFinishFuzzTest,
        NotifyUnmutePortFuzzTest,
        MuteSinkPortFuzzTest,
        MuteDefaultSinkPortFuzzTest,
        DoUnmutePortFuzzTest,
        UnmutePortAfterMuteDurationFuzzTest,
        DeInitFuzzTest,
        SetAsyncActionHandlerFuzzTest,
        OpenPortAndInsertIOHandleFuzzTest,
        ClosePortAndEraseIOHandleFuzzTest,
        ReloadPortAndUpdateIOHandleFuzzTest,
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

/* Fuzzer entry point */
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
