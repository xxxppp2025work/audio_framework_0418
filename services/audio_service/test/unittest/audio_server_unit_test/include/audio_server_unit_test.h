/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef AUDIO_SERVER_UNIT_TEST_H
#define AUDIO_SERVER_UNIT_TEST_H

#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "source/i_audio_capture_source.h"
#include "adapter/i_device_manager.h"
#include "manager/hdi_adapter_manager.h"


namespace OHOS {
namespace AudioStandard {

class MockDeviceManager : public IDeviceManager {
public:
    MOCK_METHOD(int32_t, LoadAdapter, (const std::string &adapterName), (override));
    MOCK_METHOD(void, UnloadAdapter, (const std::string &adapterName, bool force), (override));
    MOCK_METHOD(void, AllAdapterSetMicMute, (bool isMute), (override));

    MOCK_METHOD(std::string, GetAudioParameter,
        (const std::string &adapterName, const AudioParamKey key, const std::string &condition), (override));
    MOCK_METHOD(int32_t, SetAudioParameter,
        (const std::string &adapterName, const AudioParamKey key, const std::string &condition,
            const std::string &value), (override));
    MOCK_METHOD(int32_t, SetOutputRoute,
        (const std::string &adapterName, const std::vector<DeviceType> &devices, int32_t streamId), (override));
    MOCK_METHOD(int32_t, SetInputRoute,
        (const std::string &adapterName, DeviceType device, int32_t streamId, int32_t inputType), (override));
    MOCK_METHOD(void, ReleaseOutputRoute, (const std::string &adapterName), (override));
    MOCK_METHOD(void, SetMicMute, (const std::string &adapterName, bool isMute), (override));
    MOCK_METHOD(int32_t, HandleEvent, (const std::string &adapterName, const AudioParamKey key, const char *condition,
        const char *value, void *reserved), (override));
    MOCK_METHOD(void, RegistRenderSinkCallback, (const std::string &adapterName, uint32_t hdiRenderId,
        std::shared_ptr<IDeviceManagerCallback> callback), (override));
    MOCK_METHOD(void, RegistCaptureSourceCallback, (const std::string &adapterName, uint32_t hdiCaptureId,
        std::shared_ptr<IDeviceManagerCallback> callback), (override));
    MOCK_METHOD(void, RegistAdapterManagerCallback, (const std::string &adapterName,
        IAudioSinkCallback *callback), (override));
    MOCK_METHOD(void, UnRegistRenderSinkCallback, (const std::string &adapterName, uint32_t hdiRenderId), (override));
    MOCK_METHOD(void, UnRegistCaptureSourceCallback, (const std::string &adapterName,
        uint32_t hdiCaptureId), (override));
    MOCK_METHOD(void, RegistCallback, (uint32_t type, IAudioSinkCallback *callback), (override));
    MOCK_METHOD(void, UnRegistAdapterManagerCallback, (const std::string &adapterName), (override));
    MOCK_METHOD(void *, CreateRender, (const std::string &adapterName, void *param, void *deviceDesc,
        uint32_t &hdiRenderId), (override));
    MOCK_METHOD(void, DestroyRender, (const std::string &adapterName, uint32_t hdiRenderId), (override));
    MOCK_METHOD(void *, CreateCapture, (const std::string &adapterName, void *param, void *deviceDesc,
        uint32_t &hdiCaptureId), (override));
    MOCK_METHOD(void, DestroyCapture, (const std::string &adapterName, uint32_t hdiCaptureId), (override));
    MOCK_METHOD(void, DumpInfo, (std::string &dumpString), (override));
    MOCK_METHOD(void, SetDmDeviceType, (uint16_t dmDeviceType, DeviceType deviceType), (override));
    MOCK_METHOD(void, SetAudioScene, (const AudioScene scene), (override));
    MOCK_METHOD(int32_t, CreateCognitionStream, (const std::string &adapterName, void *param,
        int32_t &sinkId, void *buffer), (override));
    MOCK_METHOD(int32_t, DestroyCognitionStream, (const std::string &adapterName,
        const int32_t &sinkId), (override));
    MOCK_METHOD(int32_t, NotifyCognitionData, (const std::string &adapterName, const int32_t &sinkId,
        uint32_t size, uint32_t offset), (override));
}
class TestAudioCaptureSource : public IAudioCaptureSource {
public:
    int32_t Init(const IAudioSourceAttr& attr) override {return 0;};

    void DeInit(void) override {};
    bool IsInited(void) override {return true;};

    int32_t Start(void) override {return 0;};
    int32_t Stop(void) override {return 0;};
    int32_t Resume(void) override {return 0;};
    int32_t Pause(void) override {return 0;};
    int32_t Flush(void) override {return 0;};
    int32_t Reset(void) override {return 0;};
    int32_t CaptureFrame(char* frame, uint64_t requestBytes, uint64_t& replyBytes) override {return 0;};

    std::string GetAudioParameter(const AudioParamKey key, const std::string& condition) override {return "";};
    void SetAudioParameter(const AudioParamKey key, const std::string &condition, const std::string &value) override {};

    int32_t SetVolume(float left, float right)override {return 0;};
    int32_t GetVolume(float &left, float &right)override {return 0;};
    int32_t SetMute(bool isMute)override {return 0;};
    int32_t GetMute(bool &isMute)override {return 0;};

    int32_t GetPresentationPosition(uint64_t& frames, int64_t& timeSec, int64_t& timeNanoSec) override {return 0;};
    float GetMaxAmplitude(void) override {return 0;};

    int32_t UpdateAppsUid(const int32_t appsUid[PA_MAX_OUTPUTS_PER_SOURCE], const size_t size) override {return 0;};
    int32_t UpdateAppsUid(const std::vector<int32_t>& appsUid) override {return 0;};

    void DumpInfo(std::string& dumpString) override {};
};

class AudioServerUnitTest : public testing::Test {
public:
    // SetUpTestCase: Called before all test cases
    static void SetUpTestCase(void);
    // TearDownTestCase: Called after all test case
    static void TearDownTestCase(void);
    // SetUp: Called before each test cases
    void SetUp(void);
    // TearDown: Called after each test cases
    void TearDown(void);
    static std::shared_ptr<MockDeviceManager> mockDeviceManager_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_SERVER_UNIT_TEST_H