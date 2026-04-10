/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef ST_AUDIO_CAPTURE_EFFECT_SERVICE_H
#define ST_AUDIO_CAPTURE_EFFECT_SERVICE_H

#include <mutex>
#include <unordered_map>
#include <vector>

#include "audio_noise_reduction_types.h"
#include "audio_stream_change_info.h"

namespace OHOS {
namespace AudioStandard {

class AudioCaptureEffectService {
public:
    AudioCaptureEffectService() = default;
    virtual ~AudioCaptureEffectService() = default;

    int32_t SetNoiseReductionMode(int32_t clientUid, const std::shared_ptr<AudioDeviceDescriptor> &device,
        NoiseReductionMode mode);
    int32_t GetNoiseReductionMode(int32_t clientUid, const std::shared_ptr<AudioDeviceDescriptor> &device,
        NoiseReductionMode &mode);
    int32_t GetSupportedNoiseReductionModes(const std::shared_ptr<AudioDeviceDescriptor> &device,
        std::vector<NoiseReductionMode> &modes);
    int32_t UpdateDeviceNoiseReductionCapability(const NoiseReductionCapability &capability);
    void EvaluateLiveNoiseReductionMode(const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &capturerInfos);

protected:
    void EnsureNoiseReductionDataLoaded();
    void PersistNoiseReductionModes();
    void PersistNoiseReductionCapabilities();
    std::vector<NoiseReductionMode> GetSupportedNoiseReductionModesByDeviceKey(const std::string &deviceKey) const;
    void UpdateLiveSessionOrder(const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &capturerInfos);
    std::shared_ptr<AudioCapturerChangeInfo> GetTopPriorityLiveCapturer(
        const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &capturerInfos) const;
    NoiseReductionMode GetNoiseReductionModeForClient(int32_t clientUid, const AudioDeviceDescriptor &device)
        const;
    bool ShouldApplyRequestedNoiseReductionMode(int32_t clientUid, const AudioDeviceDescriptor &device) const;
    void TryApplyNoiseReductionModeToHal(NoiseReductionMode mode, DeviceType deviceType);

    std::unordered_map<std::string, NoiseReductionMode> noiseReductionModeRecordMap_;
    std::unordered_map<std::string, std::vector<NoiseReductionMode>> noiseReductionCapabilityMap_;
    std::unordered_map<uint32_t, uint64_t> liveSessionOrderMap_;
    uint64_t liveSessionOrderCounter_ = 0;
    bool isLiveWinnerValid_ = false;
    bool isLiveNoiseReductionApplied_ = false;
    uint32_t liveWinnerSessionId_ = 0;
    int32_t liveWinnerUid_ = -1;
    std::string liveWinnerDeviceKey_;
    NoiseReductionMode liveWinnerMode_ = NOISE_REDUCTION_MODE_FIDELITY;
    bool noiseReductionDataLoaded_ = false;
    mutable std::mutex noiseReductionMutex_;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // ST_AUDIO_CAPTURE_EFFECT_SERVICE_H
