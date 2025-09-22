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

#include <securec.h>

#include "audio_log.h"
#include "audio_resource_service.h"
#include "../fuzz_utils.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();
const std::u16string FORMMGR_INTERFACE_TOKEN = u"IAudioPolicy";

typedef void (*TestFuncs)();
constexpr int32_t POSITIVE_MASK = 0x7fffffff;
constexpr int32_t BYTE_MASK = 0xFF;
constexpr uint8_t MAX_PID_COUNT = 3;
constexpr uint8_t MAX_GROUP_COUNT = 2;
constexpr uint8_t MAX_PAIR_COUNT = 5;
constexpr int32_t QOS_LEVEL_MIN = 1;
constexpr int32_t QOS_LEVEL_MAX = 8;

class RemoteObjectTestStub : public IRemoteObject {
public:
    RemoteObjectTestStub() : IRemoteObject(u"IRemoteObject") {}
    int32_t GetObjectRefCount() { return 0; };
    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) { return 0; };
    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    int Dump(int fd, const std::vector<std::u16string> &args) { return 0; };
};

void ResourceServiceCreateAudioWorkgroupFuzzTest()
{
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    sptr<IRemoteObject> remoteObject = data.ReadRemoteObject();
    if (remoteObject == nullptr) {
        return;
    }
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    audioResourceService->CreateAudioWorkgroup(pid, remoteObject);
}

void ResourceServiceAudioWorkgroupDeathRecipientFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    const int32_t pid = g_fuzzUtils.GetData<int32_t>();
    const int32_t groupId = g_fuzzUtils.GetData<int32_t>();

    auto workgroup = std::make_shared<AudioWorkgroup>(groupId);
    sptr<IRemoteObject> remoteObj = new RemoteObjectTestStub();
    audioResourceService->audioWorkgroupMap_[pid].groups[groupId] = workgroup;

    sptr<AudioResourceService::AudioWorkgroupDeathRecipient> deathRecipient =
        new AudioResourceService::AudioWorkgroupDeathRecipient();
    audioResourceService->deathRecipientMap_[workgroup] = std::make_pair(remoteObj, deathRecipient);

    deathRecipient->SetNotifyCb([audioResourceService, workgroup, remoteObj]() {
        audioResourceService->OnWorkgroupRemoteDied(workgroup, remoteObj);
    });

    deathRecipient->OnRemoteDied(nullptr);
}

void ResourceServiceSetNotifyCbFuzzTest()
{
    AudioResourceService::AudioWorkgroupDeathRecipient deathRecipient;

    deathRecipient.SetNotifyCb(AudioResourceService::AudioWorkgroupDeathRecipient::NotifyCbFunc{});
    deathRecipient.OnRemoteDied(nullptr);

    int invoked = 0;
    auto cb = [&invoked]() { ++invoked; };
    deathRecipient.SetNotifyCb(cb);
    deathRecipient.OnRemoteDied(nullptr);

    (void)invoked;
}

void ResourceServiceOnWorkgroupRemoteDiedFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }

    uint8_t pidCount = g_fuzzUtils.GetData<uint8_t>() % MAX_PID_COUNT + 1;
    std::shared_ptr<AudioWorkgroup> victim;
    sptr<IRemoteObject> remoteObj = new RemoteObjectTestStub();

    for (uint8_t i = 0; i < pidCount; ++i) {
        int32_t pid = g_fuzzUtils.GetData<int32_t>() & POSITIVE_MASK;
        uint8_t groupCount = (g_fuzzUtils.GetData<uint8_t>() % MAX_GROUP_COUNT) + 1;
        for (uint8_t j = 0; j < groupCount; ++j) {
            int32_t gid = (g_fuzzUtils.GetData<int32_t>() & BYTE_MASK);
            auto workGroup = std::make_shared<AudioWorkgroup>(gid);
            audioResourceService->audioWorkgroupMap_[pid].groups[gid] = workGroup;
            if (victim == nullptr) {
                victim = workGroup;
            }
        }
    }

    if (victim) {
        audioResourceService->OnWorkgroupRemoteDied(victim, remoteObj);
    }
}

void ResourceServiceReleaseWorkgroupDeathRecipientFuzzTest()
{
    std::shared_ptr<AudioWorkgroup> workgroup =
        std::make_shared<AudioWorkgroup>(g_fuzzUtils.GetData<int32_t>() & BYTE_MASK);
    sptr<IRemoteObject> remoteObj = new RemoteObjectTestStub();
    AudioResourceService::GetInstance()->ReleaseWorkgroupDeathRecipient(workgroup, remoteObj);
}

void ResourceServiceWorkgroupRendererMonitorFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    int32_t testPid = g_fuzzUtils.GetData<int32_t>();
    if (audioResourceService == nullptr) {
        return;
    }
    audioResourceService->audioWorkgroupMap_[testPid].permission = g_fuzzUtils.GetData<bool>();
    audioResourceService->WorkgroupRendererMonitor(testPid, true);
}

void ResourceServiceDumpAudioWorkgroupMapFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    audioResourceService->DumpAudioWorkgroupMap();
}

void ResourceServiceGroupLifecycleOpsFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }

    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    int32_t gid = (g_fuzzUtils.GetData<int32_t>() & BYTE_MASK);
    auto workGroup = std::make_shared<AudioWorkgroup>(gid);
    audioResourceService->audioWorkgroupMap_[pid].groups[gid] = workGroup;

    int32_t tokenA = g_fuzzUtils.GetData<int32_t>();
    int32_t tokenB = g_fuzzUtils.GetData<int32_t>();
    if (tokenA == pid) {
        tokenA ^= 0x1;
    }
    audioResourceService->AddThreadToGroup(pid, gid, tokenA);
    audioResourceService->AddThreadToGroup(pid, gid, tokenB);

    uint64_t startTime = g_fuzzUtils.GetData<uint64_t>();
    uint64_t endTime = g_fuzzUtils.GetData<uint64_t>();
    audioResourceService->StartGroup(pid, gid, startTime, endTime);
    audioResourceService->StopGroup(pid, gid);
    audioResourceService->RemoveThreadFromGroup(pid, gid, tokenA);
    audioResourceService->RemoveThreadFromGroup(pid, gid, tokenB);
    audioResourceService->ReleaseAudioWorkgroup(pid, gid);
}

void ResourceServiceQueryAndPrioFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }

    int32_t pidIn = g_fuzzUtils.GetData<int32_t>() & POSITIVE_MASK;
    int32_t pidOut = g_fuzzUtils.GetData<int32_t>() & POSITIVE_MASK;

    int32_t gid = (g_fuzzUtils.GetData<int32_t>() & BYTE_MASK);
    audioResourceService->audioWorkgroupMap_[pidIn].groups[gid] = std::make_shared<AudioWorkgroup>(gid);
    audioResourceService->audioWorkgroupMap_[pidIn].hasSystemPermission = g_fuzzUtils.GetData<bool>();

    audioResourceService->IsProcessInWorkgroup(pidIn);
    audioResourceService->IsProcessInWorkgroup(pidOut);
    audioResourceService->IsProcessHasSystemPermission(pidIn);
    audioResourceService->IsProcessHasSystemPermission(pidOut);
    audioResourceService->GetProcessesOfAudioWorkgroup();

    std::unordered_map<int32_t, bool> threadsUp;
    std::unordered_map<int32_t, int32_t> threadsRestore;
    uint8_t n1 = g_fuzzUtils.GetData<uint8_t>() % MAX_PAIR_COUNT;
    for (uint8_t i = 0; i < n1; ++i) {
    int32_t tid = g_fuzzUtils.GetData<int32_t>() & POSITIVE_MASK;
        threadsUp.emplace(tid, g_fuzzUtils.GetData<bool>());
    }
    uint8_t n2 = g_fuzzUtils.GetData<uint8_t>() % MAX_PAIR_COUNT;
    for (uint8_t i = 0; i < n2; ++i) {
        int32_t tid = g_fuzzUtils.GetData<int32_t>() & POSITIVE_MASK;
    int32_t qos = static_cast<uint32_t>(g_fuzzUtils.GetData<int32_t>()) % QOS_LEVEL_MAX + QOS_LEVEL_MIN;
        threadsRestore.emplace(tid, qos);
    }

    audioResourceService->ImproveAudioWorkgroupPrio(pidIn, threadsUp);
    audioResourceService->RestoreAudioWorkgroupPrio(pidIn, threadsRestore);
}

void ResourceServiceRegisterMonitorFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }

    int32_t pid = g_fuzzUtils.GetData<int32_t>() & POSITIVE_MASK;
    int32_t gid = (g_fuzzUtils.GetData<int32_t>() & BYTE_MASK);
    sptr<IRemoteObject> remoteObj = new RemoteObjectTestStub();

    audioResourceService->audioWorkgroupMap_[pid].groups[gid] = std::make_shared<AudioWorkgroup>(gid);
    audioResourceService->RegisterAudioWorkgroupMonitor(pid, gid, remoteObj);
}

vector<TestFuncs> g_testFuncs = {
    ResourceServiceCreateAudioWorkgroupFuzzTest,
    ResourceServiceAudioWorkgroupDeathRecipientFuzzTest,
    ResourceServiceSetNotifyCbFuzzTest,
    ResourceServiceOnWorkgroupRemoteDiedFuzzTest,
    ResourceServiceReleaseWorkgroupDeathRecipientFuzzTest,
    ResourceServiceWorkgroupRendererMonitorFuzzTest,
    ResourceServiceDumpAudioWorkgroupMapFuzzTest,
    ResourceServiceGroupLifecycleOpsFuzzTest,
    ResourceServiceQueryAndPrioFuzzTest,
    ResourceServiceRegisterMonitorFuzzTest,
};

} // namespace AudioStandard
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::g_fuzzUtils.fuzzTest(data, size, OHOS::AudioStandard::g_testFuncs);
    return 0;
}