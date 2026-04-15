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
#define LOG_TAG "OHAudioRenderer"
#endif

#include "OHAudioRenderer.h"
#include <limits>
#include "audio_errors.h"
#include "audio_utils.h"
#include "OHAudioCommon.h"
#include "audio_fault_code.h"

using OHOS::AudioStandard::Timestamp;

static const int64_t SECOND_TO_NANOSECOND = 1000000000;

static constexpr float MIN_LOUDNESS_GAIN = -90.0;
static constexpr float MAX_LOUDNESS_GAIN = 24.0;

inline void ReportRendererFault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, %{public}s", GetFaultDescription(faultCode).c_str(), extraInfo.c_str());
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::AUDIO_STREAM_CREATE_ERROR_STATS,
        Media::MediaMonitor::EventType::FAULT_EVENT);
    bean->Add("FAULT_CODE", static_cast<int32_t>(faultCode));
    bean->Add("ERROR_CODE", errCode);
    bean->Add("FUNC_NAME", funcName);
    bean->Add("IS_PLAYBACK", 1);
    bean->Add("CLIENT_UID", static_cast<int32_t>(getuid()));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

static OHOS::AudioStandard::OHAudioRenderer *convertRenderer(OH_AudioRenderer *renderer)
{
    return (OHOS::AudioStandard::OHAudioRenderer*) renderer;
}

static OH_AudioStream_Result ConvertError(int32_t err)
{
    if (err == OHOS::AudioStandard::SUCCESS) {
        return AUDIOSTREAM_SUCCESS;
    } else if (err == OHOS::AudioStandard::ERR_INVALID_PARAM) {
        return AUDIOSTREAM_ERROR_INVALID_PARAM;
    } else if (err == OHOS::AudioStandard::ERR_ILLEGAL_STATE) {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    return AUDIOSTREAM_ERROR_SYSTEM;
}

enum class RendererApiScene {
    START,
    PAUSE,
    STOP,
    FLUSH,
    RELEASE,
    QUERY,
    CONFIG,
    SWITCH_DEVICE,
    VOLUME,
};

inline uint32_t GetRendererInstanceNullFaultCode(RendererApiScene scene)
{
    switch (scene) {
        case RendererApiScene::START:
            return AudioFaultCode::PLAY_START_DEPENDENCY_NULL;
        case RendererApiScene::PAUSE:
            return AudioFaultCode::PLAY_PAUSE_INSTANCE_NULL;
        case RendererApiScene::STOP:
            return AudioFaultCode::PLAY_STOP_INSTANCE_NULL;
        case RendererApiScene::FLUSH:
            return AudioFaultCode::PLAY_FLUSH_INSTANCE_NULL;
        case RendererApiScene::RELEASE:
            return AudioFaultCode::PLAY_RELEASE_INSTANCE_NULL;
        case RendererApiScene::SWITCH_DEVICE:
            return AudioFaultCode::PLAY_SWITCH_DEPENDENCY_NULL;
        case RendererApiScene::VOLUME:
            return AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL;
        case RendererApiScene::CONFIG:
            return AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL;
        case RendererApiScene::QUERY:
        default:
            return AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL;
    }
}

inline uint32_t GetRendererOutputParamNullFaultCode(RendererApiScene scene)
{
    return scene == RendererApiScene::VOLUME ? AudioFaultCode::PLAY_VOLUME_OUTPUT_PARAM_NULL :
        AudioFaultCode::PLAY_QUERY_INVALID_PARAM;
}

inline OH_AudioStream_Result ReturnRendererInstanceNull(RendererApiScene scene, const char *funcName,
    const char *extraInfo)
{
    ReportRendererFault(GetRendererInstanceNullFaultCode(scene), AUDIOSTREAM_ERROR_INVALID_PARAM, funcName,
        extraInfo);
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

inline OH_AudioStream_Result ReturnRendererOutputParamNull(RendererApiScene scene, const char *funcName,
    const char *extraInfo)
{
    ReportRendererFault(GetRendererOutputParamNullFaultCode(scene), AUDIOSTREAM_ERROR_INVALID_PARAM, funcName,
        extraInfo);
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

inline OH_AudioStream_Result ReturnRendererInvalidParam(uint32_t faultCode, const char *funcName,
    const char *extraInfo)
{
    ReportRendererFault(faultCode, AUDIOSTREAM_ERROR_INVALID_PARAM, funcName, extraInfo);
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

OH_AudioStream_Result OH_AudioRenderer_Start(OH_AudioRenderer *renderer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::START, __FUNCTION__, "convert renderer failed");
    }
    if (audioRenderer->Start()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioRenderer_Pause(OH_AudioRenderer *renderer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::PAUSE, __FUNCTION__, "convert renderer failed");
    }

    if (audioRenderer->Pause()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioRenderer_Stop(OH_AudioRenderer *renderer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::STOP, __FUNCTION__, "convert renderer failed");
    }

    if (audioRenderer->Stop()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioRenderer_Flush(OH_AudioRenderer *renderer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::FLUSH, __FUNCTION__, "convert renderer failed");
    }

    if (audioRenderer->Flush()) {
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioRenderer_Release(OH_AudioRenderer *renderer)
{
    AUDIO_INFO_LOG("in");
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::RELEASE, __FUNCTION__, "convert renderer failed");
    }

    if (audioRenderer->Release()) {
        OHOS::AudioStandard::ObjectRefMap<OHOS::AudioStandard::OHAudioRenderer>::DecreaseRef(audioRenderer);
        return AUDIOSTREAM_SUCCESS;
    } else {
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
}

OH_AudioStream_Result OH_AudioRenderer_GetCurrentState(OH_AudioRenderer *renderer, OH_AudioStream_State *state)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    OHOS::AudioStandard::RendererState rendererState = audioRenderer->GetCurrentState();
    if (state == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "state is nullptr");
    }
    *state = (OH_AudioStream_State)rendererState;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetSamplingRate(OH_AudioRenderer *renderer, int32_t *rate)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (rate == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "rate is nullptr");
    }
    *rate = audioRenderer->GetSamplingRate();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetStreamId(OH_AudioRenderer *renderer, uint32_t *streamId)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (streamId == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "streamId is nullptr");
    }
    audioRenderer->GetStreamId(*streamId);
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetChannelCount(OH_AudioRenderer *renderer, int32_t *channelCount)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (channelCount == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "channelCount is nullptr");
    }
    *channelCount = audioRenderer->GetChannelCount();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetSampleFormat(OH_AudioRenderer *renderer,
    OH_AudioStream_SampleFormat *sampleFormat)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (sampleFormat == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "sampleFormat is nullptr");
    }
    *sampleFormat = (OH_AudioStream_SampleFormat)audioRenderer->GetSampleFormat();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetLatencyMode(OH_AudioRenderer *renderer,
    OH_AudioStream_LatencyMode *latencyMode)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    OHOS::AudioStandard::AudioRendererInfo rendererInfo;
    audioRenderer->GetRendererInfo(rendererInfo);
    if (latencyMode == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "latencyMode is nullptr");
    }
    *latencyMode = (OH_AudioStream_LatencyMode)rendererInfo.rendererFlags;

    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetRendererInfo(OH_AudioRenderer *renderer,
    OH_AudioStream_Usage *usage)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    OHOS::AudioStandard::AudioRendererInfo rendererInfo;
    audioRenderer->GetRendererInfo(rendererInfo);
    if (usage == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "usage is nullptr");
    }
    *usage = (OH_AudioStream_Usage)rendererInfo.streamUsage;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetRendererPrivacy(OH_AudioRenderer* renderer,
    OH_AudioStream_PrivacyType* privacy)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (privacy == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "privacy is nullptr");
    }
    *privacy = (OH_AudioStream_PrivacyType)audioRenderer->GetRendererPrivacy();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetEncodingType(OH_AudioRenderer *renderer,
    OH_AudioStream_EncodingType *encodingType)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (encodingType == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "encodingType is nullptr");
    }
    *encodingType = (OH_AudioStream_EncodingType)audioRenderer->GetEncodingType();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetFramesWritten(OH_AudioRenderer *renderer, int64_t *frames)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (frames == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "frames is nullptr");
    }
    *frames = audioRenderer->GetFramesWritten();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetTimestamp(OH_AudioRenderer *renderer,
    clockid_t clockId, int64_t *framePosition, int64_t *timestamp)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (clockId != CLOCK_MONOTONIC) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_QUERY_CLOCK_ID_INVALID, __FUNCTION__,
            "error clockId value");
    }
    Timestamp stamp;
    Timestamp::Timestampbase base = Timestamp::Timestampbase::MONOTONIC;
    bool ret = audioRenderer->GetTimestamp(stamp, base);
    if (!ret) {
        AUDIO_ERR_LOG("GetTimestamp error!");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    if (framePosition == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "framePosition is nullptr");
    }
    *framePosition = stamp.framePosition;
    if (timestamp == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "timestamp is nullptr");
    }
    *timestamp = stamp.time.tv_sec * SECOND_TO_NANOSECOND + stamp.time.tv_nsec;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetAudioTimestampInfo(OH_AudioRenderer *renderer,
    int64_t *framePosition, int64_t *timestamp)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (framePosition == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "framePosition ptr err");
    }
    if (timestamp == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "timestamp ptr err");
    }
    Timestamp stamp;
    Timestamp::Timestampbase base = Timestamp::Timestampbase::MONOTONIC;
    int32_t errcode = audioRenderer->GetAudioTimestampInfo(stamp, base);
    if (errcode != OHOS::AudioStandard::SUCCESS) {
        return ConvertError(errcode);
    }
    *framePosition = stamp.framePosition;
    *timestamp = stamp.time.tv_sec * SECOND_TO_NANOSECOND + stamp.time.tv_nsec;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetFrameSizeInCallback(OH_AudioRenderer *renderer, int32_t *frameSize)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (frameSize == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "frameSize is nullptr");
    }
    *frameSize = audioRenderer->GetFrameSizeInCallback();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetSpeed(OH_AudioRenderer *renderer, float *speed)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (speed == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "speed is nullptr");
    }
    *speed = audioRenderer->GetSpeed();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetSpeed(OH_AudioRenderer *renderer, float speed)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::CONFIG, __FUNCTION__, "convert renderer failed");
    }
    audioRenderer->SetSpeed(speed);
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetUnderflowCount(OH_AudioRenderer* renderer, uint32_t* count)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (count == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "count is nullptr");
    }
    *count = audioRenderer->GetUnderflowCount();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetVolume(OH_AudioRenderer *renderer, float volume)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::VOLUME, __FUNCTION__, "convert renderer failed");
    }
    if (!(((volume >= 0) && (volume <= 1)))) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_VOLUME_VALUE_INVALID, __FUNCTION__,
            "volume set invalid");
    }
    int32_t err = audioRenderer->SetVolume(volume);
    return ConvertError(err);
}

OH_AudioStream_Result OH_AudioRenderer_SetVolumeWithRamp(OH_AudioRenderer *renderer, float volume, int32_t durationMs)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::VOLUME, __FUNCTION__, "convert renderer failed");
    }
    if (!(((volume >= 0) && (volume <= 1)))) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_VOLUME_VALUE_INVALID, __FUNCTION__,
            "volume set invalid");
    }
    int32_t err = audioRenderer->SetVolumeWithRamp(volume, durationMs);
    return ConvertError(err);
}

OH_AudioStream_Result OH_AudioRenderer_GetVolume(OH_AudioRenderer *renderer, float *volume)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::VOLUME, __FUNCTION__, "convert renderer failed");
    }
    if (volume == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::VOLUME, __FUNCTION__, "volume is nullptr");
    }
    *volume = audioRenderer->GetVolume();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetLoudnessGain(OH_AudioRenderer *renderer, float loudnessGain)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::VOLUME, __FUNCTION__, "convert renderer failed");
    }
    OH_AudioStream_Usage usage = (OH_AudioStream_Usage)audioRenderer->GetOriginalStreamUsage();
    if (!((usage == AUDIOSTREAM_USAGE_MUSIC || usage == AUDIOSTREAM_USAGE_MOVIE ||
        usage == AUDIOSTREAM_USAGE_AUDIOBOOK))) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_VOLUME_USAGE_UNSUPPORTED, __FUNCTION__,
            "audio stream type not supported");
    }
    if (!(((loudnessGain >= MIN_LOUDNESS_GAIN) && (loudnessGain <= MAX_LOUDNESS_GAIN)))) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_VOLUME_LOUDNESS_GAIN_INVALID, __FUNCTION__,
            "loudnessGain set invalid");
    }
    int32_t err = audioRenderer->SetLoudnessGain(loudnessGain);
    if (!(err != OHOS::AudioStandard::ERR_PRO_STREAM_NOT_SUPPORTED)) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_VOLUME_USAGE_UNSUPPORTED, __FUNCTION__,
            "pro stream not supported.");
    }
    if (!(err != OHOS::AudioStandard::ERROR_UNSUPPORTED)) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_VOLUME_USAGE_UNSUPPORTED, __FUNCTION__,
            "not supported.");
    }
    return ConvertError(err);
}

OH_AudioStream_Result OH_AudioRenderer_GetLoudnessGain(OH_AudioRenderer *renderer, float *loudnessGain)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::VOLUME, __FUNCTION__, "convert renderer failed");
    }
    if (loudnessGain == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::VOLUME, __FUNCTION__, "loudnessGain is nullptr");
    }
    OH_AudioStream_Usage usage = (OH_AudioStream_Usage)audioRenderer->GetOriginalStreamUsage();
    if (usage == AUDIOSTREAM_USAGE_UNKNOWN) {
        *loudnessGain = 0.0f;
    } else {
        *loudnessGain = audioRenderer->GetLoudnessGain();
    }
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetMarkPosition(OH_AudioRenderer *renderer, uint32_t samplePos,
    OH_AudioRenderer_OnMarkReachedCallback callback, void *userData)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::CONFIG, __FUNCTION__, "convert renderer failed");
    }
    if (callback == nullptr) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_CONFIG_CALLBACK_NULL, __FUNCTION__,
            "callback is nullptr");
    }
    if (!(samplePos > 0)) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_CONFIG_MARK_POSITION_INVALID, __FUNCTION__,
            "framePos set invalid");
    }
    int32_t err = audioRenderer->SetRendererPositionCallback(callback, samplePos, userData);
    return ConvertError(err);
}

OH_AudioStream_Result OH_AudioRenderer_CancelMark(OH_AudioRenderer *renderer)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::CONFIG, __FUNCTION__, "convert renderer failed");
    }
    audioRenderer->UnsetRendererPositionCallback();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetChannelLayout(OH_AudioRenderer *renderer,
    OH_AudioChannelLayout *channelLayout)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (channelLayout == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "channelLayout is nullptr");
    }
    *channelLayout = (OH_AudioChannelLayout)audioRenderer->GetChannelLayout();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetEffectMode(OH_AudioRenderer *renderer,
    OH_AudioStream_AudioEffectMode *effectMode)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (effectMode == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "effectMode is nullptr");
    }
    *effectMode = (OH_AudioStream_AudioEffectMode)audioRenderer->GetEffectMode();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetEffectMode(OH_AudioRenderer *renderer,
    OH_AudioStream_AudioEffectMode effectMode)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::CONFIG, __FUNCTION__, "convert renderer failed");
    }
    audioRenderer->SetEffectMode((OHOS::AudioStandard::AudioEffectMode)effectMode);
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetSilentModeAndMixWithOthers(
    OH_AudioRenderer* renderer, bool on)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::CONFIG, __FUNCTION__, "convert renderer failed");
    }
    audioRenderer->SetSilentModeAndMixWithOthers(on);
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetSilentModeAndMixWithOthers(
    OH_AudioRenderer* renderer, bool* on)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "convert renderer failed");
    }
    if (on == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "on is nullptr");
    }
    *on = audioRenderer->GetSilentModeAndMixWithOthers();
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetDefaultOutputDevice(
    OH_AudioRenderer* renderer, OH_AudioDevice_Type deviceType)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::SWITCH_DEVICE, __FUNCTION__, "convert renderer failed");
    }
    bool result = (deviceType == AUDIO_DEVICE_TYPE_EARPIECE || deviceType == AUDIO_DEVICE_TYPE_SPEAKER ||
        deviceType == AUDIO_DEVICE_TYPE_DEFAULT) ? true : false;
    if (!(result != false)) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_SWITCH_DEVICE_PARAM_INVALID, __FUNCTION__,
            "deviceType is not valid");
    }
    int32_t ret = audioRenderer->SetDefaultOutputDevice((OHOS::AudioStandard::DeviceType)deviceType);
    if (ret == OHOS::AudioStandard::ERR_NOT_SUPPORTED) {
        AUDIO_ERR_LOG("This audiorenderer can not reset the output device");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    } else if (ret != AUDIOSTREAM_SUCCESS) {
        AUDIO_ERR_LOG("system error when calling this function");
        return AUDIOSTREAM_ERROR_SYSTEM;
    }
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetFastStatus(OH_AudioRenderer *renderer,
    OH_AudioStream_FastStatus *status)
{
    if (renderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "renderer is nullptr");
    }
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (status == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "status is nullptr");
    }
    OHOS::AudioStandard::FastStatus fastStatus = audioRenderer->GetFastStatus();
    if (fastStatus == OHOS::AudioStandard::FastStatus::FASTSTATUS_INVALID) {
        AUDIO_ERR_LOG("This audiorenderer can not get the fast status");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    *status = (OH_AudioStream_FastStatus)fastStatus;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetKeepRunning(OH_AudioRenderer* renderer,
    bool* keepRunning)
{
    if (renderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "renderer is nullptr");
    }
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (keepRunning == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "keepRunning is nullptr");
    }
    int32_t ret = audioRenderer->GetKeepRunning(*keepRunning);
    if (!(ret == OHOS::AudioStandard::SUCCESS)) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL, AUDIOSTREAM_ERROR_SYSTEM, __FUNCTION__,
            "GetKeepRunning failed");
        return AUDIOSTREAM_ERROR_SYSTEM;
    }
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_GetLatency(OH_AudioRenderer* renderer,
    OH_AudioStream_LatencyType type, int32_t* latencyMs)
{
    if (renderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::QUERY, __FUNCTION__, "renderer is nullptr");
    }
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (latencyMs == nullptr) {
        return ReturnRendererOutputParamNull(RendererApiScene::QUERY, __FUNCTION__, "latencyMs is nullptr");
    }

    OHOS::AudioStandard::LatencyFlag flag;
    switch (type) {
        case AUDIOSTREAM_LATENCY_TYPE_ALL:
            flag = static_cast<OHOS::AudioStandard::LatencyFlag>(
                OHOS::AudioStandard::LatencyFlag::LATENCY_FLAG_ENGINE |
                OHOS::AudioStandard::LatencyFlag::LATENCY_FLAG_HARDWARE);
            break;
        case AUDIOSTREAM_LATENCY_TYPE_SOFTWARE:
            flag = OHOS::AudioStandard::LatencyFlag::LATENCY_FLAG_ENGINE;
            break;
        case AUDIOSTREAM_LATENCY_TYPE_HARDWARE:
            flag = OHOS::AudioStandard::LatencyFlag::LATENCY_FLAG_HARDWARE;
            break;
        default:
            AUDIO_ERR_LOG("invalid latency type %{public}d", static_cast<int32_t>(type));
            ReportRendererFault(AudioFaultCode::PLAY_QUERY_LATENCY_TYPE_INVALID, AUDIOSTREAM_ERROR_INVALID_PARAM,
                __FUNCTION__, "invalid latency type");
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
    }

    uint64_t latencyUs = 0;
    int32_t ret = audioRenderer->GetLatencyWithFlag(latencyUs, flag);
    if (!(ret == OHOS::AudioStandard::SUCCESS)) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL, AUDIOSTREAM_ERROR_SYSTEM, __FUNCTION__,
            "GetLatencyWithFlag failed");
        return AUDIOSTREAM_ERROR_SYSTEM;
    }

    int64_t latencyInMs = static_cast<int64_t>(latencyUs / OHOS::AudioStandard::AUDIO_US_PER_MS);
    if (!(latencyInMs <= std::numeric_limits<int32_t>::max())) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_RESULT_INVALID, AUDIOSTREAM_ERROR_SYSTEM, __FUNCTION__,
            "latency exceeds int32 range");
        return AUDIOSTREAM_ERROR_SYSTEM;
    }
    *latencyMs = static_cast<int32_t>(latencyInMs);
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioRenderer_SetIndependentAudioSessionStrategy(
    OH_AudioRenderer* renderer, const OH_AudioSession_Strategy *strategy, uint32_t behavior)
{
    OHOS::AudioStandard::OHAudioRenderer *audioRenderer = convertRenderer(renderer);
    if (audioRenderer == nullptr) {
        return ReturnRendererInstanceNull(RendererApiScene::CONFIG, __FUNCTION__, "convert renderer failed");
    }
    if (strategy == nullptr) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_CONFIG_STRATEGY_NULL, __FUNCTION__,
            "strategy is nullptr");
    }
    if (!((behavior & ~static_cast<uint32_t>(OHOS::AudioStandard::AudioSessionBehaviorFlags::MASK_VALID_BEHAVIOR))
        == 0)) {
        return ReturnRendererInvalidParam(AudioFaultCode::PLAY_CONFIG_BEHAVIOR_INVALID, __FUNCTION__,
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
            ReportRendererFault(AudioFaultCode::PLAY_CONFIG_CONCURRENCY_MODE_INVALID, AUDIOSTREAM_ERROR_INVALID_PARAM,
                __FUNCTION__, "concurrencyMode is invalid");
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
    }
    int32_t ret = audioRenderer->SetIndependentAudioSessionStrategy(audioStrategy, behavior);
    if (!(ret == OHOS::AudioStandard::SUCCESS)) {
        ReportRendererFault(AudioFaultCode::PLAY_CONFIG_STATE_ILLEGAL, AUDIOSTREAM_ERROR_ILLEGAL_STATE, __FUNCTION__,
            "Set independent audio session strategy failed");
        return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
    }
    return AUDIOSTREAM_SUCCESS;
}

namespace OHOS {
namespace AudioStandard {
OHAudioRenderer::OHAudioRenderer()
{
    AUDIO_INFO_LOG("OHAudioRenderer created!");
}

OHAudioRenderer::~OHAudioRenderer()
{
    AUDIO_INFO_LOG("OHAudioRenderer destroyed!");
}

bool OHAudioRenderer::Initialize(AudioRendererOptions &rendererOptions)
{
    // save the original stream usage for some functions based on stream usage
    originalStreamUsage_ = rendererOptions.rendererInfo.streamUsage;

    // unknown stream use music policy as default and do not allow to use offload output
    if (rendererOptions.rendererInfo.streamUsage == STREAM_USAGE_UNKNOWN) {
        AUDIO_WARNING_LOG("stream usage is unknown, use music policy as default "
            "and do not allow to use offload output");
        rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_MUSIC;
        rendererOptions.rendererInfo.isOffloadAllowed = false;
    }
    audioRenderer_ = AudioRenderer::CreateRenderer(rendererOptions);

    return audioRenderer_ != nullptr;
}

bool OHAudioRenderer::Start()
{
    if (audioRenderer_ == nullptr) {
        AUDIO_ERR_LOG("renderer client is nullptr");
        return false;
    }
    return audioRenderer_->Start();
}

bool OHAudioRenderer::Pause()
{
    if (audioRenderer_ == nullptr) {
        AUDIO_ERR_LOG("renderer client is nullptr");
        return false;
    }
    return audioRenderer_->Pause();
}

bool OHAudioRenderer::Stop()
{
    if (audioRenderer_ == nullptr) {
        AUDIO_ERR_LOG("renderer client is nullptr");
        return false;
    }
    return audioRenderer_->Stop();
}

bool OHAudioRenderer::Flush()
{
    if (audioRenderer_ == nullptr) {
        AUDIO_ERR_LOG("renderer client is nullptr");
        return false;
    }
    return audioRenderer_->Flush();
}

bool OHAudioRenderer::Release()
{
    if (audioRenderer_ == nullptr) {
        AUDIO_ERR_LOG("renderer client is nullptr");
        return false;
    }

    if (!audioRenderer_->Release()) {
        return false;
    }
    audioRenderer_ = nullptr;
    audioRendererCallback_ = nullptr;
    return true;
}

RendererState OHAudioRenderer::GetCurrentState()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, RENDERER_INVALID, __FUNCTION__,
            "renderer client is nullptr");
        return RENDERER_INVALID;
    }
    return audioRenderer_->GetStatus();
}

void OHAudioRenderer::GetStreamId(uint32_t &streamId)
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    audioRenderer_->GetAudioStreamId(streamId);
}

AudioChannel OHAudioRenderer::GetChannelCount()
{
    CHECK_AND_RETURN_RET_LOG(audioRenderer_ != nullptr, MONO, "renderer client is nullptr");
    AudioRendererParams params;
    audioRenderer_->GetParams(params);
    return params.channelCount;
}

int32_t OHAudioRenderer::GetSamplingRate()
{
    CHECK_AND_RETURN_RET_LOG(audioRenderer_ != nullptr, MONO, "renderer client is nullptr");
    AudioRendererParams params;
    audioRenderer_->GetParams(params);
    return params.sampleRate;
}

AudioSampleFormat OHAudioRenderer::GetSampleFormat()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, INVALID_WIDTH, __FUNCTION__,
            "renderer client is nullptr");
        return INVALID_WIDTH;
    }
    AudioRendererParams params;
    audioRenderer_->GetParams(params);
    return params.sampleFormat;
}

void OHAudioRenderer::GetRendererInfo(AudioRendererInfo& rendererInfo)
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    audioRenderer_->GetRendererInfo(rendererInfo);
}

AudioEncodingType OHAudioRenderer::GetEncodingType()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ENCODING_INVALID, __FUNCTION__,
            "renderer client is nullptr");
        return ENCODING_INVALID;
    }
    AudioRendererParams params;
    audioRenderer_->GetParams(params);
    return params.encodingType;
}

int64_t OHAudioRenderer::GetFramesWritten()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetFramesWritten();
}

bool OHAudioRenderer::GetTimestamp(Timestamp &timestamp, Timestamp::Timestampbase base)
{
    CHECK_AND_RETURN_RET_LOG(audioRenderer_ != nullptr, false, "renderer client is nullptr");
    return audioRenderer_->GetAudioPosition(timestamp, base);
}

int32_t OHAudioRenderer::GetAudioTimestampInfo(Timestamp &timestamp, Timestamp::Timestampbase base)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetAudioTimestampInfo(timestamp, base);
}

int32_t OHAudioRenderer::GetFrameSizeInCallback()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    uint32_t frameSize;
    audioRenderer_->GetFrameCount(frameSize);
    return static_cast<int32_t>(frameSize);
}

int32_t OHAudioRenderer::GetBufferDesc(BufferDesc &bufDesc) const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_SEND_DEPENDENCY_NULL, ERROR, __FUNCTION__, "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetBufferDesc(bufDesc);
}

int32_t OHAudioRenderer::Enqueue(const BufferDesc &bufDesc) const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_SEND_DEPENDENCY_NULL, ERROR, __FUNCTION__, "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->Enqueue(bufDesc);
}

int32_t OHAudioRenderer::SetSpeed(float speed)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->SetSpeed(speed);
}

float OHAudioRenderer::GetSpeed()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetSpeed();
}

int32_t OHAudioRenderer::SetVolume(float volume) const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->SetVolume(volume);
}

float OHAudioRenderer::GetVolume() const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetVolume();
}

int32_t OHAudioRenderer::SetVolumeWithRamp(float volume, int32_t duration)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->SetVolumeWithRamp(volume, duration);
}

int32_t OHAudioRenderer::SetLoudnessGain(float loudnessGain) const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->SetLoudnessGain(loudnessGain);
}

float OHAudioRenderer::GetLoudnessGain() const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_VOLUME_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetLoudnessGain();
}

int32_t OHAudioRenderer::SetRendererPositionCallback(OH_AudioRenderer_OnMarkReachedCallback callback,
    uint32_t markPosition, void *userData)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    if (callback == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_CONFIG_CALLBACK_NULL, ERROR, __FUNCTION__, "callback is nullptr");
        return ERROR;
    }
    rendererPositionCallback_ = std::make_shared<OHRendererPositionCallback>(callback,
        reinterpret_cast<OH_AudioRenderer*>(this), userData);
    return audioRenderer_->SetRendererPositionCallback(markPosition, rendererPositionCallback_);
}

void OHAudioRenderer::UnsetRendererPositionCallback()
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    audioRenderer_->UnsetRendererPositionCallback();
}

void OHRendererPositionCallback::OnMarkReached(const int64_t &framePosition)
{
    CHECK_AND_RETURN_LOG(ohAudioRenderer_ != nullptr, "renderer client is nullptr");
    CHECK_AND_RETURN_LOG(callback_ != nullptr, "pointer to the function is nullptr");
    callback_(ohAudioRenderer_, framePosition, userData_);
}

AudioChannelLayout OHAudioRenderer::GetChannelLayout()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, CH_LAYOUT_UNKNOWN, __FUNCTION__,
            "renderer client is nullptr");
        return CH_LAYOUT_UNKNOWN;
    }
    AudioRendererParams params;
    audioRenderer_->GetParams(params);
    return params.channelLayout;
}

AudioPrivacyType OHAudioRenderer::GetRendererPrivacy()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, PRIVACY_TYPE_PUBLIC, __FUNCTION__,
            "renderer client is nullptr for privacy");
        return PRIVACY_TYPE_PUBLIC;
    }
    return audioRenderer_->GetAudioPrivacyType();
}

AudioEffectMode OHAudioRenderer::GetEffectMode()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, EFFECT_NONE, __FUNCTION__,
            "renderer client is nullptr");
        return EFFECT_NONE;
    }
    return audioRenderer_->GetAudioEffectMode();
}

int32_t OHAudioRenderer::SetEffectMode(AudioEffectMode effectMode)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->SetAudioEffectMode(effectMode);
}

void OHAudioRenderer::SetWriteDataCallback(RendererCallback rendererCallbacks, void *userData,
    void *metadataUserData, AudioEncodingType encodingType)
{
    if (encodingType == ENCODING_AUDIOVIVID && rendererCallbacks.writeDataWithMetadataCallback != nullptr) {
        std::shared_ptr<AudioRendererWriteCallback> callback = std::make_shared<OHAudioRendererModeCallback>(
            rendererCallbacks.writeDataWithMetadataCallback, (OH_AudioRenderer*)this, metadataUserData, encodingType);
        audioRenderer_->SetRendererWriteCallback(callback);
        AUDIO_INFO_LOG("The write callback function is for AudioVivid type");
    } else if (encodingType == ENCODING_PCM) {
        if (writeDataCallbackType_ == WRITE_DATA_CALLBACK_WITH_RESULT &&
            rendererCallbacks.onWriteDataCallback != nullptr) {
            std::shared_ptr<AudioRendererWriteCallback> callback = std::make_shared<OHAudioRendererModeCallback>(
                rendererCallbacks.onWriteDataCallback, (OH_AudioRenderer*)this, userData, encodingType);
            audioRenderer_->SetRendererWriteCallback(callback);
            AUDIO_INFO_LOG("The write callback function is for PCM type with result");
        }

        if (writeDataCallbackType_ == WRITE_DATA_CALLBACK_WITHOUT_RESULT &&
            rendererCallbacks.callbacks.OH_AudioRenderer_OnWriteData != nullptr) {
            std::shared_ptr<AudioRendererWriteCallback> callback = std::make_shared<OHAudioRendererModeCallback>(
                rendererCallbacks.callbacks, (OH_AudioRenderer*)this, userData, encodingType);
            audioRenderer_->SetRendererWriteCallback(callback);
            AUDIO_INFO_LOG("The write callback function is for PCM type without result");
        }

        if (writeDataCallbackType_ == WRITE_DATA_CALLBACK_ADVANCED &&
            rendererCallbacks.onWriteDataCallbackAdavanced != nullptr) {
            std::shared_ptr<AudioRendererWriteCallback> callback = std::make_shared<OHAudioRendererModeCallback>(
                rendererCallbacks.onWriteDataCallbackAdavanced, (OH_AudioRenderer*)this, userData, encodingType);
            audioRenderer_->SetRendererWriteCallback(callback);
            AUDIO_INFO_LOG("The write callback function is for PCM type advanced");
        }
    } else {
        AUDIO_WARNING_LOG("The write callback function is not set");
    }
}

void OHAudioRenderer::SetInterruptCallback(RendererCallback rendererCallbacks, void *userData)
{
    if (interruptCallbackType_ == INTERRUPT_EVENT_CALLBACK_SEPERATED &&
        rendererCallbacks.onInterruptEventCallback != nullptr) {
        audioRendererCallback_ = std::make_shared<OHAudioRendererCallback>(
            rendererCallbacks.onInterruptEventCallback, (OH_AudioRenderer*)this, userData);
        audioRenderer_->SetRendererCallback(audioRendererCallback_);
    } else if (interruptCallbackType_ == INTERRUPT_EVENT_CALLBACK_COMBINED &&
        rendererCallbacks.callbacks.OH_AudioRenderer_OnInterruptEvent != nullptr) {
        audioRendererCallback_ = std::make_shared<OHAudioRendererCallback>(rendererCallbacks.callbacks,
            (OH_AudioRenderer*)this, userData);
        audioRenderer_->SetRendererCallback(audioRendererCallback_);
    } else {
        AUDIO_WARNING_LOG("The audio renderer interrupt callback function is not set");
    }
}

void OHAudioRenderer::SetErrorCallback(RendererCallback rendererCallbacks, void *userData)
{
    if (errorCallbackType_ == ERROR_CALLBACK_SEPERATED &&
        rendererCallbacks.onErrorCallback != nullptr) {
        std::shared_ptr<AudioRendererPolicyServiceDiedCallback> callback =
            std::make_shared<OHServiceDiedCallback>(rendererCallbacks.onErrorCallback,
            (OH_AudioRenderer*)this, userData);
        int32_t clientPid = getpid();
        audioRenderer_->RegisterAudioPolicyServerDiedCb(clientPid, callback);

        std::shared_ptr<AudioRendererErrorCallback> errorCallback = std::make_shared<OHAudioRendererErrorCallback>(
            rendererCallbacks.onErrorCallback, (OH_AudioRenderer*)this, userData);
        audioRenderer_->SetAudioRendererErrorCallback(errorCallback);
    } else if (errorCallbackType_ == ERROR_CALLBACK_COMBINED &&
        rendererCallbacks.callbacks.OH_AudioRenderer_OnError != nullptr) {
        std::shared_ptr<AudioRendererPolicyServiceDiedCallback> callback =
            std::make_shared<OHServiceDiedCallback>(rendererCallbacks.callbacks, (OH_AudioRenderer*)this, userData);
        int32_t clientPid = getpid();
        audioRenderer_->RegisterAudioPolicyServerDiedCb(clientPid, callback);

        std::shared_ptr<AudioRendererErrorCallback> errorCallback = std::make_shared<OHAudioRendererErrorCallback>(
            rendererCallbacks.callbacks, (OH_AudioRenderer*)this, userData);
        audioRenderer_->SetAudioRendererErrorCallback(errorCallback);
    } else {
        AUDIO_WARNING_LOG("The audio renderer error callback function is not set");
    }
}

void OHAudioRenderer::SetRendererCallback(RendererCallback rendererCallbacks, void *userData, void *metadataUserData)
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    audioRenderer_->SetRenderMode(RENDER_MODE_CALLBACK);

    AudioEncodingType encodingType = GetEncodingType();
    SetWriteDataCallback(rendererCallbacks, userData, metadataUserData, encodingType);
    SetInterruptCallback(rendererCallbacks, userData);
    SetErrorCallback(rendererCallbacks, userData);
}

void OHAudioRenderer::SetRendererOutputDeviceChangeCallback(OH_AudioRenderer_OutputDeviceChangeCallback callback,
    void *userData)
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    CHECK_AND_RETURN_LOG(callback != nullptr, "callback is nullptr");
    audioRendererDeviceChangeCallbackWithInfo_ =
        std::make_shared<OHAudioRendererDeviceChangeCallbackWithInfo> (callback,
        reinterpret_cast<OH_AudioRenderer*>(this), userData);
    audioRenderer_->RegisterOutputDeviceChangeWithInfoCallback(audioRendererDeviceChangeCallbackWithInfo_);
}

void OHAudioRenderer::SetRendererFastStatusChangeCallback(OH_AudioRenderer_OnFastStatusChange callback, void *userData)
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    CHECK_AND_RETURN_LOG(callback != nullptr, "callback is nullptr");
    audioRendererFastStatusChangeCallback_ = std::make_shared<OHAudioRendererFastStatusChangeCallback> (callback,
        reinterpret_cast<OH_AudioRenderer*>(this), userData);
    audioRenderer_->SetFastStatusChangeCallback(audioRendererFastStatusChangeCallback_);
}

void OHAudioRenderer::SetPreferredFrameSize(int32_t frameSize)
{
    audioRenderer_->SetPreferredFrameSize(frameSize);
}

bool OHAudioRenderer::IsFastRenderer()
{
    return audioRenderer_->IsFastRenderer();
}

uint32_t OHAudioRenderer::GetUnderflowCount()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetUnderflowCount();
}

void OHAudioRendererModeCallback::OnWriteData(size_t length)
{
    OHAudioRenderer *audioRenderer = (OHAudioRenderer*)ohAudioRenderer_;
    OHOS::AudioStandard::ObjectRefMap objectGuard(audioRenderer);
    audioRenderer = objectGuard.GetPtr();
    CHECK_AND_RETURN_LOG(audioRenderer != nullptr, "renderer client is nullptr");
    CHECK_AND_RETURN_LOG(((encodingType_ == ENCODING_PCM) && (callbacks_.OH_AudioRenderer_OnWriteData != nullptr)) ||
        ((encodingType_ == ENCODING_PCM) && (onWriteDataAdvancedCallback_ != nullptr)) ||
        ((encodingType_ == ENCODING_PCM) && (onWriteDataCallback_ != nullptr)) ||
        ((encodingType_ == ENCODING_AUDIOVIVID) && (writeDataWithMetadataCallback_ != nullptr)),
        "pointer to the function is nullptr");
    BufferDesc bufDesc;
    audioRenderer->GetBufferDesc(bufDesc);
    if (encodingType_ == ENCODING_AUDIOVIVID && writeDataWithMetadataCallback_ != nullptr) {
        writeDataWithMetadataCallback_(ohAudioRenderer_, metadataUserData_, (void*)bufDesc.buffer, bufDesc.bufLength,
            (void*)bufDesc.metaBuffer, bufDesc.metaLength);
    } else {
        if (audioRenderer->GetRendererWriteDataCallbackType() == WRITE_DATA_CALLBACK_WITHOUT_RESULT &&
            callbacks_.OH_AudioRenderer_OnWriteData != nullptr) {
            callbacks_.OH_AudioRenderer_OnWriteData(ohAudioRenderer_, userData_,
                (void*)bufDesc.buffer, bufDesc.bufLength);
        }
        if (audioRenderer->GetRendererWriteDataCallbackType() == WRITE_DATA_CALLBACK_WITH_RESULT &&
            onWriteDataCallback_ != nullptr) {
            OH_AudioData_Callback_Result result = onWriteDataCallback_(ohAudioRenderer_, userData_,
                (void*)bufDesc.buffer, bufDesc.bufLength);
            if (result == AUDIO_DATA_CALLBACK_RESULT_INVALID) {
                AUDIO_DEBUG_LOG("Data callback returned invalid, data will not be used.");
                bufDesc.dataLength = 0; // Ensure that the invalid data is not used.
            }
        }
        if (audioRenderer->GetRendererWriteDataCallbackType() == WRITE_DATA_CALLBACK_ADVANCED &&
            onWriteDataAdvancedCallback_ != nullptr) {
            int32_t writeFrameInByte = onWriteDataAdvancedCallback_(ohAudioRenderer_, userData_,
                (void*)bufDesc.buffer, bufDesc.bufLength);
            if (writeFrameInByte < 0) {
                AUDIO_ERR_LOG("app ret : %{public}d", writeFrameInByte);
                writeFrameInByte = 0;
            }

            if (writeFrameInByte > static_cast<int32_t>(bufDesc.bufLength)) {
                AUDIO_ERR_LOG("cbBufferSize is:%{public}zu, app ret : %{public}d", bufDesc.bufLength, writeFrameInByte);
                writeFrameInByte = static_cast<int32_t>(bufDesc.bufLength);
            }

            bufDesc.dataLength = static_cast<size_t>(writeFrameInByte);
            bufDesc.bufLength = (writeFrameInByte == 0) ? bufDesc.bufLength : static_cast<size_t>(writeFrameInByte);
        }
    }
    audioRenderer->Enqueue(bufDesc);
}

void OHAudioRendererDeviceChangeCallback::OnOutputDeviceChange(const AudioDeviceDescriptor &deviceInfo,
    const AudioStreamDeviceChangeReason reason)
{
    CHECK_AND_RETURN_LOG(ohAudioRenderer_ != nullptr, "renderer client is nullptr");
    CHECK_AND_RETURN_LOG(callbacks_.OH_AudioRenderer_OnStreamEvent != nullptr, "pointer to the function is nullptr");

    OH_AudioStream_Event event =  AUDIOSTREAM_EVENT_ROUTING_CHANGED;
    callbacks_.OH_AudioRenderer_OnStreamEvent(ohAudioRenderer_, userData_, event);
}

void OHAudioRendererCallback::OnInterrupt(const InterruptEvent &interruptEvent)
{
    CHECK_AND_RETURN_LOG(ohAudioRenderer_ != nullptr, "renderer client is nullptr");
    OHAudioRenderer *audioRenderer = (OHAudioRenderer*)ohAudioRenderer_;
    if (audioRenderer->GetRendererInterruptEventCallbackType() == INTERRUPT_EVENT_CALLBACK_COMBINED &&
        callbacks_.OH_AudioRenderer_OnInterruptEvent != nullptr) {
        OH_AudioInterrupt_ForceType type = (OH_AudioInterrupt_ForceType)(interruptEvent.forceType);
        OH_AudioInterrupt_Hint hint = OH_AudioInterrupt_Hint(interruptEvent.hintType);
        callbacks_.OH_AudioRenderer_OnInterruptEvent(ohAudioRenderer_, userData_, type, hint);
    }

    if (audioRenderer->GetRendererInterruptEventCallbackType() == INTERRUPT_EVENT_CALLBACK_SEPERATED &&
        onInterruptEventCallback_ != nullptr) {
        OH_AudioInterrupt_ForceType type = (OH_AudioInterrupt_ForceType)(interruptEvent.forceType);
        OH_AudioInterrupt_Hint hint = OH_AudioInterrupt_Hint(interruptEvent.hintType);
        onInterruptEventCallback_(ohAudioRenderer_, userData_, type, hint);
    }
}

void OHServiceDiedCallback::OnAudioPolicyServiceDied()
{
    CHECK_AND_RETURN_LOG(ohAudioRenderer_ != nullptr, "renderer client is nullptr");
    OHAudioRenderer *audioRenderer = (OHAudioRenderer*)ohAudioRenderer_;
    if (audioRenderer->GetRendererErrorCallbackType() == ERROR_CALLBACK_COMBINED &&
        callbacks_.OH_AudioRenderer_OnError != nullptr) {
            OH_AudioStream_Result error = AUDIOSTREAM_ERROR_SYSTEM;
        callbacks_.OH_AudioRenderer_OnError(ohAudioRenderer_, userData_, error);
    }

    if (audioRenderer->GetRendererErrorCallbackType() == ERROR_CALLBACK_SEPERATED &&
        errorCallback_ != nullptr) {
            OH_AudioStream_Result error = AUDIOSTREAM_ERROR_SYSTEM;
        errorCallback_(ohAudioRenderer_, userData_, error);
    }
}

inline uint32_t GetRendererFaultCode(AudioErrors errorCode)
{
    switch (errorCode) {
        case ERROR_ILLEGAL_STATE:
            return AudioFaultCode::PLAY_STATE_INCONSISTENT;
        case ERROR_INVALID_PARAM:
            return AudioFaultCode::PLAY_CALLBACK_INVALID_PARAM;
        case ERROR_SYSTEM:
            return AudioFaultCode::PLAY_CALLBACK_SYSTEM_ERROR;
        case ERROR_UNSUPPORTED_FORMAT:
            return AudioFaultCode::PLAY_CALLBACK_UNSUPPORTED_FORMAT;
        default:
            return AudioFaultCode::PLAY_CALLBACK_SYSTEM_ERROR;
    }
}

OH_AudioStream_Result OHAudioRendererErrorCallback::GetErrorResult(AudioErrors errorCode) const
{
    AUDIO_ERR_LOG("%{public}s", GetFaultDescription(GetRendererFaultCode(errorCode)).c_str());
    switch (errorCode) {
        case ERROR_ILLEGAL_STATE:
            return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
        case ERROR_INVALID_PARAM:
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
        case ERROR_SYSTEM:
            return AUDIOSTREAM_ERROR_SYSTEM;
        case ERROR_UNSUPPORTED_FORMAT:
            return AUDIOSTREAM_ERROR_UNSUPPORTED_FORMAT;
        default:
            return AUDIOSTREAM_ERROR_SYSTEM;
    }
}

void OHAudioRendererErrorCallback::OnError(AudioErrors errorCode)
{
    CHECK_AND_RETURN_LOG(ohAudioRenderer_ != nullptr, "renderer client is nullptr");
    OHAudioRenderer *audioRenderer = (OHAudioRenderer*)ohAudioRenderer_;

    uint32_t faultCode = GetRendererFaultCode(errorCode);
    AUDIO_ERR_LOG("%{public}s", GetFaultDescription(faultCode).c_str());

    if (audioRenderer->GetRendererErrorCallbackType() == ERROR_CALLBACK_COMBINED &&
        callbacks_.OH_AudioRenderer_OnError != nullptr) {
        OH_AudioStream_Result error = GetErrorResult(errorCode);
        callbacks_.OH_AudioRenderer_OnError(ohAudioRenderer_, userData_, error);
    }

    if (audioRenderer->GetRendererErrorCallbackType() == ERROR_CALLBACK_SEPERATED && errorCallback_ != nullptr) {
        OH_AudioStream_Result error = GetErrorResult(errorCode);
        errorCallback_(ohAudioRenderer_, userData_, error);
    }
}

void OHAudioRendererDeviceChangeCallbackWithInfo::OnOutputDeviceChange(const AudioDeviceDescriptor &deviceInfo,
    const AudioStreamDeviceChangeReason reason)
{
    CHECK_AND_RETURN_LOG(ohAudioRenderer_ != nullptr, "renderer client is nullptr");
    CHECK_AND_RETURN_LOG(callback_ != nullptr, "pointer to the function is nullptr");

    callback_(ohAudioRenderer_, userData_, static_cast<OH_AudioStream_DeviceChangeReason>(reason));
}

void OHAudioRendererFastStatusChangeCallback::OnFastStatusChange(FastStatus status)
{
    CHECK_AND_RETURN_LOG(ohAudioRenderer_ != nullptr, "renderer client is nullptr");
    CHECK_AND_RETURN_LOG(callback_ != nullptr, "pointer to the function is nullptr");
    callback_(ohAudioRenderer_, userData_, static_cast<OH_AudioStream_FastStatus>(status));
}

void OHAudioRenderer::SetInterruptMode(InterruptMode mode)
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    audioRenderer_->SetInterruptMode(mode);
}

void OHAudioRenderer::SetSilentModeAndMixWithOthers(bool on)
{
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "renderer client is nullptr");
    audioRenderer_->SetSilentModeAndMixWithOthers(on);
}

bool OHAudioRenderer::GetSilentModeAndMixWithOthers()
{
    CHECK_AND_RETURN_RET_LOG(audioRenderer_ != nullptr, false, "renderer client is nullptr");
    return audioRenderer_->GetSilentModeAndMixWithOthers();
}

int32_t OHAudioRenderer::GetKeepRunning(bool &keepRunning)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetKeepRunning(keepRunning);
}

int32_t OHAudioRenderer::GetLatencyWithFlag(uint64_t &latency, LatencyFlag flag) const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->GetLatencyWithFlag(latency, flag);
}

int32_t OHAudioRenderer::SelectOutputDevice(OH_AudioDeviceDescriptor *desc) const
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_SWITCH_DEPENDENCY_NULL, ERR_INVALID_PARAM, __FUNCTION__,
            "renderer client is nullptr");
        return ERR_INVALID_PARAM;
    }
    if (desc == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_SWITCH_DEVICE_PARAM_INVALID, ERR_INVALID_PARAM, __FUNCTION__,
            "device descriptor is nullptr");
        return ERR_INVALID_PARAM;
    }
    return audioRenderer_->SelectOutputDevice(OHAudioCommon::ConvertDevice(desc));
}

int32_t OHAudioRenderer::SetDefaultOutputDevice(DeviceType deviceType)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_SWITCH_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->SetDefaultOutputDevice(deviceType);
}

FastStatus OHAudioRenderer::GetFastStatus()
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, FASTSTATUS_INVALID, __FUNCTION__,
            "renderer client is nullptr");
        return FASTSTATUS_INVALID;
    }
    return audioRenderer_->GetFastStatus();
}

void OHAudioRenderer::SetRendererWriteDataCallbackType(WriteDataCallbackType writeDataCallbackType)
{
    writeDataCallbackType_ = writeDataCallbackType;
}

WriteDataCallbackType OHAudioRenderer::GetRendererWriteDataCallbackType()
{
    return writeDataCallbackType_;
}

void OHAudioRenderer::SetRendererInterruptEventCallbackType(InterruptEventCallbackType callbackType)
{
    interruptCallbackType_ = callbackType;
    CHECK_AND_RETURN_LOG(audioRenderer_ != nullptr, "capturer client is nullptr");
    audioRenderer_->SetInterruptEventCallbackType(callbackType);
}

InterruptEventCallbackType OHAudioRenderer::GetRendererInterruptEventCallbackType()
{
    return interruptCallbackType_;
}

void OHAudioRenderer::SetRendererErrorCallbackType(ErrorCallbackType errorCallbackType)
{
    errorCallbackType_ = errorCallbackType;
}

StreamUsage OHAudioRenderer::GetOriginalStreamUsage()
{
    return originalStreamUsage_;
}

ErrorCallbackType OHAudioRenderer::GetRendererErrorCallbackType()
{
    return errorCallbackType_;
}

int32_t OHAudioRenderer::SetIndependentAudioSessionStrategy(
    const AudioSessionStrategy &strategy, const uint32_t behavior)
{
    if (audioRenderer_ == nullptr) {
        ReportRendererFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERROR, __FUNCTION__,
            "renderer client is nullptr");
        return ERROR;
    }
    return audioRenderer_->SetIndependentAudioSessionStrategy(strategy, behavior);
}
}  // namespace AudioStandard
}  // namespace OHOS
