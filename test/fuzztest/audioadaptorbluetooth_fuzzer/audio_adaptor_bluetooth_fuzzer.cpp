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
#include "audio_info.h"
#include "audio_policy_server.h"
#include "audio_policy_service.h"
#ifdef BLUETOOTH_PART_ENABLE
#include "audio_bluetooth_manager.h"
#endif
#include "common/hdi_adapter_info.h"
#include "manager/hdi_adapter_manager.h"
#include "sink/i_audio_render_sink.h"
#include "audio_device_info.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
const char *SINK_ADAPTER_NAME = "primary";
const uint64_t COMMON_UINT64_NUM = 2;
const uint32_t CHANNEL = 2;
const uint32_t SAMPLE_RATE = 48000;
static const uint8_t *RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
static uint32_t g_renderId = HDI_INVALID_ID;
const size_t THRESHOLD = 10;
const int MAX_LENGTH = 10;

void GetRenderId()
{
    g_renderId = HdiAdapterManager::GetInstance().GetId(HDI_ID_BASE_RENDER, HDI_ID_TYPE_BLUETOOTH, HDI_ID_INFO_MMAP,
        true);
}

void ReleaseRenderId()
{
    HdiAdapterManager::GetInstance().ReleaseId(g_renderId);
}

std::shared_ptr<IAudioRenderSink> GetAdaptorBlueToothSink()
{
    return HdiAdapterManager::GetInstance().GetRenderSink(g_renderId, true);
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

void IsInitedFuzzTest()
{
    GetAdaptorBlueToothSink()->IsInited();
}

void SetAudioSceneFuzzTest(FuzzedDataProvider &fdp)
{
    AudioScene audioScene = static_cast<AudioScene>(fdp.ConsumeIntegral<uint32_t>());
    GetAdaptorBlueToothSink()->SetAudioScene(audioScene);
}

void SetOutputRoutesFuzzTest(FuzzedDataProvider &fdp)
{
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<uint32_t>());
    std::vector<DeviceType> outputDevices = {deviceType};
    GetAdaptorBlueToothSink()->UpdateActiveDevice(outputDevices);
}

void SetAudioParameterFuzzTest(FuzzedDataProvider &fdp)
{
    AudioParamKey key = static_cast<AudioParamKey>(fdp.ConsumeIntegral<uint32_t>());
    std::string condition = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    std::string value = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    GetAdaptorBlueToothSink()->SetAudioParameter(key, condition, value);
}

void GetAudioParameterFuzzTest(FuzzedDataProvider &fdp)
{
    AudioParamKey key = static_cast<AudioParamKey>(fdp.ConsumeIntegral<uint32_t>());
    std::string condition = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    GetAdaptorBlueToothSink()->GetAudioParameter(key, condition);
}

void RegisterParameterCallbackFuzzTest()
{
    IAudioSinkCallback *callback_ = nullptr;
    GetAdaptorBlueToothSink()->RegistCallback(HDI_CB_RENDER_STATE, callback_);
}

void InitFuzzTest(FuzzedDataProvider &fdp)
{
    IAudioSinkAttr attr = {};
    attr.adapterName = SINK_ADAPTER_NAME;
    attr.sampleRate = SAMPLE_RATE;
    attr.channel = CHANNEL;
    attr.format = SAMPLE_S16LE;
    attr.sampleRate = fdp.ConsumeIntegral<uint32_t>();
    attr.channel = fdp.ConsumeIntegral<uint32_t>();
    attr.format = static_cast<AudioSampleFormat>(fdp.ConsumeIntegral<uint32_t>());
    attr.channelLayout = COMMON_UINT64_NUM;
    attr.deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<uint32_t>());
    attr.volume = fdp.ConsumeFloatingPoint<float>();
    attr.openMicSpeaker = fdp.ConsumeIntegral<uint32_t>();

    GetAdaptorBlueToothSink()->Init(attr);
}

void RenderFrameFuzzTest(FuzzedDataProvider &fdp)
{
    char data = fdp.ConsumeRandomLengthString()[0];
    uint64_t len = fdp.ConsumeIntegral<uint64_t>();
    uint64_t writeLen = fdp.ConsumeIntegral<uint64_t>();
    GetAdaptorBlueToothSink()->RenderFrame(data, len, writeLen);
}

void StartFuzzTest()
{
    GetAdaptorBlueToothSink()->Start();
}

void SetVolumeFuzzTest(FuzzedDataProvider &fdp)
{
    float left = fdp.ConsumeFloatingPoint<float>();
    float right = fdp.ConsumeFloatingPoint<float>();

    GetAdaptorBlueToothSink()->SetVolume(left, right);
}

void GetVolumeFuzzTest(FuzzedDataProvider &fdp)
{
    float left;
    float right;
    if (g_dataSize >= sizeof(left)) {
        left = fdp.ConsumeFloatingPoint<float>();
    } else {
        return;
    }
    if (g_dataSize >= sizeof(right)) {
        right = fdp.ConsumeFloatingPoint<float>();
    } else {
        return;
    }
    GetAdaptorBlueToothSink()->GetVolume(left, right);
}

void GetTransactionIdFuzzTest(FuzzedDataProvider &fdp)
{
    uint64_t transactionId = fdp.ConsumeIntegral<uint64_t>();
    GetAdaptorBlueToothSink()->GetTransactionId(transactionId);
}

void StopFuzzTest()
{
    GetAdaptorBlueToothSink()->Stop();
}

void PauseFuzzTest()
{
    GetAdaptorBlueToothSink()->Pause();
}

void ResumeFuzzTest()
{
    GetAdaptorBlueToothSink()->Resume();
}

void ResetFuzzTest()
{
    GetAdaptorBlueToothSink()->Reset();
}

void FlushFuzzTest()
{
    GetAdaptorBlueToothSink()->Flush();
}

void SuspendRenderSinkFuzzTest()
{
    GetAdaptorBlueToothSink()->SuspendRenderSink();
}

void RestoreRenderSinkFuzzTest()
{
    GetAdaptorBlueToothSink()->RestoreRenderSink();
}

void GetPresentationPositionFuzzTest(FuzzedDataProvider &fdp)
{
    uint64_t frames = fdp.ConsumeIntegral<uint64_t>();
    int64_t timeSec = fdp.ConsumeIntegral<uint64_t>();
    int64_t timeNanoSec = fdp.ConsumeIntegral<uint64_t>();
    GetAdaptorBlueToothSink()->GetPresentationPosition(frames, timeSec, timeNanoSec);
}

void ResetOutputRouteForDisconnectFuzzTest(FuzzedDataProvider &fdp)
{
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<uint32_t>());
    GetAdaptorBlueToothSink()->ResetActiveDeviceForDisconnect(deviceType);
}

void SetPaPowerFuzzTest(FuzzedDataProvider &fdp)
{
    int32_t flag = fdp.ConsumeIntegral<int32_t>();
    GetAdaptorBlueToothSink()->SetPaPower(flag);
}

void ReleaseRenderIdFuzzTest()
{
    g_renderId = HdiAdapterManager::GetInstance().GetId(HDI_ID_BASE_RENDER, HDI_ID_TYPE_BLUETOOTH, HDI_ID_INFO_MMAP,
        true);
}

void NoParamFuzzTest()
{
    StopFuzzTest();
    PauseFuzzTest();
    ResumeFuzzTest();
    ResetFuzzTest();
    FlushFuzzTest();
    SuspendRenderSinkFuzzTest();
    RestoreRenderSinkFuzzTest();
    StartFuzzTest();
    IsInitedFuzzTest();
    RegisterParameterCallbackFuzzTest();
}

typedef void (*TestFuncs[12])(FuzzedDataProvider &fdp);

TestFuncs g_testFuncs = {
    InitFuzzTest,
    RenderFrameFuzzTest,
    SetAudioSceneFuzzTest,
    SetOutputRoutesFuzzTest,
    SetAudioParameterFuzzTest,
    GetAudioParameterFuzzTest,
    SetVolumeFuzzTest,
    GetVolumeFuzzTest,
    GetTransactionIdFuzzTest,
    GetPresentationPositionFuzzTest,
    ResetOutputRouteForDisconnectFuzzTest,
    SetPaPowerFuzzTest,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }

    FuzzedDataProvider fdp(rawData, size);
    GetRenderId();

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    uint32_t len = GetArrLength(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    // release data
    ReleaseRenderId();
    return true;
}
} // namespace AudioStandard
} // namesapce OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::NoParamFuzzTest();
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
