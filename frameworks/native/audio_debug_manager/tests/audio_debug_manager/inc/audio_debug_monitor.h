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

#ifndef AUDIO_DEBUG_MONITOR_H
#define AUDIO_DEBUG_MONITOR_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "audio_capturer.h"
#include "audio_renderer.h"

namespace OHOS {
namespace AudioStandard {

class AudioDebugMonitor {
public:
    static AudioDebugMonitor &GetInstance();

    std::vector<std::string> SplitCommandLine(const std::string &line);
    void PrintHelp(const std::string &topic = "");
    bool HandleCommand(const std::string &line, bool &exitRequested);

    void RunInteractive();
    int RunOnce(const std::string &commandLine);

private:
    AudioDebugMonitor() = default;
    ~AudioDebugMonitor() = default;
    AudioDebugMonitor(const AudioDebugMonitor &) = delete;
    AudioDebugMonitor &operator=(const AudioDebugMonitor &) = delete;

    struct RendererEntry {
        std::unique_ptr<AudioRenderer> renderer;
        AudioRendererOptions options;
    };

    struct CapturerEntry {
        std::unique_ptr<AudioCapturer> capturer;
        AudioCapturerOptions options;
    };

    // Command handlers
    bool HandleRendererCommand(const std::vector<std::string> &tokens);
    bool HandleCapturerCommand(const std::vector<std::string> &tokens);
    bool HandleDebugCommand(const std::vector<std::string> &tokens);
    bool HandleCodeCommand(const std::vector<std::string> &tokens);
    bool HandleShowCommand(const std::vector<std::string> &tokens);

    // Command dispatch helpers
    bool ExtractDelayFromTokens(std::vector<std::string> &tokens, uint32_t &delayMs);
    bool DispatchCommand(const std::vector<std::string> &tokens, bool &exitRequested);

    // Fd parsing helpers
    int32_t ResolveFd(const std::string &fdValue, std::string &outFilePath);
    void PrintFileResult(const std::string &filePath, int32_t fd);

    // Line editing for interactive mode
    std::string ReadLineWithEdit(const std::string &prompt);
    std::string ReadLineWithEditUnix(const std::string &prompt);
    std::string ReadLineWithEditWin32(const std::string &prompt);
    void HandleUnixEscapeSequence(int seq2, std::string &line, size_t &cursorPos);
    void HandleWin32SpecialKey(int ch2, std::string &line, size_t &cursorPos);

    // Renderer operations
    bool CreateRenderer(const std::map<std::string, std::string> &options);
    bool ParseRendererOptions(const std::map<std::string, std::string> &options,
        AudioRendererOptions &rendererOptions);
    bool StartRenderer(uint32_t sessionId);
    bool StopRenderer(uint32_t sessionId);
    bool ReleaseRenderer(uint32_t sessionId);
    void ListRenderers();
    void CollectSortedRendererIds(std::vector<uint32_t> &ids);

    // Capturer operations
    bool CreateCapturer(const std::map<std::string, std::string> &options);
    bool ParseCapturerOptions(const std::map<std::string, std::string> &options,
        AudioCapturerOptions &capturerOptions);
    bool StartCapturer(uint32_t sessionId);
    bool StopCapturer(uint32_t sessionId);
    bool ReleaseCapturer(uint32_t sessionId);
    void ListCapturers();
    void CollectSortedCapturerIds(std::vector<uint32_t> &ids);

    // Code command helpers
    bool HandleCodeRandomRendererDebug();
    bool HandleCodeRandomCapturerDebug();

    // Debug command helpers
    bool HandleDebugRenderer(const std::string &id, int32_t fd);
    bool HandleDebugCapturer(const std::string &id, int32_t fd);

    // Print helpers
    void PrintRendererHelp();
    void PrintCapturerHelp();
    void PrintDebugHelp();
    void PrintCodeHelp();
    void PrintShowHelp();
    void PrintMainHelp();
    void PrintSessionIdList();

    // Cleanup
    void ReleaseAll();

    std::map<uint32_t, RendererEntry> renderers_;
    std::map<uint32_t, CapturerEntry> capturers_;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_DEBUG_MONITOR_H
