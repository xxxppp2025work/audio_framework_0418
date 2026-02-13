/*
 * Copyright (c) 2022-2025 Huawei Device Co., Ltd.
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

#ifndef ST_AUDIO_STREAM_POLICY_CLIENT_H
#define ST_AUDIO_STREAM_POLICY_CLIENT_H

#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include "audio_effect.h"
#include "audio_policy_interface.h"
#include "audio_stream_types.h"
#include "audio_stream_change_info.h"

namespace OHOS {
namespace AudioStandard {
class AudioStreamPolicyClient {
public:
    static AudioStreamPolicyClient &GetInstance();
    ~AudioStreamPolicyClient() = default;

    int32_t RegisterAudioRendererEventListener(const int32_t clientPid,
        const std::shared_ptr<AudioRendererStateChangeCallback> &callback);
    int32_t UnregisterAudioRendererEventListener(const int32_t clientPid);
    int32_t RegisterAudioRendererEventListener(const std::shared_ptr<AudioRendererStateChangeCallback> &callback);
    int32_t UnregisterAudioRendererEventListener(const std::shared_ptr<AudioRendererStateChangeCallback> &callback);

    int32_t RegisterAudioCapturerEventListener(const int32_t clientPid,
        const std::shared_ptr<AudioCapturerStateChangeCallback> &callback);
    int32_t UnregisterAudioCapturerEventListener(const int32_t clientPid);

    int32_t GetCurrentRendererChangeInfos(
        std::vector<std::shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos);
    int32_t GetCurrentCapturerChangeInfos(
        std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &audioCapturerChangeInfos);

    int32_t GetEffectInfoArray(AudioSceneEffectInfo &audioSceneEffectInfo, StreamUsage streamUsage);
    int32_t GetSupportedAudioEffectProperty(AudioEffectPropertyArray &propertyArray);
    int32_t GetSupportedAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray);
    int32_t SetAudioEffectProperty(const AudioEffectPropertyArray &propertyArray);
    int32_t GetAudioEffectProperty(AudioEffectPropertyArray &propertyArray);
    int32_t SetAudioEnhanceProperty(const AudioEnhancePropertyArray &propertyArray);
    int32_t GetAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray);

    bool IsStreamActive(AudioVolumeType volumeType) const;
    bool IsStreamActiveByStreamUsage(StreamUsage streamUsage) const;
    bool IsFastPlaybackSupported(AudioStreamInfo &streamInfo, StreamUsage usage);
    bool IsFastRecordingSupported(AudioStreamInfo &streamInfo, SourceType source);

    int32_t GetHardwareOutputSamplingRate(std::shared_ptr<AudioDeviceDescriptor> &desc);
    DirectPlaybackMode GetDirectPlaybackSupport(const AudioStreamInfo &streamInfo, const StreamUsage &streamUsage);
    int32_t SetAudioFormatUnsupportedErrorCallback(
        const std::shared_ptr<AudioFormatUnsupportedErrorCallback> &callback);
    int32_t UnsetAudioFormatUnsupportedErrorCallback();

    bool IsAcousticEchoCancelerSupported(SourceType sourceType);
    int32_t ForceStopAudioStream(StopAudioType audioType);
    bool IsCapturerFocusAvailable(const AudioCapturerInfo &capturerInfo);
    bool IsAudioLoopbackSupported(AudioLoopbackMode mode);
    bool IsIntelligentNoiseReductionEnabledForCurrentDevice(SourceType sourceType);

private:
    AudioStreamPolicyClient() = default;
    AudioStreamPolicyClient(const AudioStreamPolicyClient &) = delete;
    AudioStreamPolicyClient &operator=(const AudioStreamPolicyClient &) = delete;
    AudioStreamPolicyClient(AudioStreamPolicyClient &&) = delete;
    AudioStreamPolicyClient &operator=(AudioStreamPolicyClient &&) = delete;

    std::mutex rendererStateChangeCallbacksMutex_;
    std::vector<std::shared_ptr<AudioRendererStateChangeCallback>> rendererStateChangeCallbacks_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // ST_AUDIO_STREAM_POLICY_CLIENT_H



