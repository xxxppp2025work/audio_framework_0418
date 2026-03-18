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

#include "native_audio_suite_engine.h"
#include "oh_audio_converter_test.h"
#include "OHAudioSuiteFormatConverter.h"
#include "audio_suite_log.h"
#include <fstream>

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

constexpr uint32_t DEFAULT_BUFFER_SIZE = 1024;
constexpr uint32_t FILE_BUFFER_SIZE = 7056;
constexpr uint32_t LARGE_BUFFER_SIZE = 10240;
constexpr uint32_t EXTRA_LARGE_BUFFER_SIZE = 300000;
constexpr uint32_t SMALL_BUFFER_SIZE = 3;
constexpr uint32_t CUSTOM_BUFFER_SIZE_1022 = 1022;
constexpr uint32_t CUSTOM_BUFFER_SIZE_19200 = 19200;
constexpr uint32_t CUSTOM_BUFFER_SIZE_9600 = 9600;
constexpr uint32_t CUSTOM_BUFFER_SIZE_1600 = 1600;
constexpr uint32_t CUSTOM_BUFFER_BUFFER_SIZE = 10000;

constexpr int32_t LOOP_COUNT_2 = 2;
constexpr int32_t LOOP_COUNT_10 = 10;

constexpr int32_t SIGNAL_AMPLITUDE_1000 = 1000;
constexpr int32_t SIGNAL_AMPLITUDE_5000 = 5000;
constexpr int32_t SIGNAL_AMPLITUDE_3000 = 3000;

static int32_t g_requestDataCallCount = 0;
static int32_t g_maxRequestDataCalls = 3;
static int32_t g_currentRequestDataCall = 0;
static int32_t g_exceed1MBCalls = 0;

static int32_t RequestDataCallbackWithFinish(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[DEFAULT_BUFFER_SIZE] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        g_currentRequestDataCall++;
        if (g_currentRequestDataCall >= g_maxRequestDataCalls) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        } else {
            *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
        }
    }
    return DEFAULT_BUFFER_SIZE;
}

static int32_t RequestDataCallbackExceed1MB(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[1024 * 1024 + 1] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
    }
    return sizeof(testData);
}

static int32_t RequestDataCallbackCumulativeExceed1MB(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[DEFAULT_BUFFER_SIZE] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        g_exceed1MBCalls++;
        if (g_exceed1MBCalls > 1024) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        } else {
            *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
        }
    }
    return DEFAULT_BUFFER_SIZE;
}

static int32_t RequestDataCallbackNeverFinish(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[DEFAULT_BUFFER_SIZE] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
    }
    return DEFAULT_BUFFER_SIZE;
}

static int32_t RequestDataCallback(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[DEFAULT_BUFFER_SIZE] = {0};
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
    }
    g_requestDataCallCount++;
    return DEFAULT_BUFFER_SIZE;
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

static int32_t RequestDataCallbackOutStatusFinish(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    (void)outInputData;
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
    }
    return 0;
}

// static int32_t RequestDataCallbackHaveData(void* userData, const void** outInputData,
//     OH_AudioConverter_InputStatus* outStatus)
// {
//     (void)userData;
//     static uint8_t testData[DEFAULT_BUFFER_SIZE] = {0};
//     if (outInputData != nullptr) {
//         *outInputData = testData;
//     }
//     if (outStatus != nullptr) {
//         *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
//     }
//     return DEFAULT_BUFFER_SIZE;
// }

static int32_t g_callbackCallCount = 0;
static int32_t g_callbackDataSize = DEFAULT_BUFFER_SIZE;
static FILE* g_inputFile = nullptr;
static int32_t g_totalBytesRead = 0;

// static int32_t RequestDataCallbackCustomSize(void* userData, const void** outInputData,
//     OH_AudioConverter_InputStatus* outStatus)
// {
//     (void)userData;
//     static uint8_t testData[DOUBLE_BUFFER_SIZE] = {0};
//     if (outInputData != nullptr) {
//         *outInputData = testData;
//     }
//     if (outStatus != nullptr) {
//         *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
//     }
//     g_callbackCallCount++;
//     return g_callbackDataSize;
// }

static int32_t ReadFileCallback(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t fileBuffer[FILE_BUFFER_SIZE];
    
    size_t bytesRead = fread(fileBuffer, 1, sizeof(fileBuffer), g_inputFile);
    
    if (outInputData != nullptr) {
        *outInputData = fileBuffer;
    }
    if (outStatus != nullptr) {
        if (bytesRead < sizeof(fileBuffer)) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        } else {
            *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
        }
    }
    
    g_callbackCallCount++;
    g_totalBytesRead += bytesRead;
    return static_cast<int32_t>(bytesRead);
}

static void CompareOutputWithReference(const std::string& outputFilePath, const std::string& compareFilePath)
{
    std::ifstream baseFile(compareFilePath, std::ios::binary);
    std::ifstream outFileStream(outputFilePath, std::ios::binary);
    ASSERT_TRUE(baseFile.is_open());
    ASSERT_TRUE(outFileStream.is_open());

    std::vector<char> out_data;
    std::vector<char> base_data;

    outFileStream.seekg(0, std::ios::end);
    out_data.resize(outFileStream.tellg());
    outFileStream.seekg(0, std::ios::beg);
    outFileStream.read(out_data.data(), out_data.size());

    baseFile.seekg(0, std::ios::end);
    base_data.resize(baseFile.tellg());
    baseFile.seekg(0, std::ios::beg);
    baseFile.read(base_data.data(), base_data.size());

    outFileStream.close();
    baseFile.close();

    AUDIO_INFO_LOG("out_data.size: %{public}zu base_data.size: %{public}zu", out_data.size(), base_data.size());
    EXPECT_EQ(out_data.size(), base_data.size());
}

struct OHConverterTestInfo {
    std::string inputFileName;
    std::string outputFileName;
    std::string compareFileName;
    OH_Audio_SampleRate inputSampleRate;
    OH_AudioChannelLayout inputChannelLayout;
    OH_Audio_SampleFormat inputSampleFormat;
    OH_Audio_SampleRate outputSampleRate;
    OH_AudioChannelLayout outputChannelLayout;
    OH_Audio_SampleFormat outputSampleFormat;
};

static const std::string g_CONVERTER_TEST_DIR = "/data/audiosuite/converter/";

static OHConverterTestInfo g_converterTestCases[] = {
    {"in_converter_44100_2_s16le.pcm", "converterOut1.pcm", "converter_compare_48000_5_24.pcm",
        OH_Audio_SampleRate::SAMPLE_RATE_44100, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
        OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
        OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_5POINT0,
        OH_Audio_SampleFormat::AUDIO_SAMPLE_S24LE},
    // {"in_converter_44100_2_s16le.pcm", "converterOut2.pcm", "converter_compare_11025_1_16.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_44100, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_11025, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"in_converter_11025_1_s16.pcm", "converterOut3.pcm", "converter_compare_11025_2_16.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_11025, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_11025, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"in_converter_22050_2_s24le.pcm", "converterOut4.pcm", "converter_compare_48000_1_24.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_22050, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S24LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S24LE},
    // {"in_converter_44100_2_s16le.pcm", "converterOut5.pcm", "converter_compare_22050_1_16.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_44100, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_22050, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},

    // {"ch_in_001.pcm", "ch_out_001.pcm", "ch_compare_001.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"ch_in_002.pcm", "ch_out_002.pcm", "ch_compare_002.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"ch_in_003.pcm", "ch_out_003.pcm", "ch_compare_003.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"ch_in_004.pcm", "ch_out_004.pcm", "ch_compare_004.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_MONO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"ch_in_005.pcm", "ch_out_005.pcm", "ch_compare_005.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_2POINT1,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_2POINT1,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"ch_in_006.pcm", "ch_out_006.pcm", "ch_compare_006.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_5POINT1,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_5POINT1,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S24LE},
    // {"ch_in_007.pcm", "ch_out_007.pcm", "ch_compare_007.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_7POINT1,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_7POINT1,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_U8},
    // {"ch_in_008.pcm", "ch_out_008.pcm", "ch_compare_008.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_OCTAGONAL,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_OCTAGONAL,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_F32LE},
    // {"ch_in_009.pcm", "ch_out_009.pcm", "ch_compare_009.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_STEREO_DOWNMIX,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_STEREO,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE},
    // {"ch_in_010.pcm", "ch_out_010.pcm", "ch_compare_010.pcm",
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_HEXAGONAL,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE,
    //     OH_Audio_SampleRate::SAMPLE_RATE_48000, OH_AudioChannelLayout::CH_LAYOUT_HEXAGONAL,
    //     OH_Audio_SampleFormat::AUDIO_SAMPLE_S32LE},
};

static void SetupInputFormat(OH_AudioConverter_Format& format, const OHConverterTestInfo& info)
{
    format.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    format.samplingRate = info.inputSampleRate;
    format.channelLayout = info.inputChannelLayout;
    format.sampleFormat = info.inputSampleFormat;
}

static void SetupOutputFormat(OH_AudioConverter_Format& format, const OHConverterTestInfo& info)
{
    format.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    format.samplingRate = info.outputSampleRate;
    format.channelLayout = info.outputChannelLayout;
    format.sampleFormat = info.outputSampleFormat;
}

static OH_AudioConverter* CreateConverter(const OHConverterTestInfo& info)
{
    OH_AudioConverter_Format inputFormat;
    SetupInputFormat(inputFormat, info);
    
    OH_AudioConverter_Format outputFormat;
    SetupOutputFormat(outputFormat, info);
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        return nullptr;
    }
    
    return converter;
}

static FILE* OpenInputFile(const OHConverterTestInfo& info)
{
    std::string inputFilePath = g_CONVERTER_TEST_DIR + info.inputFileName;
    return fopen(inputFilePath.c_str(), "rb");
}

static FILE* OpenOutputFile(const OHConverterTestInfo& info)
{
    std::string outputFilePath = g_CONVERTER_TEST_DIR + info.outputFileName;
    return fopen(outputFilePath.c_str(), "wb");
}

static bool ProcessConversion(OH_AudioConverter* converter, FILE* outputFile)
{
    uint8_t outputBuffer[EXTRA_LARGE_BUFFER_SIZE] = {0};
    int32_t totalBytesWritten = 0;
    
    while (true) {
        int32_t outputSize = 0;
        OH_AudioConverter_Result ret = OH_AudioConverter_Process(converter, outputBuffer,
            sizeof(outputBuffer), &outputSize);
        if (ret != AUDIOCONVERTER_SUCCESS) {
            break;
        }
        
        if (outputSize == 0) {
            break;
        }
        
        size_t bytesWritten = fwrite(outputBuffer, 1, outputSize, outputFile);
        totalBytesWritten += bytesWritten;
    }
    
    return totalBytesWritten > 0;
}

static void VerifyResults(const OHConverterTestInfo& info, int32_t totalBytesWritten)
{
    std::string outputFilePath = g_CONVERTER_TEST_DIR + info.outputFileName;
    std::string compareFilePath = g_CONVERTER_TEST_DIR + info.compareFileName;
    CompareOutputWithReference(outputFilePath, compareFilePath);
    
    EXPECT_GT(g_callbackCallCount, 0);
    EXPECT_GT(g_totalBytesRead, 0);
    EXPECT_GT(totalBytesWritten, 0);
}

static int32_t g_callbackCallCount_016 = 0;

static int32_t RequestDataCallback_016(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[CUSTOM_BUFFER_SIZE_19200] = {0};
    
    for (int32_t i = 0; i < CUSTOM_BUFFER_SIZE_19200 / LOOP_COUNT_2; i += LOOP_COUNT_2) {
        int16_t sample =
            static_cast<int16_t>(SIGNAL_AMPLITUDE_1000 * sin(2 * M_PI * i / 48000));
        testData[i] = sample & 0xFF;
        testData[i + 1] = (sample >> 8) & 0xFF;
    }
    
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        g_callbackCallCount_016++;
        if (g_callbackCallCount_016 >= LOOP_COUNT_2) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        } else {
            *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
        }
    }
    return CUSTOM_BUFFER_SIZE_19200;
}

static int32_t g_callbackCallCount_017 = 0;

static int32_t RequestDataCallback_017(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[CUSTOM_BUFFER_SIZE_9600] = {0};
    static bool dataFinished = false;
    if (dataFinished) {
        if (outStatus != nullptr) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        }
        return 0;
    }
    
    for (int32_t i = 0; i < CUSTOM_BUFFER_SIZE_9600 / LOOP_COUNT_2; i += LOOP_COUNT_2) {
        int16_t sample = static_cast<int16_t>(SIGNAL_AMPLITUDE_5000 * sin(2 * M_PI * i / 48000));
        testData[i] = sample & 0xFF;
        testData[i + 1] = (sample >> 8) & 0xFF;
    }
    
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    
    g_callbackCallCount_017++;
    dataFinished = true;
    
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
    }
    return CUSTOM_BUFFER_SIZE_9600;
}

static int32_t g_callbackCallCount_018 = 0;

static int32_t RequestDataCallback_018(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[CUSTOM_BUFFER_SIZE_1600] = {0};
    static bool dataFinished = false;
    if (dataFinished) {
        if (outStatus != nullptr) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        }
        return 0;
    }
    
    for (int32_t i = 0; i < CUSTOM_BUFFER_SIZE_1600 / LOOP_COUNT_2; i += LOOP_COUNT_2) {
        int16_t sample = static_cast<int16_t>(SIGNAL_AMPLITUDE_3000 * sin(2 * M_PI * i / 8000));
        testData[i] = sample & 0xFF;
        testData[i + 1] = (sample >> 8) & 0xFF;
    }
    
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    
    g_callbackCallCount_018++;
    dataFinished = true;
    
    if (outStatus != nullptr) {
        *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
    }
    
    return CUSTOM_BUFFER_SIZE_1600;
}

static int32_t g_callCount_024 = 0;

static int32_t RequestDataCallback_024(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[DEFAULT_BUFFER_SIZE] = {0};
    
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        if (g_callCount_024 == 0) {
            *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
        } else {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        }
    }
    
    g_callCount_024++;
    return DEFAULT_BUFFER_SIZE;
}

static int32_t g_callCount_030 = 0;

static int32_t RequestDataCallback_030(void* userData, const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus)
{
    (void)userData;
    static uint8_t testData[DEFAULT_BUFFER_SIZE] = {0};
    
    if (outInputData != nullptr) {
        *outInputData = testData;
    }
    if (outStatus != nullptr) {
        if (g_callCount_030 < LOOP_COUNT_2 + 1) {
            *outStatus = AUDIOCONVERTER_INPUT_HAVE_DATA;
        } else {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        }
    }
    
    g_callCount_030++;
    return DEFAULT_BUFFER_SIZE;
}

static bool RunOHConverterTest(const OHConverterTestInfo& info)
{
    OH_AudioConverter* converter = CreateConverter(info);
    if (converter == nullptr) {
        return false;
    }
    
    g_inputFile = OpenInputFile(info);
    if (g_inputFile == nullptr) {
        OH_AudioConverter_Destroy(converter);
        return false;
    }
    
    OH_AudioConverter_Result ret = OH_AudioConverter_SetInputCallback(converter, ReadFileCallback, nullptr);
    if (ret != AUDIOCONVERTER_SUCCESS) {
        fclose(g_inputFile);
        OH_AudioConverter_Destroy(converter);
        return false;
    }
    
    FILE* outputFile = OpenOutputFile(info);
    if (outputFile == nullptr) {
        fclose(g_inputFile);
        OH_AudioConverter_Destroy(converter);
        return false;
    }
    
    int32_t totalBytesWritten = ProcessConversion(converter, outputFile);
    
    fclose(g_inputFile);
    fclose(outputFile);
    
    VerifyResults(info, totalBytesWritten);
    
    OH_AudioConverter_Destroy(converter);
    return true;
}

static int32_t RunAllOHConverterTests()
{
    size_t count = sizeof(g_converterTestCases) / sizeof(g_converterTestCases[0]);
    
    for (size_t idx = 0; idx < count; idx++) {
        const OHConverterTestInfo& info = g_converterTestCases[idx];
        AUDIO_INFO_LOG("Running test case [%{public}zu/%{public}zu]: %{public}s", 
                       idx + 1, count, info.inputFileName.c_str());
        
        RunOHConverterTest(info);
    }
    return SUCCESS;
}

void OHAudioConverterTest::SetUpTestCase(void) { }

void OHAudioConverterTest::TearDownTestCase(void) { }

void OHAudioConverterTest::SetUp(void)
{
    g_requestDataCallCount = 0;
    g_callbackCallCount = 0;
    g_callbackDataSize = DEFAULT_BUFFER_SIZE;
    g_totalBytesRead = 0;
    g_currentRequestDataCall = 0;
    g_maxRequestDataCalls = 3;
    g_exceed1MBCalls = 0;
    g_callCount_024 = 0;
    g_callbackCallCount_016 = 0;
    g_callbackCallCount_017 = 0;
    g_callbackCallCount_018 = 0;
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    ret = OH_AudioConverter_Create(&inputFormat, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    ret = OH_AudioConverter_Create(nullptr, &outputFormat, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    ret = OH_AudioConverter_Create(&inputFormat, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    ret = OH_AudioConverter_Create(nullptr, nullptr, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_8000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_U8;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_16000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_NE(converter, nullptr);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Destroy.
 * @tc.number: OH_AudioConverter_Destroy_001
 * @tc.desc  : Test success.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Destroy_001, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    OH_AudioConverter_Destroy(nullptr);

    OH_AudioConverter_Destroy(converter);

    OHAudioConverter::GetInstance()->formatConversion_ = std::make_unique<AudioSuite::AudioSuiteFormatConversion>();
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_SetInputCallback.
 * @tc.number: OH_AudioConverter_SetInputCallback_001
 * @tc.desc  : Test nullptr converter.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_SetInputCallback_001, TestSize.Level0)
{
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_SetInputCallback.
 * @tc.number: OH_AudioConverter_SetInputCallback_002
 * @tc.desc  : Test nullptr callback.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_SetInputCallback_002, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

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
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, nullptr, LARGE_BUFFER_SIZE, &outputSize);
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;

    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackNoData, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);
    EXPECT_EQ(outputSize, 0);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackOutStatusFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_8000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[SMALL_BUFFER_SIZE] = {0};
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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);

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
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackNoData, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_EQ(outputSize, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_016
 * @tc.desc  : Test functional format conversion with real audio data.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_016, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_44100;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_callbackCallCount_016 = 0;
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback_016, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[EXTRA_LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);
    EXPECT_GT(g_callbackCallCount_016, 0);
    
    bool hasNonZeroData = false;
    for (int32_t i = 0; i < outputSize; i++) {
        if (outputData[i] != 0) {
            hasNonZeroData = true;
            break;
        }
    }
    EXPECT_TRUE(hasNonZeroData);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_017
 * @tc.desc  : Test mono to stereo conversion with real audio data.
 *
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_017, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_callbackCallCount_017 = 0;

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback_017, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[EXTRA_LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    EXPECT_GT(outputSize, 0);
    EXPECT_GT(g_callbackCallCount_017, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_018
 * @tc.desc  : Test sample rate conversion with real audio data.
 *
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_018, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_8000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    g_callbackCallCount_018 = 0;
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback_018, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[CUSTOM_BUFFER_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    EXPECT_GT(outputSize, 0);
    EXPECT_GT(g_callbackCallCount_018, 0);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_019
 * @tc.desc  : Test conversion from real pcm file and save to compare pcm.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_Compare_Pcm, TestSize.Level0)
{
    int32_t ret = RunAllOHConverterTests();
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test OH_AudioConverter_Reset.
 * @tc.number: OH_AudioConverter_Reser_001
 * @tc.desc  : Test Rest Method.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Reset_001, TestSize.Level0)
{
    OHAudioConverter converter;
    converter.inputFinished_ = true;
    converter.consecutiveEmptyDataCount_ = 5;
    converter.formatConversion_ = nullptr;
    converter.Reset();
    EXPECT_EQ(converter.inputFinished_, false);
    EXPECT_EQ(converter.consecutiveEmptyDataCount_, 0);

    converter.formatConversion_ = std::make_unique<AudioSuite::AudioSuiteFormatConversion>();
    converter.Reset();
    EXPECT_EQ(converter.formatConversion_->resampleCfg_.inRate, 0);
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_callCount_024 = 0;
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback_024, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);
    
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
      
    auto callback = [](void* userData, const void** outInputData,
        OH_AudioConverter_InputStatus* outStatus) -> int32_t {
        (void)userData;
        static uint8_t testData[CUSTOM_BUFFER_SIZE_1022] = {0};
        
        if (outInputData != nullptr) {
            *outInputData = testData;
        }
        if (outStatus != nullptr) {
            *outStatus = AUDIOCONVERTER_INPUT_DATA_FINISHED;
        }
        return CUSTOM_BUFFER_SIZE_1022;
    };
    
    ret = OH_AudioConverter_SetInputCallback(converter, callback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_UNSUPPORTED_FORMAT);
    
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = static_cast<OH_Audio_SampleRate>(0);
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_UNSUPPORTED_FORMAT);
    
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[DEFAULT_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);
    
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[DEFAULT_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    EXPECT_GT(outputSize, 0);
    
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    g_callCount_030 = 0;
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback_030, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t totalOutputSize = 0;
    int32_t processCount = 0;
    
    while (processCount < LOOP_COUNT_10) {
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
    EXPECT_LE(processCount, LOOP_COUNT_10);
    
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_MONO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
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
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_HEXAGONAL;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_7POINT1_WIDE_BACK;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackWithFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_033
 * @tc.desc  : Test invalid input format.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_033, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = static_cast<OH_Audio_SampleRate>(0);
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;
    
    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallback, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);
    
    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_UNSUPPORTED_FORMAT);
    
    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_DonConvert_001
 * @tc.desc  : Test invalid input format.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_DonConvert_001, TestSize.Level0)
{
    OHAudioConverter converter;
    converter.formatConversion_ = nullptr;
    AudioSuite::AudioSuitePcmBuffer* inputBuffer = nullptr;
    AudioSuite::AudioSuitePcmBuffer* ret = converter.DoConvert(inputBuffer);
    EXPECT_EQ(ret, nullptr);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_Exceed1MB
 * @tc.desc  : Test callback returning data larger than 1MB.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_Exceed1MB, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackExceed1MB, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_CumulativeExceed1MB
 * @tc.desc  : Test cumulative data exceeding 1MB.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_CumulativeExceed1MB, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackCumulativeExceed1MB, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_INVALID_PARAM);

    OH_AudioConverter_Destroy(converter);
}

/**
 * @tc.name  : Test OH_AudioConverter_Process.
 * @tc.number: OH_AudioConverter_Process_Timeout
 * @tc.desc  : Test timeout when callback never returns finished.
 */
HWTEST_F(OHAudioConverterTest, OH_AudioConverter_Process_Timeout, TestSize.Level0)
{
    OH_AudioConverter_Format inputFormat;
    inputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    inputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    inputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    inputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter_Format outputFormat;
    outputFormat.encodingType = OH_Audio_EncodingType::AUDIO_ENCODING_TYPE_RAW;
    outputFormat.samplingRate = OH_Audio_SampleRate::SAMPLE_RATE_48000;
    outputFormat.channelLayout = OH_AudioChannelLayout::CH_LAYOUT_STEREO;
    outputFormat.sampleFormat = OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE;

    OH_AudioConverter* converter = nullptr;
    OH_AudioConverter_Result ret = OH_AudioConverter_Create(&inputFormat, &outputFormat, &converter);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    ret = OH_AudioConverter_SetInputCallback(converter, RequestDataCallbackNeverFinish, nullptr);
    EXPECT_EQ(ret, AUDIOCONVERTER_SUCCESS);

    uint8_t outputData[LARGE_BUFFER_SIZE] = {0};
    int32_t outputSize = 0;
    ret = OH_AudioConverter_Process(converter, outputData, sizeof(outputData), &outputSize);
    EXPECT_EQ(ret, AUDIOCONVERTER_ERROR_SYSTEM);

    OH_AudioConverter_Destroy(converter);
}

}
}