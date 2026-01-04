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

#include "hw_decoding_stream_unit_test.h"
#include <gtest/gtest.h>
#include "audio_info.h"
#include "audio_errors.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
constexpr int32_t DEFAULT_STREAM_ID = 10;
void HWDecodingRendererStreamImplUnitTest::SetUpTestCase(void)
{
    // input testsuit setup step，setup invoked before all testcases
}

void HWDecodingRendererStreamImplUnitTest::TearDownTestCase(void)
{
    // input testsuit teardown step，teardown invoked after all testcases
}

void HWDecodingRendererStreamImplUnitTest::SetUp(void)
{
    // input testcase setup step，setup invoked before each testcases
}

void HWDecodingRendererStreamImplUnitTest::TearDown(void)
{
    // input testcase teardown step，teardown invoked after each testcases
}

static AudioProcessConfig InitProcessConfig()
{
    AudioProcessConfig config;
    config.appInfo.appUid = DEFAULT_STREAM_ID;
    config.appInfo.appPid = DEFAULT_STREAM_ID;
    config.streamInfo.format = SAMPLE_S32LE;
    config.streamInfo.samplingRate = SAMPLE_RATE_48000;
    config.streamInfo.channels = STEREO;
    config.streamInfo.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;
    config.audioMode = AudioMode::AUDIO_MODE_PLAYBACK;
    config.streamType = AudioStreamType::STREAM_MUSIC;
    config.deviceType = DEVICE_TYPE_USB_HEADSET;
    return config;
}

static IAudioSinkAttr InitAttr()
{
    IAudioSinkAttr attr = {};
    attr.adapterName = "dp";
    attr.encodingType = ENCODING_EAC3; // used for HW decoding
    attr.sampleRate = SAMPLE_RATE_48000;
    attr.channel = STEREO;
    attr.format = SAMPLE_S32LE;
    attr.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;
    attr.deviceType = DEVICE_TYPE_DP; // in plan
    attr.volume = 1.0f;
    return attr;
}

/**
 * @tc.name  : Test GetDirectSampleRate API
 * @tc.type  : FUNC
 * @tc.number: GetDirectSampleRate_001
 */
HWTEST(HWDecodingRendererStreamImplUnitTest, InitTest_001, TestSize.Level1)
{
    AudioProcessConfig processConfig = InitProcessConfig();
    std::shared_ptr<HWDecodingRendererStream> stream = std::make_shared<HWDecodingRendererStream>(processConfig);

    IAudioSinkAttr attr = InitAttr();
    int32_t ret = stream->IsSinkInitted(attr);
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
}
} // namespace AudioStandard
} // namespace OHOS