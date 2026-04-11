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
#define LOG_TAG "AudioDebugMonitor"
#endif

#include "audio_debug_monitor.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <unordered_map>
#include <vector>
#include <unistd.h>

#include "audio_debug_manager.h"
#include "audio_errors.h"

using namespace std;
using namespace OHOS;
using namespace OHOS::AudioStandard;

namespace {
enum class CmdRetCode : int32_t {
    OK = 0,
    INVALID_ARGS = 1,
    NOT_FOUND = 2,
    INVALID_STATE = 3,
    CALL_FAILED = 4,
    UNSUPPORTED = 5,
};

struct RendererEntry {
    std::unique_ptr<AudioRenderer> renderer;
    AudioRendererOptions options;
};

struct CapturerEntry {
    std::unique_ptr<AudioCapturer> capturer;
    AudioCapturerOptions options;
};

unordered_map<uint32_t, RendererEntry> gRenderers;
unordered_map<uint32_t, CapturerEntry> gCapturers;

bool PrintErr(CmdRetCode code, const string &message)
{
    cout << "[ERR][" << static_cast<int32_t>(code) << "] " << message << endl;
    return false;
}

bool PrintOk(const string &message)
{
    cout << "[OK] " << message << endl;
    return true;
}

string ToLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

bool ParseUInt32(const std::string &value, uint32_t &result)
{
    try {
        const uint64_t temp = std::stoull(value);
        if (temp > std::numeric_limits<uint32_t>::max()) {
            return false;
        }
        result = static_cast<uint32_t>(temp);
        return true;
    } catch (...) {
        return false;
    }
}

unordered_map<string, string> ParseOptions(const vector<string> &tokens, size_t startIndex)
{
    unordered_map<string, string> options;
    for (size_t i = startIndex; i < tokens.size(); ++i) {
        const string &token = tokens[i];
        if (!token.empty() && token[0] == '-') {
            string value;
            if (i + 1 < tokens.size() && !tokens[i + 1].empty() && tokens[i + 1][0] != '-') {
                value = tokens[i + 1];
                ++i;
            }
            options[ToLower(token)] = value;
        }
    }
    return options;
}

string ResolveOptionKey(const string &rawKey, const set<string> &allowed)
{
    if (allowed.find(rawKey) != allowed.end()) {
        return rawKey;
    }

    vector<string> matches;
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

bool NormalizeAndCompleteOptions(const unordered_map<string, string> &rawOptions, const set<string> &allowed,
    unordered_map<string, string> &normalized)
{
    normalized.clear();
    for (auto [key, value] : rawOptions) {
        if (key == "-" && !value.empty()) {
            key = "-" + ToLower(value);
            value = "";
        }

        const string resolvedKey = ResolveOptionKey(key, allowed);
        if (resolvedKey.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "unsupported option: " + key);
        }
        if (resolvedKey == "?") {
            return PrintErr(CmdRetCode::INVALID_ARGS, "ambiguous option: " + key);
        }
        normalized[resolvedKey] = value;
    }
    return true;
}

const string &FindOptionWithFallback(const unordered_map<string, string> &options, const string &key,
    const string &fallbackKey)
{
    static const string EMPTY;
    auto it = options.find(key);
    if (it != options.end()) {
        return it->second;
    }
    it = options.find(fallbackKey);
    if (it != options.end()) {
        return it->second;
    }
    return EMPTY;
}

string RendererStateToString(RendererState state)
{
    switch (state) {
        case RENDERER_NEW:
            return "new";
        case RENDERER_PREPARED:
            return "prepared";
        case RENDERER_RUNNING:
            return "running";
        case RENDERER_STOPPED:
            return "stopped";
        case RENDERER_RELEASED:
            return "released";
        case RENDERER_PAUSED:
            return "paused";
        default:
            return "invalid";
    }
}

string CapturerStateToString(CapturerState state)
{
    switch (state) {
        case CAPTURER_NEW:
            return "new";
        case CAPTURER_PREPARED:
            return "prepared";
        case CAPTURER_RUNNING:
            return "running";
        case CAPTURER_STOPPED:
            return "stopped";
        case CAPTURER_RELEASED:
            return "released";
        case CAPTURER_PAUSED:
            return "paused";
        default:
            return "invalid";
    }
}

void PrintRendererHelp()
{
    cout << "renderer commands:" << endl;
    cout << "  renderer -opt create [-rate 48000] [-format s16le] [-channels stereo] [-usage media] [-flag normal]"
        << endl;
    cout << "  renderer -opt start -id <sessionId|all>" << endl;
    cout << "  renderer -opt stop -id <sessionId|all>" << endl;
    cout << "  renderer -opt release -id <sessionId|all>" << endl;
    cout << "  renderer -opt list" << endl;
    cout << "  defaults: rate=48000, format=s16le, channels=stereo, usage=media, flag=normal" << endl;
    cout << "  valid -rate: 8000|11025|12000|16000|22050|24000|32000|44100|48000|64000|96000" << endl;
    cout << "  valid -format: u8|s16le|s24le|s32le|f32le" << endl;
    cout << "  valid -channels: mono|stereo" << endl;
    cout << "  valid -usage: media|music|game|voice_communication|voice_assistant" << endl;
    cout << "  valid -flag: normal|fast" << endl;
}

void PrintCapturerHelp()
{
    cout << "capturer commands:" << endl;
    cout << "  capturer -opt create [-rate 48000] [-format s16le] [-channels stereo] [-source mic] [-flag normal]"
        << endl;
    cout << "  capturer -opt start -id <sessionId|all>" << endl;
    cout << "  capturer -opt stop -id <sessionId|all>" << endl;
    cout << "  capturer -opt release -id <sessionId|all>" << endl;
    cout << "  capturer -opt list" << endl;
    cout << "  defaults: rate=48000, format=s16le, channels=stereo, source=mic, flag=normal" << endl;
    cout << "  valid -rate: 8000|11025|12000|16000|22050|24000|32000|44100|48000|64000|96000" << endl;
    cout << "  valid -format: u8|s16le|s24le|s32le|f32le" << endl;
    cout << "  valid -channels: mono|stereo" << endl;
    cout << "  valid -source: mic|voice_communication|voice_recognition|wakeup" << endl;
    cout << "  valid -flag: normal|fast" << endl;
}

void PrintDebugHelp()
{
    cout << "debug commands:" << endl;
    cout << "  debug -type app" << endl;
    cout << "  debug -type renderer [-id <sessionId>|all]" << endl;
    cout << "  debug -type capturer [-id <sessionId>|all]" << endl;
    cout << "  debug -type loopback" << endl;
    cout << "  note: -id omitted means all" << endl;
}

bool ParseSamplingRate(const std::string &value, AudioSamplingRate &rate)
{
    static const map<string, AudioSamplingRate> MAP = {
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
        {"96000", SAMPLE_RATE_96000},
    };
    const auto it = MAP.find(ToLower(value));
    if (it == MAP.end()) {
        return false;
    }
    rate = it->second;
    return true;
}

bool ParseSampleFormat(const std::string &value, AudioSampleFormat &format)
{
    static const map<string, AudioSampleFormat> MAP = {
        {"u8", SAMPLE_U8},
        {"s16le", SAMPLE_S16LE},
        {"s24le", SAMPLE_S24LE},
        {"s32le", SAMPLE_S32LE},
        {"f32le", SAMPLE_F32LE},
    };
    const auto it = MAP.find(ToLower(value));
    if (it == MAP.end()) {
        return false;
    }
    format = it->second;
    return true;
}

bool ParseChannel(const std::string &value, AudioChannel &channel)
{
    static const map<string, AudioChannel> MAP = {
        {"mono", MONO},
        {"stereo", STEREO},
    };
    const auto it = MAP.find(ToLower(value));
    if (it == MAP.end()) {
        return false;
    }
    channel = it->second;
    return true;
}

bool ParseStreamFlag(const std::string &value, AudioStreamFlag &flag)
{
    static const map<string, AudioStreamFlag> MAP = {
        {"normal", STREAM_FLAG_NORMAL},
        {"fast", STREAM_FLAG_FAST},
    };
    const auto it = MAP.find(ToLower(value));
    if (it == MAP.end()) {
        return false;
    }
    flag = it->second;
    return true;
}

bool ParseStreamUsage(const std::string &value, StreamUsage &usage)
{
    static const map<string, StreamUsage> MAP = {
        {"media", STREAM_USAGE_MEDIA},
        {"music", STREAM_USAGE_MUSIC},
        {"game", STREAM_USAGE_GAME},
        {"voice_communication", STREAM_USAGE_VOICE_COMMUNICATION},
        {"voice_assistant", STREAM_USAGE_VOICE_ASSISTANT},
    };
    const auto it = MAP.find(ToLower(value));
    if (it == MAP.end()) {
        return false;
    }
    usage = it->second;
    return true;
}

bool ParseSourceType(const std::string &value, SourceType &source)
{
    static const map<string, SourceType> MAP = {
        {"mic", SOURCE_TYPE_MIC},
        {"voice_communication", SOURCE_TYPE_VOICE_COMMUNICATION},
        {"voice_recognition", SOURCE_TYPE_VOICE_RECOGNITION},
        {"wakeup", SOURCE_TYPE_WAKEUP},
    };
    const auto it = MAP.find(ToLower(value));
    if (it == MAP.end()) {
        return false;
    }
    source = it->second;
    return true;
}

bool ParseRendererOptions(const unordered_map<string, string> &options, AudioRendererOptions &rendererOptions)
{
    rendererOptions = {
        {
            SAMPLE_RATE_48000,
            ENCODING_PCM,
            SAMPLE_S16LE,
            STEREO,
        },
        {
            CONTENT_TYPE_UNKNOWN,
            STREAM_USAGE_MEDIA,
            STREAM_FLAG_NORMAL,
        }
    };

    auto it = options.find("-rate");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-rate requires a value");
        }
        if (!ParseSamplingRate(it->second, rendererOptions.streamInfo.samplingRate)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -rate: " + it->second);
        }
    }

    it = options.find("-format");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-format requires a value");
        }
        if (!ParseSampleFormat(it->second, rendererOptions.streamInfo.format)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -format: " + it->second);
        }
    }

    it = options.find("-channels");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-channels requires a value");
        }
        if (!ParseChannel(it->second, rendererOptions.streamInfo.channels)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -channels: " + it->second);
        }
    }

    it = options.find("-usage");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-usage requires a value");
        }
        if (!ParseStreamUsage(it->second, rendererOptions.rendererInfo.streamUsage)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -usage: " + it->second);
        }
    }

    it = options.find("-flag");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-flag requires a value");
        }
        if (!ParseStreamFlag(it->second, rendererOptions.rendererInfo.rendererFlags)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -flag: " + it->second);
        }
    }

    return true;
}

bool ParseCapturerOptions(const unordered_map<string, string> &options, AudioCapturerOptions &capturerOptions)
{
    capturerOptions = {
        {
            SAMPLE_RATE_48000,
            ENCODING_PCM,
            SAMPLE_S16LE,
            STEREO,
        },
        {
            SOURCE_TYPE_MIC,
            STREAM_FLAG_NORMAL,
        }
    };

    auto it = options.find("-rate");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-rate requires a value");
        }
        if (!ParseSamplingRate(it->second, capturerOptions.streamInfo.samplingRate)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -rate: " + it->second);
        }
    }

    it = options.find("-format");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-format requires a value");
        }
        if (!ParseSampleFormat(it->second, capturerOptions.streamInfo.format)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -format: " + it->second);
        }
    }

    it = options.find("-channels");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-channels requires a value");
        }
        if (!ParseChannel(it->second, capturerOptions.streamInfo.channels)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -channels: " + it->second);
        }
    }

    it = options.find("-source");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-source requires a value");
        }
        if (!ParseSourceType(it->second, capturerOptions.capturerInfo.sourceType)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -source: " + it->second);
        }
    }

    it = options.find("-flag");
    if (it != options.end()) {
        if (it->second.empty()) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "-flag requires a value");
        }
        if (!ParseStreamFlag(it->second, capturerOptions.capturerInfo.capturerFlags)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -flag: " + it->second);
        }
    }

    return true;
}

void CollectSortedRendererIds(vector<uint32_t> &ids)
{
    ids.clear();
    ids.reserve(gRenderers.size());
    for (const auto &[sessionId, entry] : gRenderers) {
        (void)entry;
        ids.push_back(sessionId);
    }
    std::sort(ids.begin(), ids.end());
}

void CollectSortedCapturerIds(vector<uint32_t> &ids)
{
    ids.clear();
    ids.reserve(gCapturers.size());
    for (const auto &[sessionId, entry] : gCapturers) {
        (void)entry;
        ids.push_back(sessionId);
    }
    std::sort(ids.begin(), ids.end());
}

bool ParseTargetIds(const unordered_map<string, string> &options, vector<uint32_t> &ids,
    const string &streamType, bool isRenderer)
{
    const auto it = options.find("-id");
    if (it == options.end() || it->second.empty()) {
        return PrintErr(CmdRetCode::INVALID_ARGS, streamType + " requires -id <sessionId|all>");
    }

    const string id = ToLower(it->second);
    if (id == "all") {
        if (isRenderer) {
            CollectSortedRendererIds(ids);
            if (ids.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no renderer exists");
            }
        } else {
            CollectSortedCapturerIds(ids);
            if (ids.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no capturer exists");
            }
        }
        return true;
    }

    uint32_t sessionId = 0;
    if (!ParseUInt32(id, sessionId)) {
        return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -id: " + it->second);
    }
    ids = { sessionId };
    return true;
}

bool StartRenderer(uint32_t sessionId)
{
    auto it = gRenderers.find(sessionId);
    if (it == gRenderers.end() || it->second.renderer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "renderer not found, sessionId=" + std::to_string(sessionId));
    }

    const RendererState state = it->second.renderer->GetStatus();
    if (state == RENDERER_RUNNING) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "renderer already running, sessionId=" + std::to_string(sessionId));
    }
    if (state == RENDERER_RELEASED) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "renderer already released, sessionId=" + std::to_string(sessionId));
    }

    if (!it->second.renderer->Start()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "renderer start failed, sessionId=" + std::to_string(sessionId));
    }
    return PrintOk("renderer started, sessionId=" + std::to_string(sessionId));
}

bool StopRenderer(uint32_t sessionId)
{
    auto it = gRenderers.find(sessionId);
    if (it == gRenderers.end() || it->second.renderer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "renderer not found, sessionId=" + std::to_string(sessionId));
    }

    const RendererState state = it->second.renderer->GetStatus();
    if (state != RENDERER_RUNNING) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "renderer is not running, sessionId=" + std::to_string(sessionId) + ", state=" +
            RendererStateToString(state));
    }

    if (!it->second.renderer->Stop()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "renderer stop failed, sessionId=" + std::to_string(sessionId));
    }
    return PrintOk("renderer stopped, sessionId=" + std::to_string(sessionId));
}

bool ReleaseRenderer(uint32_t sessionId)
{
    auto it = gRenderers.find(sessionId);
    if (it == gRenderers.end() || it->second.renderer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "renderer not found, sessionId=" + std::to_string(sessionId));
    }

    const RendererState state = it->second.renderer->GetStatus();
    if (state == RENDERER_RELEASED) {
        gRenderers.erase(it);
        return PrintErr(CmdRetCode::INVALID_STATE,
            "renderer already released, sessionId=" + std::to_string(sessionId));
    }

    if (!it->second.renderer->Release()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "renderer release failed, sessionId=" + std::to_string(sessionId));
    }

    gRenderers.erase(it);
    return PrintOk("renderer released, sessionId=" + std::to_string(sessionId));
}

bool StartCapturer(uint32_t sessionId)
{
    auto it = gCapturers.find(sessionId);
    if (it == gCapturers.end() || it->second.capturer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "capturer not found, sessionId=" + std::to_string(sessionId));
    }

    const CapturerState state = it->second.capturer->GetStatus();
    if (state == CAPTURER_RUNNING) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "capturer already running, sessionId=" + std::to_string(sessionId));
    }
    if (state == CAPTURER_RELEASED) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "capturer already released, sessionId=" + std::to_string(sessionId));
    }

    if (!it->second.capturer->Start()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "capturer start failed, sessionId=" + std::to_string(sessionId));
    }
    return PrintOk("capturer started, sessionId=" + std::to_string(sessionId));
}

bool StopCapturer(uint32_t sessionId)
{
    auto it = gCapturers.find(sessionId);
    if (it == gCapturers.end() || it->second.capturer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "capturer not found, sessionId=" + std::to_string(sessionId));
    }

    const CapturerState state = it->second.capturer->GetStatus();
    if (state != CAPTURER_RUNNING) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "capturer is not running, sessionId=" + std::to_string(sessionId) + ", state=" +
            CapturerStateToString(state));
    }

    if (!it->second.capturer->Stop()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "capturer stop failed, sessionId=" + std::to_string(sessionId));
    }
    return PrintOk("capturer stopped, sessionId=" + std::to_string(sessionId));
}

bool ReleaseCapturer(uint32_t sessionId)
{
    auto it = gCapturers.find(sessionId);
    if (it == gCapturers.end() || it->second.capturer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "capturer not found, sessionId=" + std::to_string(sessionId));
    }

    const CapturerState state = it->second.capturer->GetStatus();
    if (state == CAPTURER_RELEASED) {
        gCapturers.erase(it);
        return PrintErr(CmdRetCode::INVALID_STATE,
            "capturer already released, sessionId=" + std::to_string(sessionId));
    }

    if (!it->second.capturer->Release()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "capturer release failed, sessionId=" + std::to_string(sessionId));
    }

    gCapturers.erase(it);
    return PrintOk("capturer released, sessionId=" + std::to_string(sessionId));
}

void PrintSessionIdList()
{
    vector<uint32_t> rendererIds;
    CollectSortedRendererIds(rendererIds);
    cout << "--- renderer(" << rendererIds.size() << ") ---" << endl;
    for (uint32_t sessionId : rendererIds) {
        const auto it = gRenderers.find(sessionId);
        if (it == gRenderers.end() || it->second.renderer == nullptr) {
            continue;
        }
        const auto &options = it->second.options;
        cout << "  id=" << sessionId
             << ", state=" << RendererStateToString(it->second.renderer->GetStatus())
             << ", rate=" << options.streamInfo.samplingRate
             << ", format=" << options.streamInfo.format
             << ", channels=" << options.streamInfo.channels
             << ", usage=" << options.rendererInfo.streamUsage
             << ", flag=" << options.rendererInfo.rendererFlags
             << endl;
    }

    vector<uint32_t> capturerIds;
    CollectSortedCapturerIds(capturerIds);
    cout << "--- capturer(" << capturerIds.size() << ") ---" << endl;
    for (uint32_t sessionId : capturerIds) {
        const auto it = gCapturers.find(sessionId);
        if (it == gCapturers.end() || it->second.capturer == nullptr) {
            continue;
        }
        const auto &options = it->second.options;
        cout << "  id=" << sessionId
             << ", state=" << CapturerStateToString(it->second.capturer->GetStatus())
             << ", rate=" << options.streamInfo.samplingRate
             << ", format=" << options.streamInfo.format
             << ", channels=" << options.streamInfo.channels
             << ", source=" << options.capturerInfo.sourceType
             << ", flag=" << options.capturerInfo.capturerFlags
             << endl;
    }
}

bool HandleRendererCommand(const vector<string> &tokens)
{
    const auto rawOptions = ParseOptions(tokens, 1);
    unordered_map<string, string> options;
    if (!NormalizeAndCompleteOptions(rawOptions,
        {"-opt", "-id", "-rate", "-format", "-channels", "-usage", "-flag"}, options)) {
        return false;
    }

    auto itOpt = options.find("-opt");
    const string opt = (itOpt == options.end() ? "list" : ToLower(itOpt->second));
    if (itOpt != options.end() && opt.empty()) {
        return PrintErr(CmdRetCode::INVALID_ARGS, "renderer -opt requires a value");
    }

    if (opt == "create") {
        AudioRendererOptions rendererOptions;
        if (!ParseRendererOptions(options, rendererOptions)) {
            return false;
        }
        auto renderer = AudioRenderer::Create(rendererOptions);
        if (renderer == nullptr) {
            return PrintErr(CmdRetCode::CALL_FAILED, "create renderer failed");
        }

        uint32_t sessionId = 0;
        const int32_t ret = renderer->GetAudioStreamId(sessionId);
        if (ret != SUCCESS) {
            (void)renderer->Release();
            return PrintErr(CmdRetCode::CALL_FAILED,
                "create renderer failed to get sessionId, ret=" + std::to_string(ret));
        }

        if (gRenderers.find(sessionId) != gRenderers.end()) {
            (void)renderer->Release();
            return PrintErr(CmdRetCode::CALL_FAILED, "renderer sessionId conflict, sessionId=" +
                std::to_string(sessionId));
        }

        gRenderers[sessionId] = { std::move(renderer), rendererOptions };
        return PrintOk("create renderer success, sessionId=" + std::to_string(sessionId));
    }

    if (opt == "list") {
        vector<uint32_t> ids;
        CollectSortedRendererIds(ids);
        cout << "renderer(" << ids.size() << "):" << endl;
        for (uint32_t sessionId : ids) {
            const auto it = gRenderers.find(sessionId);
            if (it == gRenderers.end() || it->second.renderer == nullptr) {
                continue;
            }
            cout << "  id=" << sessionId << ", state=" << RendererStateToString(it->second.renderer->GetStatus())
                << endl;
        }
        return true;
    }

    if (opt != "start" && opt != "stop" && opt != "release") {
        return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported renderer -opt: " + opt);
    }

    vector<uint32_t> targetIds;
    if (!ParseTargetIds(options, targetIds, "renderer", true)) {
        return false;
    }

    bool allSuccess = true;
    for (uint32_t sessionId : targetIds) {
        bool ret = false;
        if (opt == "start") {
            ret = StartRenderer(sessionId);
        } else if (opt == "stop") {
            ret = StopRenderer(sessionId);
        } else {
            ret = ReleaseRenderer(sessionId);
        }
        allSuccess = allSuccess && ret;
    }
    return allSuccess;
}

bool HandleCapturerCommand(const vector<string> &tokens)
{
    const auto rawOptions = ParseOptions(tokens, 1);
    unordered_map<string, string> options;
    if (!NormalizeAndCompleteOptions(rawOptions,
        {"-opt", "-id", "-rate", "-format", "-channels", "-source", "-flag"}, options)) {
        return false;
    }

    auto itOpt = options.find("-opt");
    const string opt = (itOpt == options.end() ? "list" : ToLower(itOpt->second));
    if (itOpt != options.end() && opt.empty()) {
        return PrintErr(CmdRetCode::INVALID_ARGS, "capturer -opt requires a value");
    }

    if (opt == "create") {
        AudioCapturerOptions capturerOptions;
        if (!ParseCapturerOptions(options, capturerOptions)) {
            return false;
        }
        auto capturer = AudioCapturer::Create(capturerOptions);
        if (capturer == nullptr) {
            return PrintErr(CmdRetCode::CALL_FAILED, "create capturer failed");
        }

        uint32_t sessionId = 0;
        const int32_t ret = capturer->GetAudioStreamId(sessionId);
        if (ret != SUCCESS) {
            (void)capturer->Release();
            return PrintErr(CmdRetCode::CALL_FAILED,
                "create capturer failed to get sessionId, ret=" + std::to_string(ret));
        }

        if (gCapturers.find(sessionId) != gCapturers.end()) {
            (void)capturer->Release();
            return PrintErr(CmdRetCode::CALL_FAILED, "capturer sessionId conflict, sessionId=" +
                std::to_string(sessionId));
        }

        gCapturers[sessionId] = { std::move(capturer), capturerOptions };
        return PrintOk("create capturer success, sessionId=" + std::to_string(sessionId));
    }

    if (opt == "list") {
        vector<uint32_t> ids;
        CollectSortedCapturerIds(ids);
        cout << "capturer(" << ids.size() << "):" << endl;
        for (uint32_t sessionId : ids) {
            const auto it = gCapturers.find(sessionId);
            if (it == gCapturers.end() || it->second.capturer == nullptr) {
                continue;
            }
            cout << "  id=" << sessionId << ", state=" << CapturerStateToString(it->second.capturer->GetStatus())
                << endl;
        }
        return true;
    }

    if (opt != "start" && opt != "stop" && opt != "release") {
        return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported capturer -opt: " + opt);
    }

    vector<uint32_t> targetIds;
    if (!ParseTargetIds(options, targetIds, "capturer", false)) {
        return false;
    }

    bool allSuccess = true;
    for (uint32_t sessionId : targetIds) {
        bool ret = false;
        if (opt == "start") {
            ret = StartCapturer(sessionId);
        } else if (opt == "stop") {
            ret = StopCapturer(sessionId);
        } else {
            ret = ReleaseCapturer(sessionId);
        }
        allSuccess = allSuccess && ret;
    }
    return allSuccess;
}

bool HandleDebugCommand(const vector<string> &tokens)
{
    const auto rawOptions = ParseOptions(tokens, 1);
    unordered_map<string, string> options;
    if (!NormalizeAndCompleteOptions(rawOptions, {"-type", "-tyep", "-id"}, options)) {
        return false;
    }

    const string type = ToLower(FindOptionWithFallback(options, "-type", "-tyep"));
    const string normalizedType = (type.empty() ? "app" : type);

    if (normalizedType == "app") {
        const int32_t ret = AudioDebugManager::GetInstance().PrintAppAudioDebugInfo(STDOUT_FILENO);
        return ret == SUCCESS ? PrintOk("print app debug info success") :
            PrintErr(CmdRetCode::CALL_FAILED, "print app debug info failed");
    }
    if (normalizedType == "loopback") {
        const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioLoopbacksDebugInfo(STDOUT_FILENO);
        return ret == SUCCESS ? PrintOk("print loopback debug info success") :
            PrintErr(CmdRetCode::CALL_FAILED, "print loopback debug info failed");
    }

    auto itId = options.find("-id");
    const string id = (itId == options.end() ? "all" : ToLower(itId->second));

    if (normalizedType == "renderer") {
        if (id.empty() || id == "all") {
            const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioRenderersDebugInfo(STDOUT_FILENO);
            return ret == SUCCESS ? PrintOk("print all renderer debug info success") :
                PrintErr(CmdRetCode::CALL_FAILED, "print all renderer debug info failed");
        }

        uint32_t sessionId = 0;
        if (!ParseUInt32(id, sessionId)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid renderer id: " + id);
        }

        auto itRenderer = gRenderers.find(sessionId);
        if (itRenderer == gRenderers.end() || itRenderer->second.renderer == nullptr) {
            return PrintErr(CmdRetCode::NOT_FOUND, "renderer not found, sessionId=" + std::to_string(sessionId));
        }

        const int32_t ret = AudioDebugManager::GetInstance().PrintAudioRendererDebugInfo(
            reinterpret_cast<uintptr_t>(itRenderer->second.renderer.get()), STDOUT_FILENO);
        return ret == SUCCESS ?
            PrintOk("print renderer debug info success, sessionId=" + std::to_string(sessionId)) :
            PrintErr(CmdRetCode::CALL_FAILED,
                "print renderer debug info failed, sessionId=" + std::to_string(sessionId));
    }

    if (normalizedType == "capturer") {
        if (id.empty() || id == "all") {
            const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioCapturersDebugInfo(STDOUT_FILENO);
            return ret == SUCCESS ? PrintOk("print all capturer debug info success") :
                PrintErr(CmdRetCode::CALL_FAILED, "print all capturer debug info failed");
        }

        uint32_t sessionId = 0;
        if (!ParseUInt32(id, sessionId)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid capturer id: " + id);
        }

        auto itCapturer = gCapturers.find(sessionId);
        if (itCapturer == gCapturers.end() || itCapturer->second.capturer == nullptr) {
            return PrintErr(CmdRetCode::NOT_FOUND, "capturer not found, sessionId=" + std::to_string(sessionId));
        }

        const int32_t ret = AudioDebugManager::GetInstance().PrintAudioCapturerDebugInfo(
            reinterpret_cast<uintptr_t>(itCapturer->second.capturer.get()), STDOUT_FILENO);
        return ret == SUCCESS ? PrintOk("print capturer debug info success, sessionId=" + std::to_string(sessionId)) :
            PrintErr(CmdRetCode::CALL_FAILED,
                "print capturer debug info failed, sessionId=" + std::to_string(sessionId));
    }

    return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported debug -type: " + normalizedType);
}
} // namespace

std::vector<std::string> OHOS::AudioStandard::SplitCommandLine(const std::string &line)
{
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

void OHOS::AudioStandard::PrintHelp(const std::string &topic)
{
    const string loweredTopic = ToLower(topic);
    if (loweredTopic == "renderer") {
        PrintRendererHelp();
        return;
    }
    if (loweredTopic == "capturer") {
        PrintCapturerHelp();
        return;
    }
    if (loweredTopic == "debug") {
        PrintDebugHelp();
        return;
    }

    cout << "AudioDebug (二级命令 + 参数解析)" << endl;
    cout << "一级命令: renderer | capturer | debug | list | help | exit" << endl;
    cout << "说明: 返回格式统一为 [OK] 或 [ERR][code]" << endl;
    cout << "说明: 支持选项前缀自动补全，例如 -chan => -channels，`- chan` 也会识别为 `-chan`" << endl;
    cout << "示例:" << endl;
    cout << "  AudioDebug renderer -opt create" << endl;
    cout << "  renderer -opt create" << endl;
    cout << "  renderer -opt create -rate 48000 -format s16le -channels stereo -usage media -flag normal" << endl;
    cout << "  renderer -opt start -id 1234" << endl;
    cout << "  renderer -opt stop -id 1234" << endl;
    cout << "  renderer -opt release -id 1234" << endl;
    cout << "  renderer -opt start -id all" << endl;
    cout << "  capturer -opt create -source mic" << endl;
    cout << "  capturer -opt stop -id all" << endl;
    cout << "  debug -type renderer -id 1234" << endl;
    cout << "  debug -type renderer -id all" << endl;
    cout << "  debug -type app" << endl;
    cout << "  list" << endl;
    cout << "  help renderer | help capturer | help debug" << endl;
}

bool OHOS::AudioStandard::HandleCommand(const std::string &line, bool &exitRequested)
{
    const auto tokens = SplitCommandLine(line);
    if (tokens.empty()) {
        return true;
    }

    const string cmd = ToLower(tokens[0]);
    if (cmd == "exit" || cmd == "quit" || cmd == "\\q") {
        exitRequested = true;
        return true;
    }
    if (cmd == "help") {
        PrintHelp(tokens.size() > 1 ? tokens[1] : "");
        return true;
    }
    if (cmd == "list") {
        PrintSessionIdList();
        return true;
    }
    if (cmd == "renderer") {
        return HandleRendererCommand(tokens);
    }
    if (cmd == "capturer") {
        return HandleCapturerCommand(tokens);
    }
    if (cmd == "debug") {
        return HandleDebugCommand(tokens);
    }

    return PrintErr(CmdRetCode::UNSUPPORTED, "unknown command: " + cmd);
}

int main(int argc, char *argv[])
{
    bool exitRequested = false;
    int retCode = 0;

    if (argc > 1) {
        std::ostringstream oss;
        for (int i = 1; i < argc; ++i) {
            if (i > 1) {
                oss << " ";
            }
            oss << argv[i];
        }
        const bool ret = HandleCommand(oss.str(), exitRequested);
        retCode = ret ? 0 : 1;
    } else {
        PrintHelp();
        while (!exitRequested) {
            cout << "AudioDebugMonitor> ";
            std::string line;
            if (!std::getline(cin, line)) {
                break;
            }
            (void)HandleCommand(line, exitRequested);
        }
    }

    for (auto &[sessionId, entry] : gRenderers) {
        (void)sessionId;
        if (entry.renderer != nullptr) {
            (void)entry.renderer->Release();
        }
    }
    gRenderers.clear();

    for (auto &[sessionId, entry] : gCapturers) {
        (void)sessionId;
        if (entry.capturer != nullptr) {
            (void)entry.capturer->Release();
        }
    }
    gCapturers.clear();

    return retCode;
}
