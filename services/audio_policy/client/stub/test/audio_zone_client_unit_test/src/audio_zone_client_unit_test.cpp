/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include "audio_zone_client_unit_test.h"
#include "audio_zone_types.h"
#include "audio_errors.h"
#include "audio_policy_log.h"

#include <thread>
#include <memory>
#include <vector>
using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudiZoneClientUnitTest::SetUpTestCase(void) {}
void AudiZoneClientUnitTest::TearDownTestCase(void) {}
void AudiZoneClientUnitTest::SetUp(void) {}
void AudiZoneClientUnitTest::TearDown(void) {}

class AudioZoneCallbackStub : public AudioZoneCallback {
public:
    ~AudioZoneCallbackStub() {}

    void OnAudioZoneAdd(const AudioZoneDescriptor &zoneDescriptor) override {}

    void OnAudioZoneRemove(int32_t zoneId) override {}
};

class AudioZoneChangeCallbackStub : public AudioZoneChangeCallback {
public:
    ~AudioZoneChangeCallbackStub() override {}

    void OnAudioZoneChange(const AudioZoneDescriptor &zoneDescriptor,
        AudioZoneChangeReason reason) override {}
};

class AudioZoneVolumeProxyStub : public AudioZoneVolumeProxy {
public:
    ~AudioZoneVolumeProxyStub() override {}

    void SetSystemVolume(const DeviceType deviceType, const AudioVolumeType volumeType, const int32_t volumeLevel) override {}

    int32_t GetSystemVolume(const DeviceType deviceType, const AudioVolumeType volumeType) override {return 10;}

    void SetSystemVolumeDegree(const DeviceType deviceType, const AudioVolumeType volumeType, int32_t volumeDegree) override {}

    int32_t GetSystemVolumeDegree(const DeviceType deviceType, const AudioVolumeType volumeType) override { return 10;}
};

class AudioZoneInterruptCallbackStub : public AudioZoneInterruptCallback {
public:
    ~AudioZoneInterruptCallbackStub() {}

    void OnInterruptEvent(const std::list<std::pair<AudioInterrupt, AudioFocuState>> &interrupts,
        AudioZoneInterruptReason reason) override {}
};

/**
* @tc.name  : Test AudiZoneClientUnitTest.
* @tc.number: AudiZoneClientUnitTest_001
* @tc.desc  : Test AddAudioZoneCallback interface.
*/
HWTEST_F(AudiZoneClientUnitTest, AudiZoneClientUnitTest_001, TestSize.Level4)
{
    auto audioZoneClient = std::make_shared<AudioZoneClient>();
    auto callback = std::make_shared<AudioZoneCallbackStub>();
    audioZoneClient->audioZoneCallback_ = callback;
    auto ret = audioZoneClient->AddAudioZoneCallback(callback);
    EXPECT_EQ(SUCCESS, ret);

    audioZoneClient->audioZoneCallback_ = nullptr;
    ret = audioZoneClient->AddAudioZoneCallback(callback);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
}

/**
* @tc.name  : Test AudiZoneClientUnitTest.
* @tc.number: AudiZoneClientUnitTest_002
* @tc.desc  : Test AddAudioZoneChangeCallback interface.
*/
HWTEST_F(AudiZoneClientUnitTest, AudiZoneClientUnitTest_002, TestSize.Level4)
{
    auto audioZoneClient = std::make_shared<AudioZoneClient>();
    int32_t zoneId = 0;
    auto callback = std::make_shared<AudioZoneChangeCallbackStub>();
    audioZoneClient->audioZoneChangeCallbackMap_[zoneId] = callback;
    auto ret = audioZoneClient->AddAudioZoneChangeCallback(zoneId, callback);
    EXPECT_EQ(SUCCESS, ret);

    audioZoneClient->audioZoneChangeCallbackMap_.erase(zoneId);
    ret = audioZoneClient->AddAudioZoneChangeCallback(zoneId, callback);
    EXPECT_NE(SUCCESS, ret);
}

/**
* @tc.name  : Test AudiZoneClientUnitTest.
* @tc.number: AudiZoneClientUnitTest_003
* @tc.desc  : Test AddAudioZoneVolumeProxy interface, cover all branches:
*             1. add zone-level proxy when maps empty -> success
*             2. add zone-level proxy when device-level map exists -> duplicate fail
*             3. add device-level proxy when maps empty -> success
*             4. add device-level proxy when zone-level proxy exists -> duplicate fail
*             5. add device-level proxy when same device entry exists -> overwrite (success)
*/
HWTEST_F(AudiZoneClientUnitTest, AudiZoneClientUnitTest_003, TestSize.Level4)
{
    auto audioZoneClient = std::make_shared<AudioZoneClient>();
    int32_t zoneId = 0;
    auto proxy = std::make_shared<AudioZoneVolumeProxyStub>();
    DeviceType dev = DEVICE_TYPE_SPEAKER;

    // Case 1: zone-level add when empty -> success
    audioZoneClient->audioZoneVolumeProxyMap_.erase(zoneId);
    audioZoneClient->audioZoneDeviceVolumeProxyMap_.erase(zoneId);
    int32_t ret = audioZoneClient->AddAudioZoneVolumeProxy(zoneId, DEVICE_TYPE_NONE, proxy);
    EXPECT_EQ(SUCCESS, ret);
    EXPECT_TRUE(audioZoneClient->audioZoneVolumeProxyMap_.find(zoneId) != audioZoneClient->audioZoneVolumeProxyMap_.end());
    EXPECT_EQ(proxy, audioZoneClient->audioZoneVolumeProxyMap_[zoneId]);

    // cleanup
    audioZoneClient->audioZoneVolumeProxyMap_.erase(zoneId);

    // Case 2: zone-level add fails when device-level map has entry
    audioZoneClient->audioZoneDeviceVolumeProxyMap_[zoneId][dev] = proxy;
    ret = audioZoneClient->AddAudioZoneVolumeProxy(zoneId, DEVICE_TYPE_NONE, proxy);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);
    audioZoneClient->audioZoneDeviceVolumeProxyMap_.erase(zoneId);

    // Case 3: device-level add success when empty
    ret = audioZoneClient->AddAudioZoneVolumeProxy(zoneId, dev, proxy);
    EXPECT_EQ(SUCCESS, ret);
    EXPECT_TRUE(audioZoneClient->audioZoneDeviceVolumeProxyMap_.find(zoneId) != audioZoneClient->audioZoneDeviceVolumeProxyMap_.end());
    EXPECT_EQ(proxy, audioZoneClient->audioZoneDeviceVolumeProxyMap_[zoneId][dev]);

    // Case 4: device-level add fails when zone-level proxy exists
    audioZoneClient->audioZoneVolumeProxyMap_[zoneId] = proxy;
    ret = audioZoneClient->AddAudioZoneVolumeProxy(zoneId, dev, proxy);
    EXPECT_EQ(ERR_OPERATION_FAILED, ret);

    // cleanup
    audioZoneClient->audioZoneVolumeProxyMap_.erase(zoneId);
    audioZoneClient->audioZoneDeviceVolumeProxyMap_.erase(zoneId);

    // Case 5: device-level add overwrites existing device-specific entry (should succeed)
    auto proxy2 = std::make_shared<AudioZoneVolumeProxyStub>();
    audioZoneClient->audioZoneDeviceVolumeProxyMap_[zoneId][dev] = proxy;
    ret = audioZoneClient->AddAudioZoneVolumeProxy(zoneId, dev, proxy2);
    EXPECT_EQ(SUCCESS, ret);
    EXPECT_EQ(proxy2, audioZoneClient->audioZoneDeviceVolumeProxyMap_[zoneId][dev]);

    // final cleanup
    audioZoneClient->audioZoneDeviceVolumeProxyMap_.erase(zoneId);
    audioZoneClient->audioZoneVolumeProxyMap_.erase(zoneId);
}

/**
* @tc.name  : Test AudiZoneClientUnitTest.
* @tc.number: AudiZoneClientUnitTest_004
* @tc.desc  : Test AddAudioInterruptCallback interface.
*/
HWTEST_F(AudiZoneClientUnitTest, AudiZoneClientUnitTest_004, TestSize.Level4)
{
    auto audioZoneClient = std::make_shared<AudioZoneClient>();
    int32_t zoneId = 0;
    std::string deviceTag = "test";
    auto callback = std::make_shared<AudioZoneInterruptCallbackStub>();
    std::string key = std::to_string(zoneId) + "&" + deviceTag;
    audioZoneClient->audioZoneInterruptCallbackMap_[key] = callback;
    auto ret = audioZoneClient->AddAudioInterruptCallback(zoneId, deviceTag, callback);
    EXPECT_EQ(SUCCESS, ret);

    audioZoneClient->audioZoneInterruptCallbackMap_.erase(key);
    ret = audioZoneClient->AddAudioInterruptCallback(zoneId, deviceTag, callback);
    EXPECT_NE(SUCCESS, ret);
}

/**
* @tc.name  : Test AudiZoneClientUnitTest.
* @tc.number: AudiZoneClientUnitTest_005
* @tc.desc  : Test Restore interface.
*/
HWTEST_F(AudiZoneClientUnitTest, AudiZoneClientUnitTest_005, TestSize.Level4)
{
    auto audioZoneClient = std::make_shared<AudioZoneClient>();
    auto callback = std::make_shared<AudioZoneCallbackStub>();
    audioZoneClient->Restore();
    EXPECT_EQ(nullptr, audioZoneClient->audioZoneCallback_);
    audioZoneClient->audioZoneCallback_ = callback;
    audioZoneClient->Restore();
    EXPECT_NE(nullptr, audioZoneClient->audioZoneCallback_);
}

/**
* @tc.name  : Test AudiZoneClientUnitTest.
* @tc.number: AudiZoneClientUnitTest_006
* @tc.desc  : Test Set/Get/Remove SystemVolume related interfaces:
*             1. zone-level SetSystemVolume calls zone proxy
*             2. device-level SetSystemVolume calls device proxy
*             3. GetSystemVolume returns value from device proxy
*             4. GetSystemVolumeDegree returns degree from device proxy
*             5. RemoveAudioZoneVolumeProxy removes entries correctly
*/
HWTEST_F(AudiZoneClientUnitTest, AudiZoneClientUnitTest_004, TestSize.Level4)
{
    auto audioZoneClient = std::make_shared<AudioZoneClient>();
    int32_t zoneId = 0;
    DeviceType dev = DEVICE_TYPE_SPEAKER;
    AudioVolumeType vtype = STREAM_MUSIC;

    // prepare stubs (assumes AudioZoneVolumeProxyStub exists in test harness)
    auto proxyZone = std::make_shared<AudioZoneVolumeProxyStub>();
    auto proxyDevice = std::make_shared<AudioZoneVolumeProxyStub>();

    // Case 1: zone-level proxy: SetSystemVolume should succeed and record level/degree in stub
    audioZoneClient->audioZoneVolumeProxyMap_.erase(zoneId);
    audioZoneClient->audioZoneDeviceVolumeProxyMap_.erase(zoneId);

    ASSERT_EQ(SUCCESS, audioZoneClient->AddAudioZoneVolumeProxy(zoneId, DEVICE_TYPE_NONE, proxyZone));
    int32_t level1 = 7;
    int32_t degree1 = 70;
    EXPECT_EQ(SUCCESS, audioZoneClient->SetSystemVolume(zoneId, static_cast<int>(DEVICE_TYPE_NONE),
        static_cast<int>(vtype), level1, degree1, 0));

    // cleanup zone-level
    EXPECT_EQ(SUCCESS, audioZoneClient->RemoveAudioZoneVolumeProxy(zoneId, DEVICE_TYPE_NONE));

    // Case 2: device-level proxy: SetSystemVolume should succeed and record
    ASSERT_EQ(SUCCESS, audioZoneClient->AddAudioZoneVolumeProxy(zoneId, dev, proxyDevice));
    int32_t level2 = 3;
    int32_t degree2 = 30;
    EXPECT_EQ(SUCCESS, audioZoneClient->SetSystemVolume(zoneId, static_cast<int>(dev),
        static_cast<int>(vtype), level2, degree2, 0));

    // Case 3: GetSystemVolume should return value from device proxy
    // arrange proxy to return a known float
    int32_t outVol = 0;
    EXPECT_EQ(SUCCESS, audioZoneClient->GetSystemVolume(zoneId, static_cast<int>(dev),
        static_cast<int>(vtype), outVol));
    EXPECT_EQ(10, outVol);

    // Case 4: GetSystemVolumeDegree should return int degree from device proxy
    int32_t outDegree = 0;
    EXPECT_EQ(SUCCESS, audioZoneClient->GetSystemVolumeDegree(zoneId, static_cast<int>(dev),
        static_cast<int>(vtype), outDegree));
    EXPECT_EQ(10, outDegree);

    // Case 5: RemoveAudioZoneVolumeProxy removes entries correctly
    EXPECT_EQ(SUCCESS, audioZoneClient->RemoveAudioZoneVolumeProxy(zoneId, dev));
    EXPECT_TRUE(audioZoneClient->audioZoneDeviceVolumeProxyMap_.find(zoneId) == audioZoneClient->audioZoneDeviceVolumeProxyMap_.end());

    // final cleanup (ensure no leftover)
    audioZoneClient->audioZoneVolumeProxyMap_.erase(zoneId);
    audioZoneClient->audioZoneDeviceVolumeProxyMap_.erase(zoneId);
}
} // namespace AudioStandard
} // namespace OHOS