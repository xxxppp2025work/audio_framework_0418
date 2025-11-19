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

#include "oh_audio_render_unit_test.h"

using namespace testing::ext;
using namespace OHOS::AudioStandard::OHAudioRenderUT;

namespace OHOS {
namespace AudioStandard {
/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency API invalid renderer.
 * @tc.number: OH_Audio_Render_GetLatency_001
 * @tc.desc  : Returns AUDIOSTREAM_ERROR_INVALID_PARAM when renderer is nullptr.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_001, TestSize.Level1)
{
    int32_t latencyMs = 0;
    OH_AudioStream_Result result = OH_AudioRenderer_GetLatency(nullptr, AUDIOSTREAM_LATENCY_TYPE_ALL, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency API invalid latency pointer.
 * @tc.number: OH_Audio_Render_GetLatency_002
 * @tc.desc  : Returns AUDIOSTREAM_ERROR_INVALID_PARAM when latencyMs is nullptr.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_002, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_ALL, nullptr);
    EXPECT_EQ(result, AUDIOSTREAM_ERROR_INVALID_PARAM);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency API invalid latency type.
 * @tc.number: OH_Audio_Render_GetLatency_003
 * @tc.desc  : Returns AUDIOSTREAM_ERROR_INVALID_PARAM when latency type is invalid.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_003, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, static_cast<OH_AudioStream_LatencyType>(-1), &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_ERROR_INVALID_PARAM);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency ALL type success.
 * @tc.number: OH_Audio_Render_GetLatency_004
 * @tc.desc  : Expect success when latency type is AUDIOSTREAM_LATENCY_TYPE_ALL.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_004, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_ALL, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency SOFTWARE type success.
 * @tc.number: OH_Audio_Render_GetLatency_005
 * @tc.desc  : Expect success when latency type is AUDIOSTREAM_LATENCY_TYPE_SOFTWARE.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_005, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_SOFTWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency HARDWARE type success.
 * @tc.number: OH_Audio_Render_GetLatency_006
 * @tc.desc  : Expect success when latency type is AUDIOSTREAM_LATENCY_TYPE_HARDWARE.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_006, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_HARDWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency ALL type success with movie usage.
 * @tc.number: OH_Audio_Render_GetLatency_007
 * @tc.desc  : Expect success when latency type is ALL and usage is movie.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_007, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MOVIE);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_ALL, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency SOFTWARE type success with movie usage.
 * @tc.number: OH_Audio_Render_GetLatency_008
 * @tc.desc  : Expect success when latency type is SOFTWARE and usage is movie.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_008, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MOVIE);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_SOFTWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency HARDWARE type success with movie usage.
 * @tc.number: OH_Audio_Render_GetLatency_009
 * @tc.desc  : Expect success when latency type is HARDWARE and usage is movie.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_009, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MOVIE);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_HARDWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency ALL type success with music usage and S32 format.
 * @tc.number: OH_Audio_Render_GetLatency_010
 * @tc.desc  : Expect success when latency type is ALL and usage is music with S32 sample format.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_010, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MUSIC);
    OH_AudioStreamBuilder_SetSampleFormat(builder, AUDIOSTREAM_SAMPLE_S32LE);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_ALL, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency SOFTWARE type success with music usage and S32 format.
 * @tc.number: OH_Audio_Render_GetLatency_011
 * @tc.desc  : Expect success when latency type is SOFTWARE and usage is music with S32 sample format.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_011, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MUSIC);
    OH_AudioStreamBuilder_SetSampleFormat(builder, AUDIOSTREAM_SAMPLE_S32LE);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_SOFTWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency HARDWARE type success with music usage and S32 format.
 * @tc.number: OH_Audio_Render_GetLatency_012
 * @tc.desc  : Expect success when latency type is HARDWARE and usage is music with S32 sample format.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_012, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MUSIC);
    OH_AudioStreamBuilder_SetSampleFormat(builder, AUDIOSTREAM_SAMPLE_S32LE);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_HARDWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency ALL with music usage, S32 format, 48000 rate.
 * @tc.number: OH_Audio_Render_GetLatency_013
 * @tc.desc  : Expect success when type ALL, usage music, format S32LE, rate 48000.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_013, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MUSIC);
    OH_AudioStreamBuilder_SetSampleFormat(builder, AUDIOSTREAM_SAMPLE_S32LE);
    OH_AudioStreamBuilder_SetSamplingRate(builder, SAMPLE_RATE_48000);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_ALL, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency SOFTWARE with music usage, S32 format, 48000 rate.
 * @tc.number: OH_Audio_Render_GetLatency_014
 * @tc.desc  : Expect success when type SOFTWARE, usage music, format S32LE, rate 48000.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_014, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MUSIC);
    OH_AudioStreamBuilder_SetSampleFormat(builder, AUDIOSTREAM_SAMPLE_S32LE);
    OH_AudioStreamBuilder_SetSamplingRate(builder, SAMPLE_RATE_48000);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_SOFTWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}

/**
 * @tc.name  : Test OH_AudioRenderer_GetLatency HARDWARE with music usage, S32 format, 48000 rate.
 * @tc.number: OH_Audio_Render_GetLatency_015
 * @tc.desc  : Expect success when type HARDWARE, usage music, format S32LE, rate 48000.
 */
HWTEST(OHAudioRenderUnitTest, OH_Audio_Render_GetLatency_015, TestSize.Level1)
{
    OH_AudioStreamBuilder* builder = OHAudioRenderUnitTest::CreateRenderBuilder();
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MUSIC);
    OH_AudioStreamBuilder_SetSampleFormat(builder, AUDIOSTREAM_SAMPLE_S32LE);
    OH_AudioStreamBuilder_SetSamplingRate(builder, SAMPLE_RATE_48000);
    OH_AudioRenderer* renderer = nullptr;
    OH_AudioStream_Result result = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    int32_t latencyMs = 0;
    result = OH_AudioRenderer_GetLatency(renderer, AUDIOSTREAM_LATENCY_TYPE_HARDWARE, &latencyMs);
    EXPECT_EQ(result, AUDIOSTREAM_SUCCESS);

    OH_AudioRenderer_Release(renderer);
    OH_AudioStreamBuilder_Destroy(builder);
}
} // namespace AudioStandard
} // namespace OHOS
