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
#include <cstdio>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "audio_renderer_log.h"

#ifdef __unix__
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>
#elif _WIN32
#include <conio.h>
#include <io.h>
#include <windows.h>
#define O_WRONLY _O_WRONLY
#define O_CREAT _O_CREAT
#define O_TRUNC _O_TRUNC
#define STDOUT_FILENO 1
#define open _open
#define close _close
#endif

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

// ----- Line editing -----

namespace {
// ASCII control characters
constexpr int ASCII_CTRL_A = 1;   // Move to start
constexpr int ASCII_CTRL_D = 4;   // EOF / exit
constexpr int ASCII_CTRL_E = 5;   // Move to end
constexpr int ASCII_CTRL_K = 11;  // Kill to end
constexpr int ASCII_CTRL_U = 21;  // Kill to start
constexpr int ASCII_ESC = 27;     // Escape sequence prefix
constexpr int ASCII_BACKSPACE = 8;
constexpr int ASCII_DEL = 127;    // DEL / Backspace on some terminals
constexpr int ASCII_PRINTABLE_MIN = 32;
constexpr int ASCII_PRINTABLE_MAX = 126;

// ANSI CSI sequence codes (after ESC [)
constexpr int CSI_LEFT = 68;
constexpr int CSI_RIGHT = 67;
constexpr int CSI_HOME = 72;
constexpr int CSI_END = 70;
constexpr int CSI_DELETE_PREFIX = 51;
constexpr int CSI_DELETE_SUFFIX = 126;
constexpr int CSI_PREFIX = 91;

// Windows virtual key codes
constexpr int WIN_SPECIAL_KEY = 224;
constexpr int WIN_LEFT = 75;
constexpr int WIN_RIGHT = 77;
constexpr int WIN_HOME = 71;
constexpr int WIN_END = 79;
constexpr int WIN_DELETE = 83;
} // namespace

void AudioDebugMonitor::HandleUnixEscapeSequence(int seq2, std::string &line, size_t &cursorPos)
{
    if (seq2 == CSI_LEFT && cursorPos > 0) {
        cursorPos--;
        std::cout << "\033[D" << std::flush;
    } else if (seq2 == CSI_RIGHT && cursorPos < line.size()) {
        cursorPos++;
        std::cout << "\033[C" << std::flush;
    } else if (seq2 == CSI_HOME) {
        cursorPos = 0;
        std::cout << "\033[1G" << std::flush;
    } else if (seq2 == CSI_END) {
        cursorPos = line.size();
        std::cout << "\033[" << (cursorPos + 1) << "G" << std::flush;
    } else if (seq2 == CSI_DELETE_PREFIX) {
        int seq3 = getchar();
        if (seq3 == CSI_DELETE_SUFFIX && cursorPos < line.size()) {
            line.erase(cursorPos, 1);
            std::cout << line << " \033[K";
            std::cout << "\033[" << (cursorPos + 1) << "G" << std::flush;
        }
    }
}

std::string AudioDebugMonitor::ReadLineWithEditUnix(const std::string &prompt)
{
    std::cout << prompt << std::flush;
    std::string line;
    struct termios origTermios;
    struct termios rawTermios;
    if (tcgetattr(STDIN_FILENO, &origTermios) != 0) {
        std::getline(std::cin, line);
        return line;
    }
    rawTermios = origTermios;
    rawTermios.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    rawTermios.c_cc[VMIN] = 1;
    rawTermios.c_cc[VTIME] = 0;
    (void)tcsetattr(STDIN_FILENO, TCSANOW, &rawTermios);

    size_t cursorPos = 0;
    while (true) {
        int ch = getchar();
        if (ch == '\n' || ch == '\r') {
            line.push_back('\n');
            std::cout << '\n' << std::flush;
            break;
        } else if (ch == ASCII_DEL || ch == ASCII_BACKSPACE) {
            if (cursorPos > 0) {
                line.erase(cursorPos - 1, 1);
                cursorPos--;
                std::cout << "\033[" << (cursorPos + 1) << "G" << line << " \033[K";
                if (cursorPos < line.size()) {
                    std::cout << "\033[" << (cursorPos + 1) << "G";
                }
                std::cout << std::flush;
            }
        } else if (ch == ASCII_CTRL_D) {
            if (line.empty()) {
                (void)tcsetattr(STDIN_FILENO, TCSANOW, &origTermios);
                return "";
            }
        } else if (ch == ASCII_CTRL_A) {
            cursorPos = 0;
            std::cout << "\033[1G" << std::flush;
        } else if (ch == ASCII_CTRL_E) {
            cursorPos = line.size();
            std::cout << "\033[" << (cursorPos + 1) << "G" << std::flush;
        } else if (ch == ASCII_CTRL_K) {
            line.erase(cursorPos);
            std::cout << "\033[K" << std::flush;
        } else if (ch == ASCII_CTRL_U) {
            std::cout << "\033[1G\033[K" << line << std::flush;
            line.erase(0, cursorPos);
            cursorPos = 0;
            std::cout << "\033[1G" << line << "\033[" << (cursorPos + 1) << "G" << std::flush;
        } else if (ch == ASCII_ESC) {
            int seq1 = getchar();
            int seq2 = getchar();
            if (seq1 == CSI_PREFIX) {
                HandleUnixEscapeSequence(seq2, line, cursorPos);
            }
        } else if (ch >= ASCII_PRINTABLE_MIN && ch <= ASCII_PRINTABLE_MAX) {
            line.insert(cursorPos, 1, static_cast<char>(ch));
            cursorPos++;
            std::cout << line.substr(cursorPos - 1)
                      << "\033[" << ((line.size() - cursorPos) + 1) << "D" << std::flush;
        }
    }
    (void)tcsetattr(STDIN_FILENO, TCSANOW, &origTermios);
    if (!line.empty() && line.back() == '\n') {
        line.pop_back();
    }
    return line;
}

void AudioDebugMonitor::HandleWin32SpecialKey(int ch2, std::string &line, size_t &cursorPos)
{
    if (ch2 == WIN_LEFT && cursorPos > 0) {
        cursorPos--;
        std::cout << "\033[D" << std::flush;
    } else if (ch2 == WIN_RIGHT && cursorPos < line.size()) {
        cursorPos++;
        std::cout << "\033[C" << std::flush;
    } else if (ch2 == WIN_HOME) {
        cursorPos = 0;
        std::cout << "\033[1G" << std::flush;
    } else if (ch2 == WIN_END) {
        cursorPos = line.size();
        std::cout << "\033[" << (cursorPos + 1) << "G" << std::flush;
    } else if (ch2 == WIN_DELETE && cursorPos < line.size()) {
        line.erase(cursorPos, 1);
        std::cout << line << " \033[K";
        std::cout << "\033[" << (cursorPos + 1) << "G" << std::flush;
    }
}

std::string AudioDebugMonitor::ReadLineWithEditWin32(const std::string &prompt)
{
    std::cout << prompt << std::flush;
    std::string line;
    size_t cursorPos = 0;
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    while (true) {
        int ch = _getch();
        if (ch == '\r') {
            std::cout << '\n' << std::flush;
            break;
        } else if (ch == ASCII_BACKSPACE) {
            if (cursorPos > 0) {
                line.erase(cursorPos - 1, 1);
                cursorPos--;
                CONSOLE_SCREEN_BUFFER_INFO csbi;
                GetConsoleScreenBufferInfo(hConsole, &csbi);
                COORD coord = {static_cast<SHORT>(csbi.dwCursorPosition.X - 1), csbi.dwCursorPosition.Y};
                SetConsoleCursorPosition(hConsole, coord);
                std::cout << line << " " << std::flush;
                SHORT newX = static_cast<SHORT>(csbi.dwCursorPosition.X - 1 + static_cast<SHORT>(cursorPos));
                SetConsoleCursorPosition(hConsole, {newX, csbi.dwCursorPosition.Y});
            }
        } else if (ch == WIN_SPECIAL_KEY || ch == 0) {
            int ch2 = _getch();
            HandleWin32SpecialKey(ch2, line, cursorPos);
        } else if (ch == ASCII_CTRL_A) {
            cursorPos = 0;
            std::cout << "\033[1G" << std::flush;
        } else if (ch == ASCII_CTRL_E) {
            cursorPos = line.size();
            std::cout << "\033[" << (cursorPos + 1) << "G" << std::flush;
        } else if (ch == ASCII_CTRL_K) {
            line.erase(cursorPos);
            std::cout << "\033[K" << std::flush;
        } else if (ch == ASCII_CTRL_U) {
            line.erase(0, cursorPos);
            cursorPos = 0;
            std::cout << "\r" << prompt << line << "\033[K\033[1G" << prompt << line;
            std::cout << "\033[" << (cursorPos + prompt.size() + 1) << "G" << std::flush;
        } else if (ch >= ASCII_PRINTABLE_MIN) {
            line.insert(cursorPos, 1, static_cast<char>(ch));
            cursorPos++;
            std::cout << line.substr(cursorPos - 1)
                      << "\033[" << ((line.size() - cursorPos) + 1) << "D" << std::flush;
        }
    }
    return line;
}

std::string AudioDebugMonitor::ReadLineWithEdit(const std::string &prompt)
{
#ifdef __unix__
    return ReadLineWithEditUnix(prompt);
#elif _WIN32
    return ReadLineWithEditWin32(prompt);
#else
    std::string line;
    std::getline(std::cin, line);
    return line;
#endif
}

// ----- Fd helpers -----

int32_t AudioDebugMonitor::ResolveFd(const std::string &fdValue, std::string &outFilePath)
{
    outFilePath.clear();
    if (fdValue.empty()) {
        return STDOUT_FILENO;
    }
    if (ToLower(fdValue) == "log") {
        return -1; // fd < 0 means log to hilog
    }
    if (fdValue.find("file:") == 0 || fdValue.find("FILE:") == 0) {
        std::string filePath = fdValue.substr(5); // skip "file:"
        if (filePath.empty()) {
            return STDOUT_FILENO;
        }
        int32_t fd = static_cast<int32_t>(open(filePath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644));
        if (fd < 0) {
            PrintErr(CmdRetCode::CALL_FAILED, "cannot open file: " + filePath);
            return STDOUT_FILENO;
        }
        outFilePath = filePath;
        return fd;
    }
    // Try as numeric fd
    int32_t numFd = 0;
    if (ParseInt32(fdValue, numFd)) {
        return numFd;
    }
    return STDOUT_FILENO;
}

void AudioDebugMonitor::PrintFileResult(const std::string &filePath, int32_t fd)
{
    if (filePath.empty() || fd < 0) {
        return;
    }
    // Close the file fd we opened
    (void)close(fd);
    // Read and print file content
    std::ifstream ifs(filePath);
    if (!ifs.is_open()) {
        std::cout << "[file] " << filePath << " (cannot re-read)" << std::endl;
        return;
    }
    std::cout << "[file] path: " << filePath << std::endl;
    std::cout << "[file] content:" << std::endl;
    std::cout << "--------" << std::endl;
    std::string fileLine;
    while (std::getline(ifs, fileLine)) {
        std::cout << fileLine << std::endl;
    }
    std::cout << "--------" << std::endl;
}

// ----- Help -----

void AudioDebugMonitor::PrintMainHelp()
{
    std::cout << "AudioDebug Monitor - interactive debug terminal" << std::endl;
    std::cout << "Commands: renderer | capturer | debug | show | code | list | help | exit" << std::endl;
    std::cout << "Output format: [OK] or [ERR][code]" << std::endl;
    std::cout << "Option prefix auto-complete: -chan => -channels" << std::endl;
    std::cout << "Enum values accept name or number: -format s16le | -format 1" << std::endl;
    std::cout << "Multi-command: separate with ',' or ';'  e.g. code 1; code 2" << std::endl;
    std::cout << "Delay: -delay <ms>  e.g. renderer -opt start -id 1 -delay 500" << std::endl;
    std::cout << "Line editing: Left/Right/Home/End, Ctrl+A/E, Ctrl+K kill-to-end, "
              << "Ctrl+U kill-to-start" << std::endl;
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
    std::cout << "  renderer -opt create -rate 48000 -format s16le -channels stereo "
              << "-usage media -flag normal" << std::endl;
    std::cout << "  renderer -opt start -id 1234" << std::endl;
    std::cout << "  renderer -opt stop -id 1234" << std::endl;
    std::cout << "  renderer -opt release -id 1234" << std::endl;
    std::cout << "  renderer -opt start -id all" << std::endl;
    std::cout << "  capturer -opt create -sourceType mic" << std::endl;
    std::cout << "  capturer -opt stop -id all" << std::endl;
    std::cout << "  debug -type renderer -id 1234" << std::endl;
    std::cout << "  debug -type app" << std::endl;
    std::cout << "  show renderer -id 1234" << std::endl;
    std::cout << "  show app" << std::endl;
    std::cout << "  show capturer -fd log" << std::endl;
    std::cout << "  show loopback -fd file:/tmp/debug.txt" << std::endl;
    std::cout << "  list" << std::endl;
    std::cout << "  help renderer | help capturer | help debug | help show | help code" << std::endl;
}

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
    if (loweredTopic == "show") {
        PrintShowHelp();
        return;
    }
    if (loweredTopic == "code") {
        PrintCodeHelp();
        return;
    }
    PrintMainHelp();
}

void AudioDebugMonitor::PrintRendererHelp()
{
    std::cout << "renderer commands:" << std::endl;
    std::cout << "  renderer -opt create [-rate 48000] [-format s16le] [-channels stereo]" << std::endl;
    std::cout << "                       [-contentType unknown] [-usage media] [-streamType default]" << std::endl;
    std::cout << "                       [-encoding pcm] [-flag normal] "
              << "[-privacyType public] [-delay <ms>]" << std::endl;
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
    std::cout << "  debug -type app [-fd <fdValue>] [-delay <ms>]" << std::endl;
    std::cout << "  debug -type renderer [-id <sessionId>|all] [-fd <fdValue>] [-delay <ms>]" << std::endl;
    std::cout << "  debug -type capturer [-id <sessionId>|all] [-fd <fdValue>] [-delay <ms>]" << std::endl;
    std::cout << "  debug -type loopback [-fd <fdValue>] [-delay <ms>]" << std::endl;
    std::cout << "  note: -id omitted means all" << std::endl;
    std::cout << "  -fd values:" << std::endl;
    std::cout << "    <number>    Use specified fd (e.g. -fd 3)" << std::endl;
    std::cout << "    file:<path> Write to file, print path & content after "
              << "(e.g. -fd file:/tmp/debug.txt)" << std::endl;
    std::cout << "    log         Print to hilog (fd=-1)" << std::endl;
    std::cout << "    (omitted)   Default: output to stdout" << std::endl;
}

void AudioDebugMonitor::PrintShowHelp()
{
    std::cout << "show commands (shortcut for debug -type):" << std::endl;
    std::cout << "  show app                          Same as: debug -type app" << std::endl;
    std::cout << "  show renderer [-id <sessionId>]   Same as: debug -type renderer -id ..." << std::endl;
    std::cout << "  show capturer [-id <sessionId>]   Same as: debug -type capturer -id ..." << std::endl;
    std::cout << "  show loopback                     Same as: debug -type loopback" << std::endl;
    std::cout << "  All show commands also support -fd and -delay options" << std::endl;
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
    if (cmd == "show") {
        return HandleShowCommand(tokens);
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
        std::string line = ReadLineWithEdit("AudioDebugMonitor> ");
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
constexpr size_t MIN_SHOW_TOKENS = 2;
}

bool AudioDebugMonitor::HandleCodeRandomRendererDebug()
{
    if (renderers_.empty()) {
        return PrintErr(CmdRetCode::NOT_FOUND, "no renderer exists");
    }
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
        it->second.renderer->GetRendererDebugKey(), STDOUT_FILENO);
    return ret == SUCCESS ?
        PrintOk("print renderer debug info success, sessionId=" + std::to_string(sessionId)) :
        PrintErr(CmdRetCode::CALL_FAILED,
            "print renderer debug info failed, sessionId=" + std::to_string(sessionId));
}

bool AudioDebugMonitor::HandleCodeRandomCapturerDebug()
{
    if (capturers_.empty()) {
        return PrintErr(CmdRetCode::NOT_FOUND, "no capturer exists");
    }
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
        it->second.capturer->GetCapturerDebugKey(), STDOUT_FILENO);
    return ret == SUCCESS ?
        PrintOk("print capturer debug info success, sessionId=" + std::to_string(sessionId)) :
        PrintErr(CmdRetCode::CALL_FAILED,
            "print capturer debug info failed, sessionId=" + std::to_string(sessionId));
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
            std::map<std::string, std::string> emptyOpts;
            return CreateRenderer(emptyOpts);
        }
        case CODE_CREATE_CAPTURER: {
            std::map<std::string, std::string> emptyOpts;
            return CreateCapturer(emptyOpts);
        }
        case CODE_RELEASE_ALL:
            ReleaseAll();
            return PrintOk("all streams released");
        case CODE_RANDOM_RENDERER_DEBUG:
            return HandleCodeRandomRendererDebug();
        case CODE_ALL_RENDERER_DEBUG:
            if (renderers_.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no renderer exists");
            }
            return AudioDebugManager::GetInstance().PrintAllAudioRenderersDebugInfo(STDOUT_FILENO) == SUCCESS ?
                PrintOk("print all renderer debug info success") :
                PrintErr(CmdRetCode::CALL_FAILED, "print all renderer debug info failed");
        case CODE_RANDOM_CAPTURER_DEBUG:
            return HandleCodeRandomCapturerDebug();
        case CODE_ALL_CAPTURER_DEBUG:
            if (capturers_.empty()) {
                return PrintErr(CmdRetCode::NOT_FOUND, "no capturer exists");
            }
            return AudioDebugManager::GetInstance().PrintAllAudioCapturersDebugInfo(STDOUT_FILENO) == SUCCESS ?
                PrintOk("print all capturer debug info success") :
                PrintErr(CmdRetCode::CALL_FAILED, "print all capturer debug info failed");
        case CODE_APP_DEBUG: {
            const int32_t ret = AudioDebugManager::GetInstance().PrintAppAudioDebugInfo(STDOUT_FILENO);
            return ret == SUCCESS ? PrintOk("print app debug info success") :
                PrintErr(CmdRetCode::CALL_FAILED, "print app debug info failed");
        }
        default:
            return PrintErr(CmdRetCode::UNSUPPORTED,
                "unsupported code: " + std::to_string(codeNum) + " (1-8)");
    }
}

// ----- Renderer operations -----

namespace {
bool ParseStreamInfoOptions(const std::map<std::string, std::string> &options,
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
    return true;
}

bool ParseRendererInfoOptions(const std::map<std::string, std::string> &options,
    AudioRendererOptions &rendererOptions)
{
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
} // namespace

bool AudioDebugMonitor::ParseRendererOptions(const std::map<std::string, std::string> &options,
    AudioRendererOptions &rendererOptions)
{
    if (!ParseStreamInfoOptions(options, rendererOptions)) {
        return false;
    }
    if (!ParseRendererInfoOptions(options, rendererOptions)) {
        return false;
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

bool AudioDebugMonitor::HandleDebugRenderer(const std::string &id, int32_t fd)
{
    if (id.empty() || id == "all") {
        const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioRenderersDebugInfo(fd);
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
        itRenderer->second.renderer->GetRendererDebugKey(), fd);
    return ret == SUCCESS ?
        PrintOk("print renderer debug info success, sessionId=" + std::to_string(sessionId)) :
        PrintErr(CmdRetCode::CALL_FAILED,
            "print renderer debug info failed, sessionId=" + std::to_string(sessionId));
}

bool AudioDebugMonitor::HandleDebugCapturer(const std::string &id, int32_t fd)
{
    if (id.empty() || id == "all") {
        const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioCapturersDebugInfo(fd);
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
        itCapturer->second.capturer->GetCapturerDebugKey(), fd);
    return ret == SUCCESS ?
        PrintOk("print capturer debug info success, sessionId=" + std::to_string(sessionId)) :
        PrintErr(CmdRetCode::CALL_FAILED,
            "print capturer debug info failed, sessionId=" + std::to_string(sessionId));
}

bool AudioDebugMonitor::HandleDebugCommand(const std::vector<std::string> &tokens)
{
    auto options = ParseOptions(tokens, 1);
    if (!NormalizeAndCompleteOptions(options, {"-type", "-id", "-fd", "-delay"})) {
        return false;
    }

    // Resolve fd
    std::string fdValue = FindOption(options, "-fd");
    std::string outFilePath;
    int32_t fd = ResolveFd(fdValue, outFilePath);
    bool isFileFd = !outFilePath.empty();

    const std::string type = ToLower(FindOption(options, "-type"));
    const std::string normalizedType = (type.empty() ? "app" : type);
    bool result = false;

    if (normalizedType == "app") {
        const int32_t ret = AudioDebugManager::GetInstance().PrintAppAudioDebugInfo(fd);
        result = (ret == SUCCESS);
        if (result) {
            PrintOk("print app debug info success");
        } else {
            PrintErr(CmdRetCode::CALL_FAILED, "print app debug info failed");
        }
    } else if (normalizedType == "loopback") {
        const int32_t ret = AudioDebugManager::GetInstance().PrintAllAudioLoopbacksDebugInfo(fd);
        result = (ret == SUCCESS);
        if (result) {
            PrintOk("print loopback debug info success");
        } else {
            PrintErr(CmdRetCode::CALL_FAILED, "print loopback debug info failed");
        }
    } else {
        auto itId = options.find("-id");
        const std::string id = (itId == options.end() ? "all" : ToLower(itId->second));
        if (normalizedType == "renderer") {
            result = HandleDebugRenderer(id, fd);
        } else if (normalizedType == "capturer") {
            result = HandleDebugCapturer(id, fd);
        } else {
            return PrintErr(CmdRetCode::UNSUPPORTED, "unsupported debug -type: " + normalizedType);
        }
    }

    if (isFileFd) {
        PrintFileResult(outFilePath, fd);
    }
    return result;
}

bool AudioDebugMonitor::HandleShowCommand(const std::vector<std::string> &tokens)
{
    // show <type> [options] => debug -type <type> [options]
    if (tokens.size() < MIN_SHOW_TOKENS) {
        return PrintErr(CmdRetCode::INVALID_ARGS,
            "show requires a type: show app|renderer|capturer|loopback");
    }

    // Build equivalent debug command tokens
    std::vector<std::string> debugTokens;
    debugTokens.push_back("debug");
    debugTokens.push_back("-type");
    debugTokens.push_back(tokens[1]); // type
    // Pass remaining options
    for (size_t i = 2; i < tokens.size(); ++i) {
        debugTokens.push_back(tokens[i]);
    }

    return HandleDebugCommand(debugTokens);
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
