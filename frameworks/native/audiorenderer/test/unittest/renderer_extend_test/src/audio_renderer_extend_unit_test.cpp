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

#include "audio_renderer_unit_test.h"

#include <chrono>
#include <thread>

#include "audio_renderer_proxy_obj.h"
#include "audio_policy_manager.h"
#include "audio_renderer_private.h"
#include "audio_stream_enum.h"

using namespace std;
using namespace std::chrono;
using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {

InterruptEvent AudioRendererUnitTest::interruptEventTest_ = {};

void RenderExtUT::StartRenderThread(AudioRenderer *audioRenderer, uint32_t limit)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    auto buffer = std::make_unique<uint8_t[]>(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = 0;
    int32_t bytesWritten = 0;
    size_t minBytes = 4;
    int32_t numBuffersToRender = RenderExtUT::WRITE_BUFFERS_COUNT;
    auto start = chrono::system_clock::now();

    while (numBuffersToRender) {
        bytesToWrite = fread(buffer.get(), 1, bufferLen, wavFile);
        bytesWritten = 0;
        while ((static_cast<size_t>(bytesWritten) < bytesToWrite) &&
            ((static_cast<size_t>(bytesToWrite) - bytesWritten) > minBytes)) {
            bytesWritten += audioRenderer->Write(buffer.get() + static_cast<size_t>(bytesWritten),
                                                 bytesToWrite - static_cast<size_t>(bytesWritten));
            if (bytesWritten < 0) {
                break;
            }
        }
        numBuffersToRender--;

        if ((limit > 0) && (duration_cast<seconds>(system_clock::now() - start).count() > limit)) {
            break;
        }
    }

    audioRenderer->Drain();

    fclose(wavFile);
}

int32_t AudioRendererUnitTest::InitializeRenderer(unique_ptr<AudioRenderer> &audioRenderer)
{
    AudioRendererParams rendererParams;
    rendererParams.sampleFormat = SAMPLE_S16LE;
    rendererParams.sampleRate = SAMPLE_RATE_44100;
    rendererParams.channelCount = STEREO;
    rendererParams.encodingType = ENCODING_PCM;

    return audioRenderer->SetParams(rendererParams);
}

void AudioRendererUnitTest::InitializeRendererOptions(AudioRendererOptions &rendererOptions)
{
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_44100;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S16LE;
    rendererOptions.streamInfo.channels = AudioChannel::STEREO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_MOVIE;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_MOVIE;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    return;
}

void AudioRendererUnitTest::InitializeRendererSpatialOptions(AudioRendererOptions &rendererOptions)
{
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_AUDIOVIVID;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S16LE;
    rendererOptions.streamInfo.channels = AudioChannel::CHANNEL_8;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_MUSIC;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
    return;
}

void AudioRendererUnitTest::GetBuffersAndLen(unique_ptr<AudioRenderer> &audioRenderer,
    uint8_t *&buffer, uint8_t *&metaBuffer, size_t &bufferLen)
{
    uint32_t ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);
    buffer = new uint8_t[bufferLen];
    ASSERT_NE(nullptr, buffer);
    EXPECT_GE(RenderExtUT::MAX_BUFFER_SIZE, bufferLen);
    metaBuffer = new uint8_t[RenderExtUT::AVS3METADATA_SIZE];
    ASSERT_NE(nullptr, metaBuffer);
}

void AudioRendererUnitTest::ReleaseBufferAndFiles(uint8_t* &buffer, uint8_t* &metaBuffer,
    FILE* &wavFile, FILE* &metaFile)
{
    delete []buffer;
    delete []metaBuffer;
    (void)fclose(wavFile);
    fclose(metaFile);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_001
 * @tc.desc  : Test Create interface with STREAM_MUSIC. Returns audioRenderer instance, if create is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_001, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_MUSIC);
    EXPECT_NE(nullptr, audioRenderer);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_002
 * @tc.desc  : Test Create interface with STREAM_RING. Returns audioRenderer instance, if create is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_002, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_RING);
    EXPECT_NE(nullptr, audioRenderer);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_003
 * @tc.desc  : Test Create interface with STREAM_VOICE_CALL. Returns audioRenderer instance if create is successful.
 *             Note: instance will be created but functional support for STREAM_VOICE_CALL not available yet.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_003, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_VOICE_CALL);
    EXPECT_NE(nullptr, audioRenderer);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_004
 * @tc.desc  : Test Create interface with STREAM_SYSTEM. Returns audioRenderer instance, if create is successful.
 *             Note: instance will be created but functional support for STREAM_SYSTEM not available yet.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_004, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_SYSTEM);
    EXPECT_NE(nullptr, audioRenderer);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_005
 * @tc.desc  : Test Create interface with STREAM_BLUETOOTH_SCO. Returns audioRenderer instance, if create is successful.
 *             Note: instance will be created but functional support for STREAM_BLUETOOTH_SCO not available yet
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_005, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_BLUETOOTH_SCO);
    EXPECT_NE(nullptr, audioRenderer);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_006
 * @tc.desc  : Test Create interface with STREAM_ALARM. Returns audioRenderer instance, if create is successful.
 *             Note: instance will be created but functional support for STREAM_ALARM not available yet.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_006, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_ALARM);
    EXPECT_NE(nullptr, audioRenderer);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_007
 * @tc.desc  : Test Create interface with STREAM_NOTIFICATION. Returns audioRenderer instance, if create is successful.
 *             Note: instance will be created but functional support for STREAM_NOTIFICATION not available yet.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_007, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_NOTIFICATION);
    EXPECT_NE(nullptr, audioRenderer);
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_008
 * @tc.desc  : Test Create interface with AudioRendererOptions below.
 *             Returns audioRenderer instance, if create is successful.
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_96000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_U8;
 *             rendererOptions.streamInfo.channels = MONO;
 *             rendererOptions.rendererInfo.contentType = CONTENT_TYPE_MUSIC;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
 *             rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_008, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_96000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_U8;
    rendererOptions.streamInfo.channels = AudioChannel::MONO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_MUSIC;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_009
 * @tc.desc  : Test Create interface with AudioRendererOptions below.
 *             Returns audioRenderer instance, if create is successful.
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_96000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_U8;
 *             rendererOptions.streamInfo.channels = STEREO;
 *             rendererOptions.rendererInfo.contentType = CONTENT_TYPE_MOVIE;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
 *             rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_009, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_8000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_U8;
    rendererOptions.streamInfo.channels = AudioChannel::STEREO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_MOVIE;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_010
 * @tc.desc  : Test Create interface with AudioRendererOptions below.
 *             Returns audioRenderer instance, if create is successful.
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_64000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S32LE;
 *             rendererOptions.streamInfo.channels = MONO;
 *             rendererOptions.rendererInfo.contentType = CONTENT_TYPE_RINGTONE;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_NOTIFICATION_RINGTONE;
 *             rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_010, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_64000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S32LE;
    rendererOptions.streamInfo.channels = AudioChannel::MONO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_RINGTONE;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_NOTIFICATION_RINGTONE;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_011
 * @tc.desc  : Test Create interface with AudioRendererOptions below.
 *             Returns audioRenderer instance, if create is successful.
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_48000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S24LE;
 *             rendererOptions.streamInfo.channels = STEREO;
 *             rendererOptions.rendererInfo.contentType = CONTENT_TYPE_MOVIE;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
 *             rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_011, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S24LE;
    rendererOptions.streamInfo.channels = AudioChannel::STEREO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_MOVIE;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_MEDIA;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_012
 * @tc.desc  : Test Create interface with AudioRendererOptions below.
 *             Returns audioRenderer instance, if create is successful.
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_44100;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S16LE;
 *             rendererOptions.streamInfo.channels = MONO;
 *             rendererOptions.rendererInfo.contentType = CONTENT_TYPE_SONIFICATION;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_VOICE_ASSISTANT;
 *             rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_012, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_44100;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S16LE;
    rendererOptions.streamInfo.channels = AudioChannel::MONO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_SONIFICATION;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_VOICE_ASSISTANT;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_013
 * @tc.desc  : Test Create interface with AudioRendererOptions below.
 *             Returns audioRenderer instance, if create is successful.
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_22050;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S24LE;
 *             rendererOptions.streamInfo.channels = STEREO;
 *             rendererOptions.rendererInfo.contentType = CONTENT_TYPE_SPEECH;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
 *             rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_013, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_22050;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S24LE;
    rendererOptions.streamInfo.channels = AudioChannel::STEREO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_SPEECH;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_VOICE_COMMUNICATION;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_014
 * @tc.desc  : Test Create interface with AudioRendererOptions below.
 *             Returns audioRenderer instance, if create is successful.
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_12000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S24LE;
 *             rendererOptions.streamInfo.channels = MONO;
 *             rendererOptions.rendererInfo.contentType = CONTENT_TYPE_MUSIC;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_VOICE_ASSISTANT;
 *             rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_014, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_12000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S24LE;
    rendererOptions.streamInfo.channels = AudioChannel::MONO;
    rendererOptions.rendererInfo.contentType = ContentType::CONTENT_TYPE_MUSIC;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_VOICE_ASSISTANT;
    rendererOptions.rendererInfo.rendererFlags = RenderExtUT::RENDERER_FLAG;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input.
 * @tc.number: Audio_Renderer_Create_015
 * @tc.desc  : Test Create interface with STREAM_MUSIC. Returns audioRenderer instance, if create is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_015, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_MEDIA);
    EXPECT_NE(nullptr, audioRenderer);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input for virtual keyboard
 * @tc.number: Audio_Renderer_Create_016
 * @tc.desc  : Test Create interface with AudioRendererOptions below to see if rendererInfo is set properly
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_12000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S24LE;
 *             rendererOptions.streamInfo.channels = MONO;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
 *             rendererOptions.rendererInfo.rendererFlags = AUDIO_FLAG_VKB_NORMAL;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_016, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_12000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S24LE;
    rendererOptions.streamInfo.channels = AudioChannel::MONO;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_VOICE_COMMUNICATION;
    rendererOptions.rendererInfo.rendererFlags = AUDIO_FLAG_VKB_NORMAL;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    AudioRendererInfo rendererInfo;
    audioRenderer->GetRendererInfo(rendererInfo);
    EXPECT_EQ(AUDIO_FLAG_NORMAL, rendererInfo.rendererFlags);
    EXPECT_FALSE(rendererInfo.isVirtualKeyboard);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input for virtual keyboard
 * @tc.number: Audio_Renderer_Create_017
 * @tc.desc  : Test Create interface with AudioRendererOptions below to see if rendererInfo is set properly
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_12000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S24LE;
 *             rendererOptions.streamInfo.channels = MONO;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
 *             rendererOptions.rendererInfo.rendererFlags = AUDIO_FLAG_VKB_FAST;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_017, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_12000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S24LE;
    rendererOptions.streamInfo.channels = AudioChannel::MONO;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_VOICE_COMMUNICATION;
    rendererOptions.rendererInfo.rendererFlags = AUDIO_FLAG_VKB_FAST;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    AudioRendererInfo rendererInfo;
    audioRenderer->GetRendererInfo(rendererInfo);
    EXPECT_NE(AUDIO_FLAG_VKB_FAST, rendererInfo.rendererFlags);
    EXPECT_FALSE(rendererInfo.isVirtualKeyboard);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Create API via legal input for virtual keyboard
 * @tc.number: Audio_Renderer_Create_018
 * @tc.desc  : Test Create interface with AudioRendererOptions below to see if rendererInfo is set properly
 *             rendererOptions.streamInfo.samplingRate = SAMPLE_RATE_12000;
 *             rendererOptions.streamInfo.encoding = ENCODING_PCM;
 *             rendererOptions.streamInfo.format = SAMPLE_S24LE;
 *             rendererOptions.streamInfo.channels = MONO;
 *             rendererOptions.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
 *             rendererOptions.rendererInfo.rendererFlags = AUDIO_FLAG_MMAP;
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Create_018, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;
    rendererOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_12000;
    rendererOptions.streamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    rendererOptions.streamInfo.format = AudioSampleFormat::SAMPLE_S24LE;
    rendererOptions.streamInfo.channels = AudioChannel::MONO;
    rendererOptions.rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_VOICE_COMMUNICATION;
    rendererOptions.rendererInfo.rendererFlags = AUDIO_FLAG_MMAP;

    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    AudioRendererInfo rendererInfo;
    audioRenderer->GetRendererInfo(rendererInfo);
    EXPECT_NE(AUDIO_FLAG_VKB_FAST, rendererInfo.rendererFlags);
    EXPECT_FALSE(rendererInfo.isVirtualKeyboard);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test CheckMaxRendererInstances API
 * @tc.number: Audio_Renderer_CheckMaxRendererInstances_001
 * @tc.desc  : Test CheckMaxRendererInstances interface. Returns SUCCESS, if check max renderer instances is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_CheckMaxRendererInstances_001, TestSize.Level0)
{
    int32_t result = AudioRenderer::CheckMaxRendererInstances();
    EXPECT_EQ(SUCCESS, result);
}

/**
 * @tc.name  : Test Mute API
 * @tc.number: Audio_Renderer_Mute_001
 * @tc.desc  : Test Mute interface. Returns true, if check Mute is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Mute_001, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_MEDIA);
    EXPECT_NE(nullptr, audioRenderer);
    bool result = audioRenderer->Mute();
    EXPECT_TRUE(result);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Unmute API
 * @tc.number: Audio_Renderer_Unmute_001
 * @tc.desc  : Test Unmute interface. Returns true, if check Unmute is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Unmute_001, TestSize.Level0)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_MEDIA);
    EXPECT_NE(nullptr, audioRenderer);
    bool result = audioRenderer->Unmute();
    EXPECT_TRUE(result);
    audioRenderer->Release();
}

/**
 * @tc.name  : Test Renderer playback
 * @tc.number: Audio_Renderer_Playback_001
 * @tc.desc  : Test normal playback for 2 sec
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Playback_001, TestSize.Level0)
{
    AudioRendererOptions rendererOptions;
    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    thread renderThread(RenderExtUT::StartRenderThread, audioRenderer.get(), RenderExtUT::PLAYBACK_DURATION);

    renderThread.join();

    bool isStopped = audioRenderer->Stop();
    EXPECT_EQ(true, isStopped);

    bool isReleased = audioRenderer->Release();
    EXPECT_EQ(true, isReleased);
}

/**
 * @tc.name  : Test Start API via legal state, RENDERER_PREPARED.
 * @tc.number: Audio_Renderer_Start_001
 * @tc.desc  : Test Start interface. Returns true if start is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Start_001, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Start API via illegal state, RENDERER_NEW: without initializing the renderer.
 * @tc.number: Audio_Renderer_Start_002
 * @tc.desc  : Test Start interface. Returns false, if the renderer state is RENDERER_NEW.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Start_002, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);
}

/**
 * @tc.name  : Test Start API via illegal state, RENDERER_RELEASED: call Start after Release
 * @tc.number: Audio_Renderer_Start_003
 * @tc.desc  : Test Start interface. Returns false, if the renderer state is RENDERER_RELEASED.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Start_003, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isReleased = audioRenderer->Release();
    EXPECT_EQ(true, isReleased);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(false, isStarted);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Start API via legal state, RENDERER_STOPPED: Start Stop and then Start again
 * @tc.number: Audio_Renderer_Start_004
 * @tc.desc  : Test Start interface. Returns true, if the start is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Start_004, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    bool isStopped = audioRenderer->Stop();
    EXPECT_EQ(true, isStopped);

    isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Start API via illegal state, RENDERER_RUNNING : call Start repeatedly
 * @tc.number: Audio_Renderer_Start_005
 * @tc.desc  : Test Start interface. Returns false, if the renderer state is RENDERER_RUNNING.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Start_005, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    isStarted = audioRenderer->Start();
    EXPECT_EQ(false, isStarted);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Start API via legal state, RENDERER_PAUSED : call Start after pause
 * @tc.number: Audio_Renderer_Start_005
 * @tc.desc  : Test Start interface. Returns false, if the renderer state is RENDERER_PAUSED.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Start_006, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    bool isPaused = audioRenderer->Pause();
    EXPECT_EQ(true, isPaused);

    isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Write API.
 * @tc.number: Audio_Renderer_Write_001
 * @tc.desc  : Test Write interface. Returns number of bytes written, if the write is successful.
 */

HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_001, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;
    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = 0;
    int32_t bytesWritten = 0;
    size_t minBytes = 4;
    int32_t numBuffersToRender = RenderExtUT::WRITE_BUFFERS_COUNT;

    while (numBuffersToRender) {
        bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
        bytesWritten = 0;
        while ((static_cast<size_t>(bytesWritten) < bytesToWrite) &&
            ((static_cast<size_t>(bytesToWrite) - bytesWritten) > minBytes)) {
            bytesWritten += audioRenderer->Write(buffer + static_cast<size_t>(bytesWritten),
                                                 bytesToWrite - static_cast<size_t>(bytesWritten));
            EXPECT_GE(bytesWritten, RenderExtUT::VALUE_ZERO);
            if (bytesWritten < 0) {
                break;
            }
        }
        numBuffersToRender--;
    }

    audioRenderer->Drain();
    audioRenderer->Stop();
    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API via illegl state, RENDERER_NEW : without Initializing the renderer.
 * @tc.number: Audio_Renderer_Write_002
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is RENDERER_NEW.
 *           : bufferLen is invalid here, firstly bufferLen is validated in Write. So it returns ERR_INVALID_PARAM.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_002, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;
    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    int32_t bytesWritten = audioRenderer->Write(buffer, bytesToWrite);
    EXPECT_EQ(RenderExtUT::MIN_CACHE_SIZE, bytesWritten);

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API via illegl state, RENDERER_PREPARED : Write without Start.
 * @tc.number: Audio_Renderer_Write_003
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is not RENDERER_RUNNING.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_003, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    int32_t bytesWritten = audioRenderer->Write(buffer, bytesToWrite);
    EXPECT_EQ(ERR_ILLEGAL_STATE, bytesWritten);

    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API via illegal input, bufferLength = 0.
 * @tc.number: Audio_Renderer_Write_004
 * @tc.desc  : Test Write interface. Returns error code, if the bufferLength <= 0.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_004, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen = 0;

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    int32_t bytesWritten = audioRenderer->Write(buffer, bytesToWrite);
    EXPECT_EQ(ERR_INVALID_PARAM, bytesWritten);

    audioRenderer->Stop();
    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API via illegal input, buffer = nullptr.
 * @tc.number: Audio_Renderer_Write_005
 * @tc.desc  : Test Write interface. Returns error code, if the buffer = nullptr.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_005, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    uint8_t *buffer_null = nullptr;
    int32_t bytesWritten = audioRenderer->Write(buffer_null, bytesToWrite);
    EXPECT_EQ(ERR_INVALID_PARAM, bytesWritten);

    audioRenderer->Stop();
    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API via illegal state, RENDERER_STOPPED: Write after Stop
 * @tc.number: Audio_Renderer_Write_006
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is not RENDERER_RUNNING
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_006, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    bool isStopped = audioRenderer->Stop();
    EXPECT_EQ(true, isStopped);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    int32_t bytesWritten = audioRenderer->Write(buffer, bytesToWrite);
    EXPECT_EQ(ERR_ILLEGAL_STATE, bytesWritten);

    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API via illegal state, RENDERER_RELEASED: Write after Release
 * @tc.number: Audio_Renderer_Write_007
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is not RENDERER_RUNNING
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_007, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    bool isReleased = audioRenderer->Release();
    EXPECT_EQ(true, isReleased);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    int32_t bytesWritten = audioRenderer->Write(buffer, bytesToWrite);
    EXPECT_EQ(ERR_ILLEGAL_STATE, bytesWritten);

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API.
 * @tc.number: Audio_Renderer_Write_008
 * @tc.desc  : Test Write interface after pause and resume. Returns number of bytes written, if the write is successful.
 */

HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_008, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen;
    int32_t ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = 0;
    int32_t bytesWritten = 0;
    size_t minBytes = 4;
    int32_t numBuffersToRender = RenderExtUT::WRITE_BUFFERS_COUNT;
    bool pauseTested = false;

    while (numBuffersToRender) {
        bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
        bytesWritten = 0;
        uint64_t currFilePos = ftell(wavFile);
        if (!pauseTested && (currFilePos > RenderExtUT::PAUSE_BUFFER_POSITION) && audioRenderer->Pause()) {
            pauseTested = true;
            sleep(RenderExtUT::PAUSE_RENDER_TIME_SECONDS);
            isStarted = audioRenderer->Start();
            EXPECT_EQ(true, isStarted);

            ret = audioRenderer->SetVolume(0.5);
            EXPECT_EQ(SUCCESS, ret);
            float volume = audioRenderer->GetVolume();
            EXPECT_EQ(0.5, volume);
        }

        while ((static_cast<size_t>(bytesWritten) < bytesToWrite) &&
            ((static_cast<size_t>(bytesToWrite) - bytesWritten) > minBytes)) {
            bytesWritten += audioRenderer->Write(buffer + static_cast<size_t>(bytesWritten),
                                                 bytesToWrite - static_cast<size_t>(bytesWritten));
            EXPECT_GE(bytesWritten, RenderExtUT::VALUE_ZERO);
            if (bytesWritten < 0) {
                break;
            }
        }
        numBuffersToRender--;
    }

    audioRenderer->Drain();
    audioRenderer->Stop();
    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Write API via illegl render mode, RENDER_MODE_CALLBACK.
 * @tc.number: Audio_Renderer_Write_009
 * @tc.desc  : Test Write interface. Returns error code, if the render mode is RENDER_MODE_CALLBACK.
 *           : In RENDER_MODE_CALLBACK Write API call not supported. By default render mode is RENDER_MODE_NORMAL.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_009, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    ret = audioRenderer->SetRenderMode(RENDER_MODE_CALLBACK);
    EXPECT_EQ(SUCCESS, ret);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    int32_t bytesWritten = audioRenderer->Write(buffer, bytesToWrite);
    EXPECT_EQ(ERR_INCORRECT_MODE, bytesWritten);

    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
   * @tc.name  : Test Write API.
   * @tc.number: Audio_Renderer_Write_With_Meta_001
   * @tc.desc  : Test Write interface. Returns number of bytes written, if the write is successful.
   */

HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_001, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;
        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        size_t bytesToWrite = 0;
        size_t bytesWritten = 0;
        int32_t numBuffersToRender = RenderExtUT::WRITE_BUFFERS_COUNT;

        while (numBuffersToRender) {
            bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
            fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
            std::fill(buffer + bytesToWrite, buffer + bufferLen, 0);
            bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
            EXPECT_GE(bytesWritten, RenderExtUT::VALUE_ZERO);
            numBuffersToRender--;
        }

        audioRenderer->Drain();
        audioRenderer->Stop();
        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegl state, RENDERER_NEW : without Initializing the renderer.
 * @tc.number: Audio_Renderer_Write_With_Meta_002
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is RENDERER_NEW.
 *           : encodingType is not initialized here, so it returns ERR_NOT_SUPPORTED for encodingType that is wrong.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_002, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;
        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        int32_t ret = audioRenderer->GetBufferSize(bufferLen);
        EXPECT_EQ(SUCCESS, ret);

        buffer = new uint8_t[bufferLen];
        ASSERT_NE(nullptr, buffer);
        metaBuffer = new uint8_t[RenderExtUT::AVS3METADATA_SIZE];
        ASSERT_NE(nullptr, metaBuffer);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(RenderExtUT::MAX_CACHE_SIZE, bytesWritten);

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegl state, RENDERER_PREPARED : Write without Start.
 * @tc.number: Audio_Renderer_Write_With_Meta_003
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is not RENDERER_RUNNING.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_003, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(ERR_ILLEGAL_STATE, bytesWritten);

        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegal input, bufferLength = 0.
 * @tc.number: Audio_Renderer_Write_With_Meta_004
 * @tc.desc  : Test Write interface. Returns error code, if the bufferLength != samples * inchs * bps.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_004, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen = 0;

        uint8_t *buffer = new uint8_t[bufferLen];
        ASSERT_NE(nullptr, buffer);
        uint8_t *metaBuffer = new uint8_t[RenderExtUT::AVS3METADATA_SIZE];
        ASSERT_NE(nullptr, metaBuffer);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);

        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(ERR_INVALID_PARAM, bytesWritten);

        audioRenderer->Stop();
        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegal input, metaLength = 0.
 * @tc.number: Audio_Renderer_Write_With_Meta_005
 * @tc.desc  : Test Write interface. Returns error code, if the metaLength != sizeoof(avs3metadata).
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_005, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        int32_t ret = audioRenderer->GetBufferSize(bufferLen);
        EXPECT_EQ(SUCCESS, ret);

        uint8_t *buffer = new uint8_t[bufferLen];
        ASSERT_NE(nullptr, buffer);
        uint8_t *metaBuffer = new uint8_t[0];
        ASSERT_NE(nullptr, metaBuffer);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, 0, metaFile);

        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, 0);
        EXPECT_EQ(ERR_INVALID_PARAM, bytesWritten);

        audioRenderer->Stop();
        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegal input, buffer = nullptr.
 * @tc.number: Audio_Renderer_Write_With_Meta_006
 * @tc.desc  : Test Write interface. Returns error code, if the buffer = nullptr.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_006, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
        uint8_t *buffer_null = nullptr;
        int32_t bytesWritten = audioRenderer->Write(buffer_null, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(ERR_INVALID_PARAM, bytesWritten);

        audioRenderer->Stop();
        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegal input, metaBuffer = nullptr.
 * @tc.number: Audio_Renderer_Write_With_Meta_007
 * @tc.desc  : Test Write interface. Returns error code, if the metaBuffer = nullptr.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_007, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
        uint8_t *buffer_null = nullptr;
        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, buffer_null, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(ERR_INVALID_PARAM, bytesWritten);

        audioRenderer->Stop();
        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegal state, RENDERER_STOPPED: Write after Stop
 * @tc.number: Audio_Renderer_Write_With_Meta_008
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is not RENDERER_RUNNING
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_008, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        bool isStopped = audioRenderer->Stop();
        EXPECT_EQ(true, isStopped);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(ERR_ILLEGAL_STATE, bytesWritten);

        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegal state, RENDERER_RELEASED: Write after Release
 * @tc.number: Audio_Renderer_Write_With_Meta_009
 * @tc.desc  : Test Write interface. Returns error code, if the renderer state is not RENDERER_RUNNING
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_009, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        bool isReleased = audioRenderer->Release();
        EXPECT_EQ(true, isReleased);


        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(ERR_ILLEGAL_STATE, bytesWritten);

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API.
 * @tc.number: Audio_Renderer_Write_With_Meta_010
 * @tc.desc  : Test Write interface after pause and resume. Returns number of bytes written, if the write is successful.
 */

HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_010, TestSize.Level1)
{
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        size_t bytesToWrite = 0;
        int32_t bytesWritten = 0;
        int32_t numBuffersToRender = RenderExtUT::WRITE_BUFFERS_COUNT;
        bool pauseTested = false;

        while (numBuffersToRender) {
            bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
            fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);

            std::fill(buffer + bytesToWrite, buffer + bufferLen, 0);

            bytesWritten = 0;
            uint64_t currFilePos = ftell(wavFile);
            if (!pauseTested && (currFilePos > RenderExtUT::PAUSE_BUFFER_POSITION) && audioRenderer->Pause()) {
                pauseTested = true;
                sleep(RenderExtUT::PAUSE_RENDER_TIME_SECONDS);
                isStarted = audioRenderer->Start();
                EXPECT_EQ(true, isStarted);

                int32_t ret = audioRenderer->SetVolume(0.5);
                EXPECT_EQ(SUCCESS, ret);
                float volume = audioRenderer->GetVolume();
                EXPECT_EQ(0.5, volume);
            }

            bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
            EXPECT_GE(bytesWritten, ERROR);
            numBuffersToRender--;
        }

        audioRenderer->Drain();
        audioRenderer->Stop();
        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Write API via illegl render mode, RENDER_MODE_CALLBACK.
 * @tc.number: Audio_Renderer_Write_With_Meta_011
 * @tc.desc  : Test Write interface. Returns error code, if the render mode is RENDER_MODE_CALLBACK.
 *           : In RENDER_MODE_CALLBACK Write API call not supported. By default render mode is RENDER_MODE_NORMAL.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Write_With_Meta_011, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_PCMFILE_PATH.c_str(), "rb");
    FILE *metaFile = fopen(RenderExtUT::AUDIORENDER_TEST_METAFILE_PATH.c_str(), "rb");
    if (wavFile != nullptr) {
        ASSERT_NE(nullptr, wavFile);
        ASSERT_NE(nullptr, metaFile);

        AudioRendererOptions rendererOptions;

        AudioRendererUnitTest::InitializeRendererSpatialOptions(rendererOptions);
        unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
        ASSERT_NE(nullptr, audioRenderer);

        ret = audioRenderer->SetRenderMode(RENDER_MODE_CALLBACK);
        EXPECT_EQ(SUCCESS, ret);

        size_t bufferLen;
        uint8_t *buffer;
        uint8_t *metaBuffer;

        AudioRendererUnitTest::GetBuffersAndLen(audioRenderer, buffer, metaBuffer, bufferLen);

        bool isStarted = audioRenderer->Start();
        EXPECT_EQ(true, isStarted);

        fread(buffer, 1, bufferLen, wavFile);
        fread(metaBuffer, 1, RenderExtUT::AVS3METADATA_SIZE, metaFile);
        int32_t bytesWritten = audioRenderer->Write(buffer, bufferLen, metaBuffer, RenderExtUT::AVS3METADATA_SIZE);
        EXPECT_EQ(ERR_INCORRECT_MODE, bytesWritten);

        audioRenderer->Release();

        AudioRendererUnitTest::ReleaseBufferAndFiles(buffer, metaBuffer, wavFile, metaFile);
    }
}

/**
 * @tc.name  : Test Drain API.
 * @tc.number: Audio_Renderer_Drain_001
 * @tc.desc  : Test Drain interface. Returns true, if the flush is successful.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Drain_001, TestSize.Level1)
{
    int32_t ret = -1;
    FILE *wavFile = fopen(RenderExtUT::AUDIORENDER_TEST_FILE_PATH.c_str(), "rb");
    ASSERT_NE(nullptr, wavFile);

    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    size_t bufferLen;
    ret = audioRenderer->GetBufferSize(bufferLen);
    EXPECT_EQ(SUCCESS, ret);

    uint8_t *buffer = (uint8_t *) malloc(bufferLen);
    ASSERT_NE(nullptr, buffer);

    size_t bytesToWrite = fread(buffer, 1, bufferLen, wavFile);
    int32_t bytesWritten = audioRenderer->Write(buffer, bytesToWrite);
    EXPECT_GE(bytesWritten, RenderExtUT::VALUE_ZERO);

    bool isDrained = audioRenderer->Drain();
    EXPECT_EQ(true, isDrained);

    audioRenderer->Stop();
    audioRenderer->Release();

    free(buffer);
    fclose(wavFile);
}

/**
 * @tc.name  : Test Drain API via illegal state, RENDERER_NEW: Without initializing the renderer.
 * @tc.number: Audio_Renderer_Drain_002
 * @tc.desc  : Test Drain interface. Returns false, if the renderer state is not RENDERER_RUNNING.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Drain_002, TestSize.Level1)
{
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(STREAM_MUSIC);
    ASSERT_NE(nullptr, audioRenderer);

    bool isDrained = audioRenderer->Drain();
    EXPECT_EQ(false, isDrained);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Drain API via illegal state, RENDERER_PREPARED: Without Start.
 * @tc.number: Audio_Renderer_Drain_003
 * @tc.desc  : Test Drain interface. Returns false, if the renderer state is not RENDERER_RUNNING.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Drain_003, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isDrained = audioRenderer->Drain();
    EXPECT_EQ(false, isDrained);

    audioRenderer->Release();
}

/**
 * @tc.name  : Test Drain API via illegal state, RENDERER_STOPPED: call Stop before Drain.
 * @tc.number: Audio_Renderer_Drain_004
 * @tc.desc  : Test Drain interface. Returns false, if the renderer state is not RENDERER_RUNNING.
 */
HWTEST(AudioRendererUnitTest, Audio_Renderer_Drain_004, TestSize.Level1)
{
    AudioRendererOptions rendererOptions;

    AudioRendererUnitTest::InitializeRendererOptions(rendererOptions);
    unique_ptr<AudioRenderer> audioRenderer = AudioRenderer::Create(rendererOptions);
    ASSERT_NE(nullptr, audioRenderer);

    bool isStarted = audioRenderer->Start();
    EXPECT_EQ(true, isStarted);

    bool isStopped = audioRenderer->Stop();
    EXPECT_EQ(true, isStopped);

    bool isDrained = audioRenderer->Drain();
    EXPECT_EQ(false, isDrained);

    audioRenderer->Release();
}
} // namespace AudioStandard
} // namespace OHOS
