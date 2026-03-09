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
#include <unistd.h>

#include "audio_common_log.h"
#include "audio_errors.h"
#include "audio_routing_client_manager.h"
#include "audio_devices_client_manager.h"

namespace {
const size_t MAX_VALID_SIZE = 128;
const int32_t APP_SELECT_INDEPENDENT = 1;

// Convert C opaque handle to internal singleton type.
static OHOS::AudioStandard::OHAudioDeviceEnhanceManager *ConvertEnhanceManager(OH_AudioDeviceEnhanceManager *manager)
{
    return reinterpret_cast<OHOS::AudioStandard::OHAudioDeviceEnhanceManager *>(manager);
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
}

OH_AudioCommon_Result OH_AudioManager_GetAudioDeviceEnhanceManager(
    OH_AudioDeviceEnhanceManager **audioDeviceEnhanceManager)
{
    CHECK_AND_RETURN_RET_LOG(audioDeviceEnhanceManager != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "audioDeviceEnhanceManager is nullptr");
    *audioDeviceEnhanceManager =
        reinterpret_cast<OH_AudioDeviceEnhanceManager *>(OHOS::AudioStandard::OHAudioDeviceEnhanceManager::GetInstance());
    return AUDIOCOMMON_RESULT_SUCCESS;
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_IsEnhancedRoutingSupported(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, bool *supported)
{
    auto *mgr = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(mgr != nullptr && supported != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "invalid params");
    return static_cast<OH_AudioCommon_Result>(mgr->IsEnhancedRoutingSupported(supported));
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_SelectOutputDevice(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, OH_AudioDeviceDescriptor *deviceDescriptor)
{
    auto *mgr = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(mgr != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    return static_cast<OH_AudioCommon_Result>(mgr->SelectOutputDevice(ConvertDevice(deviceDescriptor)));
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_SelectInputDevice(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager, OH_AudioDeviceDescriptor *deviceDescriptor)
{
    auto *mgr = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(mgr != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    return static_cast<OH_AudioCommon_Result>(mgr->SelectInputDevice(ConvertDevice(deviceDescriptor)));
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
    auto *mgr = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(mgr != nullptr && callback != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "invalid params");
    return static_cast<OH_AudioCommon_Result>(mgr->RegisterCurrentOutputDeviceChangeCallback(callback));
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_UnregisterCurrentOutputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback callback)
{
    auto *mgr = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(mgr != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    return static_cast<OH_AudioCommon_Result>(mgr->UnregisterCurrentOutputDeviceChangeCallback(callback));
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_RegisterCurrentInputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback callback)
{
    auto *mgr = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(mgr != nullptr && callback != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "invalid params");
    return static_cast<OH_AudioCommon_Result>(mgr->RegisterCurrentInputDeviceChangeCallback(callback));
}

OH_AudioCommon_Result OH_AudioDeviceEnhanceManager_UnregisterCurrentInputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager *audioDeviceEnhanceManager,
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback callback)
{
    auto *mgr = ConvertEnhanceManager(audioDeviceEnhanceManager);
    CHECK_AND_RETURN_RET_LOG(mgr != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "manager is nullptr");
    return static_cast<OH_AudioCommon_Result>(mgr->UnregisterCurrentInputDeviceChangeCallback(callback));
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

OHAudioDeviceEnhanceManager *OHAudioDeviceEnhanceManager::GetInstance()
{
    static OHAudioDeviceEnhanceManager manager;
    return &manager;
}

int32_t OHAudioDeviceEnhanceManager::IsEnhancedRoutingSupported(bool *supported)
{
    CHECK_AND_RETURN_RET_LOG(supported != nullptr, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM, "supported is nullptr");
    *supported = true;
    return AUDIOCOMMON_RESULT_SUCCESS;
}

int32_t OHAudioDeviceEnhanceManager::SelectOutputDevice(std::shared_ptr<AudioDeviceDescriptor> desc)
{
    int32_t uid = static_cast<int32_t>(getuid());
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr, ERR_OPERATION_FAILED, "create renderer filter failed");
    audioRendererFilter->uid = uid;
    return AudioDevicesClientManager::GetInstance().SelectOutputDevice(
        audioRendererFilter, audioDeviceDescriptors, APP_SELECT_INDEPENDENT);
}

int32_t OHAudioDeviceEnhanceManager::SelectInputDevice(std::shared_ptr<AudioDeviceDescriptor> desc)
{
    int32_t uid = static_cast<int32_t>(getuid());
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioCapturerFilter> audioCapturerFilter = new(std::nothrow) AudioCapturerFilter();
    CHECK_AND_RETURN_RET_LOG(audioCapturerFilter != nullptr, ERR_OPERATION_FAILED, "create capturer filter failed");
    audioCapturerFilter->uid = uid;
    audioCapturerFilter->audioDeviceSelectMode = APP_SELECT_INDEPENDENT;
    return AudioDevicesClientManager::GetInstance().SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
}

int32_t OHAudioDeviceEnhanceManager::RegisterCurrentOutputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback callback)
{
    auto outCb = std::make_shared<OHAudioOutputDeviceEnhancedChangeCallback>(callback);
    CHECK_AND_RETURN_RET_LOG(outCb != nullptr, AUDIOCOMMON_RESULT_ERROR_NO_MEMORY, "alloc callback failed");
    int32_t uid = static_cast<int32_t>(getuid());
    int32_t ret = AudioRoutingClientManager::GetInstance().SetAudioEnhancePreferredOutputDeviceChangeCallback(outCb, uid);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, AUDIOCOMMON_RESULT_ERROR_SYSTEM, "register callback failed: %{public}d", ret);
    outputCallbacks_.push_back(outCb);
    return AUDIOCOMMON_RESULT_SUCCESS;
}

int32_t OHAudioDeviceEnhanceManager::UnregisterCurrentOutputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager_CurrentOutputDeviceChangedCallback callback)
{
    if (callback == nullptr) {
        int32_t ret = AudioRoutingClientManager::GetInstance().UnsetAudioEnhancePreferredOutputDeviceChangeCallback(nullptr);
        outputCallbacks_.clear();
        return ret == SUCCESS ? AUDIOCOMMON_RESULT_SUCCESS : AUDIOCOMMON_RESULT_ERROR_SYSTEM;
    }
    auto it = std::find_if(outputCallbacks_.begin(), outputCallbacks_.end(),
        [&](const std::shared_ptr<OHAudioOutputDeviceEnhancedChangeCallback> &item) {
            return item->GetCallback() == callback;
        });
    CHECK_AND_RETURN_RET_LOG(it != outputCallbacks_.end(), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "callback not found");
    int32_t ret = AudioRoutingClientManager::GetInstance().UnsetAudioEnhancePreferredOutputDeviceChangeCallback(*it);
    if (ret == SUCCESS) {
        outputCallbacks_.erase(it);
        return AUDIOCOMMON_RESULT_SUCCESS;
    }
    return AUDIOCOMMON_RESULT_ERROR_SYSTEM;
}

int32_t OHAudioDeviceEnhanceManager::RegisterCurrentInputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback callback)
{
    auto inCb = std::make_shared<OHAudioInputDeviceEnhancedChangeCallback>(callback);
    CHECK_AND_RETURN_RET_LOG(inCb != nullptr, AUDIOCOMMON_RESULT_ERROR_NO_MEMORY, "alloc callback failed");
    int32_t ret = AudioRoutingClientManager::GetInstance().SetAudioEnhancePreferredInputDeviceChangeCallback(inCb);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, AUDIOCOMMON_RESULT_ERROR_SYSTEM, "register callback failed: %{public}d", ret);
    inputCallbacks_.push_back(inCb);
    return AUDIOCOMMON_RESULT_SUCCESS;
}

int32_t OHAudioDeviceEnhanceManager::UnregisterCurrentInputDeviceChangeCallback(
    OH_AudioDeviceEnhanceManager_CurrentInputDeviceChangedCallback callback)
{
    if (callback == nullptr) {
        int32_t ret = AudioRoutingClientManager::GetInstance().UnsetAudioEnhancePreferredInputDeviceChangeCallback(nullptr);
        inputCallbacks_.clear();
        return ret == SUCCESS ? AUDIOCOMMON_RESULT_SUCCESS : AUDIOCOMMON_RESULT_ERROR_SYSTEM;
    }
    auto it = std::find_if(inputCallbacks_.begin(), inputCallbacks_.end(),
        [&](const std::shared_ptr<OHAudioInputDeviceEnhancedChangeCallback> &item) {
            return item->GetCallback() == callback;
        });
    CHECK_AND_RETURN_RET_LOG(it != inputCallbacks_.end(), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM,
        "callback not found");
    int32_t ret = AudioRoutingClientManager::GetInstance().UnsetAudioEnhancePreferredInputDeviceChangeCallback(*it);
    if (ret == SUCCESS) {
        inputCallbacks_.erase(it);
        return AUDIOCOMMON_RESULT_SUCCESS;
    }
    return AUDIOCOMMON_RESULT_ERROR_SYSTEM;
}
} // namespace AudioStandard
} // namespace OHOS
