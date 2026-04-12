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

#include "audio_debug_monitor_utils.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <iostream>
#include <limits>
#include <sstream>
#include <thread>

namespace OHOS {
namespace AudioStandard {
namespace MonitorUtils {

// ----- Print helpers -----

bool PrintErr(CmdRetCode code, const std::string &message)
{
    std::cout << "[ERR][" << static_cast<int32_t>(code) << "] " << message << std::endl;
    return false;
}

bool PrintOk(const std::string &message)
{
    std::cout << "[OK] " << message << std::endl;
    return true;
}

constexpr uint64_t DECIMAL_BASE = 10;

// ----- String / number utilities -----

std::string ToLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

bool ParseUInt32(const std::string &value, uint32_t &result)
{
    if (value.empty()) {
        return false;
    }
    uint64_t temp = 0;
    for (size_t i = 0; i < value.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(value[i]))) {
            return false;
        }
        if (temp > (std::numeric_limits<uint64_t>::max() - static_cast<uint64_t>(value[i] - '0')) / DECIMAL_BASE) {
            return false; // overflow
        }
        temp = temp * DECIMAL_BASE + static_cast<uint64_t>(value[i] - '0');
    }
    if (temp > std::numeric_limits<uint32_t>::max()) {
        return false;
    }
    result = static_cast<uint32_t>(temp);
    return true;
}

bool ParseInt32(const std::string &value, int32_t &result)
{
    if (value.empty()) {
        return false;
    }
    size_t start = 0;
    bool negative = false;
    if (value[0] == '-') {
        negative = true;
        start = 1;
        if (value.size() == 1) {
            return false;
        }
    } else if (value[0] == '+') {
        start = 1;
        if (value.size() == 1) {
            return false;
        }
    }
    uint64_t temp = 0;
    for (size_t i = start; i < value.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(value[i]))) {
            return false;
        }
        if (temp > (std::numeric_limits<uint64_t>::max() - static_cast<uint64_t>(value[i] - '0')) / DECIMAL_BASE) {
            return false; // overflow
        }
        temp = temp * DECIMAL_BASE + static_cast<uint64_t>(value[i] - '0');
    }
    if (negative) {
        if (temp > static_cast<uint64_t>(std::numeric_limits<int32_t>::max()) + 1) {
            return false;
        }
        result = -static_cast<int32_t>(temp);
    } else {
        if (temp > static_cast<uint64_t>(std::numeric_limits<int32_t>::max())) {
            return false;
        }
        result = static_cast<int32_t>(temp);
    }
    return true;
}

// ----- Delay parsing -----

bool ParseDelayMs(const std::string &value, uint32_t &delayMs)
{
    if (value.empty()) {
        return false;
    }
    // Accept formats: "500", "500ms", "500Ms", "500MS"
    std::string numPart;
    for (size_t i = 0; i < value.size(); ++i) {
        if (std::isdigit(static_cast<unsigned char>(value[i]))) {
            numPart += value[i];
        } else {
            break;
        }
    }
    if (numPart.empty()) {
        return false;
    }
    uint64_t temp = 0;
    for (size_t i = 0; i < numPart.size(); ++i) {
        if (temp > (std::numeric_limits<uint64_t>::max() -
            static_cast<uint64_t>(numPart[i] - '0')) / DECIMAL_BASE) {
            return false; // overflow
        }
        temp = temp * DECIMAL_BASE + static_cast<uint64_t>(numPart[i] - '0');
    }
    if (temp > std::numeric_limits<uint32_t>::max()) {
        return false;
    }
    delayMs = static_cast<uint32_t>(temp);
    return true;
}

// ----- Option parsing -----

std::unordered_map<std::string, std::string> ParseOptions(
    const std::vector<std::string> &tokens, size_t startIndex)
{
    std::unordered_map<std::string, std::string> options;
    for (size_t i = startIndex; i < tokens.size(); ++i) {
        const std::string &token = tokens[i];
        if (!token.empty() && token[0] == '-') {
            std::string value;
            if (i + 1 < tokens.size() && !tokens[i + 1].empty() && tokens[i + 1][0] != '-') {
                value = tokens[i + 1];
                ++i;
            }
            options[ToLower(token)] = value;
        }
    }
    return options;
}

// ----- Option aliases -----

const std::unordered_map<std::string, std::string> RENDERER_OPTION_ALIASES = {
    {"-u", "-usage"}, {"-stream", "-streamtype"}, {"-st", "-streamtype"},
    {"-ct", "-contenttype"}, {"-r", "-rate"}, {"-f", "-format"},
    {"-chan", "-channels"}, {"-fl", "-flag"}, {"-enc", "-encoding"},
    {"-pt", "-privacytype"}, {"-privacy", "-privacytype"},
};

const std::unordered_map<std::string, std::string> CAPTURER_OPTION_ALIASES = {
    {"-s", "-sourcetype"}, {"-source", "-sourcetype"},
    {"-r", "-rate"}, {"-f", "-format"},
    {"-chan", "-channels"}, {"-fl", "-flag"}, {"-enc", "-encoding"},
};

void ExpandAliases(std::unordered_map<std::string, std::string> &options,
    const std::unordered_map<std::string, std::string> &aliases)
{
    std::vector<std::pair<std::string, std::string>> expansions;
    std::vector<std::string> keysToRemove;

    for (const auto &[key, value] : options) {
        auto it = aliases.find(key);
        if (it != aliases.end()) {
            const std::string &canonicalKey = it->second;
            if (options.find(canonicalKey) == options.end()) {
                expansions.emplace_back(canonicalKey, value);
            }
            keysToRemove.push_back(key);
        }
    }

    for (const auto &key : keysToRemove) {
        options.erase(key);
    }
    for (auto &[key, value] : expansions) {
        options[key] = std::move(value);
    }
}

std::string ResolveOptionKey(const std::string &rawKey, const std::set<std::string> &allowed)
{
    if (allowed.find(rawKey) != allowed.end()) {
        return rawKey;
    }

    std::vector<std::string> matches;
    for (const auto &candidate : allowed) {
        if (candidate.rfind(rawKey, 0) == 0) {
            matches.emplace_back(candidate);
        }
    }

    if (matches.empty()) {
        return "";
    }
    if (matches.size() == 1) {
        return matches[0];
    }
    return "?";
}

bool NormalizeAndCompleteOptions(std::unordered_map<std::string, std::string> &rawOptions,
    const std::set<std::string> &allowed,
    const std::unordered_map<std::string, std::string> &aliases)
{
    if (!aliases.empty()) {
        ExpandAliases(rawOptions, aliases);
    }
    std::unordered_map<std::string, std::string> resolved;
    for (const auto &[rawKey, rawValue] : rawOptions) {
        std::string key = rawKey;
        std::string value = rawValue;
        if (key == "-" && !value.empty()) {
            key = "-" + ToLower(value);
            value = "";
        }

        const std::string resolvedKey = ResolveOptionKey(key, allowed);
        if (resolvedKey.empty()) {
            PrintErr(CmdRetCode::INVALID_ARGS, "unsupported option: " + key);
            return false;
        }
        if (resolvedKey == "?") {
            PrintErr(CmdRetCode::INVALID_ARGS, "ambiguous option: " + key);
            return false;
        }
        resolved[resolvedKey] = value;
    }
    rawOptions = std::move(resolved);
    return true;
}

const std::string &FindOption(const std::unordered_map<std::string, std::string> &options,
    const std::string &key)
{
    static const std::string EMPTY;
    auto it = options.find(key);
    return (it != options.end()) ? it->second : EMPTY;
}

// ----- Multi-command splitting -----

std::vector<std::string> SplitMultiCommands(const std::string &line)
{
    std::vector<std::string> commands;
    std::string current;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == ',' || c == ';') {
            // Trim current
            size_t start = current.find_first_not_of(" \t");
            size_t end = current.find_last_not_of(" \t");
            if (start != std::string::npos && end != std::string::npos) {
                commands.push_back(current.substr(start, end - start + 1));
            }
            current.clear();
        } else {
            current += c;
        }
    }

    // Last segment
    size_t start = current.find_first_not_of(" \t");
    size_t end = current.find_last_not_of(" \t");
    if (start != std::string::npos && end != std::string::npos) {
        commands.push_back(current.substr(start, end - start + 1));
    }

    return commands;
}

// ----- Enum maps -----

const std::map<RendererState, std::string> RENDERER_STATE_MAP = {
    {RENDERER_NEW, "new"},
    {RENDERER_PREPARED, "prepared"},
    {RENDERER_RUNNING, "running"},
    {RENDERER_STOPPED, "stopped"},
    {RENDERER_RELEASED, "released"},
    {RENDERER_PAUSED, "paused"},
};

const std::map<CapturerState, std::string> CAPTURER_STATE_MAP = {
    {CAPTURER_NEW, "new"},
    {CAPTURER_PREPARED, "prepared"},
    {CAPTURER_RUNNING, "running"},
    {CAPTURER_STOPPED, "stopped"},
    {CAPTURER_RELEASED, "released"},
    {CAPTURER_PAUSED, "paused"},
};

const std::map<std::string, AudioSamplingRate> SAMPLING_RATE_MAP = {
    {"8000", SAMPLE_RATE_8000},
    {"11025", SAMPLE_RATE_11025},
    {"12000", SAMPLE_RATE_12000},
    {"16000", SAMPLE_RATE_16000},
    {"22050", SAMPLE_RATE_22050},
    {"24000", SAMPLE_RATE_24000},
    {"32000", SAMPLE_RATE_32000},
    {"44100", SAMPLE_RATE_44100},
    {"48000", SAMPLE_RATE_48000},
    {"64000", SAMPLE_RATE_64000},
    {"88200", SAMPLE_RATE_88200},
    {"96000", SAMPLE_RATE_96000},
    {"176400", SAMPLE_RATE_176400},
    {"192000", SAMPLE_RATE_192000},
    {"384000", SAMPLE_RATE_384000},
};

const std::map<std::string, AudioSampleFormat> SAMPLE_FORMAT_MAP = {
    {"u8", SAMPLE_U8},       {"0", SAMPLE_U8},
    {"s16le", SAMPLE_S16LE}, {"1", SAMPLE_S16LE},
    {"s24le", SAMPLE_S24LE}, {"2", SAMPLE_S24LE},
    {"s32le", SAMPLE_S32LE}, {"3", SAMPLE_S32LE},
    {"f32le", SAMPLE_F32LE}, {"4", SAMPLE_F32LE},
};

const std::map<std::string, AudioChannel> CHANNEL_MAP = {
    {"mono", MONO},   {"1", MONO},
    {"stereo", STEREO}, {"2", STEREO},
    {"3", CHANNEL_3}, {"4", CHANNEL_4},
    {"5", CHANNEL_5}, {"6", CHANNEL_6},
    {"7", CHANNEL_7}, {"8", CHANNEL_8},
};

const std::map<std::string, AudioEncodingType> ENCODING_TYPE_MAP = {
    {"invalid", ENCODING_INVALID}, {"-1", ENCODING_INVALID},
    {"pcm", ENCODING_PCM},         {"0", ENCODING_PCM},
    {"audiovivid", ENCODING_AUDIOVIVID}, {"1", ENCODING_AUDIOVIVID},
    {"eac3", ENCODING_EAC3},       {"2", ENCODING_EAC3},
    {"ac3", ENCODING_AC3},         {"3", ENCODING_AC3},
    {"truehd", ENCODING_TRUE_HD},  {"4", ENCODING_TRUE_HD},
    {"dtshd", ENCODING_DTS_HD},    {"5", ENCODING_DTS_HD},
    {"dtsx", ENCODING_DTS_X},      {"6", ENCODING_DTS_X},
    {"audiovivid_direct", ENCODING_AUDIOVIVID_DIRECT}, {"7", ENCODING_AUDIOVIVID_DIRECT},
    {"audiovivid_3da_direct", ENCODING_AUDIOVIVID_3DA_DIRECT}, {"8", ENCODING_AUDIOVIVID_3DA_DIRECT},
};

const std::map<std::string, ContentType> CONTENT_TYPE_MAP = {
    {"unknown", CONTENT_TYPE_UNKNOWN},       {"0", CONTENT_TYPE_UNKNOWN},
    {"speech", CONTENT_TYPE_SPEECH},         {"1", CONTENT_TYPE_SPEECH},
    {"music", CONTENT_TYPE_MUSIC},           {"2", CONTENT_TYPE_MUSIC},
    {"movie", CONTENT_TYPE_MOVIE},           {"3", CONTENT_TYPE_MOVIE},
    {"sonification", CONTENT_TYPE_SONIFICATION}, {"4", CONTENT_TYPE_SONIFICATION},
    {"ringtone", CONTENT_TYPE_RINGTONE},     {"5", CONTENT_TYPE_RINGTONE},
    {"prompt", CONTENT_TYPE_PROMPT},         {"6", CONTENT_TYPE_PROMPT},
    {"game", CONTENT_TYPE_GAME},             {"7", CONTENT_TYPE_GAME},
    {"dtmf", CONTENT_TYPE_DTMF},             {"8", CONTENT_TYPE_DTMF},
    {"ultrasonic", CONTENT_TYPE_ULTRASONIC}, {"9", CONTENT_TYPE_ULTRASONIC},
};

const std::map<std::string, StreamUsage> STREAM_USAGE_MAP = {
    {"invalid", STREAM_USAGE_INVALID},       {"-1", STREAM_USAGE_INVALID},
    {"unknown", STREAM_USAGE_UNKNOWN},       {"0", STREAM_USAGE_UNKNOWN},
    {"media", STREAM_USAGE_MEDIA},           {"1", STREAM_USAGE_MEDIA},
    {"music", STREAM_USAGE_MUSIC},
    {"voice_communication", STREAM_USAGE_VOICE_COMMUNICATION}, {"2", STREAM_USAGE_VOICE_COMMUNICATION},
    {"voice_assistant", STREAM_USAGE_VOICE_ASSISTANT},         {"3", STREAM_USAGE_VOICE_ASSISTANT},
    {"alarm", STREAM_USAGE_ALARM},           {"4", STREAM_USAGE_ALARM},
    {"voice_message", STREAM_USAGE_VOICE_MESSAGE},             {"5", STREAM_USAGE_VOICE_MESSAGE},
    {"notification_ringtone", STREAM_USAGE_NOTIFICATION_RINGTONE}, {"6", STREAM_USAGE_NOTIFICATION_RINGTONE},
    {"ringtone", STREAM_USAGE_RINGTONE},
    {"notification", STREAM_USAGE_NOTIFICATION}, {"7", STREAM_USAGE_NOTIFICATION},
    {"accessibility", STREAM_USAGE_ACCESSIBILITY}, {"8", STREAM_USAGE_ACCESSIBILITY},
    {"system", STREAM_USAGE_SYSTEM},         {"9", STREAM_USAGE_SYSTEM},
    {"movie", STREAM_USAGE_MOVIE},           {"10", STREAM_USAGE_MOVIE},
    {"game", STREAM_USAGE_GAME},             {"11", STREAM_USAGE_GAME},
    {"audiobook", STREAM_USAGE_AUDIOBOOK},   {"12", STREAM_USAGE_AUDIOBOOK},
    {"navigation", STREAM_USAGE_NAVIGATION}, {"13", STREAM_USAGE_NAVIGATION},
    {"dtmf", STREAM_USAGE_DTMF},             {"14", STREAM_USAGE_DTMF},
    {"enforced_tone", STREAM_USAGE_ENFORCED_TONE}, {"15", STREAM_USAGE_ENFORCED_TONE},
    {"ultrasonic", STREAM_USAGE_ULTRASONIC}, {"16", STREAM_USAGE_ULTRASONIC},
    {"video_communication", STREAM_USAGE_VIDEO_COMMUNICATION}, {"17", STREAM_USAGE_VIDEO_COMMUNICATION},
};

const std::map<std::string, SourceType> SOURCE_TYPE_MAP = {
    {"invalid", SOURCE_TYPE_INVALID},         {"-1", SOURCE_TYPE_INVALID},
    {"mic", SOURCE_TYPE_MIC},                 {"0", SOURCE_TYPE_MIC},
    {"voice_recognition", SOURCE_TYPE_VOICE_RECOGNITION}, {"1", SOURCE_TYPE_VOICE_RECOGNITION},
    {"playback_capture", SOURCE_TYPE_PLAYBACK_CAPTURE},   {"2", SOURCE_TYPE_PLAYBACK_CAPTURE},
    {"wakeup", SOURCE_TYPE_WAKEUP},           {"3", SOURCE_TYPE_WAKEUP},
    {"voice_call", SOURCE_TYPE_VOICE_CALL},   {"4", SOURCE_TYPE_VOICE_CALL},
    {"voice_communication", SOURCE_TYPE_VOICE_COMMUNICATION}, {"7", SOURCE_TYPE_VOICE_COMMUNICATION},
    {"ultrasonic", SOURCE_TYPE_ULTRASONIC},   {"8", SOURCE_TYPE_ULTRASONIC},
    {"virtual_capture", SOURCE_TYPE_VIRTUAL_CAPTURE},       {"9", SOURCE_TYPE_VIRTUAL_CAPTURE},
    {"voice_message", SOURCE_TYPE_VOICE_MESSAGE},           {"10", SOURCE_TYPE_VOICE_MESSAGE},
    {"remote_cast", SOURCE_TYPE_REMOTE_CAST},               {"11", SOURCE_TYPE_REMOTE_CAST},
    {"voice_transcription", SOURCE_TYPE_VOICE_TRANSCRIPTION}, {"12", SOURCE_TYPE_VOICE_TRANSCRIPTION},
    {"camcorder", SOURCE_TYPE_CAMCORDER},     {"13", SOURCE_TYPE_CAMCORDER},
    {"unprocessed", SOURCE_TYPE_UNPROCESSED}, {"14", SOURCE_TYPE_UNPROCESSED},
    {"ec", SOURCE_TYPE_EC},                   {"15", SOURCE_TYPE_EC},
    {"mic_ref", SOURCE_TYPE_MIC_REF},         {"16", SOURCE_TYPE_MIC_REF},
    {"live", SOURCE_TYPE_LIVE},               {"17", SOURCE_TYPE_LIVE},
    {"offload_capture", SOURCE_TYPE_OFFLOAD_CAPTURE}, {"18", SOURCE_TYPE_OFFLOAD_CAPTURE},
    {"unprocessed_voice_assistant", SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT},
    {"19", SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT},
};

const std::map<std::string, AudioStreamType> AUDIO_STREAM_TYPE_MAP = {
    {"default", STREAM_DEFAULT},               {"0", STREAM_DEFAULT},
    {"voice_call", STREAM_VOICE_CALL},         {"1", STREAM_VOICE_CALL},
    {"music", STREAM_MUSIC},                   {"2", STREAM_MUSIC},
    {"ring", STREAM_RING},                     {"3", STREAM_RING},
    {"media", STREAM_MEDIA},                   {"4", STREAM_MEDIA},
    {"voice_assistant", STREAM_VOICE_ASSISTANT}, {"5", STREAM_VOICE_ASSISTANT},
    {"system", STREAM_SYSTEM},                 {"6", STREAM_SYSTEM},
    {"alarm", STREAM_ALARM},                   {"7", STREAM_ALARM},
    {"notification", STREAM_NOTIFICATION},     {"8", STREAM_NOTIFICATION},
    {"bluetooth_sco", STREAM_BLUETOOTH_SCO},   {"9", STREAM_BLUETOOTH_SCO},
    {"enforced_audible", STREAM_ENFORCED_AUDIBLE}, {"10", STREAM_ENFORCED_AUDIBLE},
    {"dtmf", STREAM_DTMF},                     {"11", STREAM_DTMF},
    {"tts", STREAM_TTS},                       {"12", STREAM_TTS},
    {"accessibility", STREAM_ACCESSIBILITY},          {"13", STREAM_ACCESSIBILITY},
    {"recording", STREAM_RECORDING},           {"14", STREAM_RECORDING},
    {"movie", STREAM_MOVIE},                   {"15", STREAM_MOVIE},
    {"game", STREAM_GAME},                     {"16", STREAM_GAME},
    {"speech", STREAM_SPEECH},                 {"17", STREAM_SPEECH},
    {"system_enforced", STREAM_SYSTEM_ENFORCED}, {"18", STREAM_SYSTEM_ENFORCED},
    {"ultrasonic", STREAM_ULTRASONIC},         {"19", STREAM_ULTRASONIC},
};

const std::map<std::string, AudioPrivacyType> PRIVACY_TYPE_MAP = {
    {"public", PRIVACY_TYPE_PUBLIC},   {"0", PRIVACY_TYPE_PUBLIC},
    {"private", PRIVACY_TYPE_PRIVATE}, {"1", PRIVACY_TYPE_PRIVATE},
    {"shared", PRIVACY_TYPE_SHARED},   {"2", PRIVACY_TYPE_SHARED},
};

const std::map<std::string, int32_t> STREAM_FLAG_MAP = {
    {"normal", AUDIO_FLAG_NORMAL}, {"0", AUDIO_FLAG_NORMAL},
    {"fast", AUDIO_FLAG_FAST},     {"1", AUDIO_FLAG_FAST},
    {"mmap", AUDIO_FLAG_MMAP},     {"3", AUDIO_FLAG_MMAP},
    {"direct", AUDIO_FLAG_DIRECT}, {"4", AUDIO_FLAG_DIRECT},
};

// ----- ID parsing -----

bool ParseTargetIds(const std::unordered_map<std::string, std::string> &options,
    std::vector<uint32_t> &ids, const std::string &streamType,
    const std::map<uint32_t, uint32_t> &existingIds, const std::string &label)
{
    const auto it = options.find("-id");
    if (it == options.end() || it->second.empty()) {
        return PrintErr(CmdRetCode::INVALID_ARGS, streamType + " requires -id <sessionId|all>");
    }

    const std::string id = ToLower(it->second);
    if (id == "all") {
        ids.clear();
        for (const auto &[sessionId, _] : existingIds) {
            (void)_;
            ids.push_back(sessionId);
        }
        std::sort(ids.begin(), ids.end());
        if (ids.empty()) {
            return PrintErr(CmdRetCode::NOT_FOUND, "no " + label + " exists");
        }
        return true;
    }

    uint32_t sessionId = 0;
    if (!ParseUInt32(id, sessionId)) {
        return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -id: " + it->second);
    }
    ids = {sessionId};
    return true;
}

// ----- State to string -----

std::string RendererStateToString(RendererState state)
{
    auto it = RENDERER_STATE_MAP.find(state);
    return (it != RENDERER_STATE_MAP.end()) ? it->second : "invalid";
}

std::string CapturerStateToString(CapturerState state)
{
    auto it = CAPTURER_STATE_MAP.find(state);
    return (it != CAPTURER_STATE_MAP.end()) ? it->second : "invalid";
}

} // namespace MonitorUtils
} // namespace AudioStandard
} // namespace OHOS
