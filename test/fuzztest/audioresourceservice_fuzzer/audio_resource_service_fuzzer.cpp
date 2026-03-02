/*
* Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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
const int32_t TEST_RTG_ID = 2;
const int32_t TEST_PID_BASE = 1000;
const int32_t TEST_INVALID_PID = -1;
const int32_t TEST_WORKGROUP_ID_OFFSET = 10;
const int32_t TEST_THREAD_ID_OFFSET = 2000;
const int32_t TEST_QOS_LEVEL = 7;
const int32_t START_TIME_OFFSET = 1;

typedef void (*TestFuncs)();

class RemoteObjectTestStub : public IRemoteObject {
public:
    RemoteObjectTestStub() : IRemoteObject(u"IRemoteObject") {}
    int32_t GetObjectRefCount() { return 0; };
    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) { return 0; };
    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    int Dump(int fd, const std::vector<std::u16string> &args) { return 0; };
};

sptr<IRemoteObject> CreateRemoteObject()
{
    return new RemoteObjectTestStub();
}

int32_t GetTestPid()
{
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    if (pid <= 0) {
        return TEST_PID_BASE;
    }
    return pid;
}

void ResourceServiceCreateAudioWorkgroupFuzzTest()
{
    int32_t pid = GetTestPid();
    MessageParcel data;
    data.WriteInterfaceToken(FORMMGR_INTERFACE_TOKEN);
    sptr<IRemoteObject> remoteObject = data.ReadRemoteObject();
    if (remoteObject == nullptr) {
        remoteObject = CreateRemoteObject();
    }
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    audioResourceService->CreateAudioWorkgroup(pid, remoteObject);
    audioResourceService->CreateAudioWorkgroup(TEST_INVALID_PID, remoteObject);
    audioResourceService->CreateAudioWorkgroup(pid, nullptr);
}

void ResourceServiceAudioWorkgroupDeathRecipientFuzzTest()
{
    AudioResourceService::AudioWorkgroupDeathRecipient deathRecipient;
    std::function<void()> diedCb = []() {
    };
    deathRecipient.diedCb_ = diedCb;
    deathRecipient.OnRemoteDied(nullptr);
}

void ResourceServiceSetNotifyCbFuzzTest()
{
    AudioResourceService::AudioWorkgroupDeathRecipient deathRecipient;
    std::function<void()> func = []() {
    };

    deathRecipient.diedCb_ = func;
    deathRecipient.SetNotifyCb(func);
}

void ResourceServiceOnWorkgroupRemoteDiedFuzzTest()
{
    std::shared_ptr<AudioWorkgroup> workgroup = std::make_shared<AudioWorkgroup>(TEST_RTG_ID);
    sptr<IRemoteObject> remoteObj = nullptr;
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    audioResourceService->audioWorkgroupMap_[1].groups[TEST_RTG_ID] = {workgroup};
    audioResourceService->OnWorkgroupRemoteDied(workgroup, remoteObj);
}

void ResourceServiceReleaseWorkgroupDeathRecipientFuzzTest()
{
    std::shared_ptr<AudioWorkgroup> workgroup = std::make_shared<AudioWorkgroup>(TEST_RTG_ID);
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
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    int32_t workgroupId = g_fuzzUtils.GetData<int32_t>();
    AudioWorkgroupPerProcess audioWorkgroupPerProcess;
    audioWorkgroupPerProcess.groups.clear();
    int32_t id = g_fuzzUtils.GetData<int32_t>();
    audioWorkgroupPerProcess.groups[workgroupId] = std::make_shared<AudioWorkgroup>(id);
    audioResourceService->audioWorkgroupMap_[pid] = audioWorkgroupPerProcess;
    audioResourceService->DumpAudioWorkgroupMap();
}

void AudioWorkgroupGetMethodFuzzTest()
{
    int32_t id = g_fuzzUtils.GetData<int32_t>();
    std::shared_ptr<AudioWorkgroup> workgroup = std::make_shared<AudioWorkgroup>(id);
    workgroup->GetWorkgroupId();
    workgroup->GetThreadsNums();
    workgroup->GetCgroupLimitId();
}

void AudioWorkgroupAddAndRemoveThreadFuzzTest()
{
    int32_t id = g_fuzzUtils.GetData<int32_t>();
    std::shared_ptr<AudioWorkgroup> workgroup = std::make_shared<AudioWorkgroup>(id);
    int32_t tid = g_fuzzUtils.GetData<int32_t>();
    workgroup->AddThread(tid);
    workgroup->RemoveThread(tid);
}

void AudioWorkgroupStartAndStopFuzzTest()
{
    int32_t id = g_fuzzUtils.GetData<int32_t>();
    std::shared_ptr<AudioWorkgroup> workgroup = std::make_shared<AudioWorkgroup>(id);
    uint64_t startTime = g_fuzzUtils.GetData<uint64_t>();
    uint64_t deadlineTime = g_fuzzUtils.GetData<uint64_t>();
    workgroup->Start(startTime, deadlineTime);
    workgroup->Stop();
}

void AudioWorkgroupCheckFuzzTest()
{
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    AudioWorkgroupPerProcess audioWorkgroupPerProcess;
    audioWorkgroupPerProcess.groups.clear();
    audioResourceService->audioWorkgroupMap_[pid] = audioWorkgroupPerProcess;
    audioResourceService->AudioWorkgroupCheck(pid);

    int32_t id = g_fuzzUtils.GetData<int32_t>();
    audioWorkgroupPerProcess.groups[0] = std::make_shared<AudioWorkgroup>(id);
    audioWorkgroupPerProcess.groups[1] = std::make_shared<AudioWorkgroup>(id);
    audioWorkgroupPerProcess.groups[TEST_RTG_ID] = std::make_shared<AudioWorkgroup>(id);
    audioResourceService->AudioWorkgroupCheck(pid);

    audioWorkgroupPerProcess.groups.clear();
    audioWorkgroupPerProcess.hasSystemPermission = g_fuzzUtils.GetData<bool>();
    audioResourceService->AudioWorkgroupCheck(pid);
}

void GetAudioWorkgroupFuzzTest()
{
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    int32_t workgroupId = g_fuzzUtils.GetData<int32_t>();
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    AudioWorkgroupPerProcess audioWorkgroupPerProcess;
    audioWorkgroupPerProcess.groups.clear();
    audioResourceService->audioWorkgroupMap_[pid] = audioWorkgroupPerProcess;
    audioResourceService->GetAudioWorkgroup(pid, workgroupId);

    audioWorkgroupPerProcess.groups[workgroupId] = nullptr;
    audioResourceService->audioWorkgroupMap_[pid] = audioWorkgroupPerProcess;
    audioResourceService->GetAudioWorkgroup(pid, workgroupId);
}

void ReleaseAudioWorkgroupFuzzTest()
{
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    int32_t workgroupId = g_fuzzUtils.GetData<int32_t>();
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    AudioWorkgroupPerProcess audioWorkgroupPerProcess;
    audioWorkgroupPerProcess.groups.clear();
    int32_t id = g_fuzzUtils.GetData<int32_t>();
    audioWorkgroupPerProcess.groups[workgroupId] = std::make_shared<AudioWorkgroup>(id);
    audioResourceService->audioWorkgroupMap_[pid] = audioWorkgroupPerProcess;
    audioResourceService->ReleaseAudioWorkgroup(pid, workgroupId);
}

void GetThreadsNumPerProcessFuzzTest()
{
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    int32_t workgroupId = g_fuzzUtils.GetData<int32_t>();
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    AudioWorkgroupPerProcess audioWorkgroupPerProcess;
    audioWorkgroupPerProcess.groups.clear();
    int32_t id = g_fuzzUtils.GetData<int32_t>();
    audioWorkgroupPerProcess.groups[workgroupId] = std::make_shared<AudioWorkgroup>(id);
    audioResourceService->audioWorkgroupMap_[pid] = audioWorkgroupPerProcess;
    audioResourceService->GetThreadsNumPerProcess(pid);
}

void FillAudioWorkgroupCgroupLimitFuzzTest()
{
    int32_t pid = g_fuzzUtils.GetData<int32_t>();
    int32_t workgroupId = g_fuzzUtils.GetData<int32_t>();
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    AudioWorkgroupPerProcess audioWorkgroupPerProcess;
    audioWorkgroupPerProcess.groups.clear();
    int32_t id = g_fuzzUtils.GetData<int32_t>();
    audioWorkgroupPerProcess.groups[workgroupId] = std::make_shared<AudioWorkgroup>(id);
    audioResourceService->audioWorkgroupMap_[pid] = audioWorkgroupPerProcess;
    audioResourceService->FillAudioWorkgroupCgroupLimit(pid, audioWorkgroupPerProcess.groups[workgroupId]);
    std::shared_ptr<AudioWorkgroup> nullWorkgroup = nullptr;
    audioResourceService->FillAudioWorkgroupCgroupLimit(pid, nullWorkgroup);
}

void ResourceServiceGroupOperationFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    int32_t pid = GetTestPid();
    int32_t workgroupId = TEST_RTG_ID + (g_fuzzUtils.GetData<int32_t>() % TEST_WORKGROUP_ID_OFFSET);
    int32_t tokenId = g_fuzzUtils.GetData<int32_t>() + TEST_THREAD_ID_OFFSET;
    audioResourceService->audioWorkgroupMap_[pid].groups[workgroupId] =
        std::make_shared<AudioWorkgroup>(workgroupId);
    audioResourceService->AddThreadToGroup(pid, workgroupId, pid);
    audioResourceService->AddThreadToGroup(pid, workgroupId, tokenId);
    audioResourceService->RemoveThreadFromGroup(pid, workgroupId, tokenId);
    audioResourceService->RemoveThreadFromGroup(pid, workgroupId, pid);

    uint64_t startTime = g_fuzzUtils.GetData<uint64_t>();
    uint64_t deadlineTime = startTime + START_TIME_OFFSET + g_fuzzUtils.GetData<uint64_t>();
    audioResourceService->StartGroup(pid, workgroupId, startTime, deadlineTime);
    audioResourceService->StartGroup(pid, workgroupId, deadlineTime, startTime);
    audioResourceService->StopGroup(pid, workgroupId);
}

void ResourceServiceStateAndPriorityFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    int32_t pid = GetTestPid();
    int32_t workgroupId = TEST_RTG_ID + (g_fuzzUtils.GetData<int32_t>() % TEST_WORKGROUP_ID_OFFSET);
    audioResourceService->audioWorkgroupMap_[pid].groups[workgroupId] =
        std::make_shared<AudioWorkgroup>(workgroupId);
    audioResourceService->audioWorkgroupMap_[pid].hasSystemPermission = g_fuzzUtils.GetData<bool>();
    audioResourceService->IsProcessInWorkgroup(pid);
    audioResourceService->IsProcessInWorkgroup(TEST_INVALID_PID);
    audioResourceService->IsProcessHasSystemPermission(pid);
    audioResourceService->GetProcessesOfAudioWorkgroup();

    std::unordered_map<int32_t, bool> improveThreads;
    int32_t improveTid = g_fuzzUtils.GetData<int32_t>() + TEST_THREAD_ID_OFFSET;
    improveThreads[improveTid] = g_fuzzUtils.GetData<bool>();
    audioResourceService->ImproveAudioWorkgroupPrio(pid, improveThreads);
    std::unordered_map<int32_t, bool> emptyImproveThreads;
    audioResourceService->ImproveAudioWorkgroupPrio(pid, emptyImproveThreads);

    std::unordered_map<int32_t, int32_t> restoreThreads;
    int32_t restoreTid = g_fuzzUtils.GetData<int32_t>() + TEST_THREAD_ID_OFFSET;
    restoreThreads[restoreTid] = TEST_QOS_LEVEL;
    audioResourceService->RestoreAudioWorkgroupPrio(pid, restoreThreads);
    std::unordered_map<int32_t, int32_t> emptyRestoreThreads;
    audioResourceService->RestoreAudioWorkgroupPrio(pid, emptyRestoreThreads);
}

void ResourceServiceRegisterMonitorFuzzTest()
{
    auto audioResourceService = AudioResourceService::GetInstance();
    if (audioResourceService == nullptr) {
        return;
    }
    int32_t pid = GetTestPid();
    int32_t workgroupId = TEST_RTG_ID + (g_fuzzUtils.GetData<int32_t>() % TEST_WORKGROUP_ID_OFFSET);
    audioResourceService->audioWorkgroupMap_[pid].groups[workgroupId] =
        std::make_shared<AudioWorkgroup>(workgroupId);
    sptr<IRemoteObject> remoteObject = CreateRemoteObject();
    audioResourceService->RegisterAudioWorkgroupMonitor(pid, workgroupId, remoteObject);
    audioResourceService->RegisterAudioWorkgroupMonitor(pid, workgroupId, nullptr);
}

vector<TestFuncs> g_testFuncs = {
    ResourceServiceCreateAudioWorkgroupFuzzTest,
    ResourceServiceAudioWorkgroupDeathRecipientFuzzTest,
    ResourceServiceSetNotifyCbFuzzTest,
    ResourceServiceOnWorkgroupRemoteDiedFuzzTest,
    ResourceServiceReleaseWorkgroupDeathRecipientFuzzTest,
    ResourceServiceWorkgroupRendererMonitorFuzzTest,
    ResourceServiceDumpAudioWorkgroupMapFuzzTest,
    AudioWorkgroupGetMethodFuzzTest,
    AudioWorkgroupAddAndRemoveThreadFuzzTest,
    AudioWorkgroupStartAndStopFuzzTest,
    AudioWorkgroupCheckFuzzTest,
    GetAudioWorkgroupFuzzTest,
    ReleaseAudioWorkgroupFuzzTest,
    GetThreadsNumPerProcessFuzzTest,
    FillAudioWorkgroupCgroupLimitFuzzTest,
    ResourceServiceGroupOperationFuzzTest,
    ResourceServiceStateAndPriorityFuzzTest,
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
