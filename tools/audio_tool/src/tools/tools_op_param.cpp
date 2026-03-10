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
#include <map>

namespace OHOS {
namespace Multimedia {
namespace AudioTool {

using namespace OHOS::AudioStandard;

void ParamRegister()
{
    ToolsOp::Register(ToolsOp {
        {"param", "get"},
        {{"key", false}},
        [](const std::map<std::string, (std::vector<std::string>> &args) -> int {
            auto it = args.find("key");
            if (it == args.end() || it->second.empty()) {
                std::cerr << "error: key parameter is required\n";
                return -1;
            }

            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            std::string value = manager->GetAudioParameter(it->second[0]);
            std::cout << "Parameter value: " << value << "\n";
            return 0;
        }
    });

    ToolsOp::Register(ToolsOp {
        {"param", "set"},
        {{"key", false}, {"value", false}},
        [](const std::map<std::string, std::vector<std::string>> &args) -> int {
            auto keyIt = args.find("key");
            auto valueIt = args.find("value");

            if (keyIt == args.end() || keyIt->second.empty()) {
                std::cerr << "error: key parameter is required\n";
                return -1;
            }
            if (valueIt == args.end() || valueIt->second.empty()) {
                std::cerr << "error: value parameter is required\n";
                return -1;
            }

            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            manager->SetAudioParameter(keyIt->second[0], valueIt->second[0]);
            std::cout << "Set audio parameter successfully\n";
            return 0;
        }
    });
}

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS
