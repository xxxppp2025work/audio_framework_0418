/*
 * Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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
#define LOG_TAG "CoreServiceProviderStub"
#endif

#include "core_service_provider_stub.h"
#include "audio_service_log.h"
#include "audio_errors.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
namespace {
inline int32_t ReturnCoreServiceWorkerUnavailable(uint32_t faultCode, const std::string &funcName,
    const std::string &extraInfo)
{
    return ReturnClientFault(faultCode, ERR_OPERATION_FAILED, funcName, extraInfo);
}

inline int32_t ReturnCoreServiceWorkerLegacyResult(uint32_t faultCode, int32_t ret, const std::string &funcName,
    const std::string &extraInfo)
{
    if (ret != SUCCESS) {
        return ReportClientFaultAndReturnLegacy(faultCode, ret, funcName, extraInfo);
    }
    return ret;
}
}

CoreServiceProviderWrapper::~CoreServiceProviderWrapper()
{
    coreServiceWorker_ = nullptr;
}

CoreServiceProviderWrapper::CoreServiceProviderWrapper(ICoreServiceProvider *coreServiceWorker)
    : coreServiceWorker_(coreServiceWorker)
{
}

int32_t CoreServiceProviderWrapper::UpdateSessionOperation(uint32_t sessionId, uint32_t operation, uint32_t opMsg,
    bool needRemoveFromMap)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    int32_t ret = coreServiceWorker_->UpdateSessionOperation(sessionId, static_cast<SessionOperation>(operation),
        static_cast<SessionOperationMsg>(opMsg), needRemoveFromMap);
    return ReturnCoreServiceWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "UpdateSessionOperation failed");
}

int32_t CoreServiceProviderWrapper::ReloadCaptureSession(uint32_t sessionId, uint32_t operation)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    int32_t ret = coreServiceWorker_->ReloadCaptureSession(sessionId, static_cast<SessionOperation>(operation));
    return ReturnCoreServiceWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "ReloadCaptureSession failed");
}

int32_t CoreServiceProviderWrapper::SetDefaultOutputDevice(int32_t defaultOutputDevice,
    uint32_t sessionID, int32_t streamUsage, bool isRunning, bool skipForce)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    int32_t ret = coreServiceWorker_->SetDefaultOutputDevice(static_cast<DeviceType>(defaultOutputDevice), sessionID,
        static_cast<StreamUsage>(streamUsage), isRunning, skipForce);
    return ReturnCoreServiceWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetDefaultOutputDevice failed");
}

int32_t CoreServiceProviderWrapper::GetAdapterNameBySessionId(uint32_t sessionID, std::string& name)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    name = coreServiceWorker_->GetAdapterNameBySessionId(sessionID);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::GetModuleNameBySessionId(uint32_t sessionID, std::string& name)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    name = coreServiceWorker_->GetModuleNameBySessionId(sessionID);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::GetProcessDeviceInfoBySessionId(uint32_t sessionId,
    AudioDeviceDescriptor &deviceInfo, AudioStreamInfo &streamInfo, bool &isUltraFast, bool isReloadProcess)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    int32_t ret = coreServiceWorker_->GetProcessDeviceInfoBySessionId(sessionId, deviceInfo, streamInfo, isUltraFast,
        isReloadProcess);
    return ReturnCoreServiceWorkerLegacyResult(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "GetProcessDeviceInfoBySessionId failed");
}

int32_t CoreServiceProviderWrapper::GenerateSessionId(uint32_t &sessionId)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    sessionId = coreServiceWorker_->GenerateSessionId();
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::SetWakeUpAudioCapturerFromAudioServer(
    const AudioProcessConfig &config, int32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    ret = coreServiceWorker_->SetWakeUpAudioCapturerFromAudioServer(config);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::GetPaIndexByPortName(const std::string &portName, uint32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    ret = coreServiceWorker_->GetPaIndexByPortName(portName);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::A2dpOffloadGetRenderPosition(uint32_t &delayValue, uint64_t &sendDataSize,
                                                                 uint32_t &timeStamp, int32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    ret = coreServiceWorker_->A2dpOffloadGetRenderPosition(delayValue, sendDataSize, timeStamp);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::SetRendererTarget(uint32_t target, uint32_t lastTarget,
    uint32_t sessionId, int32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "Injector::coreServiceWorker_ is null"),
        "Injector::coreServiceWorker_ is null");
    ret = coreServiceWorker_->SetRendererTarget(static_cast<RenderTarget>(target),
        static_cast<RenderTarget>(lastTarget), sessionId);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::StartInjection(uint32_t streamId, int32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_START_SERVICE_UNAVAILABLE, __FUNCTION__, "Injector::coreServiceWorker_ is null"),
        "Injector::coreServiceWorker_ is null");
    ret = coreServiceWorker_->StartInjection(streamId);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::RemoveIdForInjector(uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_RELEASE_SERVICE_UNAVAILABLE, __FUNCTION__, "Injector::coreServiceWorker_ is null"),
        "Injector::coreServiceWorker_ is null");
    coreServiceWorker_->RemoveIdForInjector(streamId);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::ReleaseCaptureInjector()
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_RELEASE_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    coreServiceWorker_->ReleaseCaptureInjector();
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::RebuildCaptureInjector(uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, __FUNCTION__, "Injector::coreServiceWorker_ is null"),
        "Injector::coreServiceWorker_ is null");
    coreServiceWorker_->RebuildCaptureInjector(streamId);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::OnCheckActiveMusicTime(const std::string &reason)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    coreServiceWorker_->OnCheckActiveMusicTime(reason);
    return SUCCESS;
}

int32_t CoreServiceProviderWrapper::CaptureConcurrentCheck(const uint32_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    int32_t ret = coreServiceWorker_->CaptureConcurrentCheck(sessionId);
    return ReturnCoreServiceWorkerLegacyResult(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
        "CaptureConcurrentCheck failed");
}

int32_t CoreServiceProviderWrapper::SetCapturerMuteHint(uint32_t sessionId, bool mute)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceWorker_ != nullptr, ReturnCoreServiceWorkerUnavailable(
        AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, __FUNCTION__, "coreServiceWorker_ is null"),
        "coreServiceWorker_ is null");
    int32_t ret = coreServiceWorker_->SetCapturerMuteHint(sessionId, mute);
    return ReturnCoreServiceWorkerLegacyResult(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ret, __FUNCTION__,
        "SetCapturerMuteHint failed");
}
} // namespace AudioStandard
} // namespace OHOS
