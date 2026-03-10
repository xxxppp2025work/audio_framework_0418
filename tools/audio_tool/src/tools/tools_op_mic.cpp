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
#include "audio_errors.h"

#include <iostream>
#include <map>

namespace OHOS {
namespace Multimedia {
namespace AudioTool {

using namespace OHOS::AudioStandard;

void MicRegister()
{
    ToolsOp::Register(ToolsOp {
        {"mic", "mute"},
        {{"mute", false}},
        [](const std::map<std::string, std::vector<std::string>> &args) -> int {
            auto it = args.find("mute");
            if (it == args.end() || it->second.empty()) {
                std::cerr << "error: mute parameter is required\n";
                return -1;
            }

            bool isMuted = (it->second[0] == "true");

            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            int32_t result = manager->SetMicrophoneMute(isMuted);
            if (result == SUCCESS) {
                std::cout << "Set microphone mute successfully\n";
               aresult 0;
            } else {
                std::cerr << "error: failed to set microphone mute, error code: " << result << "\n";
                return -1;
            }
        }
    });

    ToolsOp::Register(ToolsOp {
        {"mic", "status"},
        {},
        [](const std::map<std::string, std::vector<std::string>> &) -> int {
            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            bool isMuted = manager->IsMicrophoneMute();
            std::cout << "Microphone mute state: " << (isMuted ? "true" : "false") << "\n";
            return 0;
        }
    });
}

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS
