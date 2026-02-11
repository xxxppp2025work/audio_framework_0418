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
#include <memory>
#include <vector>
#include <string>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <thread>

#include "../../../../interfaces/inner_api/native/audiocommon/include/audio_info.h"
#include "../../../../services/audio_policy/common/include/audio_module_info.h"
#include "../../../../services/audio_policy/server/domain/pipe/include/audio_pipe_info.h"
#include "../../../../services/audio_policy/common/include/audio_group_handle.h"
#include "../../../../services/audio_policy/common/include/async_action_handler.h"
#include "../../../../services/audio_policy/server/include/service/audio_policy_log.h"
#include <fuzzer/FuzzedDataProvider.h>

using namespace std;

namespace OHOS {
namespace AudioStandard {

static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos = 0;
const size_t THRESHOLD = 10;
static int32_t NUM_2 = 2;

typedef void (*TestFuncs)();

class MockAsyncActionHandler : public AsyncActionHandler {
public:
    MockAsyncActionHandler() {}
    ~MockAsyncActionHandler() override {}

    int32_t Init() override { return SUCCESS; }
    void Deinit() override {}
    void OnReportInfo() override {}
    void OnReportConfig() override {}
    void SendCallback(const std::string &callbackName, int32_t eventId,
        const std::string &eventParam) override {}
    void PostAsyncAction(AsyncActionDesc &desc) override {}
};

template <typename T>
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

template <typename T>
T GetDataInRange(T min, T max)
{
    T val = GetData<T>();
    if (val < min) val = min;
    if (val > max) val = max;
    return val;
}

string GetDataString(size_t maxLen = 64)
{
    size_t len = GetDataInRange<size_t>(0, maxLen);
    if (g_pos + len > g_dataSize) {
        len = (g_dataSize > g_pos) ? (g_dataSize - g_pos) : 0;
    }
    string str(reinterpret_cast<const char*>(RAW_DATA + g_pos), len);
    g_pos += len;
    return str;
}

void DeInitFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    ioHandleMap.DeInit();
}

void SetAsyncActionHandlerFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandle = AudioIOHandleMap::GetInstance();
    
    bool setNullHandler = fdp.ConsumeBool();
    if (setNullHandler) {
        std::shared_ptr<AsyncActionHandler> nullHandler = nullptr;
        ioHandle.SetAsyncActionHandler(nullHandler);
    } else {
        auto handler = std::make_shared<MockAsyncActionHandler>();
        ioHandle.SetAsyncActionHandler(handler);
    }
}

void GetCopyFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    auto copy = ioHandleMap.GetCopy();
    (void)copy.size();
}

void GetModuleIdByKeyFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string moduleName = GetDataString();
    AudioIOHandle moduleId = GetData<uint32_t>();
    ioHandleMap.AddIOHandleInfo(moduleName, moduleId);
    
    AudioIOHandle retrievedModule;
    bool found = ioHandleMap.GetModuleIdByKey(moduleName, retrievedModule);
    (void)found;
    (void)retrievedModule;
}

void CheckIOHandleExistFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string moduleName = GetDataString();
    AudioIOHandle moduleId = GetData<uint32_t>();
    ioHandleMap.AddIOHandleInfo(moduleName, moduleId);
    
    bool exists = ioHandleMap.CheckIOHandleExist(moduleName);
    (void)exists;
}

void DelIOHandleInfoFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string moduleName = GetDataString();
    AudioIOHandle moduleId = GetData<uint32_t>();
    ioHandleMap.AddIOHandleInfo(moduleName, moduleId);
    ioHandleMap.DelIOHandleInfo(moduleName);
}

void AddIOHandleInfoFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string moduleName = GetDataString();
    AudioIOHandle moduleId = GetData<uint32_t>();
    ioHandleMap.AddIOHandleInfo(moduleName, moduleId);
}

void GetSinkIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    DeviceType deviceType = static_cast<DeviceType>(GetDataInRange<int32_t>(0, DEVICE_TYPE_MAX - 1));
    AudioIOHandle handle = ioHandleMap.GetSinkIOHandle(deviceType);
    (void)handle;
}

void GetSourceIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    DeviceType deviceType = static_cast<DeviceType>(GetDataInRange<int32_t>(0, DEVICE_TYPE_MAX - 1));
    AudioIOHandle handle = ioHandleMap.GetSourceIOHandle(deviceType);
    (void)handle;
}

void MuteSinkPortFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string portName = GetDataString();
    int32_t duration = GetData<int32_t>();
    bool isSync = fdp.ConsumeBool();
    bool isSleepEnabled = fdp.ConsumeBool();
    
    ioHandleMap.MuteSinkPort(portName, duration, isSyncisSleepEnabled);
}

void MuteDefaultSinkPortFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string networkID = GetDataString();
    string sinkName = GetDataString();
    
    ioHandleMap.MuteDefaultSinkPort(networkID, sinkName);
}

void SetMoveFinishFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    bool flag = fdp.ConsumeBool();
    ioHandleMap.SetMoveFinish(flag);
}

void NotifyUnmutePortFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    ioHandleMap.NotifyUnmutePort();
}

void UnmutePortAfterMuteDurationFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string portName = GetDataString();
    int32_t muteDuration = GetData<int32_t>();
    
    ioHandleMap.UnmutePortAfterMuteDuration(muteDuration, portName);
}

void DoUnmutePortFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string portName = GetDataString();
    int32_t muteDuration = GetData<int32_t>();
    
    ioHandleMap.DoUnmutePort(muteDuration, portName);
}

void OpenPortAndInsertIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string moduleName = GetDataString();
    AudioModuleInfo moduleInfo;
    moduleInfo.name = moduleName;
    moduleInfo.className = GetDataString();
    moduleInfo.role = GetDataString();
    
    int32_t result = ioHandleMap.OpenPortAndInsertIOHandle(moduleName, moduleInfo);
    (void)result;
}

void ClosePortAndEraseIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string moduleName = GetDataString();
    AudioModuleInfo moduleInfo;
    moduleInfo.name = moduleName;
    
    ioHandleMap.OpenPortAndInsertIOHandle(moduleName, moduleInfo);
    int32_t result = ioHandleMap.ClosePortAndEraseIOHandle(moduleName);
    (void)result;
}

void ReloadPortAndUpdateIOHandleFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    AudioModuleInfo moduleInfo;
    moduleInfo.name = GetDataString();
    moduleInfo.className = GetDataString();
    
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    bool softLinkFlag = fdp.ConsumeBool();
    
    int32_t result = ioHandleMap.ReloadPortAndUpdateIOHandle(pipeInfo, moduleInfo, softLinkFlag);
    (void)result;
}

void CombinedTestFuzzTest(FuzzedDataProvider& fdp)
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    ioHandleMap.DeInit();
    
    string moduleName = "test_module";
    AudioIOHandle moduleId = 12345;
    ioHandleMap.AddIOHandleInfo(moduleName, moduleId);
    
    AudioIOHandle retrievedModule;
    bool found = ioHandleMap.GetModuleIdByKey(moduleName, retrievedModule);
    (void)found;
    
    bool exists = ioHandleMap.CheckIOHandleExist(moduleName);
    (void)exists;
    
    auto copy = ioHandleMap.GetCopy();
    (void)copy.size();
    
    ioHandleMap.DelIOHandleInfo(moduleName);
    
    ioHandleMap.SetMoveFinish(true);
    ioHandleMap.NotifyUnmutePort();
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
        DeInitFuzzTest,
        SetAsyncActionHandlerFuzzTest,
        GetCopyFuzzTest,
        GetModuleIdByKeyFuzzTest,
        CheckIOHandleExistFuzzTest,
        DelIOHandleInfoFuzzTest,
        AddIOHandleInfoFuzzTest,
        GetSinkIOHandleFuzzTest,
        GetSourceIOHandleFuzzTest,
        MuteSinkPortFuzzTest,
        MuteDefaultSinkPortFuzzTest,
        SetMoveFinishFuzzTest,
        NotifyUnmutePortFuzzTest,
        UnmutePortAfterMuteDurationFuzzTest,
        DoUnmutePortFuzzTest,
        OpenPortAndInsertIOHandleFuzzTest,
        ClosePortAndEraseIOHandleFuzzTest,
        ReloadPortAndUpdateIOHandleFuzzTest,
        CombinedTestFuzzTest,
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
