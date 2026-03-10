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

static AudioRingerMode ParseRingerMode(const std::string &modeStr)
{
    if (modeStr == "SILENT") return AudioRingerMode::RINGER_MODE_SILENT;
    if (modeStr == "VIBRATE") return AudioRingerMode::RINGER_MODE_VIBRATE;
    if (modeStr == "NORMAL") return AudioRingerMode::RINGER_MODE_NORMAL;
    return AudioRingerMode::RINGER_MODE_NORMAL;
}

static std::string RingerModeToString(AudioRingerMode mode)
{
    switch (mode) {
        case AudioRingerMode::RINGER_MODE_SILENT:
            return "SILENT";
        case AudioRingerMode::RINGER_MODE_VIBRATE:
            return "VIBRATE";
        case AudioRingerMode::RINGER_MODE_NORMAL:
            return "NORMAL";
        default:
            return "UNKNOWN";
    }
}

void RingerRegister()
{
    ToolsOp::Register(ToolsOp {
        {"ringer", "get"},
        {},
        [](const std::map<std::string, std::vector<std::string>> &) -> int {
            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            AudioRingerMode mode = manager->GetRingerMode();
            std::cout << "Ringer mode: " << RingerModeToString(mode) << "\n";
            return 0;
        }
    });

    ToolsOp::Register(ToolsOp {
        {"ringer", "set"},
        {{"mode", false}},
        [](const std::map<std::string, std::vector<std::string>> &args) -> int {
            auto it = args.find("mode");
            if (it == args.end() || it->second.empty()) {
                std::cerr << "error: mode parameter is required\n";
                return -1;
            }

            AudioRingerMode mode = ParseRingerMode(it->second[0]);

            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            int32_t result = manager->SetRingerMode(mode);
            if (result == SUCCESS) {
                std::cout << "Set ringer mode successfully\n";
                return 0;
            } else {
                std::cerr << "error: failed to set ringer mode, error code: " << result << "\n";
                return -1;
            }
        }
    });
}

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS
