/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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
#include "audio_manager_base.h"
#include "audio_policy_manager_listener_stub_impl.h"
#include "audio_server.h"
#include "message_parcel.h"
#include "pulseaudio_ipc_interface_code.h"
#include "audio_service_types.h"
#include "../fuzz_utils.h"
using namespace std;
namespace OHOS {
namespace AudioStandard {

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();
static const uint8_t *RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
static size_t g_count = 0;
typedef void (*TestPtr)(const uint8_t *, size_t);

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

void AudioServerFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t code = provider.ConsumeIntegralInRange<uint32_t>(LIMIT_MIN, LIMIT_MAX);
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    auto payload = provider.ConsumeBytes<unsigned char>(MAX_BYTES);
    data.WriteBuffer(payload.data(), payload.size());
    data.RewindRead(0);
    MessageParcel reply;
    MessageOption option;
    sptr<AudioServer> AudioServerPtr =
        sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    if (code == static_cast<uint32_t>(AudioServerInterfaceCode::SET_PARAMETER_CALLBACK)) {
        sptr<AudioPolicyManagerListenerStubImpl> focusListenerStub =
            new(std::nothrow) AudioPolicyManagerListenerStubImpl();
        sptr<IRemoteObject> object = focusListenerStub->AsObject();
        AudioServerPtr->SetParameterCallback(object);
        return;
    }
    if (code == static_cast<uint32_t>(AudioServerInterfaceCode::GET_ASR_AEC_MODE)) {
        int32_t asrAecMode = 0;
        AudioServerPtr->SetAsrAecMode(asrAecMode);
        AudioServerPtr->OnRemoteRequest(code, data, reply, option);
        return;
    }
    AudioServerPtr->OnRemoteRequest(code, data, reply, option);
    std::string netWorkId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    if (g_audioParamKeys.empty()) {
        return;
    }
    AudioParamKey key = g_audioParamKeys[provider.ConsumeIntegral<uint32_t>() % g_audioParamKeys.size()];
    std::string condition = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    std::string value = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    AudioServerPtr->OnRenderSinkParamChange(netWorkId, key, condition, value);
}

void AudioServerUpdateLatencyTimestampTest()
{
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string timestamp = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    bool isRenderer = provider.ConsumeBool();
    data.WriteString(timestamp);
    data.WriteBool(isRenderer);
    sptr<AudioServer> AudioServerPtr = sptr<AudioServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    MessageParcel reply;
    MessageOption option;
    AudioServerPtr->OnRemoteRequest(static_cast<uint32_t>(AudioServerInterfaceCode::UPDATE_LATENCY_TIMESTAMP),
        data, reply, option);
}

TestFuncs g_testFuncs[] = {
    AudioServerDumpTest,
    AudioServerGetUsbParameterTest,
};

void FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return;
    }

    // initialize data
    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t len = sizeof(g_testFuncs) / sizeof(g_testFuncs[0]);
    if (len > 0) {
        g_testFuncs[g_count % len]();
        g_count++;
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }
    g_count = g_count == len ? 0 : g_count;

    return;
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