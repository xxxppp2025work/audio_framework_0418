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
#include <memory>
#include <cstdint>
#ifndef LOG_TAG
#define LOG_TAG "OHAudioCapturer"
#endif

#include "OHAudioCapturer.h"
#include "audio_errors.h"
#include "audio_utils.h"
#include "OHAudioDeviceDescriptor.h"
#include "OHAudioCommon.h"
#include "audio_fault_code.h"
static const int32_t START_RESULT_SUCCESS = 0;

using OHOS::AudioStandard::Timestamp;

static const int64_t SECOND_TO_NANOSECOND = 1000000000;

inline void ReportCapturerFault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, %{public}s", GetFaultDescription(faultCode).c_str(), extraInfo.c_str());
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::AUDIO_STREAM_CREATE_ERROR_STATS,
        Media::MediaMonitor::EventType::FAULT_EVENT);
    bean->Add("FAULT_CODE", static_cast<int32_t>(faultCode));
    bean->Add("ERROR_CODE", errCode);
    bean->Add("FUNC_NAME", funcName);
    bean->Add("IS_PLAYBACK", 0);
    bean->Add("CLIENT_UID", static_cast<int32_t>(getuid()));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

static OHOS::AudioStandard::OHAudioCapturer *convertCapturer(OH_AudioCapturer* capturer)
{
    return (OHOS::AudioStandard::OHAudioCapturer*) capturer;
}

enum class CapturerApiScene {
    START,
    PAUSE,
    STOP,
    FLUSH,
    RELEASE,
    QUERY,
    CONFIG,
    SWITCH_DEVICE,
};

inline uint32_t GetCapturerInstanceNullFaultCode(CapturerApiScene scene)
{
    switch (scene) {
        case CapturerApiScene::START:
            return AudioFaultCode::CAP_START_INSTANCE_NULL;
        case CapturerApiScene::PAUSE:
            return AudioFaultCode::CAP_PAUSE_INSTANCE_NULL;
        case CapturerApiScene::STOP:
            return AudioFaultCode::CAP_STOP_INSTANCE_NULL;
        case CapturerApiScene::FLUSH:
            return AudioFaultCode::CAP_FLUSH_INSTANCE_NULL;
        case CapturerApiScene::RELEASE:
            return AudioFaultCode::CAP_RELEASE_INSTANCE_NULL;
        case CapturerApiScene::CONFIG:
            return AudioFaultCode::CAP_CONFIG_INSTANCE_NULL;
        case CapturerApiScene::SWITCH_DEVICE:
            return AudioFaultCode::CAP_SWITCH_INSTANCE_NULL;
        case CapturerApiScene::QUERY:
        default:
            return AudioFaultCode::CAP_QUERY_INSTANCE_NULL;
    }
}

inline OH_AudioStream_Result ReturnCapturerInstanceNull(CapturerApiScene scene, const char *funcName,
    const char *extraInfo)
{
    ReportCapturerFault(GetCapturerInstanceNullFaultCode(scene), AUDIOSTREAM_ERROR_INVALID_PARAM, funcName,
        extraInfo);
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

inline OH_AudioStream_Result ReturnCapturerOutputParamNull(const char *funcName, const char *extraInfo)
{
    ReportCapturerFault(AudioFaultCode::CAP_QUERY_OUTPUT_PARAM_NULL, AUDIOSTREAM_ERROR_INVALID_PARAM, funcName,
        extraInfo);
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

inline OH_AudioStream_Result ReturnCapturerInvalidParam(uint32_t faultCode, const char *funcName,
    const char *extraInfo)
{
    ReportCapturerFault(faultCode, AUDIOSTREAM_ERROR_INVALID_PARAM, funcName, extraInfo);
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

OH_AudioStream_Result OH_AudioCapturer_Release(OH_AudioCapturer* capturer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::RELEASE, __FUNCTION__, "convert capturer failed");
    }
    if (audioCapturer->Release()) {
        OHOS::AudioStandard::ObjectRefMap<OHOS::AudioStandard::OHAudioCapturer>::DecreaseRef(audioCapturer);
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioCapturer_Start(OH_AudioCapturer* capturer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::START, __FUNCTION__, "convert capturer failed");
    }
    if (!(audioCapturer->IsModernInnerCapturer() != true)) {
        ReportCapturerFault(AudioFaultCode::CAP_START_STATE_ILLEGAL, AUDIOSTREAM_ERROR_ILLEGAL_STATE, __FUNCTION__,
            "Innercapturer can not use this interface");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    if (audioCapturer->Start()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioCapturer_RequestPlaybackCaptureStart(OH_AudioCapturer* capturer,
    OH_AudioCapturer_OnPlaybackCaptureStartCallback callback, void* userData)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::START, __FUNCTION__, "convert capturer failed");
    }
    int32_t startResult = audioCapturer->StartPlaybackCapture(capturer, callback, userData);
    if (startResult == START_RESULT_SUCCESS) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioCapturer_Pause(OH_AudioCapturer* capturer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::PAUSE, __FUNCTION__, "convert capturer failed");
    }

    if (audioCapturer->Pause()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioCapturer_Stop(OH_AudioCapturer* capturer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::STOP, __FUNCTION__, "convert capturer failed");
    }

    if (audioCapturer->Stop()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioCapturer_SetInputDevice(
    OH_AudioCapturer* capturer, OH_AudioDevice_Type deviceType)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::SWITCH_DEVICE, __FUNCTION__, "convert capturer failed");
    }
    int32_t ret = audioCapturer->SetInputDevice((OHOS::AudioStandard::DeviceType)deviceType);
    if (ret == OHOS::AudioStandard::ERR_NOT_SUPPORTED) {
        AUDIO_ERR_LOG("This audioCapturer can not reset the input device");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    } else if (ret == OHOS::AudioStandard::ERROR_INVALID_PARAM || ret == OHOS::AudioStandard::ERR_INVALID_PARAM) {
        return ReturnCapturerInvalidParam(AudioFaultCode::CAP_SWITCH_DEVICE_PARAM_INVALID, __FUNCTION__,
            "input device type is invalid");
    } else if (ret != AUDIOSTREAM_SUCCESS) {
        AUDIO_ERR_LOG("system error when calling this function");
        return AUDIOSTREAM_ERROR_SYSTEM;
    }
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_SetMuteHint(OH_AudioCapturer* capturer, bool mute)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::CONFIG, __FUNCTION__, "convert capturer failed");
    }
    int32_t ret = audioCapturer->SetMuteHint(mute);
    if (ret == OHOS::AudioStandard::ERROR_ILLEGAL_STATE || ret == OHOS::AudioStandard::ERR_ILLEGAL_STATE ||
        ret == static_cast<int32_t>(AudioFaultCode::CAP_CONFIG_STATE_ILLEGAL)) {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    if (ret == OHOS::AudioStandard::ERROR_INVALID_PARAM || ret == OHOS::AudioStandard::ERR_INVALID_PARAM ||
        ret == static_cast<int32_t>(AudioFaultCode::CAP_CONFIG_INVALID_PARAM)) {
        return ReturnCapturerInvalidParam(AudioFaultCode::CAP_CONFIG_MUTE_HINT_INVALID, __FUNCTION__,
            "mute hint parameter is invalid");
    }
    return ret == OHOS::AudioStandard::SUCCESS ? AUDIOSTREAM_SUCCESS : AUDIOSTREAM_ERROR_SYSTEM;
}

OH_AudioStream_Result OH_AudioCapturer_GetFastStatus(OH_AudioCapturer *capturer,
    OH_AudioStream_FastStatus *status)
{
    if (capturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "capturer is nullptr");
    }
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (status == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "status is nullptr");
    }
    OHOS::AudioStandard::FastStatus fastStatus = audioCapturer->GetFastStatus();
    if (fastStatus == OHOS::AudioStandard::FastStatus::FASTSTATUS_INVALID) {
        AUDIO_ERR_LOG("This audiocapturer can not get the fast status");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    *status = (OH_AudioStream_FastStatus)fastStatus;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_Flush(OH_AudioCapturer* capturer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::FLUSH, __FUNCTION__, "convert capturer failed");
    }

    if (audioCapturer->Flush()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}


OH_AudioStream_Result OH_AudioCapturer_GetCurrentState(OH_AudioCapturer* capturer, OH_AudioStream_State* state)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (state == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "state is nullptr");
    }

    OHOS::AudioStandard::CapturerState capturerState = audioCapturer->GetCurrentState();
    *state = (OH_AudioStream_State)capturerState;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetLatencyMode(OH_AudioCapturer* capturer,
    OH_AudioStream_LatencyMode* latencyMode)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (latencyMode == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "latencyMode is nullptr");
    }
    OHOS::AudioStandard::AudioCapturerInfo capturerInfo;
    audioCapturer->GetCapturerInfo(capturerInfo);
    *latencyMode = (OH_AudioStream_LatencyMode)capturerInfo.capturerFlags;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetStreamId(OH_AudioCapturer* capturer, uint32_t* streamId)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (streamId == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "streamId is nullptr");
    }
    audioCapturer->GetStreamId(*streamId);
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetChannelCount(OH_AudioCapturer* capturer, int32_t* channelCount)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (channelCount == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "channelCount is nullptr");
    }
    *channelCount = audioCapturer->GetChannelCount();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetSamplingRate(OH_AudioCapturer* capturer, int32_t* rate)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (rate == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "rate is nullptr");
    }

    *rate = audioCapturer->GetSamplingRate();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetSampleFormat(OH_AudioCapturer* capturer,
    OH_AudioStream_SampleFormat* sampleFormat)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (sampleFormat == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "sampleFormat is nullptr");
    }
    *sampleFormat = (OH_AudioStream_SampleFormat)audioCapturer->GetSampleFormat();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetEncodingType(OH_AudioCapturer* capturer,
    OH_AudioStream_EncodingType* encodingType)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (encodingType == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "encodingType is nullptr");
    }
    *encodingType = (OH_AudioStream_EncodingType)audioCapturer->GetEncodingType();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetCapturerInfo(OH_AudioCapturer* capturer,
    OH_AudioStream_SourceType* sourceType)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (sourceType == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "sourceType is nullptr");
    }
    OHOS::AudioStandard::AudioCapturerInfo capturerInfo;
    audioCapturer->GetCapturerInfo(capturerInfo);
    *sourceType = (OH_AudioStream_SourceType)capturerInfo.sourceType;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetFrameSizeInCallback(OH_AudioCapturer* capturer, int32_t* frameSize)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (frameSize == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "frameSize is nullptr");
    }

    *frameSize = audioCapturer->GetFrameSizeInCallback();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetTimestamp(OH_AudioCapturer* capturer,
    clockid_t clockId, int64_t* framePosition, int64_t* timestamp)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (clockId != CLOCK_MONOTONIC) {
        return ReturnCapturerInvalidParam(AudioFaultCode::CAP_QUERY_CLOCK_ID_INVALID, __FUNCTION__,
            "error clockId value");
    }
    if (framePosition == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "framePosition is nullptr");
    }
    if (timestamp == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "timestamp is nullptr");
    }

    Timestamp stamp;
    Timestamp::Timestampbase base = Timestamp::Timestampbase::MONOTONIC;
    bool ret = audioCapturer->GetAudioTime(stamp, base);
    if (!ret) {
        AUDIO_ERR_LOG("GetAudioTime error!");
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_AUDIO_TIME_FAIL, AUDIOSTREAM_ERROR_ILLEGAL_STATE, __FUNCTION__,
            "GetAudioTime failed");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    *framePosition = stamp.framePosition;
    *timestamp = stamp.time.tv_sec * SECOND_TO_NANOSECOND + stamp.time.tv_nsec;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetFramesRead(OH_AudioCapturer* capturer, int64_t* frames)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (frames == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "frames is nullptr");
    }

    *frames = audioCapturer->GetFramesRead();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_SetIndependentAudioSessionStrategy(
    OH_AudioCapturer* capturer, const OH_AudioSession_Strategy *strategy, uint32_t behavior)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::CONFIG, __FUNCTION__, "convert capturer failed");
    }
    if (strategy == nullptr) {
        return ReturnCapturerInvalidParam(AudioFaultCode::CAP_CONFIG_STRATEGY_NULL, __FUNCTION__,
            "strategy is nullptr");
    }
    if ((behavior & ~static_cast<uint32_t>(OHOS::AudioStandard::AudioSessionBehaviorFlags::MASK_VALID_BEHAVIOR))
        != 0) {
        return ReturnCapturerInvalidParam(AudioFaultCode::CAP_CONFIG_BEHAVIOR_INVALID, __FUNCTION__,
            "param behavior is invalid");
    }

    OHOS::AudioStandard::AudioSessionStrategy audioStrategy;
    audioStrategy.concurrencyMode =
        static_cast<OHOS::AudioStandard::AudioConcurrencyMode>(strategy->concurrencyMode);
    switch (audioStrategy.concurrencyMode) {
        case OHOS::AudioStandard::AudioConcurrencyMode::DEFAULT:
        case OHOS::AudioStandard::AudioConcurrencyMode::MIX_WITH_OTHERS:
        case OHOS::AudioStandard::AudioConcurrencyMode::DUCK_OTHERS:
        case OHOS::AudioStandard::AudioConcurrencyMode::PAUSE_OTHERS:
            break;
        default:
            AUDIO_ERR_LOG("concurrencyMode is invalid");
            return ReturnCapturerInvalidParam(AudioFaultCode::CAP_CONFIG_CONCURRENCY_MODE_INVALID, __FUNCTION__,
                "concurrencyMode is invalid");
    }
    int32_t ret = audioCapturer->SetIndependentAudioSessionStrategy(audioStrategy, behavior);
    if (!(ret == OHOS::AudioStandard::SUCCESS)) {
        ReportCapturerFault(AudioFaultCode::CAP_CONFIG_STATE_ILLEGAL, AUDIOSTREAM_ERROR_ILLEGAL_STATE, __FUNCTION__,
            "Set independent audio session strategy failed");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioCapturer_GetOverflowCount(OH_AudioCapturer* capturer, uint32_t* count)
{
    OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(capturer);
    if (audioCapturer == nullptr) {
        return ReturnCapturerInstanceNull(CapturerApiScene::QUERY, __FUNCTION__, "convert capturer failed");
    }
    if (count == nullptr) {
        return ReturnCapturerOutputParamNull(__FUNCTION__, "count is nullptr");
    }

    *count = audioCapturer->GetOverflowCount();
    return AUDIOSTREAM_SUCCESS;
}

namespace OHOS {
namespace AudioStandard {
OHAudioCapturer::OHAudioCapturer()
{
    AUDIO_INFO_LOG("OHAudioCapturer created!");
}

OHAudioCapturer::~OHAudioCapturer()
{
    AUDIO_INFO_LOG("OHAudioCapturer destroyed!");
}

bool OHAudioCapturer::Initialize(const AudioCapturerOptions& capturerOptions)
{
    audioCapturer_ = AudioCapturer::CreateCapturer(capturerOptions);
    isModernInnerCapturer_ = capturerOptions.playbackCaptureConfig.isModernInnerCapturer;
    return audioCapturer_ != nullptr;
}

bool OHAudioCapturer::Start()
{
    if (audioCapturer_ == nullptr) {
        AUDIO_ERR_LOG("capturer client is nullptr");
        return false;
    }
    return audioCapturer_->Start();
}

bool OHAudioCapturer::Pause()
{
    if (audioCapturer_ == nullptr) {
        AUDIO_ERR_LOG("capturer client is nullptr");
        return false;
    }
    return audioCapturer_->Pause();
}

bool OHAudioCapturer::Stop()
{
    if (audioCapturer_ == nullptr) {
        AUDIO_ERR_LOG("capturer client is nullptr");
        return false;
    }
    return audioCapturer_->Stop();
}

bool OHAudioCapturer::Flush()
{
    if (audioCapturer_ == nullptr) {
        AUDIO_ERR_LOG("capturer client is nullptr");
        return false;
    }
    return audioCapturer_->Flush();
}

bool OHAudioCapturer::Release()
{
    if (audioCapturer_ == nullptr) {
        AUDIO_ERR_LOG("capturer client is nullptr");
        return false;
    }

    if (!audioCapturer_->Release()) {
        return false;
    }
    audioCapturer_ = nullptr;
    audioCapturerCallback_= nullptr;
    return true;
}

CapturerState OHAudioCapturer::GetCurrentState()
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_INSTANCE_NULL, CAPTURER_INVALID, __FUNCTION__,
            "capturer client is nullptr");
        return CAPTURER_INVALID;
    }
    return audioCapturer_->GetStatus();
}

void OHAudioCapturer::GetStreamId(uint32_t &streamId)
{
    CHECK_AND_RETURN_LOG(audioCapturer_ != nullptr, "capturer client is nullptr");
    audioCapturer_->GetAudioStreamId(streamId);
}

AudioChannel OHAudioCapturer::GetChannelCount()
{
    CHECK_AND_RETURN_RET_LOG(audioCapturer_ != nullptr, MONO, "capturer client is nullptr");
    AudioCapturerParams params;
    audioCapturer_->GetParams(params);
    return params.audioChannel;
}

int32_t OHAudioCapturer::GetSamplingRate()
{
    CHECK_AND_RETURN_RET_LOG(audioCapturer_ != nullptr, MONO, "capturer client is nullptr");
    AudioCapturerParams params;
    audioCapturer_->GetParams(params);
    return params.samplingRate;
}

AudioEncodingType OHAudioCapturer::GetEncodingType()
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_INSTANCE_NULL, ENCODING_INVALID, __FUNCTION__,
            "capturer client is nullptr");
        return ENCODING_INVALID;
    }
    AudioCapturerParams params;
    audioCapturer_->GetParams(params);
    return params.audioEncoding;
}

void OHAudioCapturer::GetCapturerInfo(AudioCapturerInfo& capturerInfo)
{
    CHECK_AND_RETURN_LOG(audioCapturer_ != nullptr, "capturer client is nullptr");
    audioCapturer_->GetCapturerInfo(capturerInfo);
}

AudioSampleFormat OHAudioCapturer::GetSampleFormat()
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_INSTANCE_NULL, INVALID_WIDTH, __FUNCTION__,
            "capturer client is nullptr");
        return INVALID_WIDTH;
    }
    AudioCapturerParams params;
    audioCapturer_->GetParams(params);
    return params.audioSampleFormat;
}

void OHAudioCapturer::SetCapturerCallback(CapturerCallback capturerCallbacks, void *userData)
{
    CHECK_AND_RETURN_LOG(audioCapturer_ != nullptr, "capturer client is nullptr");
    int32_t ret = audioCapturer_->SetCaptureMode(CAPTURE_MODE_CALLBACK);
    CHECK_AND_RETURN_LOG(ret == SUCCESS, "SetCaptureMode failed");

    SetInterruptCallback(capturerCallbacks, userData);
    SetErrorCallback(capturerCallbacks, userData);
    SetReadDataCallback(capturerCallbacks, userData);
    SetStreamEventCallback(capturerCallbacks, userData);
}

int64_t OHAudioCapturer::GetFramesRead()
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_INSTANCE_NULL, ERROR, __FUNCTION__,
            "capturer client is nullptr");
        return ERROR;
    }
    return audioCapturer_->GetFramesRead();
}

bool OHAudioCapturer::GetAudioTime(Timestamp &timestamp, Timestamp::Timestampbase base)
{
    CHECK_AND_RETURN_RET_LOG(audioCapturer_ != nullptr, false, "capturer client is nullptr");
    return audioCapturer_->GetAudioTime(timestamp, base);
}

int32_t OHAudioCapturer::GetFrameSizeInCallback()
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_INSTANCE_NULL, ERROR, __FUNCTION__,
            "capturer client is nullptr");
        return ERROR;
    }
    uint32_t frameSize;
    audioCapturer_->GetFrameCount(frameSize);
    return static_cast<int32_t>(frameSize);
}

int32_t OHAudioCapturer::SetInputDevice(DeviceType deviceType)
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_SWITCH_INSTANCE_NULL, ERROR, __FUNCTION__,
            "capturer client is nullptr");
        return ERROR;
    }
    return audioCapturer_->SetInputDevice(deviceType);
}

int32_t OHAudioCapturer::SetMuteHint(bool mute)
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_CONFIG_INSTANCE_NULL, ERROR, __FUNCTION__,
            "capturer client is nullptr");
        return ERROR;
    }
    return audioCapturer_->SetMuteHint(mute);
}

FastStatus OHAudioCapturer::GetFastStatus()
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_INSTANCE_NULL, FASTSTATUS_INVALID, __FUNCTION__,
            "capturer client is nullptr");
        return FASTSTATUS_INVALID;
    }
    return audioCapturer_->GetFastStatus();
}

int32_t OHAudioCapturer::GetBufferDesc(BufferDesc &bufDesc) const
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_SEND_STREAM_NULL, ERROR, __FUNCTION__, "capturer client is nullptr");
        return ERROR;
    }
    return audioCapturer_->GetBufferDesc(bufDesc);
}

int32_t OHAudioCapturer::Enqueue(const BufferDesc &bufDesc) const
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_SEND_STREAM_NULL, ERROR, __FUNCTION__, "capturer client is nullptr");
        return ERROR;
    }
    return audioCapturer_->Enqueue(bufDesc);
}

int32_t OHAudioCapturer::SelectInputDevice(OH_AudioDeviceDescriptor *desc) const
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_SWITCH_INSTANCE_NULL, ERR_INVALID_PARAM, __FUNCTION__,
            "capturer client is nullptr");
        return ERR_INVALID_PARAM;
    }
    if (desc == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_SWITCH_DEVICE_PARAM_INVALID, ERR_INVALID_PARAM, __FUNCTION__,
            "device descriptor is nullptr");
        return ERR_INVALID_PARAM;
    }
    return audioCapturer_->SelectInputDevice(OHAudioCommon::ConvertDevice(desc));
}

uint32_t OHAudioCapturer::GetOverflowCount() const
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_QUERY_INSTANCE_NULL, ERROR, __FUNCTION__,
            "capturer client is nullptr");
        return ERROR;
    }
    return audioCapturer_->GetOverflowCount();
}

inline uint32_t GetCapturerFaultCode(AudioErrors errorCode)
{
    switch (errorCode) {
        case ERROR_ILLEGAL_STATE:
            return AudioFaultCode::CAP_STATE_INCONSISTENT;
        case ERROR_INVALID_PARAM:
            return AudioFaultCode::CAP_CALLBACK_INVALID_PARAM;
        case ERROR_SYSTEM:
            return AudioFaultCode::CAP_CALLBACK_SYSTEM_ERROR;
        default:
            return AudioFaultCode::CAP_CALLBACK_SYSTEM_ERROR;
    }
}

OH_AudioStream_Result OHAudioCapturerErrorCallback::GetErrorResult(AudioErrors errorCode) const
{
    AUDIO_ERR_LOG("%{public}s", GetFaultDescription(GetCapturerFaultCode(errorCode)).c_str());
    switch (errorCode) {
        case ERROR_ILLEGAL_STATE:
            return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
        case ERROR_INVALID_PARAM:
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
        case ERROR_SYSTEM:
            return AUDIOSTREAM_ERROR_SYSTEM;
        default:
            return AUDIOSTREAM_ERROR_SYSTEM;
    }
}

void OHAudioCapturerErrorCallback::OnError(AudioErrors errorCode)
{
    OHAudioCapturer* audioCapturer = (OHAudioCapturer*)ohAudioCapturer_;
    CHECK_AND_RETURN_LOG(audioCapturer != nullptr, "capturer client is nullptr");

    uint32_t faultCode = GetCapturerFaultCode(errorCode);
    AUDIO_ERR_LOG("%{public}s", GetFaultDescription(faultCode).c_str());

    if (audioCapturer->GetCapturerErrorCallbackType() == ERROR_CALLBACK_COMBINED &&
        callbacks_.OH_AudioCapturer_OnError != nullptr) {
        OH_AudioStream_Result error = GetErrorResult(errorCode);
        callbacks_.OH_AudioCapturer_OnError(ohAudioCapturer_, userData_, error);
    }

    if (audioCapturer->GetCapturerErrorCallbackType() == ERROR_CALLBACK_SEPERATED &&
        errorCallback_ != nullptr) {
        OH_AudioStream_Result error = GetErrorResult(errorCode);
        errorCallback_(ohAudioCapturer_, userData_, error);
    }
}

void OHCapturerServiceDiedCallback::OnAudioPolicyServiceDied()
{
    CHECK_AND_RETURN_LOG(ohAudioCapturer_ != nullptr, "renderer client is nullptr");
    OHAudioCapturer* audioCapturer = (OHAudioCapturer*)ohAudioCapturer_;
    if (audioCapturer->GetCapturerErrorCallbackType() == ERROR_CALLBACK_SEPERATED &&
        errorCallback_ != nullptr) {
        OH_AudioStream_Result error = AUDIOSTREAM_ERROR_SYSTEM;
        errorCallback_(ohAudioCapturer_, userData_, error);
    }
}

void OHAudioCapturerModeCallback::OnReadData(size_t length)
{
    OHAudioCapturer* audioCapturer = (OHAudioCapturer*)ohAudioCapturer_;
    OHOS::AudioStandard::ObjectRefMap objectGuard(audioCapturer);
    CHECK_AND_RETURN_LOG(audioCapturer != nullptr, "capturer client is nullptr");
    CHECK_AND_RETURN_LOG((callbacks_.OH_AudioCapturer_OnReadData != nullptr) || onReadDataCallback_ != nullptr,
        "pointer to the fuction is nullptr");
    BufferDesc bufDesc;
    int32_t ret = audioCapturer->GetBufferDesc(bufDesc);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("get bufDesc failed, bufLength=%{public}zu, dataLength=%{public}zu",
            bufDesc.bufLength, bufDesc.dataLength);
        return;
    }

    if (audioCapturer->GetCapturerReadDataCallbackType() == READ_DATA_CALLBACK_WITHOUT_RESULT &&
        callbacks_.OH_AudioCapturer_OnReadData != nullptr) {
        callbacks_.OH_AudioCapturer_OnReadData(ohAudioCapturer_, userData_,
            (void*)bufDesc.buffer, bufDesc.bufLength);
    }
    if (audioCapturer->GetCapturerReadDataCallbackType() == READ_DATA_CALLBACK_WITH_RESULT &&
        onReadDataCallback_ != nullptr) {
        onReadDataCallback_(ohAudioCapturer_, userData_, (void*)bufDesc.buffer, bufDesc.bufLength);
        if (length > bufDesc.bufLength) {
            bufDesc.dataLength = bufDesc.bufLength;
        } else {
            bufDesc.dataLength = length;
        }
    }
    audioCapturer->Enqueue(bufDesc);
}

void OHAudioCapturerDeviceChangeCallback::OnStateChange(const AudioDeviceDescriptor &deviceInfo)
{
    OHAudioCapturer* audioCapturer = (OHAudioCapturer*)ohAudioCapturer_;
    CHECK_AND_RETURN_LOG(audioCapturer != nullptr, "capturer client is nullptr");
    CHECK_AND_RETURN_LOG((callbacks_.OH_AudioCapturer_OnStreamEvent != nullptr) || onDeviceChangeCallback_ != nullptr,
        "pointer to the fuction is nullptr");
    OH_AudioStream_Event event = AUDIOSTREAM_EVENT_ROUTING_CHANGED;
    if (audioCapturer->GetCapturerStreamEventCallbackType() == STREAM_EVENT_CALLBACK_COMBINED &&
        callbacks_.OH_AudioCapturer_OnStreamEvent != nullptr) {
        callbacks_.OH_AudioCapturer_OnStreamEvent(ohAudioCapturer_, userData_, event);
    }
    if (audioCapturer->GetCapturerStreamEventCallbackType() == STREAM_EVENT_CALLBACK_SEPERATED &&
        onDeviceChangeCallback_ != nullptr) {
        std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor =
            std::make_shared<AudioDeviceDescriptor>(deviceInfo);
        OH_AudioDeviceDescriptorArray *audioDeviceDescriptorArray =
            (OH_AudioDeviceDescriptorArray *)malloc(sizeof(OH_AudioDeviceDescriptorArray));
        CHECK_AND_RETURN_LOG(audioDeviceDescriptorArray != nullptr, "audioDeviceDescriptorArray is nullptr");
        uint32_t arraySize = 1;
        int32_t arrayIndex = 0;
        audioDeviceDescriptorArray->size = arraySize;
        audioDeviceDescriptorArray->descriptors =
            (OH_AudioDeviceDescriptor **)malloc(sizeof(OH_AudioDeviceDescriptor *) * arraySize);
        if (audioDeviceDescriptorArray->descriptors == nullptr) {
            free(audioDeviceDescriptorArray);
            AUDIO_ERR_LOG("audioDeviceDescriptorArray->descriptors is nullptr");
            return;
        }
        audioDeviceDescriptorArray->descriptors[arrayIndex] =
            (OH_AudioDeviceDescriptor *)(new OHAudioDeviceDescriptor(audioDeviceDescriptor));
        if (audioDeviceDescriptorArray->descriptors[arrayIndex] == nullptr) {
            free(audioDeviceDescriptorArray->descriptors);
            free(audioDeviceDescriptorArray);
            AUDIO_ERR_LOG("audioDeviceDescriptorArray->descriptors[%{public}d] is nullptr", arrayIndex);
            return;
        }
        onDeviceChangeCallback_(ohAudioCapturer_, userData_, audioDeviceDescriptorArray);
    }
}

void OHAudioCapturerCallback::OnInterrupt(const InterruptEvent &interruptEvent)
{
    OHAudioCapturer *audioCapturer = (OHAudioCapturer*)ohAudioCapturer_;
    CHECK_AND_RETURN_LOG(ohAudioCapturer_ != nullptr, "capturer client is nullptr");
    if (audioCapturer->GetCapturerInterruptEventCallbackType() == INTERRUPT_EVENT_CALLBACK_COMBINED &&
        callbacks_.OH_AudioCapturer_OnInterruptEvent != nullptr) {
        OH_AudioInterrupt_ForceType type = (OH_AudioInterrupt_ForceType)(interruptEvent.forceType);
        OH_AudioInterrupt_Hint hint = OH_AudioInterrupt_Hint(interruptEvent.hintType);
        callbacks_.OH_AudioCapturer_OnInterruptEvent(ohAudioCapturer_, userData_, type, hint);
    } else if (audioCapturer->GetCapturerInterruptEventCallbackType() == INTERRUPT_EVENT_CALLBACK_SEPERATED &&
        onInterruptEventCallback_ != nullptr) {
        OH_AudioInterrupt_ForceType type = (OH_AudioInterrupt_ForceType)(interruptEvent.forceType);
        OH_AudioInterrupt_Hint hint = OH_AudioInterrupt_Hint(interruptEvent.hintType);
        onInterruptEventCallback_(ohAudioCapturer_, userData_, type, hint);
    }
}

void OHAudioCapturerFastStatusChangeCallback::OnFastStatusChange(FastStatus status)
{
    CHECK_AND_RETURN_LOG(ohAudioCapturer_ != nullptr, "capturer client is nullptr");
    CHECK_AND_RETURN_LOG(callback_ != nullptr, "pointer to the function is nullptr");

    callback_(ohAudioCapturer_, userData_, static_cast<OH_AudioStream_FastStatus>(status));
}

void OHAudioCapturerOnPlaybackCaptureStartCallback::OnPlaybackCaptureStartResult(
    PlaybackCaptureStartState state)
{
    CHECK_AND_RETURN_LOG(ohAudioCapturer_ != nullptr, "capturer client is nullptr");
    CHECK_AND_RETURN_LOG(callback_ != nullptr, "pointer to the function is nullptr");

    callback_(ohAudioCapturer_, userData_, static_cast<OH_AudioStream_PlaybackCaptureStartState>(state));
    if (state == START_STATE_SUCCESS) {
        OHOS::AudioStandard::OHAudioCapturer *audioCapturer = convertCapturer(ohAudioCapturer_);
        CHECK_AND_RETURN_LOG(audioCapturer != nullptr, "convert capturer failed");
        audioCapturer->Start();
    }
}

void OHAudioCapturer::SetReadDataCallback(CapturerCallback capturerCallbacks, void* userData)
{
    if (readDataCallbackType_ == READ_DATA_CALLBACK_WITH_RESULT &&
        capturerCallbacks.onReadDataCallback != nullptr) {
        std::shared_ptr<AudioCapturerReadCallback> callback = std::make_shared<OHAudioCapturerModeCallback>(
            capturerCallbacks.onReadDataCallback, (OH_AudioCapturer*)this, userData);
        int32_t ret = audioCapturer_->SetCapturerReadCallback(callback);
        CHECK_AND_RETURN_LOG(ret == SUCCESS, "SetCapturerReadCallback failed");
        AUDIO_INFO_LOG("The read callback function with result");
    } else if (readDataCallbackType_ == READ_DATA_CALLBACK_WITHOUT_RESULT &&
        capturerCallbacks.callbacks.OH_AudioCapturer_OnReadData != nullptr) {
        std::shared_ptr<AudioCapturerReadCallback> callback = std::make_shared<OHAudioCapturerModeCallback>(
            capturerCallbacks.callbacks, (OH_AudioCapturer*)this, userData);
        int32_t ret = audioCapturer_->SetCapturerReadCallback(callback);
        CHECK_AND_RETURN_LOG(ret == SUCCESS, "SetCapturerReadCallback failed");
        AUDIO_INFO_LOG("The read callback function without result");
    } else {
        AUDIO_WARNING_LOG("The read callback function is not set");
    }
}

void OHAudioCapturer::SetStreamEventCallback(CapturerCallback capturerCallbacks, void* userData)
{
    if (streamEventCallbackType_ == STREAM_EVENT_CALLBACK_SEPERATED &&
        capturerCallbacks.onDeviceChangeCallback != nullptr) {
        std::shared_ptr<AudioCapturerDeviceChangeCallback> callback =
            std::make_shared<OHAudioCapturerDeviceChangeCallback>(capturerCallbacks.onDeviceChangeCallback,
            (OH_AudioCapturer*)this, userData);
        int32_t ret = audioCapturer_->SetAudioCapturerDeviceChangeCallback(callback);
        CHECK_AND_RETURN_LOG(ret == SUCCESS, "SetAudioCapturerDeviceChangeCallback failed");
        AUDIO_INFO_LOG("The stream event callback function with result");
    } else {
        AUDIO_WARNING_LOG("The stream event callback function only supports seperated set");
    }
}

void OHAudioCapturer::SetInterruptCallback(CapturerCallback capturerCallbacks, void *userData)
{
    if (interruptCallbackType_ == INTERRUPT_EVENT_CALLBACK_SEPERATED &&
        capturerCallbacks.onInterruptEventCallback != nullptr) {
        audioCapturerCallback_ = std::make_shared<OHAudioCapturerCallback>(
            capturerCallbacks.onInterruptEventCallback, (OH_AudioCapturer*)this, userData);
        int32_t ret = audioCapturer_->SetCapturerCallback(audioCapturerCallback_);
        CHECK_AND_RETURN_LOG(ret == SUCCESS, "SetCapturerCallback failed");
        AUDIO_INFO_LOG("The Interrupt callback function is for PCM type with result");
    } else if (interruptCallbackType_ == INTERRUPT_EVENT_CALLBACK_COMBINED &&
        capturerCallbacks.callbacks.OH_AudioCapturer_OnInterruptEvent != nullptr) {
        audioCapturerCallback_ = std::make_shared<OHAudioCapturerCallback>(
            capturerCallbacks.callbacks, (OH_AudioCapturer*)this, userData);
        int32_t ret = audioCapturer_->SetCapturerCallback(audioCapturerCallback_);
        CHECK_AND_RETURN_LOG(ret == SUCCESS, "SetCapturerCallback failed");
        AUDIO_INFO_LOG("The Interrupt callback function is for PCM type without result");
    } else {
        AUDIO_WARNING_LOG("The Interrupt callback function is not set");
    }
}

void OHAudioCapturer::SetErrorCallback(CapturerCallback capturerCallbacks, void *userData)
{
    if (errorCallbackType_ == ERROR_CALLBACK_SEPERATED &&
        capturerCallbacks.onErrorCallback != nullptr) {
        std::shared_ptr<AudioCapturerPolicyServiceDiedCallback> callback =
            std::make_shared<OHCapturerServiceDiedCallback>(capturerCallbacks.onErrorCallback,
                (OH_AudioCapturer*)this, userData);
        int32_t clientPid = getpid();
        audioCapturer_->RegisterAudioPolicyServerDiedCb(clientPid, callback);

        std::shared_ptr<AudioCapturerErrorCallback> errorCallback = std::make_shared<OHAudioCapturerErrorCallback>(
            capturerCallbacks.onErrorCallback, (OH_AudioCapturer*)this, userData);
        audioCapturer_->SetAudioCapturerErrorCallback(errorCallback);
    } else {
        AUDIO_WARNING_LOG("The audio capturer error callback function only supports seperated set");
    }
}

void OHAudioCapturer::SetCapturerReadDataCallbackType(ReadDataCallbackType readDataCallbackType)
{
    readDataCallbackType_ = readDataCallbackType;
}

void OHAudioCapturer::SetCapturerStreamEventCallbackType(StreamEventCallbackType streamEventCallbackType)
{
    streamEventCallbackType_ = streamEventCallbackType;
}

void OHAudioCapturer::SetCapturerWillMuteWhenInterrupted(InterruptStrategy strategy)
{
    CHECK_AND_RETURN_LOG(audioCapturer_ != nullptr, "capturer client is nullptr");
    audioCapturer_->SetInterruptStrategy(strategy);
}

ReadDataCallbackType OHAudioCapturer::GetCapturerReadDataCallbackType()
{
    return readDataCallbackType_;
}

StreamEventCallbackType OHAudioCapturer::GetCapturerStreamEventCallbackType()
{
    return streamEventCallbackType_;
}

void OHAudioCapturer::SetCapturerInterruptEventCallbackType(InterruptEventCallbackType callbackType)
{
    interruptCallbackType_ = callbackType;
    CHECK_AND_RETURN_LOG(audioCapturer_ != nullptr, "capturer client is nullptr");
    audioCapturer_->SetInterruptEventCallbackType(callbackType);
}

InterruptEventCallbackType OHAudioCapturer::GetCapturerInterruptEventCallbackType()
{
    return interruptCallbackType_;
}

void OHAudioCapturer::SetCapturerErrorCallbackType(ErrorCallbackType errorCallbackType)
{
    errorCallbackType_ = errorCallbackType;
}

ErrorCallbackType OHAudioCapturer::GetCapturerErrorCallbackType()
{
    return errorCallbackType_;
}

void OHAudioCapturer::SetCapturerFastStatusChangeCallback(OH_AudioCapturer_OnFastStatusChange callback, void *userData)
{
    CHECK_AND_RETURN_LOG(audioCapturer_ != nullptr, "capturer client is nullptr");
    CHECK_AND_RETURN_LOG(callback != nullptr, "callback is nullptr");
    audioCapturerFastStatusChangeCallback_ = std::make_shared<OHAudioCapturerFastStatusChangeCallback> (callback,
        reinterpret_cast<OH_AudioCapturer*>(this), userData);
    audioCapturer_->SetFastStatusChangeCallback(audioCapturerFastStatusChangeCallback_);
}

int32_t OHAudioCapturer::StartPlaybackCapture(OH_AudioCapturer* capturer,
    OH_AudioCapturer_OnPlaybackCaptureStartCallback callback, void* userData)
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_START_INSTANCE_NULL, ERROR, __FUNCTION__,
            "capturer client is nullptr");
        return ERROR;
    }
    if (callback == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_START_CALLBACK_NULL, ERROR, __FUNCTION__, "callback is nullptr");
        return ERROR;
    }
    capturerOnPlaybackCaptureStartCallback_ = std::make_shared<OHAudioCapturerOnPlaybackCaptureStartCallback> (callback,
        reinterpret_cast<OH_AudioCapturer*>(this), userData);
    audioCapturer_->SetPlaybackCaptureStartStateCallback(capturerOnPlaybackCaptureStartCallback_);

    return audioCapturer_->StartPlaybackCapture();
}

bool OHAudioCapturer::IsModernInnerCapturer()
{
    CHECK_AND_RETURN_RET_LOG(audioCapturer_ != nullptr, false, "capturer client is nullptr");
    AudioCapturerInfo capturerInfo;
    CHECK_AND_RETURN_RET(audioCapturer_->GetCapturerInfo(capturerInfo) == SUCCESS, false);
    CHECK_AND_RETURN_RET(capturerInfo.sourceType == SOURCE_TYPE_PLAYBACK_CAPTURE && isModernInnerCapturer_, false);
    return true;
}

int32_t OHAudioCapturer::SetIndependentAudioSessionStrategy(
    const AudioSessionStrategy &strategy, const uint32_t behavior)
{
    if (audioCapturer_ == nullptr) {
        ReportCapturerFault(AudioFaultCode::CAP_CONFIG_INSTANCE_NULL, ERROR, __FUNCTION__,
            "capturer client is nullptr");
        return ERROR;
    }
    return audioCapturer_->SetIndependentAudioSessionStrategy(strategy, behavior);
}
}  // namespace AudioStandard
}  // namespace OHOS
