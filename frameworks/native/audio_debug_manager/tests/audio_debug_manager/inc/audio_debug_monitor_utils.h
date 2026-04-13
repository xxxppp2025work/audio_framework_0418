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

#ifndef AUDIO_DEBUG_MONITOR_UTILS_H
#define AUDIO_DEBUG_MONITOR_UTILS_H

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "audio_info.h"

namespace OHOS {
namespace AudioStandard {
namespace MonitorUtils {

// ----- Return codes -----

enum class CmdRetCode : int32_t {
    OK = 0,
    INVALID_ARGS = 1,
    NOT_FOUND = 2,
    INVALID_STATE = 3,
    CALL_FAILED = 4,
    UNSUPPORTED = 5,
};

bool PrintErr(CmdRetCode code, const std::string &message);
bool PrintOk(const std::string &message);

// ----- String / number utilities -----

std::string ToLower(std::string s);
bool ParseUInt32(const std::string &value, uint32_t &result);
bool ParseInt32(const std::string &value, int32_t &result);

// ----- Delay parsing -----

bool ParseDelayMs(const std::string &value, uint32_t &delayMs);

// ----- Option parsing -----

std::unordered_map<std::string, std::string> ParseOptions(
    const std::vector<std::string> &tokens, size_t startIndex);

// Option alias maps (context-specific)
extern const std::unordered_map<std::string, std::string> RENDERER_OPTION_ALIASES;
extern const std::unordered_map<std::string, std::string> CAPTURER_OPTION_ALIASES;

void ExpandAliases(std::unordered_map<std::string, std::string> &options,
    const std::unordered_map<std::string, std::string> &aliases);

std::string ResolveOptionKey(const std::string &rawKey, const std::set<std::string> &allowed);

bool NormalizeAndCompleteOptions(std::unordered_map<std::string, std::string> &rawOptions,
    const std::set<std::string> &allowed,
    const std::unordered_map<std::string, std::string> &aliases = {});

const std::string &FindOption(const std::unordered_map<std::string, std::string> &options,
    const std::string &key);

// ----- Multi-command splitting -----

std::vector<std::string> SplitMultiCommands(const std::string &line);

// ----- Enum maps -----

extern const std::map<RendererState, std::string> RENDERER_STATE_MAP;
extern const std::map<CapturerState, std::string> CAPTURER_STATE_MAP;
extern const std::map<std::string, AudioSamplingRate> SAMPLING_RATE_MAP;
extern const std::map<std::string, AudioSampleFormat> SAMPLE_FORMAT_MAP;
extern const std::map<std::string, AudioChannel> CHANNEL_MAP;
extern const std::map<std::string, AudioEncodingType> ENCODING_TYPE_MAP;
extern const std::map<std::string, ContentType> CONTENT_TYPE_MAP;
extern const std::map<std::string, StreamUsage> STREAM_USAGE_MAP;
extern const std::map<std::string, SourceType> SOURCE_TYPE_MAP;
extern const std::map<std::string, AudioStreamType> AUDIO_STREAM_TYPE_MAP;
extern const std::map<std::string, AudioPrivacyType> PRIVACY_TYPE_MAP;
extern const std::map<std::string, int32_t> STREAM_FLAG_MAP;

// ----- Enum parsing -----

template<typename T>
bool ParseEnum(const std::map<std::string, T> &enumMap, const std::string &value, T &result)
{
    auto it = enumMap.find(ToLower(value));
    if (it == enumMap.end()) {
        return false;
    }
    result = it->second;
    return true;
}

// ----- ID parsing -----

bool ParseTargetIds(const std::unordered_map<std::string, std::string> &options,
    std::vector<uint32_t> &ids, const std::string &streamType,
    const std::map<uint32_t, uint32_t> &existingIds, const std::string &label);

// ----- State to string -----

std::string RendererStateToString(RendererState state);
std::string CapturerStateToString(CapturerState state);

} // namespace MonitorUtils
} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_DEBUG_MONITOR_UTILS_H
