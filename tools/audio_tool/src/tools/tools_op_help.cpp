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

#include "audio_tool.h"
#include "audio_system_manager.h"

#include <iostream>

namespace OHOS {
namespace Multimedia {
namespace AudioTool {

using namespace OHOS::AudioStandard;

void HelpRegister()
{
    ToolsOp::Register(ToolsOp {
        {"help"},
        {},
        [](const std::map<std::string, std::vector<std::string>> &) -> int {
            std::cout << "Audio Tool - Command line tool for audio management\n\n";
            std::cout << "Available commands:\n";
            std::cout << "  help                    Show this help message\n";
            std::cout << "  volume                  Volume management\n";
            std::cout << "    get                    Get volume level\n";
            std::cout << "    set                    Set volume level\n";
            std::cout << "    max                    Get max volume level\n";
            std::cout << "    min                    Get min volume level\n";
            std::cout << "  mute                    Mute management\n";
            std::cout << "    get                    Get mute state\n";
            std::cout << "    set                    Set mute state\n";
            std::cout << "  device                  Device management\n";
            std::cout << "    list                   List devices\n";
            std::cout << "    active                 Get active device\n";
            std::cout << "  mic                     Microphone management\n";
            std::cout << "    mute                   Set microphone mute\n";
            std::cout << "  ringer                  Ringer mode management\n";
            std::cout << "    get                    Get ringer mode\n";
            std::cout << "    set                    Set ringer mode\n";
            std::cout << "  param                   Audio parameter management\n";
            std::cout << "    get                    Get audio parameter\n";
            std::cout << "    set                    Set audio parameter\n";
            std::cout << "\nExamples:\n";
            std::cout << "  audio_tool help\n";
            std::cout << "  audio_tool volume get --type MUSIC\n";
            std::cout << "  audio_tool volume set --type MUSIC --level 10\n";
            std::cout << "  audio_tool mute set --type MUSIC --mute true\n";
            std::cout << "  audio_tool device list --flag OUTPUT_DEVICES\n";
            std::cout << "  audio_tool mic mute --mute true\n";
            std::cout << "  audio_tool ringer get\n";
            std::cout << "  audio_tool param get --key param_key\n";
            return 0;
        }
    });
}

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS
