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
#ifndef LOG_TAG
#define LOG_TAG "AudioManagerListenerStubImpl"
#endif

#include "audio_errors.h"
#include "audio_manager_listener_stub_impl.h"
#include "audio_service_log.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {

void AudioManagerListenerStubImpl::SetParameterCallback(const std::weak_ptr<AudioParameterCallback>& callback)
{
    callback_ = callback;
}

void AudioManagerListenerStubImpl::SetWakeupSourceCallback(const std::weak_ptr<WakeUpSourceCallback>& callback)
{
    wakeUpCallback_ = callback;
}

int32_t AudioManagerListenerStubImpl::OnAudioParameterChange(const std::string &networkId, int32_t key,
    const std::string& condition, const std::string& value)
{
    std::shared_ptr<AudioParameterCallback> cb = callback_.lock();
    if (cb != nullptr) {
        cb->OnAudioParameterChange(networkId, static_cast<AudioParamKey>(key), condition, value);
    } else {
        AUDIO_WARNING_LOG("AudioRingerModeUpdateListenerStub: callback_ is nullptr");
    }
    return SUCCESS;
}

int32_t AudioManagerListenerStubImpl::OnCapturerState(bool isActive)
{
    std::shared_ptr<WakeUpSourceCallback> cb = wakeUpCallback_.lock();
    if (cb != nullptr) {
        cb->OnCapturerState(isActive);
    } else {
        AUDIO_WARNING_LOG("OnCapturerState error");
    }
    return SUCCESS;
}

int32_t AudioManagerListenerStubImpl::OnWakeupClose()
{
    std::shared_ptr<WakeUpSourceCallback> cb = wakeUpCallback_.lock();
    if (cb != nullptr) {
        cb->OnWakeupClose();
    } else {
        AUDIO_WARNING_LOG("OnWakeupClose error");
    }
    return SUCCESS;
}

} // namespace AudioStandard
} // namespace OHOS
