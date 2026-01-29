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
#include "audio_router_center.h"
#include "audio_stream_info.h"
#include "audio_device_info.h"
#include "audio_source_type.h"
#include "default_router.h"
#include "audio_policy_service.h"
#include "audio_zone_service.h"
#include "audio_scene_manager.h"
#include "../../fuzz_utils.h"
#include <fuzzer/FuzzedDataProvider.h>

using namespace std;

namespace OHOS {
namespace AudioStandard {

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();
const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
typedef void (*TestFuncs)();

class RemoteObjectFuzzTestStub : public IRemoteObject {
public:
    RemoteObjectFuzzTestStub() : IRemoteObject(u"IRemoteObject") {}
    int32_t GetObjectRefCount() { return 0; };
    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) { return 0; };
    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    int Dump(int fd, const std::vector<std::u16string> &args) { return 0; };

    DECLARE_INTERFACE_DESCRIPTOR(u"RemoteObjectFuzzTestStub");
};

void AudioRouterCenterNeedSkipSelectAudioOutputDeviceRefinedFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioRouterCenter = std::make_shared<AudioRouterCenter>();
    if (audioRouterCenter == nullptr) {
        return;
    }
    StreamUsage streamUsage = g_fuzzUtils.GetData<StreamUsage>();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceType_ = g_fuzzUtils.GetData<DeviceType>();
    descs.push_back(device);
    audioRouterCenter->NeedSkipSelectAudioOutputDeviceRefined(streamUsage, descs);
}

void AudioRouterCenterFetchVoiceMessageCaptureDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioRouterCenter = std::make_shared<AudioRouterCenter>();
    if (audioRouterCenter == nullptr) {
        return;
    }

    auto base = std::make_unique<DefaultRouter>();
    audioRouterCenter->voiceMessageRouters_.push_back(std::move(base));
    RouterType routerType;
    SourceType sourceType = g_fuzzUtils.GetData<SourceType>();
    int32_t clientUID = g_fuzzUtils.GetData<int32_t>();
    uint32_t sessionID = g_fuzzUtils.GetData<uint32_t>();
    audioRouterCenter->FetchVoiceMessageCaptureDevice(sourceType, clientUID, routerType, sessionID);
}

void AudioRouterCenterSetAudioDeviceRefinerCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioRouterCenter = std::make_shared<AudioRouterCenter>();
    if (audioRouterCenter == nullptr) {
        return;
    }
    AudioCoreService::GetCoreService()->Init();
    sptr<IRemoteObject> object = new RemoteObjectFuzzTestStub();
    audioRouterCenter->SetAudioDeviceRefinerCallback(object);
}


void AudioRouterCenterUnsetAudioDeviceRefinerCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioRouterCenter = std::make_shared<AudioRouterCenter>();
    if (audioRouterCenter == nullptr) {
        return;
    }
    audioRouterCenter->UnsetAudioDeviceRefinerCallback();
}

void AudioRouterCenterisCallRenderRouterFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioRouterCenter = std::make_shared<AudioRouterCenter>();
    if (audioRouterCenter == nullptr) {
        return;
    }
    StreamUsage streamUsage = g_fuzzUtils.GetData<StreamUsage>();
    audioRouterCenter->isCallRenderRouter(streamUsage);
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    AudioRouterCenterNeedSkipSelectAudioOutputDeviceRefinedFuzzTest,
    AudioRouterCenterFetchVoiceMessageCaptureDeviceFuzzTest,
    AudioRouterCenterSetAudioDeviceRefinerCallbackFuzzTest,
    AudioRouterCenterUnsetAudioDeviceRefinerCallbackFuzzTest,
});
    func(fdp);
}
void Init()
{
}
} // namespace AudioStandard
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}
extern "C" int LLVMFuzzerInitialize(const uint8_t* data, size_t size)
{
    OHOS::AudioStandard::Init();
    return 0;
}