/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "IpcStreamInServer"
#endif

#include <memory>
#include <cinttypes>

#include "ipc_stream_in_server.h"
#include "audio_fault_code.h"
#include "audio_service_log.h"
#include "audio_errors.h"
#include "audio_schedule_guard.h"
#include "server_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
namespace {
inline int32_t ReturnIpcControlFault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "IpcStreamInServer");
}

inline int32_t ReturnIpcModeFault(AudioMode mode, uint32_t playbackFaultCode, uint32_t captureFaultCode,
    uint32_t controlFaultCode, int32_t errCode, const char *funcName, const std::string &extraInfo = "")
{
    uint32_t faultCode = controlFaultCode;
    if (mode == AUDIO_MODE_PLAYBACK) {
        faultCode = playbackFaultCode;
    } else if (mode == AUDIO_MODE_RECORD) {
        faultCode = captureFaultCode;
    }
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "IpcStreamInServer");
}

inline int32_t ReturnIpcPlaybackFault(AudioMode mode, uint32_t playbackFaultCode, uint32_t controlFaultCode,
    int32_t errCode, const char *funcName, const std::string &extraInfo = "")
{
    uint32_t faultCode = mode == AUDIO_MODE_PLAYBACK ? playbackFaultCode : controlFaultCode;
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "IpcStreamInServer");
}

inline int32_t ReturnIpcCaptureFault(AudioMode mode, uint32_t captureFaultCode, uint32_t controlFaultCode,
    int32_t errCode, const char *funcName, const std::string &extraInfo = "")
{
    uint32_t faultCode = mode == AUDIO_MODE_RECORD ? captureFaultCode : controlFaultCode;
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "IpcStreamInServer");
}
}

int32_t StreamListenerHolder::RegisterStreamListener(sptr<IIpcStreamListener> listener)
{
    std::lock_guard<std::mutex> lock(listenerMutex_);
    // should only be set once
    if (streamListener_ != nullptr) {
        return ReturnIpcControlFault(AudioFaultCode::CTRL_CALLBACK_ALREADY_REGISTERED, ERR_INVALID_OPERATION,
            __FUNCTION__, "stream listener is already registered");
    }
    streamListener_ = listener;
    return SUCCESS;
}

int32_t StreamListenerHolder::OnOperationHandled(Operation operation, int64_t result)
{
    std::lock_guard<std::mutex> lock(listenerMutex_);
    CHECK_AND_RETURN_RET_LOG(streamListener_ != nullptr,
        ReturnIpcControlFault(AudioFaultCode::CTRL_CALLBACK_NOT_FOUND, ERR_OPERATION_FAILED, __FUNCTION__,
            "stream listener not set"),
        "stream listrener not set");
    if (IsWakeUpLaterNeeded(operation)) {
        return streamListener_->OnOperationHandledLazy(operation, result);
    } else {
        return streamListener_->OnOperationHandled(operation, result);
    }
}

bool StreamListenerHolder::IsWakeUpLaterNeeded(Operation operation)
{
    return (operation == SET_OFFLOAD_ENABLE) ||
        (operation == DATA_LINK_CONNECTING) ||
        (operation == DATA_LINK_CONNECTED);
}

sptr<IpcStreamInServer> IpcStreamInServer::Create(const AudioProcessConfig &config, int32_t &ret)
{
    AudioMode mode = config.audioMode;
    sptr<IpcStreamInServer> streamInServer = sptr<IpcStreamInServer>::MakeSptr(config, mode);
    ret = streamInServer->Config();
    if (ret != SUCCESS) {
        HILOG_COMM_ERROR("[IpcStreamInServer::Create]IpcStreamInServer Config failed: %{public}d, uid: %{public}d",
            ret, config.appInfo.appUid); // waiting for review: add uid.
        streamInServer = nullptr;
    }
    return streamInServer;
}

IpcStreamInServer::IpcStreamInServer(const AudioProcessConfig &config, AudioMode mode) : config_(config), mode_(mode)
{
    AUDIO_INFO_LOG("IpcStreamInServer(), uid: %{public}d", config.appInfo.appUid); // waiting for review: add uid.
}

IpcStreamInServer::~IpcStreamInServer()
{
    AUDIO_INFO_LOG("~IpcStreamInServer(), uid: %{public}d", config_.appInfo.appUid); // waiting for review: add uid.
    // 1. Avoid unexpected release in proRenderStreamImpl working thread
    // 2. Avoid RendererInServer/CapturerInServer destructor from AudioService weak_ptr,
    // may cause deadlock in UpdateSessionOperation
    if (rendererInServer_) {
        rendererInServer_->Release(false);
    }
    if (capturerInServer_) {
        capturerInServer_->Release(false);
    }
}

int32_t IpcStreamInServer::Config()
{
    streamListenerHolder_ = std::make_shared<StreamListenerHolder>();

    if (mode_ == AUDIO_MODE_PLAYBACK) {
        return ConfigRenderer();
    }
    if (mode_ == AUDIO_MODE_RECORD) {
        return ConfigCapturer();
    }
    return ReturnIpcControlFault(AudioFaultCode::CTRL_CREATE_RESULT_INVALID, ERR_OPERATION_FAILED, __FUNCTION__,
        "Config failed with invalid audio mode");
}

std::shared_ptr<RendererInServer> IpcStreamInServer::GetRenderer()
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        AUDIO_ERR_LOG("GetRenderer failed, mode is %{public}s", (mode_ != AUDIO_MODE_PLAYBACK ? " not playback" :
            "playback, but renderer is null!"));
        return nullptr;
    }
    return rendererInServer_;
}

std::shared_ptr<CapturerInServer> IpcStreamInServer::GetCapturer()
{
    if (mode_ != AUDIO_MODE_RECORD || capturerInServer_ == nullptr) {
        AUDIO_ERR_LOG("GetCapturer failed, mode is %{public}s", (mode_ != AUDIO_MODE_RECORD ? " not record" :
            "record, but capturer is null!"));
        return nullptr;
    }
    return capturerInServer_;
}

int32_t IpcStreamInServer::ConfigRenderer()
{
    rendererInServer_ = std::make_shared<RendererInServer>(config_, streamListenerHolder_);
    CHECK_AND_CALL_FUNC_RETURN_RET(rendererInServer_ != nullptr,
        ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CREATE_DEPENDENCY_NULL,
            AudioFaultCode::CTRL_CREATE_RESULT_INVALID, ERR_OPERATION_FAILED, __FUNCTION__,
            "Create RendererInServer failed"),
        HILOG_COMM_ERROR("[ConfigRenderer]Create RendererInServer failed"));
    int32_t ret = rendererInServer_->Init();
    CHECK_AND_CALL_FUNC_RETURN_RET(ret == SUCCESS,
        ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CREATE_STREAM_FAIL,
            AudioFaultCode::CTRL_CREATE_EXECUTE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
            "Init RendererInServer failed"),
        HILOG_COMM_ERROR("[ConfigRenderer]Init RendererInServer failed!"));
    return SUCCESS;
}

int32_t IpcStreamInServer::ConfigCapturer()
{
    capturerInServer_ = std::make_shared<CapturerInServer>(config_, streamListenerHolder_);
    CHECK_AND_RETURN_RET_LOG(capturerInServer_ != nullptr,
        ReturnIpcCaptureFault(mode_, AudioFaultCode::CAP_CREATE_DEPENDENCY_NULL,
            AudioFaultCode::CTRL_CREATE_RESULT_INVALID, ERR_OPERATION_FAILED, __FUNCTION__,
            "create CapturerInServer failed"),
        "create CapturerInServer failed!");
    int32_t ret = capturerInServer_->Init();
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS,
        ReturnIpcCaptureFault(mode_, AudioFaultCode::CAP_CREATE_STREAM_FAIL,
            AudioFaultCode::CTRL_CREATE_EXECUTE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
            "Init CapturerInServer failed"),
        "Init CapturerInServer failed");
    return SUCCESS;
}

int32_t IpcStreamInServer::RegisterStreamListener(const sptr<IRemoteObject>& object)
{
    CHECK_AND_RETURN_RET_LOG(streamListenerHolder_ != nullptr,
        ReturnIpcControlFault(AudioFaultCode::CTRL_CALLBACK_DEPENDENCY_NULL, ERR_OPERATION_FAILED, __FUNCTION__,
            "streamListenerHolder_ is nullptr"),
        "RegisterStreamListener failed!");
    sptr<IIpcStreamListener> listener = iface_cast<IIpcStreamListener>(object);
    CHECK_AND_RETURN_RET_LOG(listener != nullptr,
        ReturnIpcControlFault(AudioFaultCode::CTRL_CALLBACK_DEPENDENCY_NULL, ERR_INVALID_PARAM, __FUNCTION__,
            "RegisterStreamListener object cast failed"),
        "RegisterStreamListener obj cast failed!");
    streamListenerHolder_->RegisterStreamListener(listener);

    // in plan: get session id, use it as key to find IpcStreamInServer
    // in plan: listener->AddDeathRecipient( server ) // when client died, do release and clear works

    return SUCCESS;
}

int32_t IpcStreamInServer::ResolveBuffer(std::shared_ptr<OHAudioBuffer> &buffer)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->ResolveBuffer(buffer);
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->ResolveBuffer(buffer);
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, AudioFaultCode::CAP_QUERY_INSTANCE_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "ResolveBuffer failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::UpdatePosition()
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->UpdateWriteIndex();
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->UpdateReadIndex();
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, AudioFaultCode::CAP_QUERY_INSTANCE_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "UpdatePosition failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::GetAudioSessionID(uint32_t &sessionId)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->GetSessionId(sessionId);
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->GetSessionId(sessionId);
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL, AudioFaultCode::CAP_QUERY_EXECUTE_FAIL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "GetAudioSessionID failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::Start()
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->Start();
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->Start();
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_START_STREAM_FAIL, AudioFaultCode::CAP_START_STREAM_FAIL,
        AudioFaultCode::CTRL_START_INVALID_PARAM, ERR_OPERATION_FAILED, __FUNCTION__,
        "Start failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::Pause()
{
    {
        std::lock_guard lock(scheduleGuardsMutex_);
        scheduleGuards_[METHOD_START] = nullptr;
    }

    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->Pause();
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->Pause();
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_PAUSE_STREAM_FAIL, AudioFaultCode::CAP_PAUSE_STREAM_FAIL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "Pause failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::Stop()
{
    {
        std::lock_guard lock(scheduleGuardsMutex_);
        scheduleGuards_[METHOD_START] = nullptr;
    }

    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->Stop();
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->Stop();
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_STOP_STREAM_FAIL, AudioFaultCode::CAP_STOP_STREAM_FAIL,
        AudioFaultCode::CTRL_STOP_INVALID_PARAM, ERR_OPERATION_FAILED, __FUNCTION__,
        "Stop failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::Release(bool isSwitchStream)
{
    {
        std::lock_guard lock(scheduleGuardsMutex_);
        scheduleGuards_[METHOD_WRITE_OR_READ] = nullptr;
        scheduleGuards_[METHOD_START] = nullptr;
    }

    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->Release(isSwitchStream);
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->Release(isSwitchStream);
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_RELEASE_STREAM_FAIL, AudioFaultCode::CAP_RELEASE_STREAM_FAIL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "Release failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::Flush()
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->Flush();
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->Flush();
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_FLUSH_STREAM_FAIL, AudioFaultCode::CAP_FLUSH_STREAM_FAIL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "Flush failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::Drain(bool stopFlag)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->Drain(stopFlag);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_STOP_STREAM_FAIL, AudioFaultCode::CTRL_STOP_INVALID_PARAM,
        ERR_OPERATION_FAILED, __FUNCTION__, "Drain failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::UpdatePlaybackCaptureConfig(const AudioPlaybackCaptureConfig &config)
{
#ifdef HAS_FEATURE_INNERCAPTURER
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_ != nullptr) {
        return capturerInServer_->UpdatePlaybackCaptureConfig(config);
    }
    return ReturnIpcCaptureFault(mode_, AudioFaultCode::CAP_CONFIG_UNSUPPORTED,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "UpdatePlaybackCaptureConfig failed because mode is invalid or capturerInServer_ is null");
#else
    return ReturnIpcCaptureFault(mode_, AudioFaultCode::CAP_CONFIG_UNSUPPORTED,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERROR, __FUNCTION__,
        "Playback capture is not supported");
#endif
}

int32_t IpcStreamInServer::RequestHandleData(uint64_t syncFramePts, uint32_t size)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->RequestHandleData(syncFramePts, size);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_SEND_INVALID_PARAM,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "RequestHandleData failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::GetAudioTime(uint64_t &framePos, uint64_t &timestamp)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->GetAudioTime(framePos, timestamp);
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->GetAudioTime(framePos, timestamp);
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL,
        AudioFaultCode::CAP_QUERY_EXECUTE_FAIL, AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED,
        __FUNCTION__, "GetAudioTime failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::GetAudioPosition(uint64_t &framePos, uint64_t &timestamp, uint64_t &latency, int32_t base)
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL,
            AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "unsupported mode or rendererInServer_ is nullptr");
    }
    return rendererInServer_->GetAudioPosition(framePos, timestamp, latency, base);
}

int32_t IpcStreamInServer::GetSpeedPosition(uint64_t &framePos, uint64_t &timestamp, uint64_t &latency, int32_t base)
{
    CHECK_AND_RETURN_RET_LOG(rendererInServer_ != nullptr && mode_ == AUDIO_MODE_PLAYBACK,
        ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL,
            AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "unsupported mode or rendererInServer_ is nullptr"),
        "unsupported mode: %{public}d or renderer obj is nullptr", static_cast<int32_t>(mode_));
    return rendererInServer_->GetSpeedPosition(framePos, timestamp, latency, base);
}

int32_t IpcStreamInServer::GetLatency(uint64_t &latency)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->GetLatency(latency);
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->GetLatency(latency);
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL, AudioFaultCode::CAP_QUERY_EXECUTE_FAIL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "GetLatency failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::SetRate(int32_t rate)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetRate(rate);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "SetRate failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::GetRate(int32_t &rate)
{
    // In plan
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "GetRate is not implemented");
}

 int32_t IpcStreamInServer::SetTarget(int32_t target, int32_t &ret)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        rendererInServer_->SetTarget(static_cast<RenderTarget>(target), ret);
        return SUCCESS;
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_SWITCH_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "SetTarget failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetRebuildFlag()
{
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        capturerInServer_->SetRebuildFlag();
        return SUCCESS;
    }
    return ReturnIpcCaptureFault(mode_, AudioFaultCode::CAP_CONFIG_INSTANCE_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "SetRebuildFlag failed because mode is invalid or capturerInServer_ is null");
}

int32_t IpcStreamInServer::SetLowPowerVolume(float volume)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetLowPowerVolume(volume);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "SetLowPowerVolume failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::GetLowPowerVolume(float &volume)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->GetLowPowerVolume(volume);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "GetLowPowerVolume failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetAudioEffectMode(int32_t effectMode)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetAudioEffectMode(effectMode);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "SetAudioEffectMode failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::GetAudioEffectMode(int32_t &effectMode)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->GetAudioEffectMode(effectMode);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "GetAudioEffectMode failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetPrivacyType(int32_t privacyType)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetPrivacyType(privacyType);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "SetPrivacyType failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::GetPrivacyType(int32_t &privacyType)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->GetPrivacyType(privacyType);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "GetPrivacyType failed because mode is invalid or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetOffloadMode(int32_t state, bool isAppBack)
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "invalid mode or rendererInServer_ is null");
    }
    return rendererInServer_->SetOffloadMode(state, isAppBack);
}

int32_t IpcStreamInServer::UnsetOffloadMode()
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "invalid mode or rendererInServer_ is null");
    }
    return rendererInServer_->UnsetOffloadMode();
}

int32_t IpcStreamInServer::GetOffloadApproximatelyCacheTime(uint64_t &timestamp, uint64_t &paWriteIndex,
    uint64_t &cacheTimeDsp, uint64_t &cacheTimePa)
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL,
            AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "invalid mode or rendererInServer_ is null");
    }
    return rendererInServer_->GetOffloadApproximatelyCacheTime(timestamp, paWriteIndex, cacheTimeDsp, cacheTimePa);
}

int32_t IpcStreamInServer::UpdateSpatializationState(bool spatializationEnabled, bool headTrackingEnabled)
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "invalid mode or rendererInServer_ is null");
    }
    return rendererInServer_->UpdateSpatializationState(spatializationEnabled, headTrackingEnabled);
}

int32_t IpcStreamInServer::GetStreamManagerType()
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->GetStreamManagerType();
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "mode is not playback or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetSilentModeAndMixWithOthers(bool on)
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "invalid mode or rendererInServer_ is null");
    }
    return rendererInServer_->SetSilentModeAndMixWithOthers(on);
}

int32_t IpcStreamInServer::SetClientVolume()
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetClientVolume();
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "mode is not playback or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetLoudnessGain(float loudnessGain)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetLoudnessGain(loudnessGain);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_VOLUME_EXECUTE_FAIL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "mode is not playback or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetMute(bool isMute)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetMute(isMute);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_VOLUME_EXECUTE_FAIL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "mode is not playback or rendererInServer_ is null");
}

int32_t IpcStreamInServer::SetMuteHint(bool mute)
{
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_ != nullptr) {
        return capturerInServer_->SetMuteHint(mute);
    }
    return ReturnIpcCaptureFault(mode_, AudioFaultCode::CAP_CONFIG_INSTANCE_NULL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "mode is not record or capturerInServer_ is null");
}

int32_t IpcStreamInServer::SetDuckFactor(float duckFactor, uint32_t durationMs)
{
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->SetDuckFactor(duckFactor, durationMs);
    }
    return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_VOLUME_EXECUTE_FAIL,
        AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "mode is not playback or rendererInServer_ is null");
}

int32_t IpcStreamInServer::RegisterThreadPriority(int32_t tid, const std::string &bundleName, uint32_t method,
    uint32_t threadPriority)
{
    pid_t pid = IPCSkeleton::GetCallingPid();
    CHECK_AND_RETURN_RET_LOG(method < METHOD_MAX,
        ReturnIpcControlFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "RegisterThreadPriority method is invalid"),
        "err param %{public}u", method);
    auto sharedGuard = SharedAudioScheduleGuard::Create(pid, static_cast<pid_t>(tid), threadPriority, bundleName);
    std::lock_guard lock(scheduleGuardsMutex_);
    scheduleGuards_[method].swap(sharedGuard);
    return SUCCESS;
}

int32_t IpcStreamInServer::SetDefaultOutputDevice(int32_t defaultOutputDevice, bool skipForce)
{
    if ((mode_ != AUDIO_MODE_PLAYBACK) || (rendererInServer_ == nullptr)) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_SWITCH_DEPENDENCY_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "mode is not playback or rendererInServer_ is null");
    }
    return rendererInServer_->SetDefaultOutputDevice(static_cast<DeviceType>(defaultOutputDevice), skipForce);
}

int32_t IpcStreamInServer::SetSourceDuration(int64_t duration)
{
    if ((mode_ != AUDIO_MODE_PLAYBACK) || (rendererInServer_ == nullptr)) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "mode is not playback or rendererInServer_ is null");
    }
    return rendererInServer_->SetSourceDuration(duration);
}

int32_t IpcStreamInServer::SetSpeed(float speed)
{
    CHECK_AND_RETURN_RET_LOG(mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr,
        ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "mode is not playback or rendererInServer_ is null"),
        "mode is not playback or renderer is null");
    return rendererInServer_->SetSpeed(speed);
}

int32_t IpcStreamInServer::SetOffloadDataCallbackState(int32_t state)
{
    if ((mode_ != AUDIO_MODE_PLAYBACK) || (rendererInServer_ == nullptr)) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "mode is not playback or rendererInServer_ is null");
    }
    return rendererInServer_->SetOffloadDataCallbackState(state);
}

int32_t IpcStreamInServer::ResolveBufferBaseAndGetServerSpanSize(std::shared_ptr<OHAudioBufferBase> &buffer,
    uint32_t &spanSizeInFrame, uint64_t &engineTotalSizeInFrame)
{
    AUDIO_INFO_LOG("Resolve bufferbase, mode: %{public}d", mode_);
    if (mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr) {
        return rendererInServer_->ResolveBufferBaseAndGetServerSpanSize(buffer, spanSizeInFrame,
            engineTotalSizeInFrame);
    }
    if (mode_ == AUDIO_MODE_RECORD && capturerInServer_!= nullptr) {
        return capturerInServer_->ResolveBufferBaseAndGetServerSpanSize(buffer, spanSizeInFrame,
            engineTotalSizeInFrame);
    }
    return ReturnIpcModeFault(mode_, AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, AudioFaultCode::CAP_QUERY_INSTANCE_NULL,
        AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
        "ResolveBufferBaseAndGetServerSpanSize failed because mode is invalid or stream instance is null");
}

int32_t IpcStreamInServer::SetAudioHapticsSyncId(int32_t audioHapticsSyncId)
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "invalid mode or rendererInServer_ is null");
    }
    return rendererInServer_->SetAudioHapticsSyncId(audioHapticsSyncId);
}

int32_t IpcStreamInServer::SetLoopTimes(int64_t bufferLoopTimes)
{
    if (mode_ != AUDIO_MODE_PLAYBACK || rendererInServer_ == nullptr) {
        return ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "invalid mode or rendererInServer_ is null");
    }
    return rendererInServer_->SetLoopTimes(bufferLoopTimes);
}

int32_t IpcStreamInServer::GetLatencyWithFlag(uint64_t &latency, uint32_t flag)
{
    CHECK_AND_RETURN_RET_LOG(mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr,
        ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL,
            AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "GetLatencyWithFlag failed because mode is invalid or rendererInServer_ is null"),
        "GetLatencyWithFlag failed, invalid mode: %{public}d", static_cast<int32_t>(mode_));
    return rendererInServer_->GetLatencyWithFlag(latency, static_cast<LatencyFlag>(flag));
}

int32_t IpcStreamInServer::ResetStaticPlayPosition()
{
    CHECK_AND_RETURN_RET_LOG(mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr,
        ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "ResetStaticPlayPosition failed because mode is invalid or rendererInServer_ is null"),
        "ResetStaticPlayPosition failed, invalid mode: %{public}d", static_cast<int32_t>(mode_));
    return rendererInServer_->ResetStaticPlayPosition();
}

int32_t IpcStreamInServer::SetInMainThreadState(bool isInMainThread)
{
    CHECK_AND_RETURN_RET_LOG(mode_ == AUDIO_MODE_RECORD && capturerInServer_ != nullptr,
        ReturnIpcCaptureFault(mode_, AudioFaultCode::CAP_CONFIG_INSTANCE_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "SetInMainThreadState failed because mode is invalid or capturerInServer_ is null"),
        "Failed, invalid mode: %{public}d", static_cast<int32_t>(mode_));
    return capturerInServer_->SetInMainThreadState(isInMainThread);
}

int32_t IpcStreamInServer::CalculateCacheCount(uint32_t cacheSizeInFrame, uint32_t &cacheCount)
{
    CHECK_AND_RETURN_RET_LOG(mode_ == AUDIO_MODE_PLAYBACK && rendererInServer_ != nullptr,
        ReturnIpcPlaybackFault(mode_, AudioFaultCode::PLAY_CONFIG_STREAM_NULL,
            AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_OPERATION_FAILED, __FUNCTION__,
            "CalculateCacheCount failed because mode is invalid or rendererInServer_ is null"),
        "CalculateCacheCount failed, invalid mode: %{public}d", static_cast<int32_t>(mode_));
    return rendererInServer_->CalculateCacheCount(cacheSizeInFrame, cacheCount);
}
} // namespace AudioStandard
} // namespace OHOS
