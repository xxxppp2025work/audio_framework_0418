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

#include "OHAudioDeviceEnhanceManager.h"

#include <algorithm>
#include <mutex>
#include <unistd.h>

#include "audio_common_log.h"
#include "audio_device_enhance_manager.h"
#include "audio_errors.h"

namespace {
const size_t MAX_VALID_SIZE = 128;
std::mutex g_callbackMutex;
std::vector<std::shared_ptr<OHOS::AudioStandard::OHAudioOutputDeviceEnhancedChangeCallback>> g_outputCallbacks;
std::vector<std::shared_ptr<OHOS::AudioStandard::OHAudioInputDeviceEnhancedChangeCallback>> g_inputCallbacks;

static OH_AudioCommon_Result ConvertResult(int32_t ret)
{
    if (ret == SUCCESS) {
        return AUDIOCOMMON_RESULT_SUCCESS;
    }
    if (ret == ERR_INVALID_PARAM) {
        return AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM;
    }
    return AUDIOCOMMON_RESULT_ERROR_SYSTEM;
}

// Convert C opaque handle to internal singleton type.
static OHOS::AudioStandard::AudioDeviceEnhanceManager *ConvertEnhanceManager(OH_AudioDeviceEnhanceManager *manager)
{
    return reinterpret_cast<OHOS::AudioStandard::AudioDeviceEnhanceManager *>(manager);
}

// Convert C device descriptor wrapper to shared_ptr descriptor used by routing manager.
static std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor> ConvertDevice(OH_AudioDeviceDescriptor *desc)
{
    if (desc == nullptr) {
        return nullptr;
    }
    auto ohDesc = reinterpret_cast<OHOS::AudioStandard::OHAudioDeviceDescriptor *>(desc);
    return ohDesc->GetAudioDeviceDescriptor();
}

// Convert internal descriptor list to C descriptor array.
// Returned array must be released by OH_AudioDeviceEnhanceManager_ReleaseDevices.
static OH_AudioDeviceDescriptorArray *ConvertDesc(
    const std::vector<std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor>> &desc)
{
    size_t size = desc.size();
    if (size == 0 || size >= MAX_VALID_SIZE) {
        return nullptr;
    }

    auto *array = static_cast<OH_AudioDeviceDescriptorArray *>(malloc(sizeof(OH_AudioDeviceDescriptorArray)));
    if (array == nullptr) {
        return nullptr;
    }
    array->size = 0;
    array->descriptors = static_cast<OH_AudioDeviceDescriptor **>(
        malloc(sizeof(OH_AudioDeviceDescriptor *) * size));
    if (array->descriptors == nullptr) {
        free(array);
        return nullptr;
    }
    uint32_t index = 0;
    for (const auto &d : desc) {
        array->descriptors[index] = reinterpret_cast<OH_AudioDeviceDescriptor *>(
            new OHOS::AudioStandard::OHAudioDeviceDescriptor(d));
        if (array->descriptors[index] == nullptr) {
            for (uint32_t i = 0; i < index; i++) {
                delete reinterpret_cast<OHOS::AudioStandard::OHAudioDeviceDescriptor *>(array->descriptors[i]);
            }
            free(array->descriptors);
            free(array);
            return nullptr;
        }
        index++;
        array->size = index;
    }
    return array;
}
} // namespace

OH_AudioCommon_Result OH_AudioManager_GetAudioDeviceEnhanceManager(
    OH_AudioDeviceEnhanceManager **audioDeviceEnhanceManager)
{
    CHECK_AND_RETURN_RET_LOG(audioDeviceEnhanceManager != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "audioDeviceEnhanceManager is nullptr");
    *audioDeviceEnhanceManager =
        reinterpret_cast<OH_AudioDeviceEnhanceManager *>(&OHOS::AudioStandard::AudioDeviceEnhanceManager::GetInstance());
    return AUDIOCOMMON_RESULT_SUCCESS;
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, bool *supported)
{
    auto *manager = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(manager != nullptr && supported != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "invalid params");
    int32_t ret = manager->IsEnhancedRoutingSupported(supported);
    return ConvertResult(ret);
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_SelectOutputDevice(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, OH_AudioDeviceDescriptor *deviceDescriptor)
{
    auto *manager = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(manager != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    int32_t ret = manager->SelectOutputDevice(ConvertDevice(deviceDescriptor));
    return ConvertResult(ret);
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_SelectInputDevice(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, OH_AudioDeviceDescriptor *deviceDescriptor)
{
    auto *manager = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(manager != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    int32_t ret = manager->SelectInputDevice(ConvertDevice(deviceDescriptor));
    return ConvertResult(ret);
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_SelectOutputDeviceForAudioRenderer(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, OH_AudioRenderer *renderer,
    OH_AudioDeviceDescriptor *deviceDescriptor)
{
    // Keep compatibility with current stack: validate renderer and reuse app-level route selection.
    CHECK_AND_RETURN_RET_LOG(renderer != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "renderer is nullptr");
    return OH_AudioDeviceEnhanceManager_SelectOutputDevice(audioDeviceEnhanceManager, deviceDescriptor);
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_SelectInputDeviceForAudioCapturer(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, OH_AudioCapturer *capturer,
    OH_AudioDeviceDescriptor *deviceDescriptor)
{
    // Keep compatibility with current stack: validate capturer and reuse app-level route selection.
    CHECK_AND_RETURN_RET_LOG(capturer != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "capturer is nullptr");
    return OH_AudioDeviceEnhanceManager_SelectInputDevice(audioDeviceEnhanceManager, deviceDescriptor);
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_RegisterCurrentOutputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback callback)
{
    auto *manager = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(manager != nullptr && callback != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "invalid params");
    auto outCb = std::make_shared<OHOS::AudioStandard::OHAudioOutputDeviceEnhancedChangeCallback>(callback);
    CHECK_AND_RETURN_RET_LOG(outCb != nullptr, AUDIOCOMMON_RESULT_ERROR_NO_MEMORY, "alloc callback failed");
    int32_t ret = manager->SetCurrentOutputDeviceChangeCallback(outCb);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, AUDIOCOMMON_RESULT_ERROR_SYSTEM, "register callback failed: %{public}d", ret);
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    g_outputCallbacks.push_back(outCb);
    return AUDIOCOMMON_RESULT_SUCCESS;
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_UnregisterCurrentOutputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback callback)
{
    auto *manager = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(manager != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    if (callback == nullptr) {
        int32_t ret = manager->UnsetCurrentOutputDeviceChangeCallback(nullptr);
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        g_outputCallbacks.clear();
        return ret == SUCCESS ? AUDIOCOMMON_RESULT_SUCCESS : AUDIOCOMMON_RESULT_ERROR_SYSTEM;
    }

    std::shared_ptr<OHOS::AudioStandard::OHAudioOutputDeviceEnhancedChangeCallback> target = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        auto it = std::find_if(g_outputCallbacks.begin(), g_outputCallbacks.end(),
            [&](const std::shared_ptr<OHOS::AudioStandard::OHAudioOutputDeviceEnhancedChangeCallback> &item) {
                return item->GetCallback() == callback;
            });
        CHECK_AND_RETURN_RET_LOG(it != g_outputCallbacks.end(), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
            "callback not found");
        target = *it;
    }

    int32_t ret = manager->UnsetCurrentOutputDeviceChangeCallback(target);
    if (ret == SUCCESS) {
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        auto it = std::find_if(g_outputCallbacks.begin(), g_outputCallbacks.end(),
            [&](const std::shared_ptr<OHOS::AudioStandard::OHAudioOutputDeviceEnhancedChangeCallback> &item) {
                return item->GetCallback() == callback;
            });
        if (it != g_outputCallbacks.end()) {
            g_outputCallbacks.erase(it);
        }
        return AUDIOCOMMON_RESULT_SUCCESS;
    }
    return AUDIOCOMMON_RESULT_ERROR_SYSTEM;
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_RegisterCurrentInputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback callback)
{
    auto *manager = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(manager != nullptr && callback != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "invalid params");
    auto inCb = std::make_shared<OHOS::AudioStandard::OHAudioInputDeviceEnhancedChangeCallback>(callback);
    CHECK_AND_RETURN_RET_LOG(inCb != nullptr, AUDIOCOMMON_RESULT_ERROR_NO_MEMORY, "alloc callback failed");
    int32_t ret = manager->SetCurrentInputDeviceChangeCallback(inCb);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, AUDIOCOMMON_RESULT_ERROR_SYSTEM, "register callback failed: %{public}d", ret);
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    g_inputCallbacks.push_back(inCb);
    return AUDIOCOMMON_RESULT_SUCCESS;
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_UnregisterCurrentInputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback callback)
{
    auto *manager = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(manager != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    if (callback == nullptr) {
        int32_t ret = manager->UnsetCurrentInputDeviceChangeCallback(nullptr);
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        g_inputCallbacks.clear();
        return ret == SUCCESS ? AUDIOCOMMON_RESULT_SUCCESS : AUDIOCOMMON_RESULT_ERROR_SYSTEM;
    }

    std::shared_ptr<OHOS::AudioStandard::OHAudioInputDeviceEnhancedChangeCallback> target = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        auto it = std::find_if(g_inputCallbacks.begin(), g_inputCallbacks.end(),
            [&](const std::shared_ptr<OHOS::AudioStandard::OHAudioInputDeviceEnhancedChangeCallback> &item) {
                return item->GetCallback() == callback;
            });
        CHECK_AND_RETURN_RET_LOG(it != g_inputCallbacks.end(), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
            "callback not found");
        target = *it;
    }

    int32_t ret = manager->UnsetCurrentInputDeviceChangeCallback(target);
    if (ret == SUCCESS) {
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        auto it = std::find_if(g_inputCallbacks.begin(), g_inputCallbacks.end(),
            [&](const std::shared_ptr<OHOS::AudioStandard::OHAudioInputDeviceEnhancedChangeCallback> &item) {
                return item->GetCallback() == callback;
            });
        if (it != g_inputCallbacks.end()) {
            g_inputCallbacks.erase(it);
        }
        return AUDIOCOMMON_RESULT_SUCCESS;
    }
    return AUDIOCOMMON_RESULT_ERROR_SYSTEM;
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_ReleaseDevices(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceDescriptorArray *audioDeviceDescriptorArray)
{
    CHECK_AND_RETURN_RET_LOG(audioDeviceEnhanceManager != nullptr && audioDeviceDescriptorArray != nullptr,
        AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "invalid params");
    for (uint32_t i = 0; i < audioDeviceDescriptorArray->size; i++) {
        delete reinterpret_cast<OHOS::AudioStandard::OHAudioDeviceDescriptor *>(audioDeviceDescriptorArray->descriptors[i]);
        audioDeviceDescriptorArray->descriptors[i] = nullptr;
    }
    free(audioDeviceDescriptorArray->descriptors);
    audioDeviceDescriptorArray->descriptors = nullptr;
    free(audioDeviceDescriptorArray);
    return AUDIOCOMMON_RESULT_SUCCESS;
}

namespace OHOS {
namespace AudioStandard {

void OHAudioOutputDeviceEnhancedChangeCallback::OnPreferredOutputDeviceUpdated(
    const CurrentOutputDeviceChangedEvent &event)
{
    CHECK_AND_RETURN_LOG(callback_ != nullptr, "callback is nullptr");
    auto *array = ConvertDesc(event.devices);
    CHECK_AND_RETURN_LOG(array != nullptr, "convert desc failed");
    callback_(array, static_cast<OH_AudioStream_DeviceChangeReason>(event.changeReason),
        static_cast<OH_AudioDeviceEnhanceManager_OutputDeviceChangeRecommendedAction>(event.recommendedAction));
}

void OHAudioInputDeviceEnhancedChangeCallback::OnPreferredInputDeviceUpdated(
    const CurrentInputDeviceChangedEvent &event)
{
    CHECK_AND_RETURN_LOG(callback_ != nullptr, "callback is nullptr");
    auto *array = ConvertDesc(event.devices);
    CHECK_AND_RETURN_LOG(array != nullptr, "convert desc failed");
    callback_(array, static_cast<OH_AudioStream_DeviceChangeReason>(event.changeReason));
}
} // namespace AudioStandard
} // namespace OHOS
