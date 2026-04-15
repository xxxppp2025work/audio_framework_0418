/*
 * Copyright (c) 2023-2026 Huawei Device Co., Ltd.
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
#define LOG_TAG "FastAudioStream"
#endif

#include <chrono>
#include <thread>
#include <vector>

#include "audio_errors.h"
#include "audio_fault_code.h"
#include "audio_capturer_log.h"

#include "fast_audio_stream.h"
#include "app_bundle_manager.h"
#include "media_monitor_manager.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {
namespace {
inline void ReportFastStreamFault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    AudioMode mode, const std::string &extraInfo = "")
{
    errCode = ResolveReportedAudioError(faultCode, errCode);
    AUDIO_ERR_LOG("%{public}s, %{public}s", GetFaultDescription(faultCode).c_str(), extraInfo.c_str());
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::AUDIO_STREAM_CREATE_ERROR_STATS,
        Media::MediaMonitor::EventType::FAULT_EVENT);
    bean->Add("FAULT_CODE", static_cast<int32_t>(faultCode));
    bean->Add("ERROR_CODE", errCode);
    bean->Add("FUNC_NAME", funcName);
    bean->Add("IS_PLAYBACK", mode == AUDIO_MODE_PLAYBACK ? 1 : 0);
    bean->Add("CLIENT_UID", static_cast<int32_t>(getuid()));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

inline int32_t ReturnFastStreamFault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    AudioMode mode, const std::string &extraInfo = "")
{
    int32_t returnCode = ResolveReturnedAudioError(faultCode, errCode);
    ReportFastStreamFault(faultCode, returnCode, funcName, mode, extraInfo);
    return HasMappedPublicAudioError(faultCode) ? returnCode : static_cast<int32_t>(faultCode);
}

inline bool ReturnFastStreamFaultBool(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    AudioMode mode, const std::string &extraInfo = "")
{
    ReportFastStreamFault(faultCode, errCode, funcName, mode, extraInfo);
    return false;
}

template<typename T>
inline T ReportFastStreamFaultAndReturnDefault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    AudioMode mode, T defaultValue, const std::string &extraInfo = "")
{
    ReportFastStreamFault(faultCode, errCode, funcName, mode, extraInfo);
    return defaultValue;
}

inline uint32_t GetConfigUnsupportedFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_CONFIG_UNSUPPORTED :
        AudioFaultCode::CAP_CONFIG_UNSUPPORTED;
}

inline uint32_t GetConfigInstanceNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL :
        AudioFaultCode::CAP_CONFIG_INSTANCE_NULL;
}

inline uint32_t GetQueryInstanceNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL :
        AudioFaultCode::CAP_QUERY_INSTANCE_NULL;
}

inline uint32_t GetQueryStreamIdFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL :
        AudioFaultCode::CAP_QUERY_EXECUTE_FAIL;
}

inline uint32_t GetQueryBufferSizeFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL :
        AudioFaultCode::CAP_QUERY_EXECUTE_FAIL;
}

inline uint32_t GetQueryClockInvalidFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_QUERY_CLOCK_ID_INVALID :
        AudioFaultCode::CAP_QUERY_INVALID_PARAM;
}

inline uint32_t GetQueryAudioTimeFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL :
        AudioFaultCode::CAP_QUERY_EXECUTE_FAIL;
}

inline uint32_t GetQueryTimestampInfoFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL :
        AudioFaultCode::CAP_QUERY_EXECUTE_FAIL;
}

inline uint32_t GetQueryLatencyFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL :
        AudioFaultCode::CAP_QUERY_EXECUTE_FAIL;
}

inline uint32_t GetCreateInvalidParamFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_CREATE_INVALID_PARAM :
        AudioFaultCode::CAP_CREATE_INVALID_PARAM;
}

inline uint32_t GetCreateStreamFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_CREATE_STREAM_FAIL :
        AudioFaultCode::CAP_CREATE_STREAM_FAIL;
}

inline uint32_t GetCreateServerProxyNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_CREATE_DEPENDENCY_NULL :
        AudioFaultCode::CAP_CREATE_DEPENDENCY_NULL;
}

inline uint32_t GetStartStateIllegalFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_START_STATE_ILLEGAL :
        AudioFaultCode::CAP_START_STATE_ILLEGAL;
}

inline uint32_t GetStartInstanceNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_START_DEPENDENCY_NULL :
        AudioFaultCode::CAP_START_DEPENDENCY_NULL;
}

inline uint32_t GetStartStreamFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_START_STREAM_FAIL :
        AudioFaultCode::CAP_START_STREAM_FAIL;
}

inline uint32_t GetPauseStateIllegalFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_PAUSE_STATE_ILLEGAL :
        AudioFaultCode::CAP_PAUSE_STATE_ILLEGAL;
}

inline uint32_t GetPauseInstanceNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_PAUSE_INSTANCE_NULL :
        AudioFaultCode::CAP_PAUSE_INSTANCE_NULL;
}

inline uint32_t GetPauseStreamFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_PAUSE_STREAM_FAIL :
        AudioFaultCode::CAP_PAUSE_STREAM_FAIL;
}

inline uint32_t GetStopStateIllegalFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_STOP_STATE_ILLEGAL :
        AudioFaultCode::CAP_STOP_STATE_ILLEGAL;
}

inline uint32_t GetStopInstanceNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_STOP_INSTANCE_NULL :
        AudioFaultCode::CAP_STOP_INSTANCE_NULL;
}

inline uint32_t GetStopStreamFailFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_STOP_STREAM_FAIL :
        AudioFaultCode::CAP_STOP_STREAM_FAIL;
}

inline uint32_t GetReleaseStateIllegalFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_RELEASE_STATE_ILLEGAL :
        AudioFaultCode::CAP_RELEASE_STATE_ILLEGAL;
}

inline uint32_t GetReleaseInstanceNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_RELEASE_INSTANCE_NULL :
        AudioFaultCode::CAP_RELEASE_INSTANCE_NULL;
}

inline uint32_t GetRendererStreamCallbackNullFaultCode(AudioMode mode)
{
    return mode == AUDIO_MODE_PLAYBACK ? AudioFaultCode::CTRL_RENDERER_CALLBACK_PARAM_NULL :
        AudioFaultCode::CTRL_CAPTURER_CALLBACK_NULL;
}
} // namespace

FastAudioStream::FastAudioStream(AudioStreamType eStreamType, AudioMode eMode, int32_t appUid)
    : eStreamType_(eStreamType),
      eMode_(eMode),
      state_(NEW),
      renderMode_(RENDER_MODE_CALLBACK),
      captureMode_(CAPTURE_MODE_CALLBACK)
{
    logTag_ = eMode == AUDIO_MODE_RECORD ? "[Record]" : "[Playback]";
    AUDIO_INFO_LOG("%{public}s: ctor, appUID = %{public}d", logTag_.c_str(), appUid);
    audioStreamTracker_ = std::make_unique<AudioStreamTracker>(eMode, appUid);
    AUDIO_DEBUG_LOG("%{public}s: AudioStreamTracker created", logTag_.c_str());
}

FastAudioStream::~FastAudioStream()
{
    if (state_ != RELEASED && state_ != NEW) {
        ReleaseAudioStream(false);
    }
    AUDIO_INFO_LOG("%{public}s: dtor, sessionId:%{public}u", logTag_.c_str(), sessionId_);
}

void FastAudioStream::SetClientID(int32_t clientPid, int32_t clientUid, uint32_t appTokenId, uint64_t fullTokenId)
{
    AUDIO_INFO_LOG("%{public}s: PID:%{public}d UID:%{public}d appTokenId:%{public}u "
        "fullTokenId:%{public}" PRIu64, logTag_.c_str(), clientPid, clientUid, appTokenId, fullTokenId);
    clientPid_ = clientPid;
    clientUid_ = clientUid;
    appTokenId_ = appTokenId;
    fullTokenId_ = fullTokenId;
}

void FastAudioStream::SetClientDeviceId(const std::string &deviceId)
{
    deviceId_ = deviceId;
}

int32_t FastAudioStream::UpdatePlaybackCaptureConfig(const AudioPlaybackCaptureConfig &config)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "UpdatePlaybackCaptureConfig is not supported");
}

void FastAudioStream::SetPlaybackCaptureStartStateCallback(
    const std::shared_ptr<AudioCapturerOnPlaybackCaptureStartCallback> &callback)
{
    return;
}
 
int32_t FastAudioStream::RequestUserPrivacyAuthority(uint32_t sessionId)
{
    AUDIO_ERR_LOG("Unsupported operation: RequestUserPrivacyAuthority");
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "RequestUserPrivacyAuthority is not supported");
}

void FastAudioStream::SetRendererInfo(const AudioRendererInfo &rendererInfo)
{
    rendererInfo_ = rendererInfo;
    rendererInfo_.samplingRate = static_cast<AudioSamplingRate>(streamInfo_.samplingRate);
}

int32_t FastAudioStream::SetInMainThreadState(bool isInMainThread)
{
    AUDIO_ERR_LOG("Unsupported operation!");
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetInMainThreadState is not supported");
}

void FastAudioStream::GetRendererInfo(AudioRendererInfo &rendererInfo)
{
    rendererInfo = rendererInfo_;
}

void FastAudioStream::SetCapturerInfo(const AudioCapturerInfo &capturerInfo)
{
    capturerInfo_ = capturerInfo;
    capturerInfo_.samplingRate = static_cast<AudioSamplingRate>(streamInfo_.samplingRate);
}

int32_t FastAudioStream::InitializeAudioProcessConfig(AudioProcessConfig &config, const AudioStreamParams &info)
{
    config.appInfo.appPid = clientPid_;
    config.appInfo.appUid = clientUid_;
    config.appInfo.appTokenId = appTokenId_;
    config.appInfo.appFullTokenId = fullTokenId_;
    config.audioMode = eMode_;
    config.streamInfo.channels = static_cast<AudioChannel>(info.channels);
    config.streamInfo.encoding = static_cast<AudioEncodingType>(info.encoding);
    config.streamInfo.format = static_cast<AudioSampleFormat>(info.format);
    config.streamInfo.samplingRate = static_cast<AudioSamplingRate>(info.samplingRate);
    config.streamType = eStreamType_;
    config.originalSessionId = info.originalSessionId;
    config.ultraFastFlag = info.ultraFastFlag;
    AUDIO_DEBUG_LOG("%{public}s: originalSessionId:%{public}u",
        logTag_.c_str(), config.originalSessionId);
    if (eMode_ == AUDIO_MODE_PLAYBACK) {
        config.rendererInfo.contentType = rendererInfo_.contentType;
        config.rendererInfo.streamUsage = rendererInfo_.streamUsage;
        config.rendererInfo.rendererFlags = STREAM_FLAG_FAST;
        config.rendererInfo.volumeMode = rendererInfo_.volumeMode;
        config.rendererInfo.isVirtualKeyboard = rendererInfo_.isVirtualKeyboard;
        config.rendererInfo.originalFlag = rendererInfo_.originalFlag;
        config.rendererInfo.playerType = rendererInfo_.playerType;
        config.rendererInfo.expectedPlaybackDurationBytes = rendererInfo_.expectedPlaybackDurationBytes;
        config.rendererInfo.isLoopback = rendererInfo_.isLoopback;
        config.rendererInfo.loopbackMode = rendererInfo_.loopbackMode;
        config.rendererInfo.keepRunning = rendererInfo_.keepRunning;
        config.rendererInfo.isStatic = rendererInfo_.isStatic;
        config.staticBufferInfo = staticBufferInfo_;
    } else if (eMode_ == AUDIO_MODE_RECORD) {
        config.capturerInfo.sourceType = capturerInfo_.sourceType;
        config.capturerInfo.capturerFlags = STREAM_FLAG_FAST;
        config.capturerInfo.originalFlag = capturerInfo_.originalFlag;
        config.capturerInfo.recorderType = capturerInfo_.recorderType;
        config.capturerInfo.isLoopback = capturerInfo_.isLoopback;
        config.capturerInfo.loopbackMode = capturerInfo_.loopbackMode;
    } else {
        return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_CONFIG_UNSUPPORTED :
            AudioFaultCode::CAP_CONFIG_UNSUPPORTED, ERR_INVALID_OPERATION, __FUNCTION__, eMode_,
            "invalid audio mode");
    }
    return SUCCESS;
}

int32_t FastAudioStream::SetAudioStreamInfo(const AudioStreamParams info,
    const std::shared_ptr<AudioClientTracker> &proxyObj,
    const AudioPlaybackCaptureConfig &filterConfig)
{
    AUDIO_INFO_LOG("%{public}s::SetAudioStreamInfo, Sampling rate: %{public}d, channels: %{public}d,"
        "format: %{public}d, stream type: %{public}d", logTag_.c_str(), info.samplingRate,
        info.channels, info.format, eStreamType_);
    if (processClient_ != nullptr) {
        return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_CONFIG_STATE_ILLEGAL :
            AudioFaultCode::CAP_CONFIG_STATE_ILLEGAL, ERR_INVALID_OPERATION, __FUNCTION__, eMode_,
            "Process is already inited");
    }
    streamInfo_ = info;
    if (state_ != NEW) {
        AUDIO_INFO_LOG("%{public}s: State is not new, release existing stream", logTag_.c_str());
        StopAudioStream();
        ReleaseAudioStream(false);
    }
    AudioProcessConfig config;
    int32_t ret = InitializeAudioProcessConfig(config, info);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Initialize failed.");
    if (!AudioProcessInClient::CheckIfSupport(config)) {
        HILOG_COMM_ERROR("[SetAudioStreamInfo]Stream is not supported.");
        return ReturnFastStreamFault(GetCreateInvalidParamFaultCode(eMode_), ERR_INVALID_PARAM,
            __FUNCTION__, eMode_, "Stream is not supported");
    }
    processconfig_ = config;
    // OS_AudioPlayCb/RecordCb should lock weak_ptr of FastAudioStream before calling OnWriteData to
    // avoid using FastAudioStream after free in callback.
    auto weakStream = weak_from_this();
    processClient_ = AudioProcessInClient::Create(config, weakStream);
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetCreateStreamFailFaultCode(eMode_), ERR_INVALID_PARAM,
            __FUNCTION__, eMode_, "Create process client failed");
    }
    uint32_t frameCount = 0;
    processClient_->GetFrameCount(frameCount);
    userSettedPreferredFrameSize_ = frameCount;
    state_ = PREPARED;
    proxyObj_ = proxyObj;

    if (audioStreamTracker_ != nullptr && audioStreamTracker_.get()) {
        processClient_->GetSessionID(sessionId_);

        AudioRegisterTrackerInfo registerTrackerInfo;
        UpdateRegisterTrackerInfo(registerTrackerInfo);
        audioStreamTracker_->RegisterTracker(registerTrackerInfo, proxyObj);
    }
    InitCallbackHandler();
    return SUCCESS;
}

void FastAudioStream::InitCallbackHandler()
{
    std::lock_guard<std::mutex> lock(runnerMutex_);
    if (callbackHandler_ == nullptr) {
        callbackHandler_ = CallbackHandler::GetInstance(shared_from_this(), "OS_AudioStateCB");
    }
}

void FastAudioStream::SafeSendCallbackEvent(uint32_t eventCode, int64_t data)
{
    std::lock_guard<std::mutex> lock(runnerMutex_);
    AUDIO_INFO_LOG("code: %{public}u, data: %{public}" PRId64, eventCode, data);
    CHECK_AND_RETURN_LOG(callbackHandler_ != nullptr && runnerReleased_ == false, "Runner is Released");
    callbackHandler_->SendCallbackEvent(eventCode, data);
}

void FastAudioStream::OnHandle(uint32_t code, int64_t data)
{
    AUDIO_DEBUG_LOG("%{public}s: event code:%{public}u, data:%{public}" PRId64,
        logTag_.c_str(), code, data);
    switch (code) {
        case STATE_CHANGE_EVENT:
            HandleStateChangeEvent(data);
            break;
        default:
            break;
    }
}

void FastAudioStream::HandleStateChangeEvent(int64_t data)
{
    State state = INVALID;
    StateChangeCmdType cmdType = CMD_FROM_CLIENT;
    ParamsToStateCmdType(data, state, cmdType);
    std::unique_lock<std::mutex> lock(streamCbMutex_);
    std::shared_ptr<AudioStreamCallback> streamCb = streamCallback_.lock();
    if (streamCb != nullptr) {
        state = state != STOPPING ? state : STOPPED; // client only need STOPPED
        streamCb->OnStateChange(state, cmdType);
    }
}

int32_t FastAudioStream::ParamsToStateCmdType(int64_t params, State &state, StateChangeCmdType &cmdType)
{
    cmdType = CMD_FROM_CLIENT;
    switch (params) {
        case HANDLER_PARAM_NEW:
            state = NEW;
            break;
        case HANDLER_PARAM_PREPARED:
            state = PREPARED;
            break;
        case HANDLER_PARAM_RUNNING:
            state = RUNNING;
            break;
        case HANDLER_PARAM_STOPPED:
            state = STOPPED;
            break;
        case HANDLER_PARAM_RELEASED:
            state = RELEASED;
            break;
        case HANDLER_PARAM_PAUSED:
            state = PAUSED;
            break;
        case HANDLER_PARAM_STOPPING:
            state = STOPPING;
            break;
        case HANDLER_PARAM_RUNNING_FROM_SYSTEM:
            state = RUNNING;
            cmdType = CMD_FROM_SYSTEM;
            break;
        case HANDLER_PARAM_PAUSED_FROM_SYSTEM:
            state = PAUSED;
            cmdType = CMD_FROM_SYSTEM;
            break;
        default:
            state = INVALID;
            break;
    }
    return SUCCESS;
}

int32_t FastAudioStream::GetAudioStreamInfo(AudioStreamParams &audioStreamInfo)
{
    AUDIO_INFO_LOG("%{public}s: in", logTag_.c_str());
    audioStreamInfo = streamInfo_;
    return SUCCESS;
}

int32_t FastAudioStream::GetAudioSessionID(uint32_t &sessionID)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->GetSessionID(sessionID);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(GetQueryStreamIdFailFaultCode(eMode_), ret,
            __FUNCTION__, eMode_, "GetSessionID failed");
    }
    return SUCCESS;
}

void FastAudioStream::GetAudioPipeType(AudioPipeType &pipeType)
{
    pipeType = eMode_ == AUDIO_MODE_PLAYBACK ? rendererInfo_.pipeType : capturerInfo_.pipeType;
}

State FastAudioStream::GetState()
{
    std::lock_guard lock(switchingMutex_);
    if (switchingInfo_.isSwitching_) {
        AUDIO_INFO_LOG("%{public}s: switching, return state in switchingInfo", logTag_.c_str());
        return switchingInfo_.state_;
    }
    return state_;
}

bool FastAudioStream::GetAudioTime(Timestamp &timestamp, Timestamp::Timestampbase base)
{
    if (base != Timestamp::MONOTONIC) {
        return ReturnFastStreamFaultBool(GetQueryClockInvalidFaultCode(eMode_), ERR_INVALID_PARAM,
            __FUNCTION__, eMode_, "invalid base");
    }

    if (processClient_ == nullptr) {
        return ReturnFastStreamFaultBool(GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int64_t timeSec = 0;
    int64_t timeNsec = 0;
    bool ret = processClient_->GetAudioTime(timestamp.framePosition, timeSec, timeNsec);
    if (!ret) {
        return ReturnFastStreamFaultBool(GetQueryAudioTimeFailFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "GetAudioTime failed");
    }
    timestamp.time.tv_sec = timeSec;
    timestamp.time.tv_nsec = timeNsec;
    return true;
}

void FastAudioStream::SetSwitchInfoTimestamp(
    std::vector<std::pair<uint64_t, uint64_t>> lastFramePosAndTimePair,
    std::vector<std::pair<uint64_t, uint64_t>> lastFramePosAndTimePairWithSpeed)
{
    (void)lastFramePosAndTimePair;
    (void)lastFramePosAndTimePairWithSpeed;
    AUDIO_INFO_LOG("%{public}s: switching, not support reset timestamp", logTag_.c_str());
}

bool FastAudioStream::GetAudioPosition(Timestamp &timestamp, Timestamp::Timestampbase base)
{
    return GetAudioTime(timestamp, base);
}

int32_t FastAudioStream::GetBufferSize(size_t &bufferSize)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->GetBufferSize(bufferSize);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(GetQueryBufferSizeFailFaultCode(eMode_), ret,
            __FUNCTION__, eMode_, "GetBufferSize failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::GetFrameCount(uint32_t &frameCount)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->GetFrameCount(frameCount);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(GetQueryBufferSizeFailFaultCode(eMode_), ret,
            __FUNCTION__, eMode_, "GetFrameCount failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::GetLatency(uint64_t &latency)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->GetLatency(latency);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(GetQueryLatencyFailFaultCode(eMode_), ret,
            __FUNCTION__, eMode_, "GetLatency failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::GetLatencyWithFlag(uint64_t &latency, LatencyFlag flag)
{
    latency = 0;
    bool needHardware = (flag & LATENCY_FLAG_HARDWARE) != 0;
    bool needEngine = (flag & LATENCY_FLAG_ENGINE) != 0;

    if (needEngine) {
        latency += 5ULL * AUDIO_US_PER_MS; // engine latency 5 ms
    }
    if (needHardware) {
        latency += 20ULL * AUDIO_US_PER_MS; // hardware latency 20 ms
    }
    return SUCCESS;
}

int32_t FastAudioStream::SetAudioStreamType(AudioStreamType audioStreamType)
{
    // Stream type can only be set when create.
    AUDIO_ERR_LOG("%{public}s: Unsupported operation", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetAudioStreamType is not supported");
}

int32_t FastAudioStream::SetVolume(float volume)
{
    if (eMode_ != AUDIO_MODE_PLAYBACK) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetVolume is only supported for playback");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = SUCCESS;
    ret = processClient_->SetVolume(volume);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_VOLUME_EXECUTE_FAIL, ret,
            __FUNCTION__, eMode_, "SetVolume failed");
    }
    return SUCCESS;
}

float FastAudioStream::GetVolume()
{
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReportFastStreamFaultAndReturnDefault<float>(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_, 1.0f,
        "processClient_ is null"), "%{public}s: failed: null process", logTag_.c_str()); // 1.0f for default
    return processClient_->GetVolume();
}

int32_t FastAudioStream::SetLoudnessGain(float loudnessGain)
{
    AUDIO_WARNING_LOG("%{public}s: only for renderer", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetLoudnessGain is not supported");
}

float FastAudioStream::GetLoudnessGain()
{
    AUDIO_WARNING_LOG("%{public}s: only for renderer", logTag_.c_str());
    return 0.0;
}

int32_t FastAudioStream::SetMute(bool mute, StateChangeCmdType cmdType)
{
    AUDIO_INFO_LOG("%{public}s: set sessionId:%{}u to %{public}s with cmdType:%{public}d",
        logTag_.c_str(), sessionId_, mute ? "mute" : "unmute", cmdType);
    muteCmd_ = cmdType;
    if (eMode_ != AUDIO_MODE_PLAYBACK) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetMute is only supported for playback");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->SetMute(mute);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_VOLUME_EXECUTE_FAIL, ret,
            __FUNCTION__, eMode_, "SetMute failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::SetBackMute(bool backMute)
{
    AUDIO_INFO_LOG("when finish old stream and generate new stream, store the old backMute");
    backMute_ = backMute;
    return SUCCESS;
}

bool FastAudioStream::GetMute()
{
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReturnFastStreamFaultBool(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_,
        "processClient_ is null"), "%{public}s: failed: null process", logTag_.c_str());
    return processClient_->GetMute();
}

int32_t FastAudioStream::SetMuteHint(bool mute)
{
    AUDIO_INFO_LOG("FastAudioStream: SetMuteHint %{public}s", mute ? "true" : "false");
    if (eMode_ != AUDIO_MODE_RECORD) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetMuteHint not supported in playback mode");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::CAP_CONFIG_INSTANCE_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    return processClient_->SetMuteHint(mute);
}

int32_t FastAudioStream::SetSourceDuration(int64_t duration)
{
    if (eMode_ != AUDIO_MODE_PLAYBACK) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetSourceDuration is only supported for playback");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->SetSourceDuration(duration);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_STATE_ILLEGAL, ret,
            __FUNCTION__, eMode_, "SetSourceDuration failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::SetDuckVolume(float volume)
{
    AUDIO_INFO_LOG("%{public}s: set duckVOL:%{public}f", logTag_.c_str(), volume);
    if (eMode_ != AUDIO_MODE_PLAYBACK) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetDuckVolume is only supported for playback");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->SetDuckVolume(volume);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_VOLUME_EXECUTE_FAIL, ret,
            __FUNCTION__, eMode_, "SetDuckVolume failed");
    }
    return SUCCESS;
}

float FastAudioStream::GetDuckVolume()
{
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReportFastStreamFaultAndReturnDefault<float>(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_, 1.0f,
        "processClient_ is null"), "%{public}s: failed: null process", logTag_.c_str()); // 1.0f for default
    return processClient_->GetDuckVolume();
}

void FastAudioStream::SetSilentModeAndMixWithOthers(bool on)
{
    AUDIO_PRERELEASE_LOGI("%{public}s: setSilentMode to %{public}s",
        logTag_.c_str(), on ? "true" : "false");
    silentModeAndMixWithOthers_ = on;
    CHECK_AND_RETURN_LOG(processClient_ != nullptr,
        "%{public}s: process client is null.", logTag_.c_str());
    processClient_->SetSilentModeAndMixWithOthers(on);
}

bool FastAudioStream::GetSilentModeAndMixWithOthers()
{
    return silentModeAndMixWithOthers_;
}

int32_t FastAudioStream::SetRenderRate(AudioRendererRate renderRate)
{
    CHECK_AND_RETURN_RET(RENDER_RATE_NORMAL != renderRate, SUCCESS);
    AUDIO_ERR_LOG("%{public}s: Unsupported", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetRenderRate is not supported");
}

AudioRendererRate FastAudioStream::GetRenderRate()
{
    return renderRate_;
}

int32_t FastAudioStream::SetStreamCallback(const std::shared_ptr<AudioStreamCallback> &callback)
{
    AUDIO_INFO_LOG("%{public}s: in", logTag_.c_str());

    if (callback == nullptr) {
        AUDIO_ERR_LOG("%{public}s: failed. callback == nullptr", logTag_.c_str());
        return ReturnFastStreamFault(GetRendererStreamCallbackNullFaultCode(eMode_), ERR_INVALID_PARAM,
            __FUNCTION__, eMode_, "callback is null");
    }

    std::unique_lock<std::mutex> lock(streamCbMutex_);
    streamCallback_ = callback;
    lock.unlock();

    if (state_ != PREPARED) {
        return SUCCESS;
    }
    SafeSendCallbackEvent(STATE_CHANGE_EVENT, PREPARED);
    return SUCCESS;
}

int32_t FastAudioStream::SetRenderMode(AudioRenderMode renderMode)
{
    if (!((renderMode == RENDER_MODE_STATIC || renderMode == RENDER_MODE_CALLBACK) &&
        eMode_ == AUDIO_MODE_PLAYBACK)) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetRenderMode is not supported");
    }
    renderMode_ = renderMode;
    return SUCCESS;
}

AudioRenderMode FastAudioStream::GetRenderMode()
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    return renderMode_;
}

int32_t FastAudioStream::SetRendererWriteCallback(const std::shared_ptr<AudioRendererWriteCallback> &callback)
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    if (eMode_ != AUDIO_MODE_PLAYBACK) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetRendererWriteCallback is only supported for playback");
    }
    if (callback == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::CTRL_RENDERER_CALLBACK_PARAM_NULL, ERR_INVALID_PARAM,
            __FUNCTION__, eMode_, "callback is null");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::CTRL_CALLBACK_DEPENDENCY_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    spkProcClientCb_ = std::make_shared<FastAudioStreamRenderCallback>(callback, *this);
    int32_t ret = processClient_->SaveDataCallback(spkProcClientCb_);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(AudioFaultCode::CTRL_RENDERER_CALLBACK_REGISTER_FAIL, ret,
            __FUNCTION__, eMode_, "SaveDataCallback failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::SetRendererFirstFrameWritingCallback(
    const std::shared_ptr<AudioRendererFirstFrameWritingCallback> &callback)
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    if (eMode_ != AUDIO_MODE_PLAYBACK) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetRendererFirstFrameWritingCallback is only for playback");
    }
    if (callback == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_CALLBACK_NULL, ERR_INVALID_PARAM,
            __FUNCTION__, eMode_, "callback is null");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    firstFrameWritingCb_ = callback;
    if (rendererInfo_.isStatic) {
        procFirstFrameClientCb_ = std::make_shared<FastStaticFirstFrameCallbackImpl>(callback, *this);
        int32_t ret = processClient_->SetFirstFrameWritingCallback(procFirstFrameClientCb_);
        if (ret != SUCCESS) {
            return ReturnFastStreamFault(AudioFaultCode::CTRL_RENDERER_CALLBACK_REGISTER_FAIL, ret,
                __FUNCTION__, eMode_, "SetFirstFrameWritingCallback failed");
        }
    }
    return SUCCESS;
}

int32_t FastAudioStream::SetCaptureMode(AudioCaptureMode captureMode)
{
    if (eMode_ != AUDIO_MODE_RECORD) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetCaptureMode is only supported for capturer");
    }
    if (captureMode != CAPTURE_MODE_CALLBACK) {
        return ReturnFastStreamFault(AudioFaultCode::CTRL_CAPTURER_MODE_INCORRECT, ERR_INCORRECT_MODE,
            __FUNCTION__, eMode_, "Fast capturer only supports callback mode");
    }
    return SUCCESS;
}

AudioCaptureMode FastAudioStream::GetCaptureMode()
{
    return captureMode_;
}

int32_t FastAudioStream::SetCapturerReadCallback(const std::shared_ptr<AudioCapturerReadCallback> &callback)
{
    AUDIO_INFO_LOG("%{public}s enter.", logTag_.c_str());
    if (eMode_ != AUDIO_MODE_RECORD) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetCapturerReadCallback is only supported for capturer");
    }
    if (callback == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::CTRL_CAPTURER_READ_CB_NULL, ERR_INVALID_PARAM,
            __FUNCTION__, eMode_, "callback is null");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::CAP_CONFIG_INSTANCE_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    micProcClientCb_ = std::make_shared<FastAudioStreamCaptureCallback>(callback);
    int32_t ret = processClient_->SaveDataCallback(micProcClientCb_);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(AudioFaultCode::CTRL_CAPTURER_EVENT_LISTENER_FAIL, ret,
            __FUNCTION__, eMode_, "SaveDataCallback failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::GetBufferDesc(BufferDesc &bufDesc)
{
    AUDIO_DEBUG_LOG("%{public}s in.", logTag_.c_str());
    if (!processClient_) {
        return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_SEND_DEPENDENCY_NULL :
            AudioFaultCode::CAP_SEND_DEPENDENCY_NULL, ERR_OPERATION_FAILED, __FUNCTION__, eMode_,
            "processClient_ is null");
    }
    int32_t ret = processClient_->GetBufferDesc(bufDesc);
    if (ret != SUCCESS || bufDesc.buffer == nullptr || bufDesc.bufLength == 0) {
        return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_SEND_BUFFER_INVALID :
            AudioFaultCode::CAP_SEND_INVALID_PARAM, ret == SUCCESS ? ERR_INVALID_PARAM : ret, __FUNCTION__, eMode_,
            "GetBufferDesc failed");
    }
    return SUCCESS;
}

int32_t FastAudioStream::GetBufQueueState(BufferQueueState &bufState)
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    // note: add support
    return SUCCESS;
}

int32_t FastAudioStream::Enqueue(const BufferDesc &bufDesc)
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    if (!processClient_) {
        return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_SEND_DEPENDENCY_NULL :
            AudioFaultCode::CAP_SEND_DEPENDENCY_NULL, ERR_OPERATION_FAILED, __FUNCTION__, eMode_,
            "processClient_ is null");
    }
    int32_t ret = processClient_->Enqueue(bufDesc);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_SEND_INVALID_PARAM :
            AudioFaultCode::CAP_SEND_INVALID_PARAM, ret, __FUNCTION__, eMode_, "Enqueue failed");
    }
    return SUCCESS;
}

void FastAudioStream::SetPreferredFrameSize(int32_t frameSize, bool isRecreate)
{
    std::lock_guard<std::mutex> lockSetPreferredFrameSize(setPreferredFrameSizeMutex_);
    userSettedPreferredFrameSize_ = frameSize;
    CHECK_AND_RETURN_LOG(processClient_ != nullptr,
        "%{public}s: process client is null.", logTag_.c_str());
    processClient_->SetPreferredFrameSize(frameSize, isRecreate);
}

void FastAudioStream::UpdateLatencyTimestamp(std::string &timestamp, bool isRenderer)
{
    CHECK_AND_RETURN_LOG(processClient_ != nullptr,
        "%{public}s: process client is null.", logTag_.c_str());
    processClient_->UpdateLatencyTimestamp(timestamp, isRenderer);
}

int32_t FastAudioStream::Clear()
{
    AUDIO_INFO_LOG("%{public}s: will do nothing.", logTag_.c_str());

    return SUCCESS;
}

int32_t FastAudioStream::SetLowPowerVolume(float volume)
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    return SUCCESS;
}

float FastAudioStream::GetLowPowerVolume()
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    return 1.0f;
}

int32_t FastAudioStream::SetOffloadMode(int32_t state, bool isAppBack)
{
    AUDIO_WARNING_LOG("%{public}s: in.", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetOffloadMode is not supported");
}

int32_t FastAudioStream::UnsetOffloadMode()
{
    AUDIO_WARNING_LOG("%{public}s: in.", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "UnsetOffloadMode is not supported");
}

float FastAudioStream::GetSingleStreamVolume()
{
    AUDIO_INFO_LOG("%{public}s: in.", logTag_.c_str());
    return 1.0f;
}

AudioEffectMode FastAudioStream::GetAudioEffectMode()
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return EFFECT_NONE;
}

int32_t FastAudioStream::SetAudioEffectMode(AudioEffectMode effectMode)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetAudioEffectMode is not supported");
}

int64_t FastAudioStream::GetFramesWritten()
{
    int64_t result = -1; // -1 invalid frame
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, result,
        "%{public}s: failed, null process", logTag_.c_str());
    result = processClient_->GetFramesWritten();
    return result;
}

int64_t FastAudioStream::GetFramesRead()
{
    int64_t result = -1; // -1 invalid frame
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, result,
        "%{public}s: failed,null process", logTag_.c_str());
    result = processClient_->GetFramesRead();
    return result;
}

int32_t FastAudioStream::SetSpeed(float speed)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetSpeed is not supported");
}

int32_t FastAudioStream::SetPitch(float pitch)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetPitch is not supported");
}

float FastAudioStream::GetSpeed()
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return static_cast<float>(ERROR);
}

// only call from StartAudioStream
void FastAudioStream::RegisterThreadPriorityOnStart(StateChangeCmdType cmdType)
{
    pid_t tid;
    switch (rendererInfo_.playerType) {
        case PLAYER_TYPE_ARKTS_AUDIO_RENDERER:
            // main thread
            tid = getpid();
            break;
        case PLAYER_TYPE_OH_AUDIO_RENDERER:
            tid = gettid();
            break;
        default:
            return;
    }

    if (cmdType == CMD_FROM_CLIENT) {
        std::lock_guard lock(lastCallStartByUserTidMutex_);
        lastCallStartByUserTid_ = tid;
    } else if (cmdType == CMD_FROM_SYSTEM) {
        std::lock_guard lock(lastCallStartByUserTidMutex_);
        CHECK_AND_RETURN_LOG(lastCallStartByUserTid_.has_value(), "%{public}s: has not value", logTag_.c_str());
        tid = lastCallStartByUserTid_.value();
    } else {
        AUDIO_ERR_LOG("%{public}s: illegal param", logTag_.c_str());
        return;
    }

    CHECK_AND_RETURN_LOG(processClient_ != nullptr, "%{public}s: process client is null.", logTag_.c_str());
    processClient_->RegisterThreadPriority(tid,
        AppBundleManager::GetSelfBundleName(processconfig_.appInfo.appUid), METHOD_START,
        THREAD_PRIORITY_QOS_7);
}

bool FastAudioStream::StartAudioStream(StateChangeCmdType cmdType,
    AudioStreamDeviceChangeReasonExt reason)
{
    AUDIO_PRERELEASE_LOGI("%{public}s: in", logTag_.c_str());
    if (!((state_ == PREPARED) || (state_ == STOPPED) || (state_ == PAUSED))) {
        HILOG_COMM_ERROR("[StartAudioStream]%{public}s: Illegal state:%{public}u", logTag_.c_str(), state_);
        return ReturnFastStreamFaultBool(GetStartStateIllegalFaultCode(eMode_), ERR_ILLEGAL_STATE,
            __FUNCTION__, eMode_, "Start state is illegal");
    }

    if (processClient_ == nullptr) {
        return ReturnFastStreamFaultBool(GetStartInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    if (spkProcClientCb_ != nullptr) {
        AUDIO_DEBUG_LOG("%{public}s: reset the first frame state before starting", logTag_.c_str());
        spkProcClientCb_->ResetFirstFrameState();
    }
    processClient_->SetIsFirstFrame(true);
    int32_t ret = ERROR;
    if (state_ == PAUSED || state_ == STOPPED) {
        ret = processClient_->Resume();
    } else {
        ret = processClient_->Start();
    }
    if (ret != SUCCESS) {
        return ReturnFastStreamFaultBool(GetStartStreamFailFaultCode(eMode_), ret,
            __FUNCTION__, eMode_, "Start or Resume failed");
    }
    state_ = RUNNING;

    AUDIO_DEBUG_LOG("%{public}s: SUCCESS, sessionId: %{public}d", logTag_.c_str(), sessionId_);

    if (audioStreamTracker_ != nullptr && audioStreamTracker_.get()) {
        AUDIO_DEBUG_LOG("%{public}s: Calling Update tracker for Running", logTag_.c_str());
        audioStreamTracker_->UpdateTracker(sessionId_, state_, clientPid_, rendererInfo_, capturerInfo_);
    }

    RegisterThreadPriorityOnStart(cmdType);

    SafeSendCallbackEvent(STATE_CHANGE_EVENT, state_);
    return true;
}

bool FastAudioStream::PauseAudioStream(StateChangeCmdType cmdType)
{
    AUDIO_PRERELEASE_LOGI("%{public}s: in", logTag_.c_str());
    if (state_ != RUNNING) {
        HILOG_COMM_ERROR("[PauseAudioStream]%{public}s: state is not RUNNING. Illegal state:%{public}u",
            logTag_.c_str(), state_);
        return ReturnFastStreamFaultBool(GetPauseStateIllegalFaultCode(eMode_), ERR_ILLEGAL_STATE,
            __FUNCTION__, eMode_, "Pause state is illegal");
    }
    State oldState = state_;

    state_ = PAUSED;
    if (processClient_ == nullptr) {
        state_ = oldState;
        return ReturnFastStreamFaultBool(GetPauseInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->Pause();
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("%{public}s: StreamPause fail,ret:%{public}d", logTag_.c_str(), ret);
        state_ = oldState;
        return ReturnFastStreamFaultBool(GetPauseStreamFailFaultCode(eMode_), ret,
            __FUNCTION__, eMode_, "Pause failed");
    }

    AUDIO_DEBUG_LOG("%{public}s: SUCCESS, sessionId: %{public}d", logTag_.c_str(), sessionId_);
    if (audioStreamTracker_ != nullptr && audioStreamTracker_.get()) {
        AUDIO_DEBUG_LOG("%{public}s: Calling Update tracker for Pause", logTag_.c_str());
        audioStreamTracker_->UpdateTracker(sessionId_, state_, clientPid_, rendererInfo_, capturerInfo_);
    }

    SafeSendCallbackEvent(STATE_CHANGE_EVENT, state_);
    return true;
}

bool FastAudioStream::StopAudioStream()
{
    if (!((state_ == RUNNING) || (state_ == PAUSED))) {
        HILOG_COMM_ERROR("[StopAudioStream]%{public}s: State is not RUNNING. Illegal state:%{public}u",
            logTag_.c_str(), state_);
        return ReturnFastStreamFaultBool(GetStopStateIllegalFaultCode(eMode_), ERR_ILLEGAL_STATE,
            __FUNCTION__, eMode_, "Stop state is illegal");
    }
    State oldState = state_;
    state_ = STOPPED; // Set it before stopping as Read/Write and Stop can be called from different threads

    if (processClient_ == nullptr) {
        state_ = oldState;
        return ReturnFastStreamFaultBool(GetStopInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->Stop();
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("%{public}s: Stop fail,ret:%{public}d", logTag_.c_str(), ret);
        state_ = oldState;
        return ReturnFastStreamFaultBool(GetStopStreamFailFaultCode(eMode_), ret,
            __FUNCTION__, eMode_, "Stop failed");
    }

    AUDIO_INFO_LOG("%{public}s::StopAudioStream SUCCESS, sessionId: %{public}d", logTag_.c_str(), sessionId_);
    if (audioStreamTracker_ != nullptr && audioStreamTracker_.get()) {
        AUDIO_DEBUG_LOG("%{public}s: Calling Update tracker for stop", logTag_.c_str());
        audioStreamTracker_->UpdateTracker(sessionId_, state_, clientPid_, rendererInfo_, capturerInfo_);
    }

    SafeSendCallbackEvent(STATE_CHANGE_EVENT, state_);
    return true;
}

bool FastAudioStream::FlushAudioStream()
{
    AUDIO_PRERELEASE_LOGI("%{public}s: in", logTag_.c_str());
    return true;
}

bool FastAudioStream::DrainAudioStream(bool stopFlag)
{
    AUDIO_INFO_LOG("%{public}s::DrainAudioStream SUCCESS", logTag_.c_str());
    return true;
}

bool FastAudioStream::ReleaseAudioStream(bool releaseRunner, bool isSwitchStream)
{
    if (state_ == RELEASED || state_ == NEW) {
        HILOG_COMM_ERROR("[ReleaseAudioStream]%{public}s: Illegal state: state = %{public}u",
            logTag_.c_str(), state_);
        return ReturnFastStreamFaultBool(GetReleaseStateIllegalFaultCode(eMode_), ERR_ILLEGAL_STATE,
            __FUNCTION__, eMode_, "Release state is illegal");
    }
    // If state_ is RUNNING try to Stop it first and Release
    if (state_ == RUNNING) {
        StopAudioStream();
    }

    if (processClient_ == nullptr) {
        return ReturnFastStreamFaultBool(GetReleaseInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    processClient_->Release(isSwitchStream);
    state_ = RELEASED;
    AUDIO_INFO_LOG("%{public}s::ReleaseAudiostream SUCCESS, sessionId:%{public}d", logTag_.c_str(), sessionId_);
    if (audioStreamTracker_ != nullptr && audioStreamTracker_.get()) {
        AUDIO_DEBUG_LOG("%{public}s: Calling Update tracker for release", logTag_.c_str());
        audioStreamTracker_->UpdateTracker(sessionId_, state_, clientPid_, rendererInfo_, capturerInfo_);
    }

    std::unique_lock<std::mutex> lock(streamCbMutex_);
    std::shared_ptr<AudioStreamCallback> streamCb = streamCallback_.lock();
    if (streamCb != nullptr) {
        AUDIO_INFO_LOG("%{public}s: Notify client the state is released", logTag_.c_str());
        streamCb->OnStateChange(RELEASED, CMD_FROM_CLIENT);
    }
    lock.unlock();
    return true;
}

int32_t FastAudioStream::Read(uint8_t &buffer, size_t userSize, bool isBlockingRead)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_SEND_STATE_ILLEGAL :
        AudioFaultCode::CAP_SEND_STATE_ILLEGAL, ERR_NOT_SUPPORTED, __FUNCTION__, eMode_,
        "Read is not supported in fast stream");
}

int32_t FastAudioStream::Write(uint8_t *buffer, size_t buffer_size)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_SEND_STATE_ILLEGAL :
        AudioFaultCode::CAP_SEND_STATE_ILLEGAL, ERR_NOT_SUPPORTED, __FUNCTION__, eMode_,
        "Write is not supported in fast stream");
}

int32_t FastAudioStream::Write(uint8_t *pcmBuffer, size_t pcmBufferSize, uint8_t *metaBuffer, size_t metaBufferSize)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(eMode_ == AUDIO_MODE_PLAYBACK ? AudioFaultCode::PLAY_SEND_STATE_ILLEGAL :
        AudioFaultCode::CAP_SEND_STATE_ILLEGAL, ERR_NOT_SUPPORTED, __FUNCTION__, eMode_,
        "Write is not supported in fast stream");
}

uint32_t FastAudioStream::GetUnderflowCount()
{
    AUDIO_INFO_LOG("%{public}s: in", logTag_.c_str());
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReportFastStreamFaultAndReturnDefault<uint32_t>(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_, 0,
        "processClient_ is null"), "%{public}s: process client is null.", logTag_.c_str());
    underflowCount_ = processClient_->GetUnderflowCount();
    return underflowCount_;
}

uint32_t FastAudioStream::GetOverflowCount()
{
    AUDIO_INFO_LOG("%{public}s: in", logTag_.c_str());
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReportFastStreamFaultAndReturnDefault<uint32_t>(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_, 0,
        "processClient_ is null"), "%{public}s: process client is null.", logTag_.c_str());
    overflowCount_ = processClient_->GetOverflowCount();
    return overflowCount_;
}

void FastAudioStream::SetUnderflowCount(uint32_t underflowCount)
{
    CHECK_AND_RETURN_LOG(processClient_ != nullptr,
        "%{public}s: process client is null.", logTag_.c_str());
    processClient_->SetUnderflowCount(underflowCount);
}

void FastAudioStream::SetOverflowCount(uint32_t overflowCount)
{
    CHECK_AND_RETURN_LOG(processClient_ != nullptr,
        "%{public}s: process client is null.", logTag_.c_str());
    processClient_->SetOverflowCount(overflowCount);
}

int32_t FastAudioStream::RegisterRemoteDiedCallback(const std::shared_ptr<RemoteDiedCallback> &callback)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetReleaseInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    return processClient_->RegisterRemoteDiedCallback(callback);
}

int32_t FastAudioStream::UnregisterRemoteDiedCallback()
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetReleaseInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    return processClient_->UnregisterRemoteDiedCallback();
}

void FastAudioStream::SetRendererPositionCallback(int64_t markPosition,
    const std::shared_ptr<RendererPositionCallback> &callback)
{
    AUDIO_INFO_LOG("Registering render frame position callback mark position");
    // note: need support
}

void FastAudioStream::UnsetRendererPositionCallback()
{
    AUDIO_INFO_LOG("Unregistering render frame position callback");
    // note: need support
}

void FastAudioStream::SetRendererPeriodPositionCallback(int64_t periodPosition,
    const std::shared_ptr<RendererPeriodPositionCallback> &callback)
{
    AUDIO_INFO_LOG("Registering render period position callback");
}

void FastAudioStream::UnsetRendererPeriodPositionCallback()
{
    AUDIO_INFO_LOG("Unregistering render period position callback");
}

void FastAudioStream::SetCapturerPositionCallback(int64_t markPosition,
    const std::shared_ptr<CapturerPositionCallback> &callback)
{
    AUDIO_INFO_LOG("Registering capture frame position callback, mark position");
}

void FastAudioStream::UnsetCapturerPositionCallback()
{
    AUDIO_INFO_LOG("Unregistering capture frame position callback");
}

void FastAudioStream::SetCapturerPeriodPositionCallback(int64_t periodPosition,
    const std::shared_ptr<CapturerPeriodPositionCallback> &callback)
{
    AUDIO_INFO_LOG("Registering period position callback");
}

void FastAudioStream::UnsetCapturerPeriodPositionCallback()
{
    AUDIO_INFO_LOG("Unregistering period position callback");
}

int32_t FastAudioStream::SetRendererSamplingRate(uint32_t sampleRate)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetRendererSamplingRate is not supported");
}

uint32_t FastAudioStream::GetRendererSamplingRate()
{
    AUDIO_INFO_LOG("%{public}s: in", logTag_.c_str());
    return streamInfo_.samplingRate;
}

int32_t FastAudioStream::SetBufferSizeInMsec(int32_t bufferSizeInMsec)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    // note: add support
    return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
        __FUNCTION__, eMode_, "SetBufferSizeInMsec is not supported");
}

void FastAudioStream::SetInnerCapturerState(bool isInnerCapturer)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
}

void FastAudioStream::SetWakeupCapturerState(bool isWakeupCapturer)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
}

void FastAudioStream::SetCapturerSource(int capturerSource)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
}

void FastAudioStream::SetPrivacyType(AudioPrivacyType privacyType)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
}

IAudioStream::StreamClass FastAudioStream::GetStreamClass()
{
    return IAudioStream::StreamClass::FAST_STREAM;
}

void FastAudioStream::SetStreamTrackerState(bool trackerRegisteredState)
{
    streamTrackerRegistered_ = trackerRegisteredState;
}

void FastAudioStream::GetSwitchInfo(IAudioStream::SwitchInfo& info)
{
    GetAudioStreamInfo(info.params);
    info.rendererInfo = rendererInfo_;
    info.capturerInfo = capturerInfo_;
    info.eStreamType = eStreamType_;
    info.state = state_;
    info.sessionId = sessionId_;

    info.clientPid = clientPid_;
    info.clientUid = clientUid_;

    info.volume = GetVolume();
    info.duckVolume = GetDuckVolume();
    info.effectMode = GetAudioEffectMode();
    info.renderMode = renderMode_;
    info.captureMode = captureMode_;
    info.renderRate = renderRate_;
    info.backMute = backMute_;

    info.underFlowCount = GetUnderflowCount();
    info.overFlowCount = GetOverflowCount();

    info.silentModeAndMixWithOthers = silentModeAndMixWithOthers_;
    info.defaultOutputDevice = defaultOutputDevice_;

    if (rendererInfo_.isStatic) {
        CHECK_AND_RETURN_LOG(processClient_ != nullptr, "processClient is nullptr");
        processClient_->GetStaticPlayPosition(info.staticBufferInfo);
        info.staticBufferInfo.sharedMemory_ = staticBufferInfo_.sharedMemory_;
        info.staticBufferInfo.totalLoopTimes_ = staticBufferInfo_.totalLoopTimes_;
        info.staticBufferEventCallback = audioStaticBufferEventCallback_;
    }

    {
        std::lock_guard<std::mutex> lock(setPreferredFrameSizeMutex_);
        info.userSettedPreferredFrameSize = userSettedPreferredFrameSize_;
    }

    {
        std::lock_guard<std::mutex> lock(lastCallStartByUserTidMutex_);
        info.lastCallStartByUserTid = lastCallStartByUserTid_;
    }

    if (spkProcClientCb_) {
        info.rendererWriteCallback = spkProcClientCb_->GetRendererWriteCallback();
    }
    if (micProcClientCb_) {
        info.capturerReadCallback = micProcClientCb_->GetCapturerReadCallback();
    }
    if (firstFrameWritingCb_) {
        info.rendererFirstFrameWritingCallback = firstFrameWritingCb_;
    }
}

void FastAudioStream::OnFirstFrameWriting()
{
    CHECK_AND_RETURN(firstFrameWritingCb_!= nullptr);
    uint64_t latency = 0;
    this->GetLatency(latency);
    firstFrameWritingCb_->OnFirstFrameWriting(latency);
}

void FastAudioStream::ResetFirstFrameState()
{
    if (spkProcClientCb_ != nullptr) {
        AUDIO_DEBUG_LOG("%{public}s: reset the first frame state", logTag_.c_str());
        spkProcClientCb_->ResetFirstFrameState();
    }
    CHECK_AND_RETURN(processClient_ != nullptr && rendererInfo_.isStatic);
    processClient_->SetIsFirstFrame(true);
}

void FastAudioStream::SetAudioHapticsSyncId(const int32_t &audioHapticsSyncId)
{
    CHECK_AND_RETURN_LOG(processClient_ != nullptr, "%{public}s: Start failed, process is null.", logTag_.c_str());
    processClient_->SetAudioHapticsSyncId(audioHapticsSyncId);
}

void FastAudioStreamRenderCallback::OnHandleData(size_t length)
{
    CHECK_AND_RETURN_LOG(rendererWriteCallback_!= nullptr, "OnHandleData failed: rendererWriteCallback_ is null.");
    if (!hasFirstFrameWrited_.load()) {
        AUDIO_DEBUG_LOG("OnHandleData: send the first frame writing event to audio haptic player");
        audioStreamImpl_.OnFirstFrameWriting();
        hasFirstFrameWrited_.store(true);
    }
    rendererWriteCallback_->OnWriteData(length);
}

void FastAudioStreamRenderCallback::ResetFirstFrameState()
{
    AUDIO_DEBUG_LOG("ResetFirstFrameState: set the hasFirstFrameWrited_ to false");
    hasFirstFrameWrited_.store(false);
}

std::shared_ptr<AudioRendererWriteCallback> FastAudioStreamRenderCallback::GetRendererWriteCallback() const
{
    return rendererWriteCallback_;
}

std::shared_ptr<AudioCapturerReadCallback> FastAudioStreamCaptureCallback::GetCapturerReadCallback() const
{
    return captureCallback_;
}

void FastAudioStreamCaptureCallback::OnHandleData(size_t length)
{
    CHECK_AND_RETURN_LOG(captureCallback_!= nullptr, "OnHandleData failed: captureCallback_ is null.");
    captureCallback_->OnReadData(length);
}

void FastStaticFirstFrameCallbackImpl::OnFirstFrameWriting()
{
    audioStreamImpl_.OnFirstFrameWriting();
}

int32_t FastAudioStream::SetChannelBlendMode(ChannelBlendMode blendMode)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return SUCCESS;
}

int32_t FastAudioStream::SetVolumeWithRamp(float volume, int32_t duration)
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return SUCCESS;
}

void FastAudioStream::UpdateRegisterTrackerInfo(AudioRegisterTrackerInfo &registerTrackerInfo)
{
    rendererInfo_.samplingRate = static_cast<AudioSamplingRate>(streamInfo_.samplingRate);
    capturerInfo_.samplingRate = static_cast<AudioSamplingRate>(streamInfo_.samplingRate);

    registerTrackerInfo.sessionId = sessionId_;
    registerTrackerInfo.clientPid = clientPid_;
    registerTrackerInfo.state = state_;
    registerTrackerInfo.rendererInfo = rendererInfo_;
    registerTrackerInfo.capturerInfo = capturerInfo_;
}

bool FastAudioStream::RestoreAudioStream(bool needStoreState)
{
    CHECK_AND_RETURN_RET_LOG(proxyObj_ != nullptr, ReturnFastStreamFaultBool(
        GetCreateServerProxyNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_,
        "proxyObj_ is null"), "%{public}s: proxyObj_ is null", logTag_.c_str());
    CHECK_AND_RETURN_RET_LOG(state_ != NEW && state_ != INVALID && state_ != RELEASED, true,
        "%{public}s: state_ is %{public}d, no need for restore", logTag_.c_str(), state_);
    bool result = false;
    State oldState = state_;
    state_ = NEW;
    SetStreamTrackerState(false);
    if (processClient_ != nullptr) {
        processClient_->Stop();
        processClient_->Release();
        processClient_ = nullptr;
    }
    if (SetAudioStreamInfo(streamInfo_, proxyObj_) != SUCCESS || SetCallbacksWhenRestore() != SUCCESS) {
        goto error;
    }

    SetDefaultOutputDevice(defaultOutputDevice_);

    switch (oldState) {
        case RUNNING:
            result = StartAudioStream();
            break;
        case PAUSED:
            result = StartAudioStream() && PauseAudioStream();
            break;
        case STOPPED:
            [[fallthrough]];
        case STOPPING:
            result = StartAudioStream() && StopAudioStream();
            break;
        default:
            break;
    }
    if (!result) {
        goto error;
    }
    return result;
error:
    AUDIO_ERR_LOG("%{public}s::RestoreAudioStream failed", logTag_.c_str());
    state_ = oldState;
    return false;
}

void FastAudioStream::JoinCallbackLoop()
{
    if (processClient_ != nullptr) {
        processClient_->JoinCallbackLoop();
    } else {
        AUDIO_WARNING_LOG("%{public}s: processClient_ is nullptr!", logTag_.c_str());
    }
}

bool FastAudioStream::GetOffloadEnable()
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return false;
}

bool FastAudioStream::GetSpatializationEnabled()
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return false;
}

bool FastAudioStream::GetHighResolutionEnabled()
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    return false;
}

int32_t FastAudioStream::SetDefaultOutputDevice(const DeviceType defaultOutputDevice, bool skipForce)
{
    if (eMode_ != AUDIO_MODE_PLAYBACK) {
        return ReturnFastStreamFault(GetConfigUnsupportedFaultCode(eMode_), ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "SetDefaultOutputDevice is only supported for playback");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_SWITCH_DEPENDENCY_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    int32_t ret = processClient_->SetDefaultOutputDevice(defaultOutputDevice, skipForce);
    if (ret != SUCCESS) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_SWITCH_FAIL, ret,
            __FUNCTION__, eMode_, "SetDefaultOutputDevice failed");
    }
    defaultOutputDevice_ = defaultOutputDevice;
    return SUCCESS;
}

FastStatus FastAudioStream::GetFastStatus()
{
    return FASTSTATUS_FAST;
}

DeviceType FastAudioStream::GetDefaultOutputDevice()
{
    return defaultOutputDevice_;
}

// diffrence from GetAudioPosition only when set speed
int32_t FastAudioStream::GetAudioTimestampInfo(Timestamp &timestamp, Timestamp::Timestampbase base)
{
    if (GetAudioTime(timestamp, base)) {
        return SUCCESS;
    }
    return ReturnFastStreamFault(GetQueryTimestampInfoFailFaultCode(eMode_), ERR_OPERATION_FAILED,
        __FUNCTION__, eMode_, "GetAudioTimestampInfo failed");
}

void FastAudioStream::SetSwitchingStatus(bool isSwitching)
{
    std::lock_guard lock(switchingMutex_);
    if (isSwitching) {
        switchingInfo_ = {true, state_};
    } else {
        switchingInfo_ = {false, INVALID};
    }
}

int32_t FastAudioStream::SetCallbacksWhenRestore()
{
    int32_t ret = SUCCESS;
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetConfigInstanceNullFaultCode(eMode_), ERROR_INVALID_PARAM,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    if (eMode_ == AUDIO_MODE_PLAYBACK) {
        ret = processClient_->SaveDataCallback(spkProcClientCb_);
    } else if (eMode_ == AUDIO_MODE_RECORD) {
        ret = processClient_->SaveDataCallback(micProcClientCb_);
    }
    return ret;
}

void FastAudioStream::GetRestoreInfo(RestoreInfo &restoreInfo)
{
    CHECK_AND_RETURN_LOG(processClient_ != nullptr, "process client is null.");
    processClient_->GetRestoreInfo(restoreInfo);
    return;
}

void FastAudioStream::SetRestoreInfo(RestoreInfo &restoreInfo)
{
    CHECK_AND_RETURN_LOG(processClient_ != nullptr, "process client is null.");
    processClient_->SetRestoreInfo(restoreInfo);
    return;
}

RestoreStatus FastAudioStream::CheckRestoreStatus()
{
    if (!IsDataCallbackSet() && !rendererInfo_.isStatic) {
        AUDIO_INFO_LOG("%{public}s: without callback, restore to normal", logTag_.c_str());
        renderMode_ = RENDER_MODE_NORMAL;
        captureMode_ = CAPTURE_MODE_NORMAL;
        return NEED_RESTORE_TO_NORMAL;
    }
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReportFastStreamFaultAndReturnDefault<RestoreStatus>(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_, RESTORE_ERROR,
        "processClient_ is null"), "process client is null.");
    return processClient_->CheckRestoreStatus();
}

RestoreStatus FastAudioStream::SetRestoreStatus(RestoreStatus restoreStatus)
{
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReportFastStreamFaultAndReturnDefault<RestoreStatus>(
        GetConfigInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_, RESTORE_ERROR,
        "processClient_ is null"), "process client is null.");
    return processClient_->SetRestoreStatus(restoreStatus);
}

void FastAudioStream::FetchDeviceForSplitStream()
{
    AUDIO_ERR_LOG("%{public}s: not supported", logTag_.c_str());
    if (processClient_) {
        processClient_->SetRestoreStatus(NO_NEED_FOR_RESTORE);
    }
}

void FastAudioStream::SetCallStartByUserTid(pid_t tid)
{
    std::lock_guard lock(lastCallStartByUserTidMutex_);
    lastCallStartByUserTid_ = tid;
}

int32_t FastAudioStream::SetRebuildFlag()
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetConfigInstanceNullFaultCode(eMode_), ERROR,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    processClient_->SetRebuildFlag();
    return SUCCESS;
}

void FastAudioStream::SetCallbackLoopTid(int32_t tid)
{
    std::unique_lock<std::mutex> waitLock(callbackLoopTidMutex_);
    AUDIO_INFO_LOG("%{public}s: Callback loop tid: %{public}d", logTag_.c_str(), tid);
    callbackLoopTid_ = tid;
    callbackLoopTidCv_.notify_all();
}

int32_t FastAudioStream::GetCallbackLoopTid()
{
    std::unique_lock<std::mutex> waitLock(callbackLoopTidMutex_);
    bool stopWaiting = callbackLoopTidCv_.wait_for(waitLock, std::chrono::seconds(1), [this] {
        return callbackLoopTid_ != -1; // callbackLoopTid_ will change when got notified.
    });

    if (!stopWaiting) {
        AUDIO_WARNING_LOG("%{public}s: Wait timeout", logTag_.c_str());
        callbackLoopTid_ = 0; // set tid to prevent get operation from getting stuck
    }
    return callbackLoopTid_;
}

void FastAudioStream::ResetCallbackLoopTid()
{
    AUDIO_INFO_LOG("%{public}s: to -1", logTag_.c_str());
    callbackLoopTid_ = -1;
}

bool FastAudioStream::GetStopFlag() const
{
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReturnFastStreamFaultBool(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_,
        "processClient_ is null"), "processClient_ is null");
    return processClient_->GetStopFlag();
}

bool FastAudioStream::IsRestoreNeeded()
{
    CHECK_AND_RETURN_RET_LOG(processClient_ != nullptr, ReturnFastStreamFaultBool(
        GetQueryInstanceNullFaultCode(eMode_), ERR_OPERATION_FAILED, __FUNCTION__, eMode_,
        "processClient_ is null"), "processClient_ is null");
    // FastAudioStream only support callback mode, FastAudioStream without callback should be restored
    if (!IsDataCallbackSet()) {
        return true;
    }
    return processClient_->IsRestoreNeeded();
}

bool FastAudioStream::IsDataCallbackSet() const
{
    return spkProcClientCb_ != nullptr || micProcClientCb_ != nullptr;
}

int32_t FastAudioStream::GetKeepRunning(bool &keepRunning) const
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(GetQueryInstanceNullFaultCode(eMode_), ERROR,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    processClient_->GetKeepRunning(keepRunning);
    return SUCCESS;
}

void FastAudioStream::SetStaticBufferInfo(StaticBufferInfo staticBufferInfo)
{
    CHECK_AND_RETURN_LOG(rendererInfo_.isStatic, "SetStaticBufferInfo not support");
    staticBufferInfo_ = staticBufferInfo;
}

int32_t FastAudioStream::SetStaticBufferEventCallback(std::shared_ptr<StaticBufferEventCallback> callback)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERR_NULL_POINTER,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    if (renderMode_ != RENDER_MODE_STATIC) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_INCORRECT_MODE,
            __FUNCTION__, eMode_, "incorrect render mode");
    }
    return processClient_->SetStaticBufferEventCallback(callback);
}

int32_t FastAudioStream::SetStaticTriggerRecreateCallback(std::function<void()> sendStaticRecreateFunc)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERR_NULL_POINTER,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    if (renderMode_ != RENDER_MODE_STATIC) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_INCORRECT_MODE,
            __FUNCTION__, eMode_, "incorrect render mode");
    }
    return processClient_->SetStaticTriggerRecreateCallback(sendStaticRecreateFunc);
}

int32_t FastAudioStream::SetLoopTimes(int64_t bufferLoopTimes)
{
    if (processClient_ == nullptr) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERR_NULL_POINTER,
            __FUNCTION__, eMode_, "processClient_ is null");
    }
    if (renderMode_ != RENDER_MODE_STATIC) {
        return ReturnFastStreamFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_INCORRECT_MODE,
            __FUNCTION__, eMode_, "incorrect render mode");
    }
    staticBufferInfo_.totalLoopTimes_ = bufferLoopTimes;
    return processClient_->SetLoopTimes(bufferLoopTimes);
}

const std::string FastAudioStream::GetBundleName()
{
    return bundleName;
}

void FastAudioStream::SetBundleName(std::string &name)
{
    bundleName = name;
}

bool FastAudioStream::ResetStaticPlayPosition()
{
    if (!rendererInfo_.isStatic) {
        return ReturnFastStreamFaultBool(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED,
            __FUNCTION__, eMode_, "Not in static mode");
    }
    if (processClient_ == nullptr) {
        return ReturnFastStreamFaultBool(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERR_OPERATION_FAILED,
            __FUNCTION__, eMode_, "processClient_ is null");
    }

    int32_t ret = processClient_->ResetStaticPlayPosition();
    if (ret != SUCCESS) {
        return ReturnFastStreamFaultBool(AudioFaultCode::PLAY_CONFIG_STATE_ILLEGAL, ret,
            __FUNCTION__, eMode_, "ResetStaticPlayPosition failed");
    }
    return true;
}

} // namespace AudioStandard
} // namespace OHOS
