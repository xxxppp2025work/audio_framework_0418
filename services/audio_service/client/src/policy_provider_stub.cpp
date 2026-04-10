/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "PolicyProviderStub"
#endif

#include "policy_provider_stub.h"
#include "audio_service_log.h"
#include "audio_errors.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
namespace {
inline int32_t ReturnPolicyServiceWorkerUnavailable(uint32_t faultCode, const std::string &funcName,
    const std::string &extraInfo)
{
    return ReturnClientFault(faultCode, ERR_OPERATION_FAILED, funcName, extraInfo);
}

inline int32_t ReturnPolicyWorkerLegacyResult(uint32_t faultCode, int32_t ret, const std::string &funcName,
    const std::string &extraInfo)
{
    if (ret != SUCCESS) {
        return ReportClientFaultAndReturnLegacy(faultCode, ret, funcName, extraInfo);
    }
    return ret;
}
}

PolicyProviderWrapper::~PolicyProviderWrapper()
{
    policyWorker_ = nullptr;
}

PolicyProviderWrapper::PolicyProviderWrapper(IPolicyProvider *policyWorker) : policyWorker_(policyWorker)
{
}

int32_t PolicyProviderWrapper::GetProcessDeviceInfo(const AudioProcessConfig &config, bool lockFlag,
    AudioDeviceDescriptor &deviceInfo)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->GetProcessDeviceInfo(config, lockFlag, deviceInfo);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "GetProcessDeviceInfo failed");
}

int32_t PolicyProviderWrapper::GetRemoteDeviceName(const std::string &deviceId, std::string &deviceName)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->GetRemoteDeviceName(deviceId, deviceName);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "GetRemoteDeviceName failed");
}

int32_t PolicyProviderWrapper::InitSharedVolume(std::shared_ptr<AudioSharedMemory> &buffer)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->InitSharedVolume(buffer);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CREATE_EXECUTE_FAIL, ret, __FUNCTION__,
        "InitSharedVolume failed");
}

int32_t PolicyProviderWrapper::NotifyCapturerAdded(const AudioCapturerInfo &capturerInfo,
    const AudioStreamInfo &streamInfo, uint32_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CALLBACK_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->NotifyCapturerAdded(capturerInfo, streamInfo, sessionId);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CALLBACK_EXECUTE_FAIL, ret, __FUNCTION__,
        "NotifyCapturerAdded failed");
}

int32_t PolicyProviderWrapper::NotifyWakeUpCapturerRemoved()
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CALLBACK_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->NotifyWakeUpCapturerRemoved();
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CALLBACK_EXECUTE_FAIL, ret, __FUNCTION__,
        "NotifyWakeUpCapturerRemoved failed");
}

int32_t PolicyProviderWrapper::IsAbsVolumeSupported(bool &isSupported)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    isSupported = policyWorker_->IsAbsVolumeSupported();
    return SUCCESS;
}

int32_t PolicyProviderWrapper::OffloadGetRenderPosition(uint32_t &delayValue, uint64_t &sendDataSize,
    uint32_t &timeStamp)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->OffloadGetRenderPosition(delayValue, sendDataSize, timeStamp);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "OffloadGetRenderPosition failed");
}

int32_t PolicyProviderWrapper::NearlinkGetRenderPosition(uint32_t &delayValue)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->NearlinkGetRenderPosition(delayValue);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "NearlinkGetRenderPosition failed");
}

int32_t PolicyProviderWrapper::GetAndSaveClientType(uint32_t uid, const std::string &bundleName)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->GetAndSaveClientType(uid, bundleName);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "GetAndSaveClientType failed");
}

int32_t PolicyProviderWrapper::GetMaxRendererInstances(int32_t &maxInstances)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    maxInstances = policyWorker_->GetMaxRendererInstances();
    return SUCCESS;
}

int32_t PolicyProviderWrapper::IsSupportInnerCaptureOffload(bool &isSupported)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    isSupported = policyWorker_->IsSupportInnerCaptureOffload();
    return SUCCESS;
}

int32_t PolicyProviderWrapper::NotifyCapturerRemoved(uint64_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CALLBACK_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->NotifyCapturerRemoved(sessionId);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CALLBACK_EXECUTE_FAIL, ret, __FUNCTION__,
        "NotifyCapturerRemoved failed");
}

int32_t PolicyProviderWrapper::LoadModernInnerCapSink(int32_t innerCapId)
{
#ifdef HAS_FEATURE_INNERCAPTURER
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->LoadModernInnerCapSink(innerCapId);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "LoadModernInnerCapSink failed");
#else
    (void)innerCapId;
    return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, AUDIO_ERR,
        __FUNCTION__, "inner capturer feature is not supported");
#endif
}

int32_t PolicyProviderWrapper::UnloadModernInnerCapSink(int32_t innerCapId)
{
#ifdef HAS_FEATURE_INNERCAPTURER
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->UnloadModernInnerCapSink(innerCapId);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "UnloadModernInnerCapSink failed");
#else
    (void)innerCapId;
    return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, AUDIO_ERR,
        __FUNCTION__, "inner capturer feature is not supported");
#endif
}

int32_t PolicyProviderWrapper::LoadModernOffloadCapSource()
{
#ifdef HAS_FEATURE_INNERCAPTURER
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->LoadModernOffloadCapSource();
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "LoadModernOffloadCapSource failed");
#else
    return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, AUDIO_ERR,
        __FUNCTION__, "inner capturer feature is not supported");
#endif
}

int32_t PolicyProviderWrapper::UnloadModernOffloadCapSource()
{
#ifdef HAS_FEATURE_INNERCAPTURER
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->UnloadModernOffloadCapSource();
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "UnloadModernOffloadCapSource failed");
#else
    return ReportClientFaultAndReturnLegacy(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, AUDIO_ERR,
        __FUNCTION__, "inner capturer feature is not supported");
#endif
}

int32_t PolicyProviderWrapper::ClearAudioFocusBySessionID(int32_t sessionID)
{
    CHECK_AND_RETURN_RET_LOG(policyWorker_ != nullptr, ReturnPolicyServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "policyWorker_ is null"),
        "policyWorker_ is null");
    int32_t ret = policyWorker_->ClearAudioFocusBySessionID(sessionID);
    return ReturnPolicyWorkerLegacyResult(AudioFaultCode::CTRL_RELEASE_EXECUTE_FAIL, ret, __FUNCTION__,
        "ClearAudioFocusBySessionID failed");
}
} // namespace AudioStandard
} // namespace OHOS
