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
#include "audio_capturer.h"
#include "audio_policy_manager.h"
#include "audio_renderer.h"
#include "client_fault_reporter.h"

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

int32_t AudioDeviceEnhanceManager::IsEnhancedRoutingSupported(bool &supported)
{
    supported = AudioPolicyManager::GetInstance().IsEnhancedRoutingSupported();
    return SUCCESS;
}

int32_t AudioDeviceEnhanceManager::SelectOutputDevice(const std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    CHECK_AND_RETURN_RET(desc != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "desc is nullptr"));
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    CHECK_AND_RETURN_RET(audioRendererFilter != nullptr, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_FILTER_CREATE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
        "create renderer filter failed"));
    int32_t uid = static_cast<int32_t>(getuid());
    audioRendererFilter->uid = uid;

    int32_t ret = AudioPolicyManager::GetInstance().SelectOutputDevice(audioRendererFilter, audioDeviceDescriptors,
        APP_SELECT_INDEPENDENT);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectOutputDevice failed"));
    return ret;
}

int32_t AudioDeviceEnhanceManager::SelectInputDevice(const std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    CHECK_AND_RETURN_RET(desc != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "desc is nullptr"));
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors = { desc };
    sptr<AudioCapturerFilter> audioCapturerFilter = new(std::nothrow) AudioCapturerFilter();
    CHECK_AND_RETURN_RET(audioCapturerFilter != nullptr, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_FILTER_CREATE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
        "create capturer filter failed"));
    int32_t uid = static_cast<int32_t>(getuid());
    audioCapturerFilter->uid = uid;
    audioCapturerFilter->audioDeviceSelectMode = APP_SELECT_INDEPENDENT;
    int32_t ret = AudioPolicyManager::GetInstance().SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectInputDevice failed"));
    return ret;
}

int32_t AudioDeviceEnhanceManager::SelectOutputDeviceForAudioRenderer(
    std::shared_ptr<AudioRenderer> &renderer, const std::shared_ptr<AudioDeviceDescriptor> &desc) const
{
    CHECK_AND_RETURN_RET(renderer != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "renderer is nullptr"));
    CHECK_AND_RETURN_RET(desc != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "desc is nullptr"));
    int32_t ret = renderer->SelectOutputDevice(desc);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectOutputDeviceForAudioRenderer failed"));
    return ret;
}

int32_t AudioDeviceEnhanceManager::SelectInputDeviceForAudioCapturer(
    std::shared_ptr<AudioCapturer> &capturer, const std::shared_ptr<AudioDeviceDescriptor> &desc) const
{
    CHECK_AND_RETURN_RET(capturer != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "capturer is nullptr"));
    CHECK_AND_RETURN_RET(desc != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "desc is nullptr"));
    int32_t ret = capturer->SelectInputDevice(desc);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectInputDeviceForAudioCapturer failed"));
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
