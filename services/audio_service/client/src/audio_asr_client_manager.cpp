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

#include "audio_asr_client_manager.h"
#include "audio_service_proxy.h"
#include "audio_log.h"
#include "client_fault_reporter.h"


namespace OHOS {
namespace AudioStandard {
AudioAsrClientManager &AudioAsrClientManager::GetInstance()
{
    static AudioAsrClientManager instance;
    return instance;
}

int32_t AudioAsrClientManager::SetAsrAecMode(const AsrAecMode asrAecMode)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t ret = gasp->SetAsrAecMode(static_cast<int32_t>(asrAecMode));
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAsrAecMode failed"));
    return ret;
}

int32_t AudioAsrClientManager::GetAsrAecMode(AsrAecMode &asrAecMode)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t mode = 0;
    int32_t ret = gasp->GetAsrAecMode(mode);
    CHECK_AND_RETURN_RET(ret == 0, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetAsrAecMode failed"));
    asrAecMode = static_cast<AsrAecMode>(mode);
    return 0;
}

int32_t AudioAsrClientManager::SetAsrNoiseSuppressionMode(const AsrNoiseSuppressionMode asrNoiseSuppressionMode)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t ret = gasp->SetAsrNoiseSuppressionMode(static_cast<int32_t>(asrNoiseSuppressionMode));
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAsrNoiseSuppressionMode failed"));
    return ret;
}

int32_t AudioAsrClientManager::GetAsrNoiseSuppressionMode(AsrNoiseSuppressionMode &asrNoiseSuppressionMode)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t mode = 0;
    int32_t ret = gasp->GetAsrNoiseSuppressionMode(mode);
    CHECK_AND_RETURN_RET(ret == 0, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetAsrNoiseSuppressionMode failed"));
    asrNoiseSuppressionMode = static_cast<AsrNoiseSuppressionMode>(mode);
    return 0;
}

int32_t AudioAsrClientManager::SetAsrWhisperDetectionMode(const AsrWhisperDetectionMode asrWhisperDetectionMode)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t ret = gasp->SetAsrWhisperDetectionMode(static_cast<int32_t>(asrWhisperDetectionMode));
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAsrWhisperDetectionMode failed"));
    return ret;
}

int32_t AudioAsrClientManager::GetAsrWhisperDetectionMode(AsrWhisperDetectionMode &asrWhisperDetectionMode)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t mode = 0;
    int32_t ret = gasp->GetAsrWhisperDetectionMode(mode);
    CHECK_AND_RETURN_RET(ret == 0, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetAsrWhisperDetectionMode failed"));
    asrWhisperDetectionMode = static_cast<AsrWhisperDetectionMode>(mode);
    return 0;
}

int32_t AudioAsrClientManager::SetAsrVoiceControlMode(const AsrVoiceControlMode asrVoiceControlMode, bool on)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t ret = gasp->SetAsrVoiceControlMode(static_cast<int32_t>(asrVoiceControlMode), on);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAsrVoiceControlMode failed"));
    return ret;
}

int32_t AudioAsrClientManager::SetAsrVoiceMuteMode(const AsrVoiceMuteMode asrVoiceMuteMode, bool on)
{
    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE,
        0, __FUNCTION__, "Audio service unavailable."));
    int32_t ret = gasp->SetAsrVoiceMuteMode(static_cast<int32_t>(asrVoiceMuteMode), on);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetAsrVoiceMuteMode failed"));
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
