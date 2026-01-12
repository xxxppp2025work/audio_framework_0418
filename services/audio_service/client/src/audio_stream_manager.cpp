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
#include "audio_stream_manager.h"

#include "audio_stream_policy_manager.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
AudioStreamManager *AudioStreamManager::GetInstance()
{
    static AudioStreamManager audioStreamManager;
    return &audioStreamManager;
}

int32_t AudioStreamManager::RegisterAudioRendererEventListener(const int32_t clientPid,
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    return AudioStreamPolicyManager::GetInstance().RegisterAudioRendererEventListener(clientPid, callback);
}

int32_t AudioStreamManager::UnregisterAudioRendererEventListener(const int32_t clientPid)
{
    return AudioStreamPolicyManager::GetInstance().UnregisterAudioRendererEventListener(clientPid);
}

int32_t AudioStreamManager::RegisterAudioRendererEventListener(
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    return AudioStreamPolicyManager::GetInstance().RegisterAudioRendererEventListener(callback);
}

int32_t AudioStreamManager::UnregisterAudioRendererEventListener(
    const std::shared_ptr<AudioRendererStateChangeCallback> &callback)
{
    return AudioStreamPolicyManager::GetInstance().UnregisterAudioRendererEventListener(callback);
}

int32_t AudioStreamManager::RegisterAudioCapturerEventListener(const int32_t clientPid,
    const std::shared_ptr<AudioCapturerStateChangeCallback> &callback)
{
    return AudioStreamPolicyManager::GetInstance().RegisterAudioCapturerEventListener(clientPid, callback);
}

int32_t AudioStreamManager::UnregisterAudioCapturerEventListener(const int32_t clientPid)
{
    return AudioStreamPolicyManager::GetInstance().UnregisterAudioCapturerEventListener(clientPid);
}

int32_t AudioStreamManager::GetCurrentRendererChangeInfos(
    vector<shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos)
{
    return AudioStreamPolicyManager::GetInstance().GetCurrentRendererChangeInfos(audioRendererChangeInfos);
}

int32_t AudioStreamManager::GetCurrentCapturerChangeInfos(
    vector<shared_ptr<AudioCapturerChangeInfo>> &audioCapturerChangeInfos)
{
    return AudioStreamPolicyManager::GetInstance().GetCurrentCapturerChangeInfos(audioCapturerChangeInfos);
}

int32_t AudioStreamManager::GetEffectInfoArray(AudioSceneEffectInfo &audioSceneEffectInfo, StreamUsage streamUsage)
{
    return AudioStreamPolicyManager::GetInstance().GetEffectInfoArray(audioSceneEffectInfo, streamUsage);
}

bool AudioStreamManager::IsStreamActive(AudioVolumeType volumeType) const
{
    return AudioStreamPolicyManager::GetInstance().IsStreamActive(volumeType);
}

bool AudioStreamManager::IsStreamActiveByStreamUsage(StreamUsage streamUsage) const
{
    return AudioStreamPolicyManager::GetInstance().IsStreamActiveByStreamUsage(streamUsage);
}

bool AudioStreamManager::IsFastPlaybackSupported(AudioStreamInfo &streamInfo, StreamUsage usage)
{
    return AudioStreamPolicyManager::GetInstance().IsFastPlaybackSupported(streamInfo, usage);
}

bool AudioStreamManager::IsFastRecordingSupported(AudioStreamInfo &streamInfo, SourceType source)
{
    return AudioStreamPolicyManager::GetInstance().IsFastRecordingSupported(streamInfo, source);
}

int32_t AudioStreamManager::GetHardwareOutputSamplingRate(std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    return AudioStreamPolicyManager::GetInstance().GetHardwareOutputSamplingRate(desc);
}

DirectPlaybackMode AudioStreamManager::GetDirectPlaybackSupport(const AudioStreamInfo &streamInfo,
    const StreamUsage &streamUsage)
{
    return AudioStreamPolicyManager::GetInstance().GetDirectPlaybackSupport(streamInfo, streamUsage);
}

int32_t AudioStreamManager::SetAudioFormatUnsupportedErrorCallback(
    const std::shared_ptr<AudioFormatUnsupportedErrorCallback> &callback)
{
    return AudioStreamPolicyManager::GetInstance().SetAudioFormatUnsupportedErrorCallback(callback);
}

int32_t AudioStreamManager::UnsetAudioFormatUnsupportedErrorCallback()
{
    return AudioStreamPolicyManager::GetInstance().UnsetAudioFormatUnsupportedErrorCallback();
}

int32_t AudioStreamManager::GetSupportedAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    return AudioStreamPolicyManager::GetInstance().GetSupportedAudioEffectProperty(propertyArray);
}

int32_t AudioStreamManager::GetSupportedAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray)
{
    return AudioStreamPolicyManager::GetInstance().GetSupportedAudioEnhanceProperty(propertyArray);
}

int32_t AudioStreamManager::SetAudioEffectProperty(const AudioEffectPropertyArray &propertyArray)
{
    return AudioStreamPolicyManager::GetInstance().SetAudioEffectProperty(propertyArray);
}

int32_t AudioStreamManager::GetAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    return AudioStreamPolicyManager::GetInstance().GetAudioEffectProperty(propertyArray);
}

int32_t AudioStreamManager::SetAudioEnhanceProperty(const AudioEnhancePropertyArray &propertyArray)
{
    return AudioStreamPolicyManager::GetInstance().SetAudioEnhanceProperty(propertyArray);
}

int32_t AudioStreamManager::GetAudioEnhanceProperty(AudioEnhancePropertyArray &propertyArray)
{
    return AudioStreamPolicyManager::GetInstance().GetAudioEnhanceProperty(propertyArray);
}

bool AudioStreamManager::IsAcousticEchoCancelerSupported(SourceType sourceType)
{
    return AudioStreamPolicyManager::GetInstance().IsAcousticEchoCancelerSupported(sourceType);
}

int32_t AudioStreamManager::ForceStopAudioStream(StopAudioType audioType)
{
    return AudioStreamPolicyManager::GetInstance().ForceStopAudioStream(audioType);
}

bool AudioStreamManager::IsCapturerFocusAvailable(const AudioCapturerInfo &capturerInfo)
{
    return AudioStreamPolicyManager::GetInstance().IsCapturerFocusAvailable(capturerInfo);
}

bool AudioStreamManager::IsAudioLoopbackSupported(AudioLoopbackMode mode)
{
    return AudioStreamPolicyManager::GetInstance().IsAudioLoopbackSupported(mode);
}

bool AudioStreamManager::IsIntelligentNoiseReductionEnabledForCurrentDevice(SourceType sourceType)
{
    return AudioStreamPolicyManager::GetInstance().IsIntelligentNoiseReductionEnabledForCurrentDevice(sourceType);
}
} // namespace AudioStandard
} // namespace OHOS
