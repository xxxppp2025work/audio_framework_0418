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
#include "audio_effect.h"
#include "audio_setting_provider.h"
#include "audio_capture_effect_service_test.h"
#include "system_ability_definition.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

namespace {
constexpr char NOISE_REDUCTION_MODE_RECORD_KEY[] = "NoiseReductionModeRecord";
constexpr char NOISE_REDUCTION_CAPABILITY_RECORD_KEY[] = "NoiseReductionCapabilityRecord";
constexpr char NOISE_REDUCTION_TABLE_TYPE[] = "system";

class AudioCaptureEffectServiceTestImpl : public AudioCaptureEffectService {
public:
    using AudioCaptureEffectService::EnsureNoiseReductionDataLoaded;
    using AudioCaptureEffectService::noiseReductionCapabilityMap_;
    using AudioCaptureEffectService::noiseReductionDataLoaded_;
    using AudioCaptureEffectService::noiseReductionModeRecordMap_;
};

std::shared_ptr<AudioDeviceDescriptor> BuildMicInputDevice()
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    if (device == nullptr) {
        return nullptr;
    }
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_MIC;
    device->macAddress_ = "11:22:33:44:55:66";
    device->networkId_ = LOCAL_NETWORK_ID;
    return device;
}

std::shared_ptr<AudioDeviceDescriptor> BuildRemoteUsbHeadsetInputDevice()
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    if (device == nullptr) {
        return nullptr;
    }
    device->deviceRole_ = INPUT_DEVICE;
    device->deviceType_ = DEVICE_TYPE_USB_HEADSET;
    device->macAddress_ = "33:44:55:66:77:88";
    device->networkId_ = "remote_device";
    return device;
}

std::string BuildPersistedNoiseReductionDeviceKey(const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    return std::to_string(static_cast<int32_t>(device->deviceType_)) + "." + device->macAddress_ + "." +
        device->networkId_;
}

std::string BuildPersistedNoiseReductionRecordKey(int32_t uid, const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    return std::to_string(uid) + "," + BuildPersistedNoiseReductionDeviceKey(device);
}

void ResetPersistedNoiseReductionSettings()
{
    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    settingProvider.SetDataShareReady(true);
    EXPECT_EQ(settingProvider.PutStringValue(NOISE_REDUCTION_MODE_RECORD_KEY, "",
        NOISE_REDUCTION_TABLE_TYPE, false), ERR_OK);
    EXPECT_EQ(settingProvider.PutStringValue(NOISE_REDUCTION_CAPABILITY_RECORD_KEY, "",
        NOISE_REDUCTION_TABLE_TYPE, false), ERR_OK);
}

std::shared_ptr<AudioCapturerChangeInfo> BuildCapturerInfo(
    int32_t uid, int32_t sessionId, CapturerState state, SourceType sourceType,
    const std::shared_ptr<AudioDeviceDescriptor> &device = nullptr)
{
    auto info = std::make_shared<AudioCapturerChangeInfo>();
    if (info == nullptr) {
        return nullptr;
    }
    info->clientUID = uid;
    info->sessionId = sessionId;
    info->capturerState = state;
    info->capturerInfo.sourceType = sourceType;
    auto targetDevice = device == nullptr ? BuildMicInputDevice() : device;
    if (targetDevice != nullptr) {
        info->inputDeviceInfo = *targetDevice;
    }
    return info;
}

std::shared_ptr<AudioCapturerChangeInfo> BuildLiveCapturerInfo(int32_t uid, int32_t sessionId, CapturerState state)
{
    return BuildCapturerInfo(uid, sessionId, state, SOURCE_TYPE_LIVE);
}
} // namespace

void AudioCaptureEffectServiceTest::SetUpTestCase(void) {}
void AudioCaptureEffectServiceTest::TearDownTestCase(void) {}
void AudioCaptureEffectServiceTest::SetUp(void) {}
void AudioCaptureEffectServiceTest::TearDown(void) {}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_001.
* @tc.desc  : Last running LIVE stream should win when multiple LIVE streams are active.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_001, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1001, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1002, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1001, 4001, CAPTURER_RUNNING);
    auto liveB = BuildLiveCapturerInfo(1002, 4002, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA, liveB };
    audioCaptureEffectService->EvaluateLiveNoiseReductionMode(capturerInfos);

    EXPECT_TRUE(audioCaptureEffectService->isLiveWinnerValid_);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerSessionId_, 4002);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerUid_, 1002);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_002.
* @tc.desc  : When latest LIVE stream stops, mode should switch back to the remaining LIVE stream.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_002, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1101, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1102, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1101, 4101, CAPTURER_RUNNING);
    auto liveB = BuildLiveCapturerInfo(1102, 4102, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA, liveB };
    audioCaptureEffectService->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerSessionId_, 4102);

    liveB->capturerState = CAPTURER_STOPPED;
    audioCaptureEffectService->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_TRUE(audioCaptureEffectService->isLiveWinnerValid_);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerSessionId_, 4101);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerUid_, 1101);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerMode_, NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_003.
* @tc.desc  : When no LIVE stream is running, LIVE winner should be cleared.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_003, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1201, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1201, 4201, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA };
    audioCaptureEffectService->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_TRUE(audioCaptureEffectService->isLiveWinnerValid_);

    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> emptyInfos;
    audioCaptureEffectService->EvaluateLiveNoiseReductionMode(emptyInfos);
    EXPECT_FALSE(audioCaptureEffectService->isLiveWinnerValid_);
    EXPECT_FALSE(audioCaptureEffectService->isLiveNoiseReductionApplied_);
    EXPECT_TRUE(audioCaptureEffectService->liveSessionOrderMap_.empty());
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_004.
* @tc.desc  : Non-winner LIVE app setting should not override current winner mode.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_004, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1301, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1302, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto liveA = BuildLiveCapturerInfo(1301, 4301, CAPTURER_RUNNING);
    auto liveB = BuildLiveCapturerInfo(1302, 4302, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { liveA, liveB };
    audioCaptureEffectService->EvaluateLiveNoiseReductionMode(capturerInfos);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerUid_, 1302);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);

    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1301, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerUid_, 1302);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_005.
* @tc.desc  : LIVE winner and mode update should still work with high-priority non-LIVE stream running.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_005, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1401, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1402, micDevice, NOISE_REDUCTION_MODE_FIDELITY), 0);

    auto voiceMsg = BuildCapturerInfo(1402, 4401, CAPTURER_RUNNING, SOURCE_TYPE_VOICE_MESSAGE);
    auto live = BuildLiveCapturerInfo(1401, 4402, CAPTURER_RUNNING);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerInfos = { voiceMsg, live };
    audioCaptureEffectService->EvaluateLiveNoiseReductionMode(capturerInfos);

    EXPECT_TRUE(audioCaptureEffectService->isLiveWinnerValid_);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerUid_, 1401);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerSessionId_, 4402);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerMode_, NOISE_REDUCTION_MODE_FIDELITY);

    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1401, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerUid_, 1401);
    EXPECT_EQ(audioCaptureEffectService->liveWinnerMode_, NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_006.
* @tc.desc  : Noise reduction should support non-MIC input device.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_006, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto remoteUsb = BuildRemoteUsbHeadsetInputDevice();
    ASSERT_NE(remoteUsb, nullptr);

    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1501, remoteUsb, NOISE_REDUCTION_MODE_FIDELITY), 0);
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1501, remoteUsb, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);

    NoiseReductionMode mode = NOISE_REDUCTION_MODE_FIDELITY;
    EXPECT_EQ(audioCaptureEffectService->GetNoiseReductionMode(1501, remoteUsb, mode), 0);
    EXPECT_EQ(mode, NOISE_REDUCTION_MODE_PURE_VOCALS);

    std::vector<NoiseReductionMode> modes;
    EXPECT_EQ(audioCaptureEffectService->GetSupportedNoiseReductionModes(remoteUsb, modes), 0);
    ASSERT_EQ(modes.size(), 2);
    EXPECT_EQ(modes[0], NOISE_REDUCTION_MODE_FIDELITY);
    EXPECT_EQ(modes[1], NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_007.
* @tc.desc  : SetNoiseReductionMode should record mode by uid and device.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_007, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    NoiseReductionMode mode = NOISE_REDUCTION_MODE_FIDELITY;
    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1601, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);
    EXPECT_EQ(audioCaptureEffectService->GetNoiseReductionMode(1601, micDevice, mode), 0);
    EXPECT_EQ(mode, NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_008.
* @tc.desc  : Update capability should normalize and expose supported modes for the device.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_008, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    NoiseReductionCapability capability;
    capability.device = micDevice;
    capability.supportedModes = {
        NOISE_REDUCTION_MODE_PURE_VOCALS,
        NOISE_REDUCTION_MODE_FIDELITY,
        NOISE_REDUCTION_MODE_PURE_VOCALS
    };

    EXPECT_EQ(audioCaptureEffectService->UpdateDeviceNoiseReductionCapability(capability), 0);

    std::vector<NoiseReductionMode> modes;
    EXPECT_EQ(audioCaptureEffectService->GetSupportedNoiseReductionModes(micDevice, modes), 0);
    ASSERT_EQ(modes.size(), 2);
    EXPECT_EQ(modes[0], NOISE_REDUCTION_MODE_FIDELITY);
    EXPECT_EQ(modes[1], NOISE_REDUCTION_MODE_PURE_VOCALS);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_009.
* @tc.desc  : Update capability should reset recorded mode if the current mode is no longer supported.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_009, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    EXPECT_EQ(audioCaptureEffectService->SetNoiseReductionMode(1701, micDevice, NOISE_REDUCTION_MODE_PURE_VOCALS), 0);

    NoiseReductionCapability capability;
    capability.device = micDevice;
    capability.supportedModes = { NOISE_REDUCTION_MODE_FIDELITY };
    EXPECT_EQ(audioCaptureEffectService->UpdateDeviceNoiseReductionCapability(capability), 0);

    NoiseReductionMode mode = NOISE_REDUCTION_MODE_PURE_VOCALS;
    EXPECT_EQ(audioCaptureEffectService->GetNoiseReductionMode(1701, micDevice, mode), 0);
    EXPECT_EQ(mode, NOISE_REDUCTION_MODE_FIDELITY);

    std::vector<NoiseReductionMode> modes;
    EXPECT_EQ(audioCaptureEffectService->GetSupportedNoiseReductionModes(micDevice, modes), 0);
    ASSERT_EQ(modes.size(), 1);
    EXPECT_EQ(modes[0], NOISE_REDUCTION_MODE_FIDELITY);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_010.
* @tc.desc  : Update capability should fail when supportedModes becomes empty after normalization.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_010, TestSize.Level4)
{
    auto audioCaptureEffectService = std::make_shared<AudioCaptureEffectService>();
    auto micDevice = BuildMicInputDevice();
    ASSERT_NE(micDevice, nullptr);

    NoiseReductionCapability capability;
    capability.device = micDevice;
    capability.supportedModes = {};
    EXPECT_NE(audioCaptureEffectService->UpdateDeviceNoiseReductionCapability(capability), 0);

    capability.supportedModes = {
        static_cast<NoiseReductionMode>(static_cast<int32_t>(NOISE_REDUCTION_MODE_MAX) + 1)
    };
    EXPECT_NE(audioCaptureEffectService->UpdateDeviceNoiseReductionCapability(capability), 0);
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_011.
* @tc.desc  : EnsureNoiseReductionDataLoaded should ignore invalid mode records when parsing persisted data.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_011, TestSize.Level4)
{
    ResetPersistedNoiseReductionSettings();
    auto micDevice = BuildMicInputDevice();
    auto remoteUsb = BuildRemoteUsbHeadsetInputDevice();
    ASSERT_NE(micDevice, nullptr);
    ASSERT_NE(remoteUsb, nullptr);

    const std::string micRecordKey = BuildPersistedNoiseReductionRecordKey(1801, micDevice);
    const std::string remoteUsbRecordKey = BuildPersistedNoiseReductionRecordKey(1802, remoteUsb);
    const std::string modesData = "invalid;"
        "=0;"
        "empty=;"
        "blank= ;"
        + micRecordKey + "=0;"
        + remoteUsbRecordKey + "=1;"
        "invalid_trailing=1a;"
        "invalid_range=2147483648;"
        "invalid_overflow=999999999999999999999999;"
        "invalid_enum=2;"
        "invalid_negative=-1;";

    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    settingProvider.SetDataShareReady(true);
    EXPECT_EQ(settingProvider.PutStringValue(NOISE_REDUCTION_MODE_RECORD_KEY, modesData,
        NOISE_REDUCTION_TABLE_TYPE, false), ERR_OK);
    EXPECT_EQ(settingProvider.PutStringValue(NOISE_REDUCTION_CAPABILITY_RECORD_KEY, "",
        NOISE_REDUCTION_TABLE_TYPE, false), ERR_OK);

    AudioCaptureEffectServiceTestImpl service;
    service.noiseReductionDataLoaded_ = false;
    service.noiseReductionModeRecordMap_.clear();
    service.noiseReductionCapabilityMap_.clear();
    service.EnsureNoiseReductionDataLoaded();

    ASSERT_EQ(service.noiseReductionModeRecordMap_.size(), 2);
    EXPECT_EQ(service.noiseReductionModeRecordMap_[micRecordKey], NOISE_REDUCTION_MODE_FIDELITY);
    EXPECT_EQ(service.noiseReductionModeRecordMap_[remoteUsbRecordKey], NOISE_REDUCTION_MODE_PURE_VOCALS);
    ResetPersistedNoiseReductionSettings();
}

/**
* @tc.name  : Test AudioCaptureEffectService.
* @tc.number: LiveNoiseReductionPriority_012.
* @tc.desc  : EnsureNoiseReductionDataLoaded should ignore invalid capability records when parsing persisted data.
*/
HWTEST(AudioCaptureEffectServiceTest, LiveNoiseReductionPriority_012, TestSize.Level4)
{
    ResetPersistedNoiseReductionSettings();
    auto remoteUsb = BuildRemoteUsbHeadsetInputDevice();
    ASSERT_NE(remoteUsb, nullptr);

    const std::string remoteUsbDeviceKey = BuildPersistedNoiseReductionDeviceKey(remoteUsb);
    const std::string capabilityData = "invalid;"
        "=0|1;"
        "empty=;"
        + remoteUsbDeviceKey + "=|1|0|1|1a|2147483648|999999999999999999999999|2|-1;"
        "invalid_only=2|3|-1|abc;";

    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    settingProvider.SetDataShareReady(true);
    EXPECT_EQ(settingProvider.PutStringValue(NOISE_REDUCTION_MODE_RECORD_KEY, "",
        NOISE_REDUCTION_TABLE_TYPE, false), ERR_OK);
    EXPECT_EQ(settingProvider.PutStringValue(NOISE_REDUCTION_CAPABILITY_RECORD_KEY, capabilityData,
        NOISE_REDUCTION_TABLE_TYPE, false), ERR_OK);

    AudioCaptureEffectServiceTestImpl service;
    service.noiseReductionDataLoaded_ = false;
    service.noiseReductionModeRecordMap_.clear();
    service.noiseReductionCapabilityMap_.clear();
    service.EnsureNoiseReductionDataLoaded();

    ASSERT_EQ(service.noiseReductionCapabilityMap_.size(), 1);
    ASSERT_EQ(service.noiseReductionCapabilityMap_[remoteUsbDeviceKey].size(), 2);
    EXPECT_EQ(service.noiseReductionCapabilityMap_[remoteUsbDeviceKey][0], NOISE_REDUCTION_MODE_FIDELITY);
    EXPECT_EQ(service.noiseReductionCapabilityMap_[remoteUsbDeviceKey][1], NOISE_REDUCTION_MODE_PURE_VOCALS);
    ResetPersistedNoiseReductionSettings();
}
} // namespace AudioStandard
} // namespace OHOS
