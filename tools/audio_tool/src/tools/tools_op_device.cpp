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
#include "audio_device_info.h"

#include <iostream>
#include <map>

namespace OHOS {
namespace Multimedia {
namespace AudioTool {

using namespace OHOS::AudioStandard;

static DeviceFlag ParseDeviceFlag(const std::string &flagStr)
{
    if (flagStr == "OUTPUT_DEVICES") return DeviceFlag::OUTPUT_DEVICES_FLAG;
    if (flagStr == "INPUT_DEVICES") return DeviceFlag::INPUT_DEVICES_FLAG;
    if (flagStr == "ALL_DEVICES") return DeviceFlag::ALL_DEVICES_FLAG;
    if (flagStr == "COMMUNICATION_DEVICES") return DeviceFlag::COMMUNICATION_DEVICES_FLAG;
    return DeviceFlag::ALL_DEVICES_FLAG;
}

void DeviceRegister()
{
    ToolsOp::Register(ToolsOp {
        {"device", "list"},
        {{"flag", false}},
        [](const std::map<std::string, std::vector<std::string>> &args) -> int {
            auto it = args.find("flag");
            DeviceFlag flag = DeviceFlag::ALL_DEVICES_FLAG;
            
            if (it != args.end() && !it->second.empty()) {
                flag = ParseDeviceFlag(it->second[0]);
            }

            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices = manager->GetDevices(flag);
            std::cout << "Found " << devices.size() << " device(s):\n";
            
            for (size_t i = 0; i < devices.size(); ++i) {
                auto &dev = devices[i];
                std::cout << "  [" << i << "] ";
                std::cout << "Type: " << DeviceTypeToString(dev->deviceType_) << ", ";
                std::cout << "Role: " << DeviceRoleToString(dev->deviceRole_) << ", ";
                std::cout << "Name: " << dev->deviceName_ << "\n";
            }
            return 0;
        }
    });

    ToolsOp::Register(ToolsOp {
        {"device", "active"},
        {},
        [](const std::map<std::string, std::vector<std::string>> &) -> int {
            AudioSystemManager *manager = AudioSystemManager::GetInstance();
            if (manager == nullptr) {
                std::cerr << "error: failed to get audio system manager\n";
                return -1;
            }

            DeviceType outputDevice = manager->GetActiveOutputDevice();
            DeviceType inputDevice = manager->GetActiveInputDevice();

            std::cout << "Active output device: " << DeviceTypeToString(outputDevice) << "\n";
            std::cout << "Active input device: " << DeviceTypeToString(inputDevice) << "\n";
            return 0;
        }
    });
}

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS
