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

#include "../../../services/audio_policy/server/domain/device/include/audio_iohandle_map.h"
#include "audio_module_info.h"
#include "audio_pipe_info.h"
#include "audio_group_handle.h"
#include "audio_policy_manager_factory.h"
#include "audio_server_proxy.h"
#include "audio_pipe_manager.h"
#include "async_action_handler.h"
#include "audio_common_log.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {

static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos = 0;
const size_t THRESHOLD = 10;

typedef void (*TestPtr)();

template <typename T>
T GetData()
{
    if (g_pos + sizeof(T) > g_dataSize) {
        g_pos = 0;
    }
    T data = *reinterpret_cast<const T*>(RAW_DATA + g_pos);
    g_pos += sizeof(T);
    return data;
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

void AudioIOHandleMapDeInitFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    ioHandleMap.DeInit();
}

void AudioIOHandleMapSetAsyncActionHandlerFuzzTest()
{
    auto& ioHandle = AudioIOHandleMap::GetInstance();
    
    bool setNullHandler = GetData<bool>();
    if (setNullHandler) {
        ioHandle.SetAsyncActionHandler(nullptr);
    } else {
        auto handler = std::make_shared<MockAsyncActionHandler>();
        ioHandle.SetAsyncActionHandler(handler);
    }
}

void AudioIOHandleMapGetCopyFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    auto copy = ioHandleMap.GetCopy();
    (void)copy.size();
}

void AudioIOHandleMapGetModuleIdByKeyFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    ioHandleMap.AddIOHandleInfo("test_module", 12345);
    
    AudioIOHandle moduleId;
    string moduleName = GetDataString();
    bool found = ioHandleMap.GetModuleIdByKey(moduleName, moduleId);
    (void)found;
    (void)moduleId;
}

void AudioIOHandleMapCheckIOHandleExistFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    ioHandleMap.AddIOHandleInfo("test_module", 12345);
    
    string moduleName = GetDataString();
    bool exists = ioHandleMap.CheckIOHandleExist(moduleName);
    (void)exists;
}

void AudioIOHandleMapDelIOHandleInfoFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    ioHandleMap.AddIOHandleInfo("test_module", 12345);
    ioHandleMap.DelIOHandleInfo("test_module");
}

void AudioIOHandleMapAddIOHandleInfoFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string moduleName = GetDataString();
    AudioIOHandle moduleId = GetData<uint32_t>();
    ioHandleMap.AddIOHandleInfo(moduleName, moduleId);
}

void AudioIOHandleMapMuteSinkPortFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string portName = GetDataString();
    int32_t duration = GetData<int32_t>();
    bool isSync = GetData<bool>();
    bool isSleepEnabled = GetData<bool>();
    
    ioHandleMap.MuteSinkPort(portName, duration, isSync, isSleepEnabled);
}

void AudioIOHandleMapMuteDefaultSinkPortFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string networkID = GetDataString();
    string sinkName = GetDataString();
    
    ioHandleMap.MuteDefaultSinkPort(networkID, sinkName);
}

void AudioIOHandleMapSetMoveFinishFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    bool flag = GetData<bool>();
    ioHandleMap.SetMoveFinish(flag);
}

void AudioIOHandleMapNotifyUnmutePortFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    ioHandleMap.NotifyUnmutePort();
}

void AudioIOHandleMapUnmutePortAfterMuteDurationFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string portName = GetDataString();
    int32_t muteDuration = GetData<int32_t>();
    
    ioHandleMap.UnmutePortAfterMuteDuration(muteDuration, portName);
}

void AudioIOHandleMapDoUnmutePortFuzzTest()
{
    auto& ioHandleMap = AudioIOHandleMap::GetInstance();
    
    string portName = GetDataString();
    int32_t muteDuration = GetData<int32_t>();
    
    ioHandleMap.DoUnmutePort(muteDuration, portName);
}

void AudioIOHandleMapCombinedTestFuzzTest()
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

const TestPtr g_testPtrs[] = {
    AudioIOHandleMapDeInitFuzzTest,
    AudioIOHandleMapSetAsyncActionHandlerFuzzTest,
    AudioIOHandleMapGetCopyFuzzTest,
    AudioIOHandleMapGetModuleIdByKeyFuzzTest,
    AudioIOHandleMapCheckIOHandleExistFuzzTest,
    AudioIOHandleMapDelIOHandleInfoFuzzTest,
    AudioIOHandleMapAddIOHandleInfoFuzzTest,
    AudioIOHandleMapMuteSinkPortFuzzTest,
    AudioIOHandleMapMuteDefaultSinkPortFuzzTest,
    AudioIOHandleMapSetMoveFinishFuzzTest,
    AudioIOHandleMapNotifyUnmutePortFuzzTest,
    AudioIOHandleMapUnmutePortAfterMuteDurationFuzzTest,
    AudioIOHandleMapDoUnmutePortFuzzTest,
    AudioIOHandleMapCombinedTestFuzzTest,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }

    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    uint32_t code = GetData<uint32_t>();
    uint32_t len = sizeof(g_testPtrs) / sizeof(g_testPtrs[0]);
    if (len > 0) {
        g_testPtrs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }
    return true;
}

} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    
    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
