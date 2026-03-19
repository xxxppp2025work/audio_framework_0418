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
#define LOG_TAG "AudioParamsUtils"
#endif

#include "audio_params_utils.h"

#include <cerrno>
#include <climits>
#include <cstdlib>

#include "audio_log.h"
#include "audio_common_log.h"
#include "parameter.h"
#include "parameters.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int32_t MAX_PARAM_LENGTH = 30;

const char *FAST_CONTROL_PARAM = "persist.multimedia.audioflag.fastcontrolled";
const char *FWK_EC_ENABLE_PARAM = "const.multimedia.audio.fwk_ec.enable";
const char *ENGINE_FLAG_PARAM = "const.multimedia.audio.proaudioEnable";
const char *HAS_EARPIECE_PARAM = "const.multimedia.audio.has_earpiece";

bool GetInt32ParameterValue(const char *key, int32_t &value)
{
    CHECK_AND_RETURN_RET_LOG(key != nullptr, false, "key is null");
    char paraValue[MAX_PARAM_LENGTH] = {0};
    auto res = GetParameter(key, "-1", paraValue, sizeof(paraValue));
    CHECK_AND_RETURN_RET_LOG(res > 0, false, "GetParameter fail, key:%{public}s res:%{public}d", key, res);
    char *end = nullptr;
    errno = 0;
    long parsedValue = std::strtol(paraValue, &end, 10);
    CHECK_AND_RETURN_RET_LOG(end != paraValue && end[0] == '\0' && errno != ERANGE &&
        parsedValue >= INT32_MIN && parsedValue <= INT32_MAX, false,
        "invalid value for key:%{public}s value:%{public}s", key, paraValue);
    value = static_cast<int32_t>(parsedValue);
    return true;
}
}

bool GetFastControlParam()
{
    int32_t fastControlFlag = 1;
    GetInt32ParameterValue(FAST_CONTROL_PARAM, fastControlFlag);
    return fastControlFlag != 0;
}

bool GetEcEnableParam()
{
    return OHOS::system::GetBoolParameter(FWK_EC_ENABLE_PARAM, false);
}

int32_t GetEngineFlag()
{
#ifdef SUPPORT_OLD_ENGINE
    static int32_t engineFlag = -1;
    if (engineFlag == -1) {
        bool res = GetInt32ParameterValue(ENGINE_FLAG_PARAM, engineFlag);
        AUDIO_INFO_LOG("get %{public}s = %{public}d", ENGINE_FLAG_PARAM, engineFlag);
        CHECK_AND_RETURN_RET_LOG(res, engineFlag, "get %{public}s fail", ENGINE_FLAG_PARAM);
    }
    return engineFlag;
#else
    return 1;
#endif
}


bool GetHasEarpieceParam()
{
    return OHOS::system::GetBoolParameter(HAS_EARPIECE_PARAM, false);
}
} // namespace AudioStandard
} // namespace OHOS
