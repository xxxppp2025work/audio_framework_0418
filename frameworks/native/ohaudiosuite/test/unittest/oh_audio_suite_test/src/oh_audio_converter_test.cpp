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

#include "../include/oh_audio_converter_test.h"
#include "OHAudioSuiteFormatConverter.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

static int32_t g_requestDataCallCount = 0;

static int32_t RequestDataCallback(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[1024] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
    }
    g_requestDataCallCount++;
    return 1024;
}

static int32_t RequestDataCallbackNoData(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    (void)outInputData;
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_NO_AVAILABLE_DATA;
    }
    return 0;
}

static int32_t RequestDataCallbackHaveData(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[1024] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
    }
    return 1024;
}

static int32_t g_callbackCallCount = 0;
static int32_t g_callbackDataSize = 1024;

static int32_t RequestDataCallbackCustomSize(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[2048] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
    }
    g_callbackCallCount++;
    return g_callbackDataSize;
}

void OHAudioConverterTest::SetUpTestCase(void) { }

void OHAudioConverterTest::TearDownTestCase(void) { }

void OHAudioConverterTest::SetUp(void)
{
    g_requestDataCallCount = 0;
    g_callbackCallCount = 0;
    g_callbackDataSize = 1024;
}

void OHAudioConverterTest::TearDown(void) { }

/**
 * @tc.name  : Test OH_AudioConverter_Create.
 * @tc.number: OH_AudioConverter_Create_001
 * @tc.desc  : Test nullptr parameters.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Create_001, TestSize.Level0)
{
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(nullptr, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    ret = OH_AudioConverter_Create(&inputFormat, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    ret = OH_AudioConverter_Create(nullptr, &outputFormat, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter* converter = nullptr;
    ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioConverter_Create.
 * @tc.number: OH_AudioConverter_Create_002
 * @tc.desc  : Test success.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Create_002, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_NE(converter, nullptr);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Create.
 * @tc.number: OH_AudioConverter_Create_003
 * @tc.desc  : Test create with different sample rates.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Create_003, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_8000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.channelCount = 1;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_U8;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_16000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_NE(converter, nullptr);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Destroy.
 * @tc.number: OH_AudioConverter_Destroy_001
 * @tc.desc  : Test nullptr.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Destroy_001, TestSize.Level0)
{
    OH_AudioConverter_Destroy(nullptr);
}

/**
 * @tc.name  : Test OH_AudioConverter_Destroy.
 * @tc.number: OH_AudioConverter_Destroy_002
 * @tc.desc  : Test success.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Destroy_002, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_SetInputCallback.
 * @tc.number: OH_AudioConverter_SetInputCallback_001
 * @tc.desc  : Test nullptr converter.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_SetInputCallback_001, TestSize.Level0)
{
    OH_AudioConverter_Result ret = OH_AudioConverter_SetInputCallback(nullptr, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioConverter_SetInputCallback.
 * @tc.number: OH_AudioConverter_SetInputCallback_002
 * @tc.desc  : Test nullptr callback.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_SetInputCallback_002, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_CALLBACK_INVALID);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_SetInputCallback.
 * @tc.number: OH_AudioConverter_SetInputCallback_003
 * @tc.desc  : Test success.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_SetInputCallback_003, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_SetInputCallback.
 * @tc.number: OH_AudioConverter_SetInputCallback_004
 * @tc.desc  : Test set callback multiple times.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_SetInputCallback_004, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_001
 * @tc.desc  : Test nullptr converter.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_001, TestSize.Level0)
{
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    OH_AudioConverter_Result ret = OH_AudioConverter_Process(nullptr, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_002
 * @tc.desc  : Test nullptr outputData.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_002, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, nullptr, 10240, &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_003
 * @tc.desc  : Test nullptr outputSize.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_003, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_004
 * @tc.desc  : Test callback not set.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_004, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_CALLBACK_NOT_SET);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_005
 * @tc.desc  : Test success with callback returning finished.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_005, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormatFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(g_requestDataCallCount, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_006
 * @tc.desc  : Test callback returning no available data.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_006, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackNoData, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_EQ(outputSize, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_007
 * @tc.desc  : Test callback returning have data.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_007, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackHaveData, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_008
 * @tc.desc  : Test process after input finished.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_008, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_009
 * @tc.desc  : Test mono to stereo conversion.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_009, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.channelCount = 1;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_010
 * @tc.desc  : Test sample rate conversion.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_010, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_8000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.channelCount = 1;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.channelCount = 1;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_011
 * @tc.desc  : Test cache accumulation - data not aligned.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_011, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackCustomSize, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    g_callbackDataSize = 1022;
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_EQ(outputSize, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_012
 * @tc.desc  : Test cache satisfied after accumulation.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_012, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackCustomSize, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    g_callbackDataSize = 1022;
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_EQ(outputSize, 0);

    g_callbackDataSize = 2;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_013
 * @tc.desc  : Test output buffer too small.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_013, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[100] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_014
 * @tc.desc  : Test multiple Process calls.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_014, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_015
 * @tc.desc  : Test empty input data.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_015, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackNoData, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_EQ(outputSize, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_022
 * @tc.desc  : Test conversion to 11025Hz sample rate.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_022, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_11025;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.channelCount = 1;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_inputFile = fopen("sj.pcm", "rb");
    ASSERT_NE(g_inputFile, nullptr);
    
    ret = OH_AudioConverter_SetInputCallback(converter, ReadFileCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    FILE* outputFile = fopen("sj_converted_11025.pcm", "wb");
    ASSERT_NE(outputFile, nullptr);
    
    uint8_t outputBuffer[20000] = {0};
    int32_t totalBytesWritten = 0;
    
    while (true) {
        int32_t outputSize = 0;
        ret = OH_AudioConverter_Process(converter, outputBuffer, sizeof(outputBuffer), &outputSize);
        
        if (ret != AUDIOCONVERTER_SUCCESS) {
            break;
        }
        
        if (outputSize == 0) {
            break;
        }
        
        size_t bytesWritten = fwrite(outputBuffer, 1, outputSize, outputFile);
        totalBytesWritten += bytesWritten;
    }
    
    fclose(g_inputFile);
    fclose(outputFile);
    
    EXPECT_GT(g_callbackCallCount, 0);
    EXPECT_GT(g_totalBytesRead, 0);
    EXPECT_GT(totalBytesWritten, 0);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_023
 * @tc.desc  : Test conversion from 11025Hz sample rate.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_023, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_11025;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.channelCount = 1;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.channelCount = 2;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_inputFile = fopen("sj.pcm", "rb");
    ASSERT_NE(g_inputFile, nullptr);
    
    ret = OH_AudioConverter_SetInputCallback(converter, ReadFileCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    FILE* outputFile = fopen("sj_converted_from_11025.pcm", "wb");
    ASSERT_NE(outputFile, nullptr);
    
    uint8_t outputBuffer[20000] = {0};
    int32_t totalBytesWritten = 0;
    
    while (true) {
        int32_t outputSize = 0;
        ret = OH_AudioConverter_Process(converter, outputBuffer, sizeof(outputBuffer), &outputSize);
        
        if (ret != AUDIOCONVERTER_SUCCESS) {
            break;
        }
        
        if (outputSize == 0) {
            break;
        }
        
        size_t bytesWritten = fwrite(outputBuffer, 1, outputSize, outputFile);
        totalBytesWritten += bytesWritten;
    }
    
    fclose(g_inputFile);
    fclose(outputFile);
    
    EXPECT_GT(g_callbackCallCount, 0);
    EXPECT_GT(g_totalBytesRead, 0);
    EXPECT_GT(totalBytesWritten, 0);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_024

 * @tc.desc  : Test conversion from 22050Hz sample rate.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_024, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_22050;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.channelCount = 1;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S24LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_inputFile = fopen("sj.pcm", "rb");
    ASSERT_NE(g_inputFile, nullptr);
    
    ret = OH_AudioConverter_SetInputCallback(converter, ReadFileCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    FILE* outputFile = fopen("sj_converted_from_22050.pcm", "wb");
    ASSERT_NE(outputFile, nullptr);
    
    uint8_t outputBuffer[20000] = {0};
    int32_t totalBytesWritten = 0;
    
    while (true) {
        int32_t outputSize = 0;
        ret = OH_AudioConverter_Process(converter, outputBuffer, sizeof(outputBuffer), &outputSize);
        
        if (ret != AUDIOCONVERTER_SUCCESS) {
            break;
        }
        
        if (outputSize == 0) {
            break;
        }
        
        size_t bytesWritten = fwrite(outputBuffer, 1, outputSize, outputFile);
        totalBytesWritten += bytesWritten;
    }
    
    fclose(g_inputFile);
    fclose(outputFile);
    
    EXPECT_GT(g_callbackCallCount, 0);
    EXPECT_GT(g_totalBytesRead, 0);
    EXPECT_GT(totalBytesWritten, 0);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_025
 * @tc.desc  : Test conversion to 22050Hz sample rate.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_025, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.channelCount = 2;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_22050;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.channelCount = 1;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_inputFile = fopen("sj.pcm", "rb");
    ASSERT_NE(g_inputFile, nullptr);
    
    ret = OH_AudioConverter_SetInputCallback(converter, ReadFileCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    FILE* outputFile = fopen("sj_converted_to_22050.pcm", "wb");
    ASSERT_NE(outputFile, nullptr);
    
    uint8_t outputBuffer[20000] = {0};
    int32_t totalBytesWritten = 0;
    
    while (true) {
        int32_t outputSize = 0;
        ret = OH_AudioConverter_Process(converter, outputBuffer, sizeof(outputBuffer), &outputSize);
        
        if (ret != AUDIOCONVERTER_SUCCESS) {
            break;
        }
        
        if (outputSize == 0) {
            break;
        }
        
        size_t bytesWritten = fwrite(outputBuffer, 1, outputSize, outputFile);
        totalBytesWritten += bytesWritten;
    }
    
    fclose(g_inputFile);
    fclose(outputFile);
    
    EXPECT_GT(g_callbackCallCount, 0);
    EXPECT_GT(g_totalBytesRead, 0);
    EXPECT_GT(totalBytesWritten, 0);
    
    OH_AudioConverter_Destroy(converter);
}




/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_024
 * @tc.desc  : Test callback returning DATA_FINISHED status.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_024, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    static int32_t callCount = 0;
    
    auto callback = [](void* userData, const void** outInputData,
        OH_AudioConverter_InputStatus* outStatus) -> int32_t {
        (void)userData;
        static uint8_t testData[1024] = {0};
        
        if (outInputData != nullptr) {
            *outInputData = testData;
        }
        if (outStatus != nullptr) {
            if (callCount == 0) {
                *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
            } else {
                *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
            }
        }
        
        callCount++;
        return 1024;
    };
    
    ret = OH_AudioConverter_SetInputCallback(converter, callback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);
    
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_025
 * @tc.desc  : Test padding logic when input finished.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_025, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    static int32_t callCount = 0;
    
    auto callback = [](void* userData, const void** outInputData,
        OH_AudioConverter_InputStatus* outStatus) -> int32_t {
        (void)userData;
        static uint8_t testData[1022] = {0};
        
        if (outInputData != nullptr) {
            *outInputData = testData;
        }
        if (outStatus != nullptr) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        }
        
        callCount++;
        return 1022;
    };
    
    ret = OH_AudioConverter_SetInputCallback(converter, callback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_026
 * @tc.desc  : Test invalid input format.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_026, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = static_cast<OH_Audio_SampleRate>(0);
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_027
 * @tc.desc  : Test invalid output format.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_027, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = static_cast<OH_Audio_SampleRate>(0);
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_028
 * @tc.desc  : Test 11025Hz special handling.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_028, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_11025;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[1024] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_029
 * @tc.desc  : Test output buffer exactly enough.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_029, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[1024] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_030
 * @tc.desc  : Test multiple Process calls until completion.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_030, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    static int32_t callCount = 0;
    
    auto callback = [](void* userData, const void** outInputData,
        OH_AudioConverter_InputStatus* outStatus) -> int32_t {
        (void)userData;
        static uint8_t testData[1024] = {0};
        
        if (outInputData != nullptr) {
            *outInputData = testData;
        }
        if (outStatus != nullptr) {
            if (callCount < 3) {
                *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
            } else {
                *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
            }
        }
        
        callCount++;
        return 1024;
    };
    
    ret = OH_AudioConverter_SetInputCallback(converter, callback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[10240] = {0};
    int32_t totalOutputSize = 0;
    int32_t processCount = 0;
    
    while (processCount < 10) {
        int32_t outputSize = 0;
        ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
        EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
        
        totalOutputSize += outputSize;
        processCount++;
        
        if (outputSize == 0) {
            break;
        }
    }
    
    EXPECT_GT(totalOutputSize, 0);
    EXPECT_LE(processCount, 10);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_031
 * @tc.desc  : Test stereo to mono conversion.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_031, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTERER_SUCCESS);
    
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_032
 * @tc.desc  : Test 16000Hz sample rate conversion.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_032, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_16000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[10240] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_001
 * @tc.number: CH_001
 * @tc.desc  : Mono to mono conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_001, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_002
 * @tc.number: CH_002
 * @tc.desc  : Stereo to stereo conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_002, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_003
 * @tc.number: CH_003
 * @tc.desc  : Mono to stereo conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_003, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_004
 * @tc.number: CH_004
 * @tc.desc  : Stereo to mono conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_004, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_005
 * @tc.number: CH_005
 * @tc.desc  : 2.1 channel to 2.1 channel conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_005, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_2POINT1;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_2POINT1;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_006
 * @tc.number: CH_006
 * @tc.desc  : 5.1 channel to 5.1 channel conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_006, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_5POINT1;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_5POINT1;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_007
 * @tc.number: CH_007
 * @tc.desc  : 7.1 channel to 7.1 channel conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_007, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_7POINT1;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_7POINT1;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_008
 * @tc.number: CH_008
 * @tc.desc  : Octagonal to octagonal conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_008, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_OCTAGONAL;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_OCTAGONAL;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_009
 * @tc.number: CH_009
 * @tc.desc  : Stereo downmix to stereo conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_009, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO_DOWNMIX;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Orthogonal Test - CH_010
 * @tc.number: CH_010
 * @tc.desc  : Hexagonal to hexagonal conversion (P1)
 */
HWTEST_F(OHAudioConverterTest, CH_010, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_HEXAGONAL;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OHAudioChannelLayout::CH_LAYOUT_HEXAGONAL;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_A) == AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[8192] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

} 
} 
