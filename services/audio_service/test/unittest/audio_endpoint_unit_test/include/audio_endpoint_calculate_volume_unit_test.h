/*
 * Copyright (c) 2024-2026 Huawei Device Co., Ltd.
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

#ifndef AUDIO_ENDPOINT_CALCULATE_VOLUME_UNIT_TEST_H
#define AUDIO_ENDPOINT_CALCULATE_VOLUME_UNIT_TEST_H

#include <memory>
#include "gtest/gtest.h"
#include "audio_endpoint_private.h"
#include "audio_volume.h"

namespace OHOS {
namespace AudioStandard {

// Mock AudioVolume 类声明
class MockAudioVolume;

// Mock AudioProcessStream 类声明
class MockAudioProcessStream;

class AudioEndpointCalculateVolumeUnitTest : public testing::Test {
public:
    // SetUpTestCase: Called before all test cases
    static void SetUpTestCase(void);
    // TearDownTestCase: Called after all test case
    static void TearDownTestCase(void);
    // SetUp: Called before each test cases
    void SetUp(void);
    // TearDown: Called after each test cases
    void TearDown(void);

    // 辅助函数：设置基本 mock 期望
    void SetupBasicMockExpectations(AudioStreamType streamType, uint32_t sessionId,
        float finalVolume, const VolumeValues& volumes);

    // 辅助函数：设置 AudioVolume mock 期望
    void SetupAudioVolumeMockExpectations(uint32_t sessionId, int32_t streamType,
        const std::string& deviceClass, float returnVolume, const VolumeValues& volumes);

protected:
    std::shared_ptr<AudioEndpointInner> audioEndpointInner_;
    MockAudioVolume* mockVolume_;
    std::shared_ptr<MockAudioProcessStream> mockProcessStream_;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_ENDPOINT_CALCULATE_VOLUME_UNIT_TEST_H