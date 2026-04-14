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
#define LOG_TAG "CoreServiceHandler"
#endif

#include "core_service_handler.h"

#include "audio_fault_code.h"
#include "audio_errors.h"
#include "audio_common_log.h"
#include "server_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
namespace {
inline int32_t ReturnCoreHandlerFault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "CoreServiceHandler");
}

template<typename T>
inline T ReturnCoreHandlerDefaultFault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const T &defaultValue, const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnDefault<T>(faultCode, errCode, funcName, defaultValue, extraInfo,
        "CoreServiceHandler");
}

}

CoreServiceHandler& CoreServiceHandler::GetInstance()
{
    static CoreServiceHandler CoreServiceHandler;
    return CoreServiceHandler;
}

CoreServiceHandler::CoreServiceHandler()
{
    AUDIO_INFO_LOG("Ctor");
}

CoreServiceHandler::~CoreServiceHandler()
{
    iCoreServiceProvider_ = nullptr;
    AUDIO_INFO_LOG("Dtor");
}

int32_t CoreServiceHandler::ConfigCoreServiceProvider(const sptr<ICoreServiceProviderIpc> coreServiceProvider)
{
    CHECK_AND_RETURN_RET_LOG(coreServiceProvider != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "Failed with null provider"),
        "Failed with null provider.");
    if (iCoreServiceProvider_ == nullptr) {
        iCoreServiceProvider_ = coreServiceProvider;
        return SUCCESS;
    }
    return ReturnCoreHandlerFault(AudioFaultCode::CTRL_CONFIG_STATE_ILLEGAL, ERR_INVALID_OPERATION, __FUNCTION__,
        "Provider is already configured");
}

int32_t CoreServiceHandler::UpdateSessionOperation(uint32_t sessionId, SessionOperation operation,
    SessionOperationMsg opMsg, bool needRemoveFromMap)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr");
    return iCoreServiceProvider_->UpdateSessionOperation(sessionId, operation, opMsg, needRemoveFromMap);
}

int32_t CoreServiceHandler::ReloadCaptureSession(uint32_t sessionId, SessionOperation operation)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr");
    return iCoreServiceProvider_->ReloadCaptureSession(sessionId, operation);
}

int32_t CoreServiceHandler::SetDefaultOutputDevice(const DeviceType defaultOutputDevice, const uint32_t sessionID,
    const StreamUsage streamUsage, bool isRunning, bool skipForce)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr");
    return iCoreServiceProvider_->SetDefaultOutputDevice(defaultOutputDevice, sessionID, streamUsage, isRunning,
        skipForce);
}

std::string CoreServiceHandler::GetAdapterNameBySessionId(uint32_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerDefaultFault<std::string>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, "", "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr");
    std::string ret{};
    iCoreServiceProvider_->GetAdapterNameBySessionId(sessionId, ret);
    return ret;
}

std::string CoreServiceHandler::GetModuleNameBySessionId(uint32_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerDefaultFault<std::string>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, "", "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr!");
    std::string ret{};
    iCoreServiceProvider_->GetModuleNameBySessionId(sessionId, ret);
    return ret;
}

int32_t CoreServiceHandler::GetProcessDeviceInfoBySessionId(uint32_t sessionId, AudioDeviceDescriptor &deviceInfo,
    AudioStreamInfo &streamInfo, bool &isUltraFast, bool isReloadProcess)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr!");
    return iCoreServiceProvider_->GetProcessDeviceInfoBySessionId(sessionId, deviceInfo, streamInfo, isUltraFast,
        isReloadProcess);
}

uint32_t CoreServiceHandler::GenerateSessionId()
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerDefaultFault<uint32_t>(AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, static_cast<uint32_t>(ERROR), "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr");
    uint32_t ret{};
    iCoreServiceProvider_->GenerateSessionId(ret);
    return ret;
}

int32_t CoreServiceHandler::SetWakeUpAudioCapturerFromAudioServer(const AudioProcessConfig &config)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr!");
    int32_t ret = ERROR;
    iCoreServiceProvider_->SetWakeUpAudioCapturerFromAudioServer(config, ret);
    return ret;
}

uint32_t CoreServiceHandler::GetPaIndexByPortName(const std::string &portName)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerDefaultFault<uint32_t>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, static_cast<uint32_t>(ERROR), "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr!");
    uint32_t ret = OPEN_PORT_FAILURE;
    iCoreServiceProvider_->GetPaIndexByPortName(portName, ret);
    return ret;
}

int32_t CoreServiceHandler::A2dpOffloadGetRenderPosition(uint32_t &delayValue, uint64_t &sendDataSize,
                                                         uint32_t &timeStamp)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr!");
    int32_t ret = ERROR;
    iCoreServiceProvider_->A2dpOffloadGetRenderPosition(delayValue, sendDataSize, timeStamp, ret);
    return ret;
}

int32_t CoreServiceHandler::SetRendererTarget(uint32_t target, uint32_t lastTarget, uint32_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "Injector::iCoreServiceProvider_ is nullptr"),
        "Injector::iCoreServiceProvider_ is nullptr!");
    int32_t ret = ERROR;
    iCoreServiceProvider_->SetRendererTarget(target, lastTarget, sessionId, ret);
    return ret;
}

int32_t CoreServiceHandler::StartInjection(uint32_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_START_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "Injector::iCoreServiceProvider_ is nullptr"),
        "Injector::iCoreServiceProvider_ is nullptr!");
    int32_t ret = ERROR;
    iCoreServiceProvider_->StartInjection(sessionId, ret);
    return ret;
}

void CoreServiceHandler::RemoveIdForInjector(uint32_t sessionId)
{
    if (iCoreServiceProvider_ == nullptr) {
        ReportServerFault(AudioFaultCode::CTRL_START_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "Injector::iCoreServiceProvider_ is nullptr", "CoreServiceHandler");
        return;
    }
    iCoreServiceProvider_->RemoveIdForInjector(sessionId);
}

void CoreServiceHandler::ReleaseCaptureInjector()
{
    if (iCoreServiceProvider_ == nullptr) {
        ReportServerFault(AudioFaultCode::CTRL_STOP_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr", "CoreServiceHandler");
        return;
    }
    iCoreServiceProvider_->ReleaseCaptureInjector();
}

void CoreServiceHandler::RebuildCaptureInjector(uint32_t sessionId)
{
    if (iCoreServiceProvider_ == nullptr) {
        ReportServerFault(AudioFaultCode::CTRL_START_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "Injector::iCoreServiceProvider_ is nullptr", "CoreServiceHandler");
        return;
    }
    iCoreServiceProvider_->RebuildCaptureInjector(sessionId);
}

void CoreServiceHandler::OnCheckActiveMusicTime(const std::string &reason)
{
    if (iCoreServiceProvider_ == nullptr) {
        ReportServerFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr", "CoreServiceHandler");
        return;
    }
    iCoreServiceProvider_->OnCheckActiveMusicTime(reason);
}

int32_t CoreServiceHandler::CaptureConcurrentCheck(const uint32_t sessionID)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr");
    return iCoreServiceProvider_->CaptureConcurrentCheck(sessionID);
}

int32_t CoreServiceHandler::SetCapturerMuteHint(uint32_t sessionId, bool mute)
{
    CHECK_AND_RETURN_RET_LOG(iCoreServiceProvider_ != nullptr,
        ReturnCoreHandlerFault(AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iCoreServiceProvider_ is nullptr"),
        "iCoreServiceProvider_ is nullptr");
    return iCoreServiceProvider_->SetCapturerMuteHint(sessionId, mute);
}
} // namespace AudioStandard
} // namespace OHOS
