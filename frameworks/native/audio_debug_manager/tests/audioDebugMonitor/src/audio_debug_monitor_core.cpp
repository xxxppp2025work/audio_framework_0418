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
#include <chrono>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "audio_debug_manager.h"
#include "audio_debug_monitor_utils.h"
#include "audio_errors.h"

using namespace OHOS::AudioStandard::MonitorUtils;

namespace OHOS {
namespace AudioStandard {

// ----- Core -----

AudioDebugMonitor &AudioDebugMonitor::GetInstance()
{
    static AudioDebugMonitor instance;
    return instance;
}

std::vector<std::string> AudioDebugMonitor::SplitCommandLine(const std::string &line)
{
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

// ----- Help -----

void AudioDebugMonitor::PrintHelp(const std::string &topic)
{
    const std::string loweredTopic = ToLower(topic);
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
    if (loweredTopic == "code") {
        PrintCodeHelp();
        return;
    }

    std::cout << "AudioDebug Monitor - interactive debug terminal" << std::endl;
    std::cout << "Commands: renderer | capturer | debug | code | list | help | exit" << std::endl;
    std::cout << "Output format: [OK] or [ERR][code]" << std::endl;
    std::cout << "Option prefix auto-complete: -chan => -channels" << std::endl;
    std::cout << "Enum values accept name or number: -format s16le | -format 1" << std::endl;
    std::cout << "Multi-command: separate with ',' or ';'  e.g. code 1; code 2" << std::endl;
    std::cout << "Delay: -delay <ms>  e.g. renderer -opt start -id 1 -delay 500" << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  code 1           # quick create renderer with defaults" << std::endl;
    std::cout << "  code 2           # quick create capturer with defaults" << std::endl;
    std::cout << "  code 3           # release all streams" << std::endl;
    std::cout << "  code 4           # random renderer debug info" << std::endl;
    std::cout << "  code 5           # all renderer info" << std::endl;
    std::cout << "  code 6           # random capturer debug info" << std::endl;
    std::cout << "  code 7           # all capturer debug info" << std::endl;
    std::cout << "  code 8           # app debug info" << std::endl;
    std::cout << "  renderer -opt create" << std::endl;
    std::cout << "  renderer -opt create -rate 48000 -format s16le -channels stereo -usage media -flag normal"
              << std::endl;
    std::cout << "  renderer -opt start -id 1234" << std::endl;
    std::cout << "  renderer -opt stop -id 1234" << std::endl;
    std::cout << "  renderer -opt release -id 1234" << std::endl;
    std::cout << "  renderer -opt start -id all" << std::endl;
    std::cout << "  capturer -opt create -sourceType mic" << std::endl;
    std::cout << "  capturer -opt stop -id all" << std::endl;
    std::cout << "  debug -type renderer -id 1234" << std::endl;
    std::cout << "  debug -type app" << std::endl;
    std::cout << "  list" << std::endl;
    std::cout << "  help renderer | help capturer | help debug | help code" << std::endl;
}

void AudioDebugMonitor::PrintRendererHelp()
{
    std::cout << "renderer commands:" << std::endl;
    std::cout << "  renderer -opt create [-rate 48000] [-format s16le] [-channels stereo]" << std::endl;
    std::cout << "                       [-contentType unknown] [-usage media] [-streamType default]" << std::endl;
    std::cout << "                       [-encoding pcm] [-flag normal] [-privacyType public] [-delay <ms>]" << std::endl;
    std::cout << "  renderer -opt start -id <sessionId|all> [-delay <ms>]" << std::endl;
    std::cout << "  renderer -opt stop -id <sessionId|all> [-delay <ms>]" << std::endl;
    std::cout << "  renderer -opt release -id <sessionId|all> [-delay <ms>]" << std::endl;
    std::cout << "  renderer -opt list" << std::endl;
    std::cout << "  defaults: rate=48000, format=s16le, channels=stereo," << std::endl;
    std::cout << "            contentType=unknown, usage=media, streamType=default," << std::endl;
    std::cout << "            encoding=pcm, flag=normal, privacyType=public" << std::endl;
    std::cout << "  option aliases: -usage/-u, -streamType/-stream/-st, -contentType/-ct, -rate/-r," << std::endl;
    std::cout << "                  -format/-f, -channels/-chan, -flag/-fl, -encoding/-enc," << std::endl;
    std::cout << "                  -privacyType/-privacy/-pt" << std::endl;
    std::cout << "  enum by name or number:" << std::endl;
    std::cout << "    -rate: 8000|11025|12000|16000|22050|24000|32000|44100|"
              << "48000|64000|88200|96000|176400|192000|384000" << std::endl;
    std::cout << "    -format: u8(0)|s16le(1)|s24le(2)|s32le(3)|f32le(4)" << std::endl;
    std::cout << "    -channels: mono(1)|stereo(2)|3|4|5|6|7|8" << std::endl;
    std::cout << "    -encoding: pcm(0)|audiovivid(1)|eac3(2)|ac3(3)|truehd(4)|dtshd(5)|"
              << "dtsx(6)|audiovivid_direct(7)|audiovivid_3da_direct(8)" << std::endl;
    std::cout << "    -contentType: unknown(0)|speech(1)|music(2)|movie(3)|"
              << "sonification(4)|ringtone(5)|prompt(6)|game(7)|dtmf(8)|ultrasonic(9)" << std::endl;
    std::cout << "    -usage: media(1)|voice_communication(2)|voice_assistant(3)|"
              << "alarm(4)|voice_message(5)|" << std::endl;
    std::cout << "            ringtone(6)|notification(7)|assistive(8)|system(9)|movie(10)|game(11)|" << std::endl;
    std::cout << "            audiobook(12)|navigation(13)|dtmf(14)|enforced_tone(15)|"
              << "ultrasonic(16)|video_communication(17)" << std::endl;
    std::cout << "    -streamType: default(0)|voice_call(1)|music(2)|ring(3)|media(4)|"
              << "voice_assistant(5)|system(6)|" << std::endl;
    std::cout << "                 alarm(7)|notification(8)|bluetooth_sco(9)|"
              << "enforced_audible(10)|dtmf(11)|tts(12)|" << std::endl;
    std::cout << "                 assistive(13)|recording(14)|movie(15)|game(16)|speech(17)|"
              << "system_enforced(18)|ultrasonic(19)" << std::endl;
    std::cout << "    -flag: normal(0)|fast(1)|mmap(3)|direct(4)" << std::endl;
    std::cout << "    -privacyType: public(0)|private(1)|shared(2)" << std::endl;
}

void AudioDebugMonitor::PrintCapturerHelp()
{
    std::cout << "capturer commands:" << std::endl;
    std::cout << "  capturer -opt create [-rate 48000] [-format s16le] [-channels stereo]" << std::endl;
    std::cout << "                       [-sourceType mic] [-encoding pcm] [-flag normal] [-delay <ms>]" << std::endl;
    std::cout << "  capturer -opt start -id <sessionId|all> [-delay <ms>]" << std::endl;
    std::cout << "  capturer -opt stop -id <sessionId|all> [-delay <ms>]" << std::endl;
    std::cout << "  capturer -opt release -id <sessionId|all> [-delay <ms>]" << std::endl;
    std::cout << "  capturer -opt list" << std::endl;
    std::cout << "  defaults: rate=48000, format=s16le, channels=stereo,"
              << " sourceType=mic, encoding=pcm, flag=normal" << std::endl;
    std::cout << "  option aliases: -sourceType/-source/-s, -rate/-r, -format/-f, -channels/-chan," << std::endl;
    std::cout << "                  -flag/-fl, -encoding/-enc" << std::endl;
    std::cout << "  enum by name or number:" << std::endl;
    std::cout << "    -rate: 8000|11025|12000|16000|22050|24000|32000|44100|"
              << "48000|64000|88200|96000|176400|192000|384000" << std::endl;
    std::cout << "    -format: u8(0)|s16le(1)|s24le(2)|s32le(3)|f32le(4)" << std::endl;
    std::cout << "    -channels: mono(1)|stereo(2)|3|4|5|6|7|8" << std::endl;
    std::cout << "    -encoding: pcm(0)|audiovivid(1)|eac3(2)|ac3(3)|truehd(4)|dtshd(5)|"
              << "dtsx(6)|audiovivid_direct(7)|audiovivid_3da_direct(8)" << std::endl;
    std::cout << "    -sourceType: mic(0)|voice_recognition(1)|playback_capture(2)|"
              << "wakeup(3)|voice_call(4)|" << std::endl;
    std::cout << "                 voice_communication(7)|ultrasonic(8)|virtual_capture(9)|"
              << "voice_message(10)|" << std::endl;
    std::cout << "                 remote_cast(11)|voice_transcription(12)|camcorder(13)|"
              << "unprocessed(14)|" << std::endl;
    std::cout << "                 ec(15)|mic_ref(16)|live(17)|offload_capture(18)|"
              << "unprocessed_voice_assistant(19)" << std::endl;
    std::cout << "    -flag: normal(0)|fast(1)|mmap(3)|direct(4)" << std::endl;
}

void AudioDebugMonitor::PrintDebugHelp()
{
    std::cout << "debug commands:" << std::endl;
    std::cout << "  debug -type app [-delay <ms>]" << std::endl;
    std::cout << "  debug -type renderer [-id <sessionId>|all] [-delay <ms>]" << std::endl;
    std::cout << "  debug -type capturer [-id <sessionId>|all] [-delay <ms>]" << std::endl;
    std::cout << "  debug -type loopback [-delay <ms>]" << std::endl;
    std::cout << "  note: -id omitted means all" << std::endl;
}

void AudioDebugMonitor::PrintCodeHelp()
{
    std::cout << "code commands (quick shortcuts):" << std::endl;
    std::cout << "  code 1    Create a renderer with default parameters" << std::endl;
    std::cout << "  code 2    Create a capturer with default parameters" << std::endl;
    std::cout << "  code 3    Release all created renderers and capturers" << std::endl;
    std::cout << "  code 4    Output a random renderer debug info" << std::endl;
    std::cout << "  code 5    Output all renderer debug info" << std::endl;
    std::cout << "  code 6    Output a random capturer debug info" << std::endl;
    std::cout << "  code 7    Output all capturer debug info" << std::endl;
    std::cout << "  code 8    Output app debug info" << std::endl;
    std::cout << "  code 1 -delay 500   Create renderer after 500ms delay" << std::endl;
}

// ----- Command dispatch -----

bool AudioDebugMonitor::ExtractDelayFromTokens(std::vector<std::string> &tokens, uint32_t &delayMs)
{
    delayMs = 0;
    std::vector<std::string> filteredTokens;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (ToLower(tokens[i]) == "-delay" && i + 1 < tokens.size()) {
            if (!ParseDelayMs(tokens[i + 1], delayMs)) {
                return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -delay value: " + tokens[i + 1]);
            }
            ++i; // skip delay value
        } else {
            filteredTokens.push_back(tokens[i]);
        }
    }
    tokens = std::move(filteredTokens);
    return true;
}

bool AudioDebugMonitor::DispatchCommand(const std::vector<std::string> &tokens, bool &exitRequested)
{
    const std::string cmd = ToLower(tokens[0]);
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
    if (cmd == "code") {
        return HandleCodeCommand(tokens);
    }
    return PrintErr(CmdRetCode::UNSUPPORTED, "unknown command: " + cmd);
}

bool AudioDebugMonitor::HandleCommand(const std::string &line, bool &exitRequested)
{
    auto tokens = SplitCommandLine(line);
    if (tokens.empty()) {
        return true;
    }

    uint32_t delayMs = 0;
    if (!ExtractDelayFromTokens(tokens, delayMs)) {
        return false;
    }

    if (tokens.empty()) {
        return true;
    }

    // Apply delay
    if (delayMs > 0) {
        std::cout << "[delay] waiting " << delayMs << "ms..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
    }

    return DispatchCommand(tokens, exitRequested);
}

void AudioDebugMonitor::RunInteractive()
{
    PrintHelp();
    bool exitRequested = false;
    while (!exitRequested) {
        std::cout << "AudioDebugMonitor> ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            break;
        }
        // Split multi-commands by comma or semicolon
        auto commands = SplitMultiCommands(line);
        for (const auto &cmd : commands) {
            if (exitRequested) {
                break;
            }
            (void)HandleCommand(cmd, exitRequested);
        }
    }
    ReleaseAll();
}

int AudioDebugMonitor::RunOnce(const std::string &commandLine)
{
    bool exitRequested = false;
    bool allSuccess = true;
    auto commands = SplitMultiCommands(commandLine);
    for (const auto &cmd : commands) {
        if (exitRequested) {
            break;
        }
        if (!HandleCommand(cmd, exitRequested)) {
            allSuccess = false;
        }
    }
    ReleaseAll();
    return allSuccess ? 0 : 1;
}

// ----- Code quick commands -----

namespace {
constexpr int32_t CODE_CREATE_RENDERER = 1;
constexpr int32_t CODE_CREATE_CAPTURER = 2;
constexpr int32_t CODE_RELEASE_ALL = 3;
constexpr int32_t CODE_RANDOM_RENDERER_DEBUG = 4;
constexpr int32_t CODE_ALL_RENDERER_DEBUG = 5;
constexpr int32_t CODE_RANDOM_CAPTURER_DEBUG = 6;
constexpr int32_t CODE_ALL_CAPTURER_DEBUG = 7;
constexpr int32_t CODE_APP_DEBUG = 8;
}

bool AudioDebugMonitor::HandleCodeCommand(const std::vector<std::string> &tokens)
{
    if (tokens.size() < CODE_CREATE_RENDERER + 1) {
        return PrintErr(CmdRetCode::INVALID_ARGS,
            "code requires a number (1-8), e.g. code 1");
    }

    int32_t codeNum = 0;
    if (!ParseInt32(tokens[1], codeNum)) {
        return PrintErr(CmdRetCode::INVALID_ARGS, "invalid code number: " + tokens[1]);
    }

    switch (codeNum) {
        case CODE_CREATE_RENDERER: {
            // Create a renderer with default parameters
            std::map<std::string, std::string> emptyOpts;
            return CreateRenderer(emptyOpts);
        }
        case CODE_CREATE_CAPTURER: {
            // Create a capturer with default parameters
            std::map<std::string, std::string> emptyOpts;
            return CreateCapturer(emptyOpts);
        }
        case CODE_RELEASE_ALL: {
            // Release all renderers and capturers
            ReleaseAll();
            return PrintOk("all streams released");
        }
        case CODE_RANDOM_RENDERER_DEBUG: {
            // Random renderer debug info
            if (renderers_.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no renderer exists");
            }
            {
                std::vector<uint32_t> ids;
                CollectSortedRendererIds(ids);
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<size_t> dist(0, ids.size() - 1);
                uint32_t sessionId = ids[dist(gen)];
                auto it = renderers_.find(sessionId);
                if (it == renderers_.end() || it->second.renderer == nullptr) {
                    return PrintErr(CmdRetCode::NOT_FOUND,
                        "renderer not found, sessionId=" + std::to_string(sessionId));
                }
                const int32_t ret = AudioDebugManager::GetInstance().PrintAudioRendererDebugInfo(
                    reinterpret_cast<uintptr_t>(it->second.renderer.get()), STDOUT_FILENO);
                return ret == SUCCESS ?
                    PrintOk("print renderer debug info success, sessionId=" + std::to_string(sessionId)) :
                    PrintErr(CmdRetCode::CALL_FAILED,
                        "print renderer debug info failed, sessionId=" + std::to_string(sessionId));
            }
        }
        case 5: {
            // All renderer debug info
            if (renderers_.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no renderer exists");
            }
            {
                const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioRenderersDebugInfo(STDOUT_FILENO);
                return ret == SUCCESS ? PrintOk("print all renderer debug info success") :
                    PrintErr(CmdRetCode::CALL_FAILED, "print all renderer debug info failed");
            }
        }
        case 6: {
            // Random capturer debug info
            if (capturers_.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no capturer exists");
            }
            {
                std::vector<uint32_t> ids;
                CollectSortedCapturerIds(ids);
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<size_t> dist(0, ids.size() - 1);
                uint32_t sessionId = ids[dist(gen)];
                auto it = capturers_.find(sessionId);
                if (it == capturers_.end() || it->second.capturer == nullptr) {
                    return PrintErr(CmdRetCode::NOT_FOUND,
                        "capturer not found, sessionId=" + std::to_string(sessionId));
                }
                const int32_t ret = AudioDebugManager::GetInstance().PrintAudioCapturerDebugInfo(
                    reinterpret_cast<uintptr_t>(it->second.capturer.get()), STDOUT_FILENO);
                return ret == SUCCESS ?
                    PrintOk("print capturer debug info success, sessionId=" + std::to_string(sessionId)) :
                    PrintErr(CmdRetCode::CALL_FAILED,
                        "print capturer debug info failed, sessionId=" + std::to_string(sessionId));
            }
        }
        case 7: {
            // All capturer debug info
            if (capturers_.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no capturer exists");
            }
            {
                const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioCapturersDebugInfo(STDOUT_FILENO);
                return ret == SUCCESS ? PrintOk("print all capturer debug info success") :
                    PrintErr(CmdRetCode::CALL_FAILED, "print all capturer debug info failed");
            }
        }
        case CODE_APP_DEBUG: {
            // App debug info
            const int32_t ret = AudioDebugManager::GetInstance().PrintAppAudioDebugInfo(STDOUT_FILENO);
            return ret == SUCCESS ? PrintOk("print app debug info success") :
                PrintErr(CmdRetCode::CALL_FAILED, "print app debug info failed");
        }
        default:
            return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported code: " + std::to_string(codeNum) + " (1-8)");
    }
}

// ----- Renderer operations -----

bool AudioDebugMonitor::ParseRendererOptions(const std::map<std::string, std::string> &options,
    AudioRendererOptions &rendererOptions)
{
    auto itRate = options.find("-rate");
    if (itRate != options.end() && !itRate->second.empty()) {
        if (!ParseEnum(SAMPLING_RATE_MAP, itRate->second, rendererOptions.streamInfo.samplingRate)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -rate: " + itRate->second);
        }
    }

    auto itFormat = options.find("-format");
    if (itFormat != options.end() && !itFormat->second.empty()) {
        if (!ParseEnum(SAMPLE_FORMAT_MAP, itFormat->second, rendererOptions.streamInfo.format)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -format: " + itFormat->second);
        }
    }

    auto itChannels = options.find("-channels");
    if (itChannels != options.end() && !itChannels->second.empty()) {
        if (!ParseEnum(CHANNEL_MAP, itChannels->second, rendererOptions.streamInfo.channels)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -channels: " + itChannels->second);
        }
    }

    auto itEncoding = options.find("-encoding");
    if (itEncoding != options.end() && !itEncoding->second.empty()) {
        if (!ParseEnum(ENCODING_TYPE_MAP, itEncoding->second, rendererOptions.streamInfo.encoding)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -encoding: " + itEncoding->second);
        }
    }

    auto itContentType = options.find("-contenttype");
    if (itContentType != options.end() && !itContentType->second.empty()) {
        if (!ParseEnum(CONTENT_TYPE_MAP, itContentType->second, rendererOptions.rendererInfo.contentType)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -contentType: " + itContentType->second);
        }
    }

    auto itUsage = options.find("-usage");
    if (itUsage != options.end() && !itUsage->second.empty()) {
        if (!ParseEnum(STREAM_USAGE_MAP, itUsage->second, rendererOptions.rendererInfo.streamUsage)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -usage: " + itUsage->second);
        }
    }

    auto itStreamType = options.find("-streamtype");
    if (itStreamType != options.end() && !itStreamType->second.empty()) {
        AudioStreamType dummy = STREAM_DEFAULT;
        if (!ParseEnum(AUDIO_STREAM_TYPE_MAP, itStreamType->second, dummy)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -streamType: " + itStreamType->second);
        }
    }

    auto itFlag = options.find("-flag");
    if (itFlag != options.end() && !itFlag->second.empty()) {
        int32_t flagValue = AUDIO_FLAG_NORMAL;
        if (!ParseEnum(STREAM_FLAG_MAP, itFlag->second, flagValue)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -flag: " + itFlag->second);
        }
        rendererOptions.rendererInfo.rendererFlags = flagValue;
    }

    auto itPrivacy = options.find("-privacytype");
    if (itPrivacy != options.end() && !itPrivacy->second.empty()) {
        if (!ParseEnum(PRIVACY_TYPE_MAP, itPrivacy->second, rendererOptions.privacyType)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -privacyType: " + itPrivacy->second);
        }
    }

    return true;
}

bool AudioDebugMonitor::CreateRenderer(const std::map<std::string, std::string> &options)
{
    AudioRendererOptions rendererOptions = {
        {
            SAMPLE_RATE_48000,
            ENCODING_PCM,
            SAMPLE_S16LE,
            STEREO,
        },
        {
            CONTENT_TYPE_UNKNOWN,
            STREAM_USAGE_MEDIA,
            AUDIO_FLAG_NORMAL,
        },
        PRIVACY_TYPE_PUBLIC,
    };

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

    if (renderers_.find(sessionId) != renderers_.end()) {
        (void)renderer->Release();
        return PrintErr(CmdRetCode::CALL_FAILED,
            "renderer sessionId conflict, sessionId=" + std::to_string(sessionId));
    }

    renderers_[sessionId] = {std::move(renderer), rendererOptions};
    return PrintOk("create renderer success, sessionId=" + std::to_string(sessionId));
}

bool AudioDebugMonitor::StartRenderer(uint32_t sessionId)
{
    auto it = renderers_.find(sessionId);
    if (it == renderers_.end() || it->second.renderer == nullptr) {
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

bool AudioDebugMonitor::StopRenderer(uint32_t sessionId)
{
    auto it = renderers_.find(sessionId);
    if (it == renderers_.end() || it->second.renderer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "renderer not found, sessionId=" + std::to_string(sessionId));
    }

    const RendererState state = it->second.renderer->GetStatus();
    if (state != RENDERER_RUNNING) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "renderer is not running, sessionId=" + std::to_string(sessionId) +
            ", state=" + RendererStateToString(state));
    }

    if (!it->second.renderer->Stop()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "renderer stop failed, sessionId=" + std::to_string(sessionId));
    }
    return PrintOk("renderer stopped, sessionId=" + std::to_string(sessionId));
}

bool AudioDebugMonitor::ReleaseRenderer(uint32_t sessionId)
{
    auto it = renderers_.find(sessionId);
    if (it == renderers_.end() || it->second.renderer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "renderer not found, sessionId=" + std::to_string(sessionId));
    }

    const RendererState state = it->second.renderer->GetStatus();
    if (state == RENDERER_RELEASED) {
        renderers_.erase(it);
        return PrintErr(CmdRetCode::INVALID_STATE,
            "renderer already released, sessionId=" + std::to_string(sessionId));
    }

    if (!it->second.renderer->Release()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "renderer release failed, sessionId=" + std::to_string(sessionId));
    }

    renderers_.erase(it);
    return PrintOk("renderer released, sessionId=" + std::to_string(sessionId));
}

void AudioDebugMonitor::ListRenderers()
{
    std::vector<uint32_t> ids;
    CollectSortedRendererIds(ids);
    std::cout << "renderer(" << ids.size() << "):" << std::endl;
    for (uint32_t sessionId : ids) {
        const auto it = renderers_.find(sessionId);
        if (it == renderers_.end() || it->second.renderer == nullptr) {
            continue;
        }
        std::cout << "  id=" << sessionId << ", state=" << RendererStateToString(it->second.renderer->GetStatus())
                  << std::endl;
    }
}

void AudioDebugMonitor::CollectSortedRendererIds(std::vector<uint32_t> &ids)
{
    ids.clear();
    ids.reserve(renderers_.size());
    for (const auto &[sessionId, entry] : renderers_) {
        (void)entry;
        ids.push_back(sessionId);
    }
    std::sort(ids.begin(), ids.end());
}

bool AudioDebugMonitor::HandleRendererCommand(const std::vector<std::string> &tokens)
{
    auto options = ParseOptions(tokens, 1);
    if (!NormalizeAndCompleteOptions(options,
        {"-opt", "-id", "-rate", "-format", "-channels", "-encoding",
         "-contenttype", "-usage", "-streamtype", "-flag", "-privacytype", "-delay"},
        RENDERER_OPTION_ALIASES)) {
        return false;
    }
    auto itOpt = options.find("-opt");
    const std::string opt = (itOpt == options.end() || itOpt->second.empty()) ? "list" : ToLower(itOpt->second);

    if (opt == "create") {
        std::map<std::string, std::string> orderedOptions(options.begin(), options.end());
        return CreateRenderer(orderedOptions);
    }

    if (opt == "list") {
        ListRenderers();
        return true;
    }

    if (opt != "start" && opt != "stop" && opt != "release") {
        return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported renderer -opt: " + opt);
    }

    std::map<uint32_t, uint32_t> existingIds;
    for (const auto &[sessionId, entry] : renderers_) {
        (void)entry;
        existingIds[sessionId] = sessionId;
    }

    std::vector<uint32_t> targetIds;
    if (!ParseTargetIds(options, targetIds, "renderer", existingIds, "renderer")) {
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

// ----- Capturer operations -----

bool AudioDebugMonitor::ParseCapturerOptions(const std::map<std::string, std::string> &options,
    AudioCapturerOptions &capturerOptions)
{
    auto itRate = options.find("-rate");
    if (itRate != options.end() && !itRate->second.empty()) {
        if (!ParseEnum(SAMPLING_RATE_MAP, itRate->second, capturerOptions.streamInfo.samplingRate)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -rate: " + itRate->second);
        }
    }

    auto itFormat = options.find("-format");
    if (itFormat != options.end() && !itFormat->second.empty()) {
        if (!ParseEnum(SAMPLE_FORMAT_MAP, itFormat->second, capturerOptions.streamInfo.format)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -format: " + itFormat->second);
        }
    }

    auto itChannels = options.find("-channels");
    if (itChannels != options.end() && !itChannels->second.empty()) {
        if (!ParseEnum(CHANNEL_MAP, itChannels->second, capturerOptions.streamInfo.channels)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -channels: " + itChannels->second);
        }
    }

    auto itEncoding = options.find("-encoding");
    if (itEncoding != options.end() && !itEncoding->second.empty()) {
        if (!ParseEnum(ENCODING_TYPE_MAP, itEncoding->second, capturerOptions.streamInfo.encoding)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -encoding: " + itEncoding->second);
        }
    }

    auto itSource = options.find("-sourcetype");
    if (itSource != options.end() && !itSource->second.empty()) {
        if (!ParseEnum(SOURCE_TYPE_MAP, itSource->second, capturerOptions.capturerInfo.sourceType)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -sourceType: " + itSource->second);
        }
    }

    auto itFlag = options.find("-flag");
    if (itFlag != options.end() && !itFlag->second.empty()) {
        int32_t flagValue = AUDIO_FLAG_NORMAL;
        if (!ParseEnum(STREAM_FLAG_MAP, itFlag->second, flagValue)) {
            return PrintErr(CmdRetCode::INVALID_ARGS, "invalid -flag: " + itFlag->second);
        }
        capturerOptions.capturerInfo.capturerFlags = flagValue;
    }

    return true;
}

bool AudioDebugMonitor::CreateCapturer(const std::map<std::string, std::string> &options)
{
    AudioCapturerOptions capturerOptions = {
        {
            SAMPLE_RATE_48000,
            ENCODING_PCM,
            SAMPLE_S16LE,
            STEREO,
        },
        {
            SOURCE_TYPE_MIC,
            AUDIO_FLAG_NORMAL,
        }
    };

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

    if (capturers_.find(sessionId) != capturers_.end()) {
        (void)capturer->Release();
        return PrintErr(CmdRetCode::CALL_FAILED,
            "capturer sessionId conflict, sessionId=" + std::to_string(sessionId));
    }

    capturers_[sessionId] = {std::move(capturer), capturerOptions};
    return PrintOk("create capturer success, sessionId=" + std::to_string(sessionId));
}

bool AudioDebugMonitor::StartCapturer(uint32_t sessionId)
{
    auto it = capturers_.find(sessionId);
    if (it == capturers_.end() || it->second.capturer == nullptr) {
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

bool AudioDebugMonitor::StopCapturer(uint32_t sessionId)
{
    auto it = capturers_.find(sessionId);
    if (it == capturers_.end() || it->second.capturer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "capturer not found, sessionId=" + std::to_string(sessionId));
    }

    const CapturerState state = it->second.capturer->GetStatus();
    if (state != CAPTURER_RUNNING) {
        return PrintErr(CmdRetCode::INVALID_STATE,
            "capturer is not running, sessionId=" + std::to_string(sessionId) +
            ", state=" + CapturerStateToString(state));
    }

    if (!it->second.capturer->Stop()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "capturer stop failed, sessionId=" + std::to_string(sessionId));
    }
    return PrintOk("capturer stopped, sessionId=" + std::to_string(sessionId));
}

bool AudioDebugMonitor::ReleaseCapturer(uint32_t sessionId)
{
    auto it = capturers_.find(sessionId);
    if (it == capturers_.end() || it->second.capturer == nullptr) {
        return PrintErr(CmdRetCode::NOT_FOUND, "capturer not found, sessionId=" + std::to_string(sessionId));
    }

    const CapturerState state = it->second.capturer->GetStatus();
    if (state == CAPTURER_RELEASED) {
        capturers_.erase(it);
        return PrintErr(CmdRetCode::INVALID_STATE,
            "capturer already released, sessionId=" + std::to_string(sessionId));
    }

    if (!it->second.capturer->Release()) {
        return PrintErr(CmdRetCode::CALL_FAILED, "capturer release failed, sessionId=" + std::to_string(sessionId));
    }

    capturers_.erase(it);
    return PrintOk("capturer released, sessionId=" + std::to_string(sessionId));
}

void AudioDebugMonitor::ListCapturers()
{
    std::vector<uint32_t> ids;
    CollectSortedCapturerIds(ids);
    std::cout << "capturer(" << ids.size() << "):" << std::endl;
    for (uint32_t sessionId : ids) {
        const auto it = capturers_.find(sessionId);
        if (it == capturers_.end() || it->second.capturer == nullptr) {
            continue;
        }
        std::cout << "  id=" << sessionId << ", state=" << CapturerStateToString(it->second.capturer->GetStatus())
                  << std::endl;
    }
}

void AudioDebugMonitor::CollectSortedCapturerIds(std::vector<uint32_t> &ids)
{
    ids.clear();
    ids.reserve(capturers_.size());
    for (const auto &[sessionId, entry] : capturers_) {
        (void)entry;
        ids.push_back(sessionId);
    }
    std::sort(ids.begin(), ids.end());
}

bool AudioDebugMonitor::HandleCapturerCommand(const std::vector<std::string> &tokens)
{
    auto options = ParseOptions(tokens, 1);
    if (!NormalizeAndCompleteOptions(options,
        {"-opt", "-id", "-rate", "-format", "-channels", "-sourcetype", "-encoding", "-flag", "-delay"},
        CAPTURER_OPTION_ALIASES)) {
        return false;
    }
    auto itOpt = options.find("-opt");
    const std::string opt = (itOpt == options.end() || itOpt->second.empty()) ? "list" : ToLower(itOpt->second);

    if (opt == "create") {
        std::map<std::string, std::string> orderedOptions(options.begin(), options.end());
        return CreateCapturer(orderedOptions);
    }

    if (opt == "list") {
        ListCapturers();
        return true;
    }

    if (opt != "start" && opt != "stop" && opt != "release") {
        return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported capturer -opt: " + opt);
    }

    std::map<uint32_t, uint32_t> existingIds;
    for (const auto &[sessionId, entry] : capturers_) {
        (void)entry;
        existingIds[sessionId] = sessionId;
    }

    std::vector<uint32_t> targetIds;
    if (!ParseTargetIds(options, targetIds, "capturer", existingIds, "capturer")) {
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

// ----- Debug operations -----

bool AudioDebugMonitor::HandleDebugCommand(const std::vector<std::string> &tokens)
{
    auto options = ParseOptions(tokens, 1);
    if (!NormalizeAndCompleteOptions(options, {"-type", "-id", "-delay"})) {
        return false;
    }
    const std::string type = ToLower(FindOption(options, "-type"));
    const std::string normalizedType = (type.empty() ? "app" : type);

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
    const std::string id = (itId == options.end() ? "all" : ToLower(itId->second));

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

        auto itRenderer = renderers_.find(sessionId);
        if (itRenderer == renderers_.end() || itRenderer->second.renderer == nullptr) {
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

        auto itCapturer = capturers_.find(sessionId);
        if (itCapturer == capturers_.end() || itCapturer->second.capturer == nullptr) {
            return PrintErr(CmdRetCode::NOT_FOUND, "capturer not found, sessionId=" + std::to_string(sessionId));
        }

        const int32_t ret = AudioDebugManager::GetInstance().PrintAudioCapturerDebugInfo(
            reinterpret_cast<uintptr_t>(itCapturer->second.capturer.get()), STDOUT_FILENO);
        return ret == SUCCESS ?
            PrintOk("print capturer debug info success, sessionId=" + std::to_string(sessionId)) :
            PrintErr(CmdRetCode::CALL_FAILED,
                "print capturer debug info failed, sessionId=" + std::to_string(sessionId));
    }

    return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported debug -type: " + normalizedType);
}

// ----- Print & Utility -----

void AudioDebugMonitor::PrintSessionIdList()
{
    std::vector<uint32_t> rendererIds;
    CollectSortedRendererIds(rendererIds);
    std::cout << "--- renderer(" << rendererIds.size() << ") ---" << std::endl;
    for (uint32_t sessionId : rendererIds) {
        const auto it = renderers_.find(sessionId);
        if (it == renderers_.end() || it->second.renderer == nullptr) {
            continue;
        }
        const auto &opts = it->second.options;
        std::cout << "  id=" << sessionId
                  << ", state=" << RendererStateToString(it->second.renderer->GetStatus())
                  << ", rate=" << opts.streamInfo.samplingRate
                  << ", format=" << opts.streamInfo.format
                  << ", channels=" << opts.streamInfo.channels
                  << ", encoding=" << opts.streamInfo.encoding
                  << ", contentType=" << opts.rendererInfo.contentType
                  << ", usage=" << opts.rendererInfo.streamUsage
                  << ", flag=" << opts.rendererInfo.rendererFlags
                  << ", privacyType=" << opts.privacyType
                  << std::endl;
    }

    std::vector<uint32_t> capturerIds;
    CollectSortedCapturerIds(capturerIds);
    std::cout << "--- capturer(" << capturerIds.size() << ") ---" << std::endl;
    for (uint32_t sessionId : capturerIds) {
        const auto it = capturers_.find(sessionId);
        if (it == capturers_.end() || it->second.capturer == nullptr) {
            continue;
        }
        const auto &opts = it->second.options;
        std::cout << "  id=" << sessionId
                  << ", state=" << CapturerStateToString(it->second.capturer->GetStatus())
                  << ", rate=" << opts.streamInfo.samplingRate
                  << ", format=" << opts.streamInfo.format
                  << ", channels=" << opts.streamInfo.channels
                  << ", encoding=" << opts.streamInfo.encoding
                  << ", sourceType=" << opts.capturerInfo.sourceType
                  << ", flag=" << opts.capturerInfo.capturerFlags
                  << std::endl;
    }
}

void AudioDebugMonitor::ReleaseAll()
{
    size_t rendererCount = renderers_.size();
    size_t capturerCount = capturers_.size();

    for (auto &[sessionId, entry] : renderers_) {
        (void)sessionId;
        if (entry.renderer != nullptr) {
            (void)entry.renderer->Release();
        }
    }
    renderers_.clear();

    for (auto &[sessionId, entry] : capturers_) {
        (void)sessionId;
        if (entry.capturer != nullptr) {
            (void)entry.capturer->Release();
        }
    }
    capturers_.clear();

    if (rendererCount > 0 || capturerCount > 0) {
        std::cout << "[OK] released " << rendererCount << " renderer(s), " << capturerCount << " capturer(s)"
                  << std::endl;
    }
}

} // namespace AudioStandard
} // namespace OHOS
