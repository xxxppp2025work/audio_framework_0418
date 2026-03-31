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
 * @addtogroup OHAudio
 * @{
 *
 * @brief Provide the definition of debug manager C interface for audio module.
 *
 * @syscap SystemCapability.Multimedia.Audio.Core
 * @since 20
 */

#ifndef NATIVE_AUDIO_DEBUG_MANAGER_H
#define NATIVE_AUDIO_DEBUG_MANAGER_H

#include <stdint.h>

#include "native_audio_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Declare the audio debug manager.
 *
 * @since 20
 */
typedef struct OH_AudioDebugManager OH_AudioDebugManager;

/**
 * @brief Fetch the audio debug manager singleton handle.
 *
 * @param debugManager output parameter to receive the {@link OH_AudioDebugManager} handle.
 * @return
 *         {@link AUDIOCOMMON_RESULT_SUCCESS} if execution succeeds.
 *         {@link AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM} if debugManager is nullptr.
 * @since 20
 */
OH_AudioCommon_Result OH_AudioManager_GetAudioDebugManager(OH_AudioDebugManager **debugManager);

/**
 * @brief Show app audio debug information.
 *
 * @param debugManager handle returned by {@link OH_AudioManager_GetAudioDebugManager}.
 * @param fd destination file descriptor. If fd < 0, the information is logged by hilog.
 * @return
 *         {@link AUDIOCOMMON_RESULT_SUCCESS} if execution succeeds.
 *         {@link AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM} if debugManager is nullptr.
 *         {@link AUDIOCOMMON_RESULT_ERROR_SYSTEM} if output failed.
 * @since 20
 */
OH_AudioCommon_Result OH_AudioDebugManager_Show(OH_AudioDebugManager *debugManager, int32_t fd);

#ifdef __cplusplus
}
#endif

/** @} */
#endif // NATIVE_AUDIO_DEBUG_MANAGER_H
