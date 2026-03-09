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

#include "audio_device_enhance_manager.h"

#include <unistd.h>
#include "audio_errors.h"
#include "audio_policy_manager.h"

namespace OHOS {
namespace AudioStandard {
namespace {
const int32_t APP_SELECT_INDEPENDENT = 1;
}

AudioDeviceEnhanceManager &AudioDeviceEnhanceManager::GetInstance()
{
    static AudioDeviceEnhanceManager manager;
    return manager;
}

int32_t AudioDeviceEnhanceManager::IsEnhancedRoutingSupported(bool *supported) const
{
    CHECK_AND_RETURN_RET_LOG(supported != nullptr, ERR_INVALID_PARAM, "supported is nullptr");
    *supported = true;
    return SUCCESS;
}

int32_t AudioDeviceEnhanceManager::SelectOutputDevice(const std::shared_ptr<AudioDeviceDescriptor> &desc) const
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr, ERR_OPERATION_FAILED, "create renderer filter failed");
    int32_t uid = static_cast<int32_t>(getuid());
    audioRendererFilter->uid = uid;
    
    return AudioPolicyManager::GetInstance().SelectOutputDevice(audioRendererFilter, audioDeviceDescriptors,
        APP_SELECT_INDEPENDENT);
}

int32_t AudioDeviceEnhanceManager::SelectOutputDeviceForAudioRenderer(const AudioRendererInfo &rendererInfo,
    const std::shared_ptr<AudioDeviceDescriptor> &desc) const
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr, ERR_OPERATION_FAILED, "create renderer filter failed");
    int32_t uid = static_cast<int32_t>(getuid());
    audioRendererFilter->uid = uid;
    audioRendererFilter->rendererInfo = rendererInfo;
    return AudioPolicyManager::GetInstance().SelectOutputDevice(audioRendererFilter, audioDeviceDescriptors,
        APP_SELECT_INDEPENDENT);
}

int32_t AudioDeviceEnhanceManager::SelectInputDevice(const std::shared_ptr<AudioDeviceDescriptor> &desc) const
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioCapturerFilter> audioCapturerFilter = new(std::nothrow) AudioCapturerFilter();
    CHECK_AND_RETURN_RET_LOG(audioCapturerFilter != nullptr, ERR_OPERATION_FAILED, "create capturer filter failed");
    int32_t uid = static_cast<int32_t>(getuid());
    audioCapturerFilter->uid = uid;
    audioCapturerFilter->audioDeviceSelectMode = APP_SELECT_INDEPENDENT;
    return AudioPolicyManager::GetInstance().SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
}

int32_t AudioDeviceEnhanceManager::SelectInputDeviceForAudioCapturer(const AudioCapturerInfo &capturerInfo,
    const std::shared_ptr<AudioDeviceDescriptor> &desc) const
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioCapturerFilter> audioCapturerFilter = new(std::nothrow) AudioCapturerFilter();
    CHECK_AND_RETURN_RET_LOG(audioCapturerFilter != nullptr, ERR_OPERATION_FAILED, "create capturer filter failed");
    int32_t uid = static_cast<int32_t>(getuid());
    audioCapturerFilter->uid = uid;
    audioCapturerFilter->capturerInfo = capturerInfo;
    audioCapturerFilter->audioDeviceSelectMode = APP_SELECT_INDEPENDENT;
    return AudioPolicyManager::GetInstance().SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
}

int32_t AudioDeviceEnhanceManager::SetCurrentOutputDeviceChangeCallback(
    const std::shared_ptr<AudioEnhancePreferredOutputDeviceChangeCallback> &callback) const
{
    int32_t uid = static_cast<int32_t>(getuid());
    return AudioPolicyManager::GetInstance().SetAudioEnhancePreferredOutputDeviceChangeCallback(callback, uid);
}

int32_t AudioDeviceEnhanceManager::UnsetCurrentOutputDeviceChangeCallback(
    const std::shared_ptr<AudioEnhancePreferredOutputDeviceChangeCallback> &callback) const
{
    return AudioPolicyManager::GetInstance().UnsetAudioEnhancePreferredOutputDeviceChangeCallback(callback);
}

int32_t AudioDeviceEnhanceManager::SetCurrentInputDeviceChangeCallback(
    const std::shared_ptr<AudioEnhancePreferredInputDeviceChangeCallback> &callback) const
{
    int32_t uid = static_cast<int32_t>(getuid());
    return AudioPolicyManager::GetInstance().SetAudioEnhancePreferredInputDeviceChangeCallback(callback, uid);
}

int32_t AudioDeviceEnhanceManager::UnsetCurrentInputDeviceChangeCallback(
    const std::shared_ptr<AudioEnhancePreferredInputDeviceChangeCallback> &callback) const
{
    return AudioPolicyManager::GetInstance().UnsetAudioEnhancePreferredInputDeviceChangeCallback(callback);
}
} // namespace AudioStandard
} // namespace OHOS
