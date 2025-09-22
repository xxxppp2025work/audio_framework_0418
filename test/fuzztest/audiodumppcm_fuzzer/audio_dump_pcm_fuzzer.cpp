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
#include <fuzzer/FuzzedDataProvider.h>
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
#include "audio_server.h"
#include "audio_effect_volume.h"
#include "futex_tool.h"
#include "format_converter.h"
#include "audio_dump_pcm.h"
#include "audio_dump_pcm_private.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
static int32_t NUM_2 = 2;
constexpr size_t MAX_DUMP_FILE_NAME_LEN = 32;
constexpr size_t CACHE_DATA_MAX_LEN = 1024;
constexpr size_t MEMBLOCK_MAX_LEN = 64 * 1024;
constexpr size_t PARAM_VALUE_MAX_LEN = 16;
constexpr uint32_t SIMPLE_OPS_MAX_CHUNKS = 3;
constexpr const char* DEFAULT_DUMP_FILE_NAME = "test.txt";
constexpr const char* DEFAULT_FILE_NAME_ABC = "abc";
constexpr const char* DEFAULT_PARAM_VALUE = "test";

using TestFuncs = void (*)(FuzzedDataProvider& fdp);

void InitFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCacheMgrInner audioCacheMgrInner;
    audioCacheMgrInner.isInited_ = fdp.ConsumeBool();
    audioCacheMgrInner.Init();
}

void DeInitFuzzTest()
{
    AudioCacheMgrInner audioCacheMgrInner;
    audioCacheMgrInner.DeInit();
    audioCacheMgrInner.InitCallbackHandler();
    audioCacheMgrInner.DeInit();
}

void DumpAllMemBlockFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCacheMgrInner audioCacheMgrInner;
    std::shared_ptr<MemChunk> memChunk = std::make_shared<MemChunk>();
    audioCacheMgrInner.isInited_ = fdp.ConsumeBool();
    audioCacheMgrInner.memChunkDeque_.push_back(memChunk);
    audioCacheMgrInner.DumpAllMemBlock();
}

void CacheDataFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioCacheMgrInner = std::make_shared<AudioCacheMgrInner>();
    if (audioCacheMgrInner == nullptr) {
        return;
    }

    std::string dumpFileName = fdp.ConsumeRandomLengthString(MAX_DUMP_FILE_NAME_LEN);
    if (dumpFileName.empty()) {
        dumpFileName = DEFAULT_DUMP_FILE_NAME;
    }
    size_t dataLength = fdp.ConsumeIntegralInRange<size_t>(1, CACHE_DATA_MAX_LEN);
    std::vector<uint8_t> buf(dataLength, 0);
    fdp.ConsumeData(buf.data(), buf.size());
    void* srcDataPointer = static_cast<void*>(buf.data());
    audioCacheMgrInner->isInited_ = fdp.ConsumeBool();
    audioCacheMgrInner->CacheData(dumpFileName, srcDataPointer, dataLength);
    audioCacheMgrInner->isDumpingData_ = fdp.ConsumeBool();
    audioCacheMgrInner->CacheData(dumpFileName, srcDataPointer, dataLength);
    audioCacheMgrInner->totalMemChunkNums_ = (fdp.ConsumeBool() ? 0 : NUM_2) * NUM_2 - 1;
    audioCacheMgrInner->CacheData(dumpFileName, srcDataPointer, dataLength);
}

void GetCachedDurationFuzzTest(FuzzedDataProvider& fdp)
{
    int64_t startTime = fdp.ConsumeIntegral<int64_t>();
    int64_t endTime = fdp.ConsumeIntegral<int64_t>();
    std::shared_ptr<MemChunk> memChunk = std::make_shared<MemChunk>();
    if (memChunk == nullptr) {
        return;
    }
    AudioCacheMgrInner audioCacheMgrInner;
    audioCacheMgrInner.isInited_ = fdp.ConsumeBool();
    audioCacheMgrInner.GetCachedDuration(startTime, endTime);
    audioCacheMgrInner.memChunkDeque_.push_back(memChunk);
    audioCacheMgrInner.memChunkDeque_.push_back(memChunk);
    audioCacheMgrInner.GetCachedDuration(startTime, endTime);
}

void GetDumpParameterFuzzTest(FuzzedDataProvider& fdp)
{
    const char* roleList[] = { "STATUS", "TIME", "MEMORY", "test" };
    size_t roleListCount = fdp.ConsumeIntegralInRange<size_t>(0, std::size(roleList) - 1);

    std::vector<std::string> subKeys;
    std::vector<std::pair<std::string, std::string>> result;
    AudioCacheMgrInner audioCacheMgrInner;
    subKeys.emplace_back(roleList[roleListCount]);
    audioCacheMgrInner.GetDumpParameter(subKeys, result);
}

void SetDumpParameterFuzzTest(FuzzedDataProvider& fdp)
{
    const char* roleList[] = { "OPEN", "CLOSE", "UPLOAD", "test1" };
    size_t roleListCount = fdp.ConsumeIntegralInRange<size_t>(0, std::size(roleList) - 1);

    std::string value = fdp.ConsumeRandomLengthString(PARAM_VALUE_MAX_LEN);
    if (value.empty()) {
        value = DEFAULT_PARAM_VALUE;
    }
    std::vector<std::pair<std::string, std::string>> params;
    params.emplace_back(std::make_pair(std::string(roleList[roleListCount]), std::move(value)));
    AudioCacheMgrInner audioCacheMgrInner;
    audioCacheMgrInner.SetDumpParameter(params);
}

void OnHandleFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioCacheMgrInner = std::make_shared<AudioCacheMgrInner>();
    if (audioCacheMgrInner == nullptr) {
        return;
    }
    uint32_t code = fdp.ConsumeIntegralInRange<uint32_t>(0, static_cast<uint32_t>(AudioCacheMgrInner::RAISE_PRIORITY));
    int64_t data = fdp.ConsumeIntegral<int64_t>();
    audioCacheMgrInner->OnHandle(code, data);
}

void GetMemBlockFuzzTest(FuzzedDataProvider& fdp)
{
    size_t dataLength = fdp.ConsumeIntegralInRange<size_t>(0, MEMBLOCK_MAX_LEN);
    std::string dumpFileName = fdp.ConsumeRandomLengthString(MAX_DUMP_FILE_NAME_LEN);
    if (dumpFileName.empty()) {
        dumpFileName = DEFAULT_FILE_NAME_ABC;
    }
    MemBlock curMemBlock;
    std::shared_ptr<MemChunk> memChunk = std::make_shared<MemChunk>();
    if (memChunk == nullptr) {
        return;
    }
    memChunk->GetMemBlock(dataLength, dumpFileName, curMemBlock);
}

void GetMemChunkDurationFuzzTest(FuzzedDataProvider& fdp)
{
    int64_t startTime = fdp.ConsumeIntegral<int64_t>();
    int64_t endTime = fdp.ConsumeIntegral<int64_t>();
    std::shared_ptr<MemChunk> memChunk = std::make_shared<MemChunk>();
    if (memChunk == nullptr) {
        return;
    }
    memChunk->GetMemChunkDuration(startTime, endTime);
}

void GetCurUsedMemoryFuzzTest(FuzzedDataProvider& fdp)
{
    size_t dataLength = fdp.ConsumeIntegral<size_t>();
    size_t bufferLength = fdp.ConsumeIntegral<size_t>();
    size_t structLength = fdp.ConsumeIntegral<size_t>();
    std::shared_ptr<MemChunk> memChunk = std::make_shared<MemChunk>();
    if (memChunk == nullptr) {
        return;
    }
    memChunk->GetCurUsedMemory(dataLength, bufferLength, structLength);
}

void CombinedResetAndPrintFuzzTest()
{
    std::shared_ptr<MemChunk> memChunk = std::make_shared<MemChunk>();
    if (memChunk == nullptr) {
        return;
    }
    memChunk->Reset();
    AudioCacheMgrInner audioCacheMgrInner;
    audioCacheMgrInner.PrintCurMemoryCondition();
}

void GetCurMemoryConditionFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCacheMgrInner audioCacheMgrInner;
    audioCacheMgrInner.isInited_ = fdp.ConsumeBool();
    uint32_t chunkCount = fdp.ConsumeIntegralInRange<uint32_t>(0, SIMPLE_OPS_MAX_CHUNKS);
    for (uint32_t i = 0; i < chunkCount; ++i) {
        audioCacheMgrInner.memChunkDeque_.push_back(std::make_shared<MemChunk>());
    }
    size_t dataLength = fdp.ConsumeIntegral<size_t>();
    size_t bufferLength = fdp.ConsumeIntegral<size_t>();
    size_t structLength = fdp.ConsumeIntegral<size_t>();
    audioCacheMgrInner.GetCurMemoryCondition(dataLength, bufferLength, structLength);
}

TestFuncs g_testFuncs[] = {
    InitFuzzTest,
    DumpAllMemBlockFuzzTest,
    CacheDataFuzzTest,
    GetCachedDurationFuzzTest,
    GetDumpParameterFuzzTest,
    SetDumpParameterFuzzTest,
    OnHandleFuzzTest,
    GetMemBlockFuzzTest,
    GetMemChunkDurationFuzzTest,
    GetCurUsedMemoryFuzzTest,
    GetCurMemoryConditionFuzzTest,
};

void FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return;
    }
    FuzzedDataProvider fdp(rawData, size);

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    uint32_t len = std::size(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return;
}
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::DeInitFuzzTest();
    OHOS::AudioStandard::CombinedResetAndPrintFuzzTest();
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
