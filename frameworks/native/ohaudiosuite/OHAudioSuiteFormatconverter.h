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

/**
 * @addtogroup OHAudioSuite
 * @{
 *
 * @brief Provide format format conversion C interface for audio suite module.
 *
 * This interface provides PCM audio format conversion functionality including
 * sample rate conversion, bit depth conversion, and channel conversion.
 * It uses pull model design to ensure output data integrity.
 *
 * @library libohaudiosuite.so
 * @syscap SystemCapability.Multimedia.Audio.SuiteEngine
 * @kit AudioKit
 * @since 26.0.0
 * @version 1.0
 */
/**
 * @file native_audio_converter.h
 *
 * @brief Declare audio format converter related interfaces.
 *
 * This file provides interfaces for creating and managing audio format converters.
 * The converter supports creating from input/output formats and processing
 * audio data with pull model pattern.
 *
 * @since 26.0.0
 * @version 1.0
 */

#ifndef NATIVE_AUDIO_CONVERTER_H
#define NATIVE_AUDIO_CONVERTER_H

#include <stdint.h>
#include <stdbool.h>
#include "multimedia/native_audio_channel_layout.h"
#include "native_audio_suite_base.h"

#ifdef __cplusplus
namespace OHOS {
namespace AudioStandard {
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Define audio converter format info structure, used to describe basic audio format.
 *
 * @since 26.0.0
 */
typedef struct OH_AudioConverter_Format {
    /**
     * @brief Audio encoding format type.
     *
     * @since 26.0.0
     */
    OH_Audio_EncodingType encodingType;
    /**
     * @brief Audio sampling rate.
     *
     * @since 26.0.0
     */
    OH_Audio_SampleRate samplingRate;
    /**
     * @brief Audio channel layout.
     *
     * @since 26.0.0
     */
    OH_AudioChannelLayout channelLayout;
    /**
     * @brief Audio channel count.
     *
     * @since 26.0.0
     */
    uint32_t channelCount;
    /**
     * @brief Audio sample format.
     *
     * @since 26.0.0
     */
    OH_Audio_SampleFormat sampleFormat;
} OH_AudioConverter_Format;

/**
 * @brief Declare audio converter.
 * The handle of audio converter is used for audio converter related functions.
 *
 * @since 26.0.0
 */
typedef struct OH_AudioConverterStruct OH_AudioConverter;

/**
 * @brief Define result of function execution.
 *
 * @since 26.0.0
 */
typedef enum {
    /**
     * @brief The call was successful.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_SUCCESS = 0,
    /**
     * @brief This means that function was executed with an invalid input parameter.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_INVALID_PARAM = 1,
    /**
     * @brief Unsupported audio format, such as unsupported encoding type, sample format etc.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_UNSUPPORTED_FORMAT = 2,
    /**
     * @brief An system error has occurred.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_SYSTEM = 3,
    /**
     * @brief Memory allocation failed.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_MEMORY_ALLOC_FAILED = 4,
    /**
     * @brief Buffer capacity is insufficient.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL = 5,
    /**
     * @brief Audio converter instance is not initialized.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_NOT_INITIALIZED = 6,
    /**
     * @brief Callback is invalid.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_CALLBACK_INVALID = 7,
    /**
     * @brief Callback is not set.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_ERROR_CALLBACK_NOT_SET = 8,
} OH_AudioConverter_Result;

/**
 * @brief Define status of input audio data provided by callback (OH_AudioConverter_RequestDataCallback).
 * The converter uses this status to determine how to handle subsequent conversion logic (e.g., continue pulling data, 
 * pause, or flush cached data).
 * Note for callers: Even if callback returns AUDIOCONVERTER_INPUT_DATA_FINISHED, OH_AudioConverter_Process()
 * must be called repeatedly 
 * until it returns AUDIOCONVERTER_SUCCESS with outputSize=0 (indicating all cached data has been flushed)
 *
 * @since 26.0.0
 */
typedef enum {
    /**
     * @brief Valid input data is available and provided.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_INPUT_HAVE_DATA = 1,
    /**
     * @brief No input data is available temporarily.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_INPUT_NO_AVAILABLE_DATA = 2,
    /**
     * @brief The input data stream is complete.
     *
     * @since 26.0.0
     */
    AUDIOCONVERTER_INPUT_DATA_FINISHED = 3,
} OH_AudioConverter_InputStatus;

/**
 * @brief Callback function of request data.
 *
 * The converter invokes this callback to actively request input audio data during OH_AudioConverter_Process().
 * The caller must populate output parameters (outInputData, outStatus) and return valid size of input data. 
 * The memory pointed to by outInputData must remain valid until OH_AudioConverter_Process() returns.
 * @param userData User-defined data passed to callback.
 * @param outInputData Pointer to a pointer that callback sets to point to input audio data buffer.
 * @param outStatus Set by callback to inform converter of data availability.
 * @return Size of valid input data pointed to by outInputData.
 * @since 26.0.0
 */
typedef int32_t (*OH_AudioConverter_RequestDataCallback)(
    void* userData,
    const void** outInputData,
    OH_AudioConverter_InputStatus* outStatus
);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Request to create audio converter.
 *
 * @param inputFormat Pointer to input audio format configuration.
 * @param outputFormat Pointer to output audio format configuration.
 * @param converter Pointer to a variable to receive audio converter.
 * @return {@link #AUDIOCONVERTER_SUCCESS} if execution succeeds,
 * or {@link #AUDIOCONVERTER_ERROR_INVALID_PARAM} If input parameters are invalid.
 * or {@link #AUDIOCONVERTER_ERROR_UNSUPPORTED_FORMAT} if specified input/output format combination is unsupported.
 * or {@link #AUDIOCONVERTER_ERROR_MEMORY_ALLOC_FAILED} if memory allocation failed.
 * or {@link #AUDIOCONVERTER_ERROR_SYSTEM} if system has other abnormalities.
 * @since 26.0.0
 */
OH_AudioConverter_Result OH_AudioConverter_Create(
    const OH_AudioConverter_Format* inputFormat,
    const OH_AudioConverter_Format* outputFormat,
    OH_AudioConverter** converter);

/**
 * @brief Request to release converter.
 *
 * @param converter Reference created by OH_AudioConverter_Create.
 * @return {@link #AUDIOCONVERTER_SUCCESS} if execution succeeds,
 * or {@link #AUDIOCONVERTER_ERROR_INVALID_PARAM} if converter is nullptr,
 * or {@link #AUDIOCONVERTER_ERROR_SYSTEM} if system has other abnormalities.
 * @since 26.0.0
 */
void OH_AudioConverter_Destroy(OH_AudioConverter* converter);

/**
 * @brief Set converter request data callback.
 *
 * This function binds input data callback function for audio converter. 
 * The callback is used by OH_AudioConverter_Process to pull input audio data dynamically.
 *
 * @param converter Reference created by OH_AudioConverter_Create.
 * @param callback Callback to functions that will write audio data.
 * @param userData Pointer to an application data structure that will be passed to callback functions.
 * @return {@link #AUDIOCONVERTER_SUCCESS} if execution succeeds
 * or {@link #AUDIOCONVERTER_ERROR_INVALID_PARAM} if parameter is invalid, e.g. (converter is nullptr, e.t.c.
 * or {@link #AUDIOCONVERTER_ERROR_NOT_INITIALIZED} if converter instance is not initialized.
 * or {@link #AUDIOCONVERTER_ERROR_CALLBACK_INVALID} if callback is invalid, e.g. invalid callback return, e.t.c.
 * or {@link #AUDIOCONVERTER_ERROR_SYSTEM} if system has other abnormalities.
 * @since 26.0.0
 */
OH_AudioConverter_Result OH_AudioConverter_SetInputCallback(
    OH_AudioConverter* converter,
    OH_AudioConverter_RequestDataCallback callback,
    void* userData
);

/**
 * @brief Executing audio format conversion.
 *
 * This function executes audio conversion to convert to target format, and writes result to user-provided output buffer. 
 * This function must be called after OH_AudioConverter_SetInputCallback . 
 * The output buffer must be allocated and managed by caller.
 *
 * @param converter Reference created by OH_AudioConverter_Create.
 * @param outputData Pointer to output buffer allocated by caller.
 * @param outputCapacity Size of output buffer user specified.
 * @param outputSize Size of output buffer system really write.
 * @return {@link #AUDIOCONVERTER_SUCCESS} if execution succeeds
 * or {@link #AUDIOCONVERTER_ERROR_INVALID_PARAM} if parameter is invalid, e.g. converter is nullptr, e.t.c.
 * or {@link #AUDIOCONVERTER_ERROR_NOT_INITIALIZED} if converter instance is not initialized.
 * or {@link #AUDIOCONVERTER_ERROR_CALLBACK_INVALID} if callback is invalid, e.g. callback returned an invalid value, e.t.c.
 * or {@link #AUDIOCONVERTER_ERROR_CALLBACK_NOT_SET} no input callback is bound to converter.
 * or {@link #AUDIOCONVERTER_ERROR_BUFFER_TOO_SMALL} output buffer capacity is insufficient.
 * or {@link #AUDIOCONVERTER_ERROR_SYSTEM} if system has other abnormalities.
 * @since 26.0.0
 */
OH_AudioConverter_Result OH_AudioConverter_Process(
    OH_AudioConverter* converter,
    void* outputData,
    int32_t outputCapacity,
    int32_t* outputSize
);

#ifdef __cplusplus
}
#endif

#endif