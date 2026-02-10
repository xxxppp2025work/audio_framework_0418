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

/**
 * @addtogroup OHAudioSuite
 * @{
 *
 * @brief Provide format conversion C interface for audio suite module.
 *
 * This interface provides PCM audio format conversion functionality including
 * sample rate conversion, bit depth conversion, and channel conversion.
 * It uses pull model design to ensure output data integrity.
 *
 * @library libohaudiosuite.so
 * @syscap SystemCapability.Multimedia.Audio.SuiteFormatConvert
 * @kit AudioKit
 * @since 22
 * @version 1.0
 */
/**
 * @file audio_format_converter.h
 *
 * @brief Declare audio format converter related interfaces.
 *
 * This file provides interfaces for creating and managing audio format converters.
 * The converter supports creating from input/output formats and processing
 * audio data with pull model pattern.
 *
 * @since 22
 * @version 1.0
 */

#ifndef AUDIO_FORMAT_CONVERTER_H
#define AUDIO_FORMAT_CONVERTER_H

#include <stdint.h>
#include <stdbool.h>
#include "native_audio_suite_base.h"
#include "audio_suite_pcm_buffer.h"
#include "audio_stream_info.h" 

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Audio format converter handle
 * @since 22
 * @version 1.0
 */
typedef struct OH_AudioFormatConverter* OH_AudioFormatConverter_Handle;

/**
 * @brief Audio format convert mode
 * @since 22
 * @version 1.0
 */
typedef enum {
    /**
     * @brief Offline mode, priority quality
     * @since 22
     */
    AUDIOSUITE_FORMAT_CONVERT_MODE_OFFLINE = 0,
    /**
     * @brief Realtime mode, priority performance
     * @since 22
     */
    AUDIOSUITE_FORMAT_CONVERT_MODE_REALTIME = 1,
} OH_AudioFormatConvertMode;

/**
 * @brief Input data request callback
 *
 * This callback is called when the converter needs input audio data.
 * The application should fill to audioData buffer with actual data.
 * When all data has been consumed, application should set finished to true.
 *
 * @param converter Format converter handle
 * @param userData User data passed by application
 * @param audioData Output buffer pointer where application should fill audio data
 * @param audioDataSize Requested data size in bytes
 * @param finished Whether all data has been consumed, true indicates completion
 * @return Actual data size written in bytes, must be in range [0, audioDataSize].
 * If return value is less than 0, system changes it to 0.
 * If return value is greater than audioDataSize, system changes it to audioDataSize.
 * @since 22
 * @version 1.0
 */
typedef int32_t (*OH_AudioFormatConvertRequestDataCallback)(
    OH_AudioFormatConverter_Handle* converter,
    void* userData,
    void* audioData,
    int32_t audioDataSize,
    bool* finished);

/**
 * @brief Format converter configuration
 * @since 22
 * @version 1.0
 */
typedef struct {
    /**
     * @brief Input audio format
     * @since 22
     */
    OHOS::AudioStandard::AudioSamplingRate samplingRate;
    /**
     * @brief Audio sample format
     * @since 22
     */
    OHOS::AudioStandard::AudioSampleFormat sampleFormat;
    /**
     * @brief Audio channel layout
     * @since 22
     */
    OHOS::AudioStandard::AudioChannelLayout channelLayout;
    /**
     * @brief Audio channel count
     * @since 22
     */
    uint32_t channelCount;
} OH_AudioFormatConver;

typedef struct {
    /**
     * @brief Input audio format
     * @since 22
     */
    OH_AudioFormatConver inputFormat;
    /**
     * @brief Output audio format
     * @since 22
     */
    OH_AudioFormatConver outputFormat;
    /**
     * @brief Work mode
     * @since 22
     */
    uint32_t mode;
} OH_AudioFormatConvertConfig;

/**
 * @brief Create audio format converter
 *
 * Create an audio format converter instance for converting input audio format to output format.
 * After creation, converter is in ready state and needs input data callback
 * before processing can begin.
 *
 * @param config Converter configuration, including input format, output format and work mode
 * @param converter Output converter handle
 * @return {@link #AUDIOSUITE_SUCCESS} if execution succeeds,
 * or {@link #AUDIOSUITE_ERROR_INVALID_PARAM} if config or converter is nullptr,
 * or {@link #AUDIOSUITE_ERROR_UNSUPPORTED_FORMAT} if input or output format is not supported,
 * or {@link #AUDIOSUITE_ERROR_MEMORY_ALLOC_FAILED} if memory allocation failed,
 * or {@link #AUDIOSUITE_ERROR_SYSTEM} if system has other abnormalities.
 * @since 22
 * @version 1.0
 */
int32_t OH_AudioFormatConverter_Create(
    const OH_AudioFormatConvertConfig* config,
    OH_AudioFormatConverter_Handle** converter);

/**
 * @brief Set input data request callback
 *
 * The converter needs to obtain input audio data through this callback.
 * When {@link OH_AudioFormatConverter_Process} is called, the converter will request
 * data through this callback.
 *
 * @param converter Format converter handle created by {@link OH_AudioFormatConverter_Create}
 * @param callback Input data request callback function
 * @param userData User data that will be passed to callback
 * @return {@link #AUDIOSUITE_SUCCESS} if execution succeeds,
 * or {@link #AUDIOSUITE_ERROR_INVALID_PARAM} if converter or callback is nullptr,
 * or {@link #AUDIOSUITE_ERROR_INVALID_STATE} if converter is not in ready state,
 * or {@link #AUDIOSUITE_ERROR_SYSTEM} if system has other abnormalities.
 * @since 22
 * @version 1.0
 */
int32_t OH_AudioFormatConverter_SetRequestDataCallback(
    OH_AudioFormatConverter_Handle* converter,
    OH_AudioFormatConvertRequestDataCallback callback,
    void* userData);

/**
 * @brief Execute audio format conversion (pull model)
 *
 * Application actively requests converted audio data through this interface.
 * The converter will obtain raw audio data through to set input callback,
 * after format conversion processing, fill to result into application provided output buffer.
 * The conversion process supports multiple types including sample rate conversion,
 * bit depth conversion, and channel conversion.
 * Application needs to call this interface in a loop until finished flag is true,
 * which indicates all input data has been processed.
 *
 * @param converter Format converter handle created by {@link OH_AudioFormatConverter_Create}
 * @param audioData Output buffer pointer where converted audio data will be written
 * @param requestFrameSize Requested frame size in samples
 * @param responseFrameSize Actual output frame size in samples
 * @param finished Completion flag, true indicates all data has been processed, false indicates more data pending
 * @return {@link #AUDIOSUITE_SUCCESS} if execution succeeds,
 * or {@link #AUDIOSUITE_ERROR_INVALID_PARAM} if converter or audioData or responseFrameSize or finished is nullptr,
 * or {@link #AUDIOSUITE_ERROR_INVALID_STATE} if converter is not in ready state or callback not set,
 * or {@link #AUDIOSUITE_ERROR_SYSTEM} if system has other abnormalities.
 * @since 22
 * @version 1.0
 */
int32_t OH_AudioFormatConverter_Process(
    OH_AudioFormatConverter_Handle* converter,
    void* audioData,
    int32_t requestFrameSize,
    int32_t* responseFrameSize,
    bool* finished);

/**
 * @brief Reset audio format converter
 *
 * Reset converter state and clear internal buffers.
 * The same converter can be reused for new conversion tasks.
 *
 * @param converter Format converter handle created by {@link OH_AudioFormatConverter_Create}
 * @return {@link #AUDIOSUITE_SUCCESS} if execution succeeds,
 * or {@link #AUDIOSUITE_ERROR_INVALID_PARAM} if converter is nullptr,
 * or {@link #AUDIOSUITE_ERROR_SYSTEM} if system has other abnormalities.
 * @since 22
 * @version 1.0
 */
int32_t OH_AudioFormatConverter_Reset(
    OH_AudioFormatConverter_Handle* converter);

/**
 * @brief Destroy audio format converter
 *
 * Release all resources occupied by converter, including internal buffers
 * and conversion engine. After destroy, the converter handle is no longer valid
 * and should not be used.
 *
 * @param converter Format converter handle created by {@link OH_AudioFormatConverter_Create}
 * @return {@link #AUDIOSUITE_SUCCESS} if execution succeeds,
 * or {@link #AUDIOSUITE_ERROR_INVALID_PARAM} if converter is nullptr,
 * or {@link #AUDIOSUITE_ERROR_SYSTEM} if system has other abnormalities.
 * @since 22
 * @version 1.0
 */
int32_t OH_AudioFormatConverter_Destroy(
    OH_AudioFormatConverter_Handle* converter);

int32_t GetSampleFormatSize(uint32_t sampleFormat);

#ifdef __cplusplus
}
#endif

#endif // AUDIO_FORMAT_CONVERTER_H
