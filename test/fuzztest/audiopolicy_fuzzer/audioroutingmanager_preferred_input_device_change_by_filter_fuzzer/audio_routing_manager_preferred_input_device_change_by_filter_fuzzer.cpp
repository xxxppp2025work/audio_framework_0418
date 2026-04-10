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
#include <atomic>
#include <thread>
#include "audio_routing_manager.h"
#include "audio_system_manager.h"
#include <fuzzer/FuzzedDataProvider.h>

using namespace std;

namespace OHOS {
namespace AudioStandard {

const int32_t LIMITSIZE = 4;
bool g_hasPermission = false;
bool g_hasServerInit = false;
static const uint8_t *RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
const size_t THRESHOLD = 10;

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

class AudioCapturerFilterChangeCallbackFuzzTest : public AudioCapturerFilterChangeCallback {
public:
    AudioCapturerFilterChangeCallbackFuzzTest() {}
    void OnPreferredInputDeviceUpdatedByFilter(
        const AudioCapturerFilter &filter,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc) override {}
};

void AudioCapturerFilterChangeCallbackFuzzTestFunc(const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < LIMITSIZE) {
        return;
    }

    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    auto audioRoutingManager = AudioRoutingManager::GetInstance();
    if (audioRoutingManager == nullptr) {
        return;
    }

    AudioCapturerFilter capturerFilter;
    capturerFilter.uid = GetData<int32_t>();
    capturerFilter.capturerInfo.sourceType = GetData<int32_t>();
    capturerFilter.streamId = GetData<int32_t>();
    capturerFilter.audioDeviceSelectMode = GetData<int32_t>();

    std::shared_ptr<AudioCapturerFilterChangeCallback> callback =
        std::make_shared<AudioCapturerFilterChangeCallbackFuzzTest>();
    
    int32_t ret = audioRoutingManager->SetPreferredInputDeviceChangeByFilterCallback(
        capturerFilter, callback);
    
    ret = audioRoutingManager->UnsetPreferredInputDeviceChangeByFilterCallback(callback);
}

void AudioRoutingManagerPreferredInputDeviceChangeByFilterFuzzTest(const uint8_t *rawData, size_t size)
{
    AudioCapturerFilterChangeCallbackFuzzTestFunc(rawData, size);
}

void AudioRoutingManagerUnsetPreferredInputDeviceChangeByFilterCallbackFuzzTest(const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < LIMITSIZE) {
        return;
    }

    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    auto audioRoutingManager = AudioRoutingManager::GetInstance();
    if (audioRoutingManager == nullptr) {
        return;
    }

    std::shared_ptr<AudioCapturerFilterChangeCallback> callback = nullptr;
    
    int32_t ret = audioRoutingManager->UnsetPreferredInputDeviceChangeByFilterCallback(callback);
}

void AudioRoutingManagerSetPreferredInputDeviceChangeByFilterCallbackWithInvalidFilterFuzzTest(
    const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < LIMITSIZE) {
        return;
    }

    auto audioRoutingManager = AudioRoutingManager::GetInstance();
    if (audioRoutingManager == nullptr) {
        return;
    }

    AudioCapturerFilter invalidFilter;
    invalidFilter.uid = -999;
    invalidFilter.capturerInfo.sourceType = static_cast<SourceType>(-1);
    invalidFilter.streamId = -999;

    std::shared_ptr<AudioCapturerFilterChangeCallback> callback =
        std::make_shared<AudioCapturerFilterChangeCallbackFuzzTest>();
    
    int32_t ret = audioRoutingManager->SetPreferredInputDeviceChangeByFilterCallback(
        invalidFilter, callback);
}

void AudioRoutingManagerSetPreferredInputDeviceChangeByFilterCallbackNullCallbackFuzzTest(
    const uint8_t *rawData, size_t size)
{
    auto audioRoutingManager = AudioRoutingManager::GetInstance();
    if (audioRoutingManager == nullptr) {
        return;
    }

    AudioCapturerFilter capturerFilter;
    capturerFilter.uid = 1000;
    capturerFilter.capturerInfo.sourceType = SourceType::SOURCE_TYPE_MIC;
    
    std::shared_ptr<AudioCapturerFilterChangeCallback> callback = nullptr;
    
    int32_t ret = audioRoutingManager->SetPreferredInputDeviceChangeByFilterCallback(
        capturerFilter, callback);
}

void AudioRoutingManagerMultipleRegisterPreferredInputDeviceChangeByFilterCallbackFuzzTest(
    const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < LIMITSIZE) {
        return;
    }

    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    auto audioRoutingManager = AudioRoutingManager::GetInstance();
    if (audioRoutingManager == nullptr) {
        return;
    }

    AudioCapturerFilter capturerFilter;
    capturerFilter.uid = GetData<int32_t>();
    capturerFilter.capturerInfo.sourceType = SourceType::SOURCE_TYPE_MIC;

    std::shared_ptr<AudioCapturerFilterChangeCallback> callback1 =
        std::make_shared<AudioCapturerFilterChangeCallbackFuzzTest>();
    std::shared_ptr<AudioCapturerFilterChangeCallback> callback2 =
        std::make_shared<AudioCapturerFilterChangeCallbackFuzzTest>();
    
    int32_t ret1 = audioRoutingManager->SetPreferredInputDeviceChangeByFilterCallback(
        capturerFilter, callback1);
    int32_t ret2 = audioRoutingManager->SetPreferredInputDeviceChangeByFilterCallback(
        capturerFilter, callback2);
    
    audioRoutingManager->UnsetPreferredInputDeviceChangeByFilterCallback(callback1);
    audioRoutingManager->UnsetPreferredInputDeviceChangeByFilterCallback(callback2);
}

void AudioRoutingManagerConcurrentPreferredInputDeviceChangeByFilterCallbackFuzzTest(
    const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < LIMITSIZE) {
        return;
    }

    const int32_t threadNum = 3;
    std::thread threads[threadNum];

    for (int32_t i = 0; i < threadNum; i++) {
        threads[i] = std::thread([rawData, size, i]() {
            auto audioRoutingManager = AudioRoutingManager::GetInstance();
            if (audioRoutingManager == nullptr) {
                return;
            }

            AudioCapturerFilter capturerFilter;
            capturerFilter.uid = 1000 + i;
            capturerFilter.capturerInfo.sourceType = SourceType::SOURCE_TYPE_MIC;

            std::shared_ptr<AudioCapturerFilterChangeCallback> callback =
                std::make_shared<AudioCapturerFilterChangeCallbackFuzzTest>();
            
            int32_t ret = audioRoutingManager->SetPreferredInputDeviceChangeByFilterCallback(
                capturerFilter, callback);
            
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            
            ret = audioRoutingManager->UnsetPreferredInputDeviceChangeByFilterCallback(callback);
        });
    }

    for (int32_t i = 0; i < threadNum; i++) {
        threads[i].join();
    }
}

void AudioRoutingManagerGetPreferredInputDeviceForCapturerFilterFuzzTest(
    const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < LIMITSIZE) {
        return;
    }

    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    auto audioRoutingManager = AudioRoutingManager::GetInstance();
    if (audioRoutingManager == nullptr) {
        return;
    }

    AudioCapturerFilter capturerFilter;
    capturerFilter.uid = GetData<int32_t>();
    capturerFilter.capturerInfo.sourceType = GetData<int32_t>();

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descriptors;
    
    int32_t ret = audioRoutingManager->GetPreferredInputDeviceForCapturerFilter(
        capturerFilter, descriptors);
}

}
}

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < OHOS::AudioStandard::LIMITSIZE) {
        return 0;
    }

    OHOS::AudioStandard::AudioRoutingManagerPreferredInputDeviceChangeByFilterFuzzTest(data, size);
    OHOS::AudioStandard::AudioRoutingManagerUnsetPreferredInputDeviceChangeByFilterCallbackFuzzTest(data, size);
    OHOS::AudioStandard::AudioRoutingManagerSetPreferredInputDeviceChangeByFilterCallbackWithInvalidFilterFuzzTest(data, size);
    OHOS::AudioStandard::AudioRoutingManagerSetPreferredInputDeviceChangeByFilterCallbackNullCallbackFuzzTest(data, size);
    OHOS::AudioStandard::AudioRoutingManagerMultipleRegisterPreferredInputDeviceChangeByFilterCallbackFuzzTest(data, size);
    OHOS::AudioStandard::AudioRoutingManagerConcurrentPreferredInputDeviceChangeByFilterCallbackFuzzTest(data, size);
    OHOS::AudioStandard::AudioRoutingManagerGetPreferredInputDeviceForCapturerFilterFuzzTest(data, size);
    
    return 0;
}