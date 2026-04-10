/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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
#ifndef LOG_TAG
#define LOG_TAG "AudioAnahsManager"
#endif

#include "audio_errors.h"
#include "audio_policy_manager.h"
#include "audio_service_log.h"

#include "audio_anahs_manager.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
AudioAnahsManager *AudioAnahsManager::GetInstance()
{
    static AudioAnahsManager audioAnahsManager;
    return &audioAnahsManager;
}

int32_t AudioAnahsManager::SetAudioDeviceAnahsCallback(const std::shared_ptr<AudioDeviceAnahs> &callback)
{
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));
    int32_t ret = AudioPolicyManager::GetInstance().SetAudioDeviceAnahsCallback(callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetAudioDeviceAnahsCallback failed"));
    return ret;
}

int32_t AudioAnahsManager::UnsetAudioDeviceAnahsCallback()
{
    int32_t ret = AudioPolicyManager::GetInstance().UnsetAudioDeviceAnahsCallback();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetAudioDeviceAnahsCallback failed"));
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
