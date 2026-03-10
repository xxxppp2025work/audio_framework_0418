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

static AudioVolumeType ParseVolumeType(const std::string &typeStr)
{
    if (typeStr == "MUSIC") return AudioVolumeType::STREAM_MUSIC;
    if (typeStr == "RING") return AudioVolumeType::STREAM_RING;
    if (typeStr == "SYSTEM") return AudioVolumeType::STREAM_SYSTEM;
    if (typeStr == "VOICE_CALL") return AudioVolumeType::STREAM_VOICE_CALL;
    if (typeStr == "ALARM") return AudioVolumeType::STREAM_ALARM;
    if (typeStr == "NOTIFICATION") return AudioVolumeType::STREAM_NOTIFICATION;
    if (typeStr == "BLUETOOTH_SCO") return AudioVolumeType::STREAM_BLUETOOTH_SCO;
    if (typeStr == "VOICE_COMMUNICATION") return AudioVolumeType::STREAM_VOICE_COMMUNICATION;
    if (typeStr == "ACCESSIBILITY") return AudioVolumeType::STREAM_ACCESSIBILITY;
    if (typeStr == "ULTRASONIC") return AudioVolumeType::STREAM_ULTRASONIC;
    return AudioVolumeType::STREAM_MUSIC;
}

void MuteRegister()
{
    ToolsOp::Register(ToolsOp {
        {"mute", "get"},
        {{"type", false}},
        [](const std::map<std::string, std::vector<std::string>> &args) -> int {
            auto it = args.find("type");
            if (it == args.end() || it->second.empty()) {
                std::cerr << "error: type parameter is required\n";
                return -1;
            }

            AudioVolumeType volumeType = ParseVolumeType(it->second[0]);
            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            bool isMuted = manager->IsStreamMute(volumeType);
            std::cout << "Mute state: " << (isMuted ? "true" : "false") << "\n";
            return 0;
        }
    });

    ToolsOp::Register(ToolsOp {
        {"mute", "set"},
        {{"type", false}, {"mute", false}},
        [](const std::map<std::string, std::vector<std::string>> &args) -> int {
            auto typeIt = args.find("type");
            auto muteIt = args.find("mute");

            if (typeIt == args.end() || typeIt->second.empty()) {
                std::cerr << "error: type parameter is required\n";
                return -1;
            }
            if (muteIt == args.end() || muteIt->second.empty()) {
                std::cerr << "error: mute parameter is required\n";
                return -1;
            }

            AudioVolumeType volumeType = ParseVolumeType(typeIt->second[0]);
            bool isMuted = (muteIt->second[0] == "true");

            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            int32_t result = manager->SetMute(volumeType, isMuted);
            if (result == SUCCESS) {
                std::cout << "Set mute state successfully\n";
                return 0;
            } else {
                std::cerr << "error: failed to set mute state, error code: " << result << "\n";
                return -1;
            }
        }
    });
}

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS
