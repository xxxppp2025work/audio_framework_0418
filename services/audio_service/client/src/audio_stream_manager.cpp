/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioStreamManager"
#endif

#include "audio_stream_manager.h"

#include "audio_stream_policy_client.h"

namespace OHOS {
namespace AudioStandard {
AudioStreamManager *AudioStreamManager::GetInstance()
{
    static AudioStreamManager audioStreamManager;
    return &audioStreamManager;
}

int32_t AudioStreamManager::RegisterAudioRendererEventListener(const int32_t clientPid,
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    return AudioStreamPolicyClient::GetInstance().RegisterAudioRendererEventListener(clientPid, callback);
}

int32_t AudioStreamManager::UnregisterAudioRendererEventListener(const int32_t clientPid)
{
    return AudioStreamPolicyClient::GetInstance().UnregisterAudioRendererEventListener(clientPid);
}

int32_t AudioStreamManager::RegisterAudioRendererEventListener(
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    return AudioStreamPolicyClient::GetInstance().RegisterAudioRendererEventListener(callback);
}

int32_t AudioStreamManager::UnregisterAudioRendererEventListener(
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    return AudioStreamPolicyClient::GetInstance().UnregisterAudioRendererEventListener(callback);
}

int32_t AudioStreamManager::RegisterAudioCapturerEventListener(const int32_t clientPid,
    const std::shared_ptr<AudioCapturerStateChangeCallback> &callback)
{
    return AudioStreamPolicyClient::GetInstance().RegisterAudioCapturerEventListener(clientPid, callback);
}

int32_t AudioStreamManager::UnregisterAudioCapturerEventListener(const int32_t clientPid)
{
    return AudioStreamPolicyClient::GetInstance().UnregisterAudioCapturerEventListener(clientPid);
}

int32_t AudioStreamManager::GetCurrentRendererChangeInfos(
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos)
{
    return AudioStreamPolicyClient::GetInstance().GetCurrentRendererChangeInfos(audioRendererChangeInfos);
}

int32_t AudioStreamManager::GetCurrentCapturerChangeInfos(
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &audioCapturerChangeInfos)
{
    return AudioStreamPolicyClient::GetInstance().GetCurrentCapturerChangeInfos(audioCapturerChangeInfos);
}

int32_t AudioStreamManager::GetEffectInfoArray(AudioSceneEffectInfo &audioSceneEffectInfo, StreamUsage streamUsage)
{
    return AudioStreamPolicyClient::GetInstance().GetEffectInfoArray(audioSceneEffectInfo, streamUsage);
}

bool AudioStreamManager::IsStreamActive(AudioVolumeType volumeType) const
{
    return AudioStreamPolicyClient::GetInstance().IsStreamActive(volumeType);
}

bool AudioStreamManager::IsStreamActiveByStreamUsage(StreamUsage streamUsage) const
{
    return AudioStreamPolicyClient::GetInstance().IsStreamActiveByStreamUsage(streamUsage);
}

bool AudioStreamManager::IsFastPlaybackSupported(AudioStreamInfo &streamInfo, StreamUsage usage)
{
    return AudioStreamPolicyClient::GetInstance().IsFastPlaybackSupported(streamInfo, usage);
}

bool AudioStreamManager::IsFastRecordingSupported(AudioStreamInfo &streamInfo, SourceType source)
{
    return AudioStreamPolicyClient::GetInstance().IsFastRecordingSupported(streamInfo, source);
}

int32_t AudioStreamManager::GetHardwareOutputSamplingRate(std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    return AudioStreamPolicyClient::GetInstance().GetHardwareOutputSamplingRate(desc);
}

DirectPlaybackMode AudioStreamManager::GetDirectPlaybackSupport(const AudioStreamInfo &streamInfo,
    const StreamUsage &streamUsage)
{
    return AudioStreamPolicyClient::GetInstance().GetDirectPlaybackSupport(streamInfo, streamUsage);
}

int32_t AudioStreamManager::SetAudioFormatUnsupportedErrorCallback(
    const std::shared_ptr<AudioFormatUnsupportedErrorCallback> &callback)
{
    return AudioStreamPolicyClient::GetInstance().SetAudioFormatUnsupportedErrorCallback(callback);
}

int32_t AudioStreamManager::UnsetAudioFormatUnsupportedErrorCallback()
{
    return AudioStreamPolicyClient::GetInstance().UnsetAudioFormatUnsupportedErrorCallback();
}

int32_t AudioStreamManager::GetSupportedAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    return AudioStreamPolicyClient::GetInstance().GetSupportedAudioEffectProperty(propertyArray);
}

int32_t AudioStreamManager::GetSupportedAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray)
{
    return AudioStreamPolicyClient::GetInstance().GetSupportedAudioEnhanceProperty(propertyArray);
}

int32_t AudioStreamManager::SetAudioEffectProperty(const AudioEffectPropertyArray &propertyArray)
{
    return AudioStreamPolicyClient::GetInstance().SetAudioEffectProperty(propertyArray);
}

int32_t AudioStreamManager::GetAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    return AudioStreamPolicyClient::GetInstance().GetAudioEffectProperty(propertyArray);
}

int32_t AudioStreamManager::SetAudioEnhanceProperty(const AudioEnhancePropertyArray &propertyArray)
{
    return AudioStreamPolicyClient::GetInstance().SetAudioEnhanceProperty(propertyArray);
}

int32_t AudioStreamManager::GetAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray)
{
    return AudioStreamPolicyClient::GetInstance().GetAudioEnhanceProperty(propertyArray);
}

bool AudioStreamManager::IsAcousticEchoCancelerSupported(SourceType sourceType)
{
    return AudioStreamPolicyClient::GetInstance().IsAcousticEchoCancelerSupported(sourceType);
}

int32_t AudioStreamManager::ForceStopAudioStream(StopAudioType audioType)
{
    return AudioStreamPolicyClient::GetInstance().ForceStopAudioStream(audioType);
}

bool AudioStreamManager::IsCapturerFocusAvailable(const AudioCapturerInfo &capturerInfo)
{
    return AudioStreamPolicyClient::GetInstance().IsCapturerFocusAvailable(capturerInfo);
}

bool AudioStreamManager::IsAudioLoopbackSupported(AudioLoopbackMode mode)
{
    return AudioStreamPolicyClient::GetInstance().IsAudioLoopbackSupported(mode);
}

bool AudioStreamManager::IsIntelligentNoiseReductionEnabledForCurrentDevice(SourceType sourceType)
{
    return AudioStreamPolicyClient::GetInstance().IsIntelligentNoiseReductionEnabledForCurrentDevice(sourceType);
}
} // namespace AudioStandard
} // namespace OHOS


