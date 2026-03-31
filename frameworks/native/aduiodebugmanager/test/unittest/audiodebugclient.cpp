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

#include <cstdlib>
#include <iostream>
#include <string>

#include "audio_debug_manager.h"

using namespace OHOS::AudioStandard;

namespace {
void PrintHelp()
{
    std::cout << "Usage:\n"
              << "  audiodebugclient show-app [fd]\n"
              << "  audiodebugclient show-renderers [fd]\n"
              << "  audiodebugclient show-capturers [fd]\n"
              << "  audiodebugclient show-loopbacks [fd]\n";
}

int32_t ParseFd(int argc, char *argv[])
{
    if (argc < 3) {
        return -1;
    }
    return static_cast<int32_t>(std::strtol(argv[2], nullptr, 10));
}
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        PrintHelp();
        return 1;
    }

    const std::string command = argv[1];
    const int32_t fd = ParseFd(argc, argv);
    auto &manager = AudioDebugManager::GetInstance();
    bool result = false;

    if (command == "show-app") {
        result = manager.ShowAppAudioDebugInfo(fd);
    } else if (command == "show-renderers") {
        result = manager.ShowAllAudioRenderersDebugInfo(fd);
    } else if (command == "show-capturers") {
        result = manager.ShowAllAudioCapturersDebugInfo(fd);
    } else if (command == "show-loopbacks") {
        result = manager.ShowAllAudioLoopbacksDebugInfo(fd);
    } else {
        PrintHelp();
        return 1;
    }

    std::cout << (result ? "SUCCESS" : "FAILED") << std::endl;
    return result ? 0 : 2;
}
