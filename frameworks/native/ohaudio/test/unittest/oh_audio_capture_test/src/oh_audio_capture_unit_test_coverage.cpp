/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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

#include "oh_audio_capture_unit_test.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_SetInputDevice_003, TestSize.Level0)
{
    OH_AudioStreamBuilder* builder = OHAudioCaptureUnitTest::CreateCapturerBuilder();
    OH_AudioStreamBuilder_SetSamplingRate(builder, AudioSamplingRate::SAMPLE_RATE_48000);
    OH_AudioStreamBuilder_SetChannelCount(builder, AudioChannel::MONO);
    OH_AudioCapturer* audioCapturer;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateCapturer(builder, &audioCapturer);
    EXPECT_TRUE(result == AUDIOSTREAM_SUCCESS);

    result = OH_AudioCapturer_SetInputDevice(audioCapturer, AUDIO_DEVICE_TYPE_INVALID);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_SYSTEM);

    OH_AudioCapturer_Release(audioCapturer);
    OH_AudioStreamBuilder_Destroy(builder);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetFastStatus_003, TestSize.Level0)
{
    OH_AudioStreamBuilder* builder = OHAudioCaptureUnitTest::CreateCapturerBuilder();
    OH_AudioStreamBuilder_SetSamplingRate(builder, AudioSamplingRate::SAMPLE_RATE_48000);
    OH_AudioStreamBuilder_SetChannelCount(builder, AudioChannel::MONO);
    OH_AudioStreamBuilder_SetLatencyMode(builder, AUDIOSTREAM_LATENCY_MODE_FAST);
    OH_AudioCapturer* audioCapturer;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateCapturer(builder, &audioCapturer);
    EXPECT_TRUE(result == AUDIOSTREAM_SUCCESS);

    OH_AudioStream_FastStatus status = AUDIOSTREAM_FASTSTATUS_FAST;
    result = OH_AudioCapturer_GetFastStatus(audioCapturer, &status);
    EXPECT_TRUE(result == AUDIOSTREAM_SUCCESS);

    OH_AudioCapturer_Release(audioCapturer);
    OH_AudioStreamBuilder_Destroy(builder);
}

}  // namespace AudioStandard
}  // namespace OHOS

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetChannelCount_001, TestSize.Level0)
{
    int32_t channelCount = 0;
    OH_AudioStream_Result result = OH_AudioCapturer_GetChannelCount(nullptr, &channelCount);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetEncodingType_002, TestSize.Level0)
{
    OH_AudioStream_EncodingType encodingType;
    OH_AudioStream_Result result = OH_AudioCapturer_GetEncodingType(nullptr, &encodingType);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetCapturerInfo_002, TestSize.Level0)
{
    OH_AudioStream_SourceType sourceType;
    OH_AudioStream_Result result = OH_AudioCapturer_GetCapturerInfo(nullptr, &sourceType);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetFrameSizeInCallback_001, TestSize.Level0)
{
    int32_t frameSize = 0;
    OH_AudioStream_Result result = OH_AudioCapturer_GetFrameSizeInCallback(nullptr, &frameSize);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetFramesRead_001, TestSize.Level0)
{
    int64_t frames = 0;
    OH_AudioStream_Result result = OH_AudioCapturer_GetFramesRead(nullptr, &frames);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetOverflowCount_001, TestSize.Level0)
{
    uint32_t count = 0;
    OH_AudioStream_Result result = OH_AudioCapturer_GetOverflowCount(nullptr, &count);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetLatencyMode_002, TestSize.Level0)
{
    OH_AudioStream_LatencyMode latencyMode;
    OH_AudioStream_Result result = OH_AudioCapturer_GetLatencyMode(nullptr, &latencyMode);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetStreamId_002, TestSize.Level0)
{
    uint32_t streamId = 0;
    OH_AudioStream_Result result = OH_AudioCapturer_GetStreamId(nullptr, &streamId);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetSampleFormat_002, TestSize.Level0)
{
    OH_AudioStream_SampleFormat sampleFormat;
    OH_AudioStream_Result result = OH_AudioCapturer_GetSampleFormat(nullptr, &sampleFormat);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetSamplingRate_002, TestSize.Level0)
{
    int32_t rate = 0;
    OH_AudioStream_Result result = OH_AudioCapturer_GetSamplingRate(nullptr, &rate);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_GetCurrentState_005, TestSize.Level0)
{
    OH_AudioStream_State state;
    OH_AudioStream_Result result = OH_AudioCapturer_GetCurrentState(nullptr, &state);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_RequestPlaybackCaptureStart_001, TestSize.Level0)
{
    OH_AudioStreamBuilder* builder = OHAudioCaptureUnitTest::CreateCapturerBuilder();
    OH_AudioCapturer* audioCapturer;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateCapturer(builder, &audioCapturer);
    EXPECT_TRUE(result == AUDIOSTREAM_SUCCESS);

    result = OH_AudioCapturer_RequestPlaybackCaptureStart(audioCapturer, nullptr, nullptr);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);

    OH_AudioCapturer_Release(audioCapturer);
    OH_AudioStreamBuilder_Destroy(builder);
}

HWTEST(OHAudioCaptureUnitTest, OH_AudioCapturer_RequestPlaybackCaptureStart_002, TestSize.Level0)
{
    OH_AudioCapturer_OnPlaybackCaptureStartCallback callback =
        [](OH_AudioCapturer* capturer, void* userData, OH_AudioStream_PlaybackCaptureStartState state) { return; };

    OH_AudioStream_Result result = OH_AudioCapturer_RequestPlaybackCaptureStart(nullptr, callback, nullptr);
    EXPECT_TRUE(result == AUDIOSTREAM_ERROR_INVALID_PARAM);
}

}  // namespace AudioStandard
}  // namespace OHOS
