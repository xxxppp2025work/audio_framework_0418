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
#include <array>
#include "audio_utils.h"
#include "audio_log.h"

#include "resource_manager_adapter.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
static constexpr std::array<const char*, 6> RES_NAME_CANDIDATES = {
    "app_name",
    "app_label",
    "string_non_exist_key",
    "audio_route_speaker",
    "audio_route_headset",
    ""
};
static constexpr std::array<uint32_t, 6> DENSITY_CANDIDATES = { 0, 120, 160, 240, 320, 480 };

typedef void (*TestFuncs)();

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

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

void ReleaseSystemResourceManagerFuzzTest()
{
    auto resourceManagerAdapter = std::make_shared<ResourceManagerAdapter>();
    if (resourceManagerAdapter == nullptr) {
        return;
    }
    resourceManagerAdapter->resourceManager_ = Global::Resource::GetSystemResourceManagerNoSandBox();
    resourceManagerAdapter->resConfig_ = Global::Resource::CreateResConfig();
    resourceManagerAdapter->RefreshResConfig();
    resourceManagerAdapter->ReleaseSystemResourceManager();
}

void GetSystemStringByNameFuzzTest()
{
    auto resourceManagerAdapter = std::make_shared<ResourceManagerAdapter>();
    if (resourceManagerAdapter == nullptr) {
        return;
    }
    uint32_t index = GetData<uint32_t>() % RES_NAME_CANDIDATES.size();
    std::string name = RES_NAME_CANDIDATES[index];
    resourceManagerAdapter->GetSystemStringByName(name);
}

void GetMediaDataByNameFuzzTest()
{
    auto resourceManagerAdapter = std::make_shared<ResourceManagerAdapter>();
    if (resourceManagerAdapter == nullptr) {
        return;
    }
    uint32_t nameIndex = GetData<uint32_t>() % RES_NAME_CANDIDATES.size();
    uint32_t densityIndex = GetData<uint32_t>() % DENSITY_CANDIDATES.size();
    std::string name = RES_NAME_CANDIDATES[nameIndex];
    uint32_t density = DENSITY_CANDIDATES[densityIndex];

    size_t len = 0;
    std::unique_ptr<uint8_t[]> outValue;
    resourceManagerAdapter->GetMediaDataByName(name, len, outValue, density);
}

TestFuncs g_testFuncs[] = {
    GetSystemStringByNameFuzzTest,
    GetMediaDataByNameFuzzTest,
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

    uint32_t code = GetData<uint32_t>();
    uint32_t len = GetArrLength(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return true;
}
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::ReleaseSystemResourceManagerFuzzTest();
    return 0;
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
