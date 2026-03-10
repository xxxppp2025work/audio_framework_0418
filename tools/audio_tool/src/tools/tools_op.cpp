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
#include "audio_stream_types.h"
#include "audio_device_info.h"

#include <iostream>
#include std::map>
#include <memory>

namespace OHOS {
namespace Multimedia {
namespace AudioTool {

using namespace OHOS::AudioStandard;

std::string ToolsOp::GetName() const
{
    std::string name;
    for (size_t i = 0; i < desc_.opName.size(); ++i) {
        if (i > 0) {
            name += " ";
        }
        name += desc_.opName[i];
    }
    return name;
}

bool ToolsOp::Register(ToolsOp &&op)
{
    opsAvailable_.emplace_back(std::move(op));
    return true;
}

bool ToolsOp::TryMatch(CRefVStrView op) const
{
    if (op.size() != desc_.opName.size()) {
        return false;
    }
    for (size_t i = 0; i < op.size(); ++i) {
        if (op[i] != desc_.opName[i]) {
            return false;
        }
    }
    return true;
}

int ToolsOp::Execute(std::map<std::string, std::vector<std::string>> mapArg) const
{
    return desc_.funcExec(mapArg);
}

std::string VolumeTypeToString(int32_t volumeType)
{
    switch (volumeType) {
        case AudioVolumeType::STREAM_MUSIC:
            return "MUSIC";
        case AudioVolumeType::STREAM_RING:
            return "RING";
        case AudioVolumeType::STREAM_SYSTEM:
            return "SYSTEM";
        case AudioVolumeType::STREAM_VOICE_CALL:
            return "VOICE_CALL";
        case AudioVolumeType::STREAM_ALARM:
            return "ALARM";
        case AudioVolumeType::STREAM_NOTIFICATION:
            return "NOTIFICATION";
        case AudioVolumeType::STREAM_BLUETOOTH_SCO:
            return "BLUETOOTH_SCO";
        case AudioVolumeType::STREAM_ENFORCED_AUDIBLE:
            return "ENFORCED_AUDIBLE";
        case AudioVolumeType::STREAM_DTMF:
            return "DTMF";
        case AudioVolumeType::STREAM_VOICE_COMMUNICATION:
            return "VOICE_COMMUNICATION";
        case AudioVolumeType::STREAM_ACCESSIBILITY:
            return "ACCESSIBILITY";
        case AudioVolumeType::STREAM_ULTRASONIC:
            return "ULTRASONIC";
        case AudioVolumeType::STREAM_ALL:
            return "ALL";
        default:
            return "UNKNOWN";
    }
}

std::string DeviceTypeToString(int32_t deviceType)
{
    switch (deviceType) {
        case DeviceType::DEVICE_TYPE_SPEAKER:
            return "SPEAKER";
        case DeviceType::DEVICE_TYPE_MIC:
            return "MIC";
        case DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP:
            return "BLUETOOTH_A2DP";
        case DeviceType::DEVICE_TYPE_BLUETOOTH_SCO:
            return "BLUETOOTH_SCO";
        case DeviceType::DEVICE_TYPE_USB_ARM:
            return "USB_ARM";
        case DeviceType::DEVICE_TYPE_USB_HEADSET:
            return "USB_HEADSET";
        case DeviceType::DEVICE_TYPE_MAX:
            return "MAX";
        case DeviceType::DEVICE_TYPE_NONE:
            return "NONE";
        default:
            return "UNKNOWN";
    }
}

std::string DeviceRoleToString(int32_t deviceRole)
{
    switch (deviceRole) {
        case DeviceRole::OUTPUT_DEVICE:
            return "OUTPUT";
        case DeviceRole::INPUT_DEVICE:
            return "INPUT";
        default:
            return "UNKNOWN";
    }
}

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS
