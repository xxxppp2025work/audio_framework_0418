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
#undef LOG_TAG
#define LOG_TAG "AudioCaptureEffectService"

#include "audio_capture_effect_service.h"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <sstream>
#include <unordered_set>

#include "audio_device_type.h"
#include "audio_errors.h"
#include "audio_policy_log.h"
#include "audio_server_proxy.h"
#include "audio_setting_provider.h"
#include "system_ability_definition.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr uint32_t INVALID_SESSION_ID = 0;
constexpr char LEGACY_LOCAL_NETWORK_ID[] = "local";
const std::string NOISE_REDUCTION_MODE_RECORD_KEY = "NoiseReductionModeRecord";
const std::string NOISE_REDUCTION_CAPABILITY_RECORD_KEY = "NoiseReductionCapabilityRecord";
const std::string NOISE_REDUCTION_TABLE_TYPE = "system";
constexpr char LIVE_EFFECT_ENABLE_KEY[] = "live_effect_enable";
constexpr char LIVE_EFFECT_ENABLE_VALUE_NR_ON[] = "NRON";
constexpr char LIVE_EFFECT_ENABLE_VALUE_VOICE[] = "VOICE";

bool IsValidNoiseReductionMode(NoiseReductionMode mode)
{
    return mode == NOISE_REDUCTION_MODE_FIDELITY || mode == NOISE_REDUCTION_MODE_PURE_VOCALS;
}

const char *NoiseReductionModeToHalValue(NoiseReductionMode mode)
{
    if (mode == NOISE_REDUCTION_MODE_PURE_VOCALS) {
        return LIVE_EFFECT_ENABLE_VALUE_VOICE;
    }
    return LIVE_EFFECT_ENABLE_VALUE_NR_ON;
}

bool IsLocalNetworkId(const std::string &networkId)
{
    return networkId.empty() || networkId == LOCAL_NETWORK_ID || networkId == LEGACY_LOCAL_NETWORK_ID;
}

bool IsSupportedNoiseReductionInputDevice(const AudioDeviceDescriptor &device)
{
    return device.deviceRole_ == INPUT_DEVICE && device.deviceType_ == DEVICE_TYPE_MIC &&
        IsLocalNetworkId(device.networkId_);
}

bool IsSupportedNoiseReductionInputDevice(const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    return device != nullptr && IsSupportedNoiseReductionInputDevice(*device);
}

bool IsRunningLiveCapturer(const std::shared_ptr<AudioCapturerChangeInfo> &capturerInfo)
{
    return capturerInfo != nullptr && capturerInfo->capturerState == CAPTURER_RUNNING &&
        capturerInfo->capturerInfo.sourceType == SOURCE_TYPE_LIVE;
}

std::string BuildNoiseReductionDeviceKey(const AudioDeviceDescriptor &device)
{
    std::ostringstream keyBuilder;
    keyBuilder << static_cast<int32_t>(device.deviceType_) << "." << device.macAddress_ << "." << device.networkId_;
    return keyBuilder.str();
}

std::string BuildNoiseReductionRecordKey(int32_t uid, const AudioDeviceDescriptor &device)
{
    return std::to_string(uid) + "," + BuildNoiseReductionDeviceKey(device);
}

std::vector<NoiseReductionMode> GetDefaultNoiseReductionModes()
{
    return {NOISE_REDUCTION_MODE_FIDELITY, NOISE_REDUCTION_MODE_PURE_VOCALS};
}

bool ContainsNoiseReductionMode(const std::vector<NoiseReductionMode> &modes, NoiseReductionMode mode)
{
    return std::find(modes.begin(), modes.end(), mode) != modes.end();
}

bool TryParseInt32(const std::string &value, int32_t &result)
{
    errno = 0;
    char *end = nullptr;
    long parsed = strtol(value.c_str(), &end, 10);
    if (errno != 0 || end == value.c_str() || *end != '\0') {
        return false;
    }
    if (parsed < INT32_MIN || parsed > INT32_MAX) {
        return false;
    }
    result = static_cast<int32_t>(parsed);
    return true;
}

void NormalizeNoiseReductionModes(std::vector<NoiseReductionMode> &modes)
{
    modes.erase(std::remove_if(modes.begin(), modes.end(), [](NoiseReductionMode mode) {
        return !IsValidNoiseReductionMode(mode);
    }), modes.end());
    std::sort(modes.begin(), modes.end(), [](NoiseReductionMode lhs, NoiseReductionMode rhs) {
        return static_cast<int32_t>(lhs) < static_cast<int32_t>(rhs);
    });
    modes.erase(std::unique(modes.begin(), modes.end()), modes.end());
}

std::string SerializeNoiseReductionModes(const std::unordered_map<std::string, NoiseReductionMode> &modeMap)
{
    std::ostringstream stream;
    for (const auto &[key, mode] : modeMap) {
        stream << key << "=" << static_cast<int32_t>(mode) << ";";
    }
    return stream.str();
}

void ParseNoiseReductionModes(
    const std::string &data, std::unordered_map<std::string, NoiseReductionMode> &modeMap)
{
    modeMap.clear();
    std::stringstream stream(data);
    std::string item;
    while (std::getline(stream, item, ';')) {
        size_t delimiter = item.find('=');
        if (delimiter == std::string::npos || delimiter == 0 || delimiter + 1 >= item.size()) {
            continue;
        }
        int32_t modeValue = 0;
        if (!TryParseInt32(item.substr(delimiter + 1), modeValue)) {
            continue;
        }
        auto mode = static_cast<NoiseReductionMode>(modeValue);
        if (IsValidNoiseReductionMode(mode)) {
            modeMap[item.substr(0, delimiter)] = mode;
        }
    }
}

std::string SerializeNoiseReductionCapabilities(
    const std::unordered_map<std::string, std::vector<NoiseReductionMode>> &capabilityMap)
{
    std::ostringstream stream;
    for (const auto &[key, modes] : capabilityMap) {
        stream << key << "=";
        for (size_t i = 0; i < modes.size(); ++i) {
            stream << static_cast<int32_t>(modes[i]);
            if (i + 1 < modes.size()) {
                stream << "|";
            }
        }
        stream << ";";
    }
    return stream.str();
}

void ParseNoiseReductionCapabilities(
    const std::string &data, std::unordered_map<std::string, std::vector<NoiseReductionMode>> &capabilityMap)
{
    capabilityMap.clear();
    std::stringstream stream(data);
    std::string item;
    while (std::getline(stream, item, ';')) {
        size_t delimiter = item.find('=');
        if (delimiter == std::string::npos || delimiter == 0 || delimiter + 1 >= item.size()) {
            continue;
        }
        std::vector<NoiseReductionMode> modes;
        std::stringstream modeStream(item.substr(delimiter + 1));
        std::string modeItem;
        while (std::getline(modeStream, modeItem, '|')) {
            int32_t modeValue = 0;
            if (!TryParseInt32(modeItem, modeValue)) {
                continue;
            }
            auto mode = static_cast<NoiseReductionMode>(modeValue);
            if (IsValidNoiseReductionMode(mode)) {
                modes.emplace_back(mode);
            }
        }
        NormalizeNoiseReductionModes(modes);
        if (!modes.empty()) {
            capabilityMap[item.substr(0, delimiter)] = modes;
        }
    }
}
} // namespace

void AudioCaptureEffectService::EnsureNoiseReductionDataLoaded()
{
    if (noiseReductionDataLoaded_) {
        return;
    }
    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    if (settingProvider.CheckOsAccountReady()) {
        std::string modesData;
        if (settingProvider.GetStringValue(NOISE_REDUCTION_MODE_RECORD_KEY, modesData, NOISE_REDUCTION_TABLE_TYPE) ==
            SUCCESS) {
            ParseNoiseReductionModes(modesData, noiseReductionModeRecordMap_);
        }
        std::string capabilityData;
        if (settingProvider.GetStringValue(NOISE_REDUCTION_CAPABILITY_RECORD_KEY, capabilityData,
            NOISE_REDUCTION_TABLE_TYPE) == SUCCESS) {
            ParseNoiseReductionCapabilities(capabilityData, noiseReductionCapabilityMap_);
        }
    }
    noiseReductionDataLoaded_ = true;
}

void AudioCaptureEffectService::PersistNoiseReductionModes()
{
    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    CHECK_AND_RETURN_LOG(settingProvider.CheckOsAccountReady(), "os account not ready");
    ErrCode ret = settingProvider.PutStringValue(NOISE_REDUCTION_MODE_RECORD_KEY,
        SerializeNoiseReductionModes(noiseReductionModeRecordMap_), NOISE_REDUCTION_TABLE_TYPE);
    CHECK_AND_RETURN_LOG(ret == SUCCESS, "save noise reduction mode failed, err:%{public}d", ret);
}

void AudioCaptureEffectService::PersistNoiseReductionCapabilities()
{
    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    CHECK_AND_RETURN_LOG(settingProvider.CheckOsAccountReady(), "os account not ready");
    ErrCode ret = settingProvider.PutStringValue(NOISE_REDUCTION_CAPABILITY_RECORD_KEY,
        SerializeNoiseReductionCapabilities(noiseReductionCapabilityMap_), NOISE_REDUCTION_TABLE_TYPE);
    CHECK_AND_RETURN_LOG(ret == SUCCESS, "save noise reduction capability failed, err:%{public}d", ret);
}

std::vector<NoiseReductionMode> AudioCaptureEffectService::GetSupportedNoiseReductionModesByDeviceKey(
    const std::string &deviceKey) const
{
    auto it = noiseReductionCapabilityMap_.find(deviceKey);
    if (it != noiseReductionCapabilityMap_.end()) {
        return it->second;
    }
    return GetDefaultNoiseReductionModes();
}

void AudioCaptureEffectService::UpdateLiveSessionOrder(
    const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &capturerInfos)
{
    std::unordered_set<uint32_t> runningSessionIds;
    for (const auto &capturerInfo : capturerInfos) {
        if (!IsRunningLiveCapturer(capturerInfo)) {
            continue;
        }
        uint32_t sessionId = static_cast<uint32_t>(capturerInfo->sessionId);
        runningSessionIds.emplace(sessionId);
        if (liveSessionOrderMap_.count(sessionId) == 0) {
            liveSessionOrderMap_[sessionId] = ++liveSessionOrderCounter_;
        }
    }
    for (auto it = liveSessionOrderMap_.begin(); it != liveSessionOrderMap_.end();) {
        if (runningSessionIds.count(it->first) == 0) {
            it = liveSessionOrderMap_.erase(it);
            continue;
        }
        ++it;
    }
}

std::shared_ptr<AudioCapturerChangeInfo> AudioCaptureEffectService::GetTopPriorityLiveCapturer(
    const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &capturerInfos) const
{
    uint64_t topOrder = 0;
    uint32_t topSessionId = INVALID_SESSION_ID;
    std::shared_ptr<AudioCapturerChangeInfo> topLiveCapturer = nullptr;
    for (const auto &capturerInfo : capturerInfos) {
        if (!IsRunningLiveCapturer(capturerInfo)) {
            continue;
        }
        if (!IsSupportedNoiseReductionInputDevice(capturerInfo->inputDeviceInfo)) {
            continue;
        }
        uint32_t sessionId = static_cast<uint32_t>(capturerInfo->sessionId);
        auto orderIt = liveSessionOrderMap_.find(sessionId);
        if (orderIt == liveSessionOrderMap_.end()) {
            continue;
        }
        if (topLiveCapturer == nullptr || orderIt->second > topOrder ||
            (orderIt->second == topOrder && sessionId > topSessionId)) {
            topOrder = orderIt->second;
            topSessionId = sessionId;
            topLiveCapturer = capturerInfo;
        }
    }
    return topLiveCapturer;
}

NoiseReductionMode AudioCaptureEffectService::GetNoiseReductionModeForClient(int32_t clientUid,
    const AudioDeviceDescriptor &device) const
{
    auto it = noiseReductionModeRecordMap_.find(BuildNoiseReductionRecordKey(clientUid, device));
    if (it == noiseReductionModeRecordMap_.end()) {
        return NOISE_REDUCTION_MODE_FIDELITY;
    }
    return it->second;
}

bool AudioCaptureEffectService::ShouldApplyRequestedNoiseReductionMode(int32_t clientUid,
    const AudioDeviceDescriptor &device) const
{
    if (!isLiveWinnerValid_) {
        return true;
    }
    return liveWinnerUid_ == clientUid && liveWinnerDeviceKey_ == BuildNoiseReductionDeviceKey(device);
}

void AudioCaptureEffectService::EvaluateLiveNoiseReductionMode(
    const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &capturerInfos)
{
    std::lock_guard<std::mutex> lock(noiseReductionMutex_);
    EnsureNoiseReductionDataLoaded();
    UpdateLiveSessionOrder(capturerInfos);
    auto topLiveCapturer = GetTopPriorityLiveCapturer(capturerInfos);
    if (topLiveCapturer == nullptr) {
        isLiveWinnerValid_ = false;
        liveWinnerSessionId_ = INVALID_SESSION_ID;
        liveWinnerUid_ = -1;
        liveWinnerDeviceKey_.clear();
        liveWinnerMode_ = NOISE_REDUCTION_MODE_FIDELITY;
        if (isLiveNoiseReductionApplied_) {
            isLiveNoiseReductionApplied_ = false;
            TryApplyNoiseReductionModeToHal(NOISE_REDUCTION_MODE_FIDELITY, DEVICE_TYPE_MIC);
        }
        return;
    }
    const AudioDeviceDescriptor &device = topLiveCapturer->inputDeviceInfo;
    CHECK_AND_RETURN_LOG(IsSupportedNoiseReductionInputDevice(device), "invalid live input device");
    std::string deviceKey = BuildNoiseReductionDeviceKey(device);
    NoiseReductionMode mode = GetNoiseReductionModeForClient(topLiveCapturer->clientUID, device);
    bool isSameWinner = isLiveWinnerValid_ && liveWinnerSessionId_ == static_cast<uint32_t>(topLiveCapturer->sessionId)
        && liveWinnerUid_ == topLiveCapturer->clientUID && liveWinnerMode_ == mode && liveWinnerDeviceKey_ == deviceKey;
    if (isSameWinner) {
        return;
    }
    isLiveWinnerValid_ = true;
    isLiveNoiseReductionApplied_ = true;
    liveWinnerSessionId_ = static_cast<uint32_t>(topLiveCapturer->sessionId);
    liveWinnerUid_ = topLiveCapturer->clientUID;
    liveWinnerDeviceKey_ = deviceKey;
    liveWinnerMode_ = mode;
    TryApplyNoiseReductionModeToHal(mode, device.deviceType_);
}

void AudioCaptureEffectService::TryApplyNoiseReductionModeToHal(NoiseReductionMode mode, DeviceType deviceType)
{
    const char *halValue = NoiseReductionModeToHalValue(mode);
    AUDIO_INFO_LOG("Apply noise reduction mode to hal, key:%{public}s, value:%{public}s, deviceType:%{public}d",
        LIVE_EFFECT_ENABLE_KEY, halValue, deviceType);
    AudioServerProxy::GetInstance().SetAudioParameterProxy(LIVE_EFFECT_ENABLE_KEY, halValue);
}

int32_t AudioCaptureEffectService::SetNoiseReductionMode(int32_t clientUid,
    const std::shared_ptr<AudioDeviceDescriptor> &device, NoiseReductionMode mode)
{
    CHECK_AND_RETURN_RET_LOG(clientUid >= 0, ERR_INVALID_PARAM, "Invalid clientUid");
    CHECK_AND_RETURN_RET_LOG(IsSupportedNoiseReductionInputDevice(device),
        ERR_INVALID_PARAM, "Invalid input device");
    CHECK_AND_RETURN_RET_LOG(IsValidNoiseReductionMode(mode), ERR_INVALID_PARAM, "Invalid mode");
    std::lock_guard<std::mutex> lock(noiseReductionMutex_);
    EnsureNoiseReductionDataLoaded();
    std::string deviceKey = BuildNoiseReductionDeviceKey(*device);
    std::vector<NoiseReductionMode> supportedModes = GetSupportedNoiseReductionModesByDeviceKey(deviceKey);
    CHECK_AND_RETURN_RET_LOG(ContainsNoiseReductionMode(supportedModes, mode), ERR_INVALID_PARAM,
        "Mode is not supported by input device");
    noiseReductionModeRecordMap_[BuildNoiseReductionRecordKey(clientUid, *device)] = mode;
    PersistNoiseReductionModes();
    if (isLiveWinnerValid_ && liveWinnerUid_ == clientUid && liveWinnerDeviceKey_ == deviceKey) {
        liveWinnerMode_ = mode;
    }
    if (!ShouldApplyRequestedNoiseReductionMode(clientUid, *device)) {
        return SUCCESS;
    }
    isLiveNoiseReductionApplied_ = true;
    TryApplyNoiseReductionModeToHal(mode, device->deviceType_);
    return SUCCESS;
}

int32_t AudioCaptureEffectService::GetNoiseReductionMode(int32_t clientUid,
    const std::shared_ptr<AudioDeviceDescriptor> &device, NoiseReductionMode &mode)
{
    CHECK_AND_RETURN_RET_LOG(clientUid >= 0, ERR_INVALID_PARAM, "Invalid clientUid");
    CHECK_AND_RETURN_RET_LOG(IsSupportedNoiseReductionInputDevice(device),
        ERR_INVALID_PARAM, "Invalid input device");
    std::lock_guard<std::mutex> lock(noiseReductionMutex_);
    EnsureNoiseReductionDataLoaded();
    auto it = noiseReductionModeRecordMap_.find(BuildNoiseReductionRecordKey(clientUid, *device));
    if (it == noiseReductionModeRecordMap_.end()) {
        mode = NOISE_REDUCTION_MODE_FIDELITY;
        return SUCCESS;
    }
    mode = it->second;
    return SUCCESS;
}

int32_t AudioCaptureEffectService::GetSupportedNoiseReductionModes(
    const std::shared_ptr<AudioDeviceDescriptor> &device, std::vector<NoiseReductionMode> &modes)
{
    CHECK_AND_RETURN_RET_LOG(IsSupportedNoiseReductionInputDevice(device),
        ERR_INVALID_PARAM, "Invalid input device");
    std::lock_guard<std::mutex> lock(noiseReductionMutex_);
    EnsureNoiseReductionDataLoaded();
    modes = GetSupportedNoiseReductionModesByDeviceKey(BuildNoiseReductionDeviceKey(*device));
    return SUCCESS;
}

int32_t AudioCaptureEffectService::UpdateDeviceNoiseReductionCapability(const NoiseReductionCapability &capability)
{
    CHECK_AND_RETURN_RET_LOG(IsSupportedNoiseReductionInputDevice(capability.device),
        ERR_INVALID_PARAM, "Invalid input device");
    std::vector<NoiseReductionMode> modes = capability.supportedModes;
    NormalizeNoiseReductionModes(modes);
    CHECK_AND_RETURN_RET_LOG(!modes.empty(), ERR_INVALID_PARAM, "supportedModes is empty");

    bool modeMapChanged = false;
    std::lock_guard<std::mutex> lock(noiseReductionMutex_);
    EnsureNoiseReductionDataLoaded();
    std::string deviceKey = BuildNoiseReductionDeviceKey(*capability.device);
    noiseReductionCapabilityMap_[deviceKey] = modes;
    PersistNoiseReductionCapabilities();
    std::string suffix = "," + deviceKey;
    for (auto &[recordKey, mode] : noiseReductionModeRecordMap_) {
        bool isCurrentDeviceRecord = recordKey.size() > suffix.size() &&
            recordKey.compare(recordKey.size() - suffix.size(), suffix.size(), suffix) == 0;
        if (isCurrentDeviceRecord && !ContainsNoiseReductionMode(modes, mode)) {
            mode = NOISE_REDUCTION_MODE_FIDELITY;
            modeMapChanged = true;
        }
    }
    if (modeMapChanged) {
        PersistNoiseReductionModes();
    }
    return SUCCESS;
}
} // namespace AudioStandard
} // namespace OHOS
