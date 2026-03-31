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

#ifndef LOG_TAG
#define LOG_TAG "OHAudioDebugManager"
#endif

#include "OHAudioDebugManager.h"

#include "audio_debug_manager.h"
#include "audio_common_log.h"

using OHOS::AudioStandard::OHAudioDebugManager;

namespace {
OHAudioDebugManager *ConvertDebugManager(OH_AudioDebugManager *debugManager)
{
    return reinterpret_cast<OHAudioDebugManager *>(debugManager);
}
}

OH_AudioCommon_Result OH_AudioManager_GetAudioDebugManager(OH_AudioDebugManager **debugManager)
{
    if (debugManager == nullptr) {
        AUDIO_ERR_LOG("invalid OH_AudioDebugManager");
        return AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM;
    }

    *debugManager = reinterpret_cast<OH_AudioDebugManager *>(OHAudioDebugManager::GetInstance());
    return AUDIOCOMMON_RESULT_SUCCESS;
}

OH_AudioCommon_Result OH_AudioDebugManager_Show(OH_AudioDebugManager *debugManager, int32_t fd)
{
    auto *manager = ConvertDebugManager(debugManager);
    if (manager == nullptr) {
        AUDIO_ERR_LOG("invalid OH_AudioDebugManager");
        return AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM;
    }

    return manager->Show(fd) ? AUDIOCOMMON_RESULT_SUCCESS : AUDIOCOMMON_RESULT_ERROR_SYSTEM;
}

namespace OHOS {
namespace AudioStandard {
OHAudioDebugManager *OHAudioDebugManager::GetInstance()
{
    static OHAudioDebugManager manager;
    return &manager;
}

bool OHAudioDebugManager::Show(int32_t fd) const
{
    return AudioDebugManager::GetInstance().ShowAppAudioDebugInfo(fd);
}
} // namespace AudioStandard
} // namespace OHOS
