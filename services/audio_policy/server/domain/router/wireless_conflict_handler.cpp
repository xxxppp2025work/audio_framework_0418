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
#define LOG_TAG "WirelessConflictHandler"
#endif

#include "wireless_conflict_handler.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {
bool WirelessConflictHandler::IsCallStreamUsage(StreamUsage streamUsage)
{
    return streamUsage == STREAM_USAGE_VOICE_COMMUNICATION ||
           streamUsage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION ||
           streamUsage == STREAM_USAGE_VIDEO_COMMUNICATION ||
           streamUsage == STREAM_USAGE_RINGTONE ||
           streamUsage == STREAM_USAGE_VOICE_RINGTONE;
}

bool WirelessConflictHandler::IsForcedRouterType(RouterType routerType)
{
    return routerType == ROUTER_TYPE_USER_SELECT ||
           routerType == ROUTER_TYPE_APP_SELECT;
}

int WirelessConflictHandler::GetPriority(StreamUsage streamUsage, SourceType sourceType, RouterType routerType, bool isOutput)
{
    if (isOutput && IsCallStreamUsage(streamUsage)) {
        return 5;
    }
    if (!isOutput && IsForcedRouterType(routerType)) {
        return 4;
    }
    if (isOutput && IsForcedRouterType(routerType)) {
        return 3;
    }
    if (isOutput) {
        return 2;
    }
    if (!isOutput) {
        return 1;
    }
    return 0;
}

bool WirelessConflictHandler::Detect(const std::shared_ptr<AudioDeviceDescriptor> &device, RouterType routerType)
{
    if (device == nullptr || device->macAddress_.empty()) {
        return false;
    }
    
    const std::string &mac = device->macAddress_;
    bool isOutputDevice = (device->deviceRole_ == OUTPUT_DEVICE);
    
    for (auto &info : outputStreamDevices_) {
        if (info.device != nullptr && info.device->macAddress_ == mac) {
            int existingPriority = GetPriority(info.streamUsage, SOURCE_TYPE_INVALID, info.routerType, true);
            int currentPriority = GetPriority(STREAM_USAGE_UNKNOWN, SOURCE_TYPE_INVALID, routerType, isOutputDevice);
            if (existingPriority > currentPriority) {
                return true;
            }
        }
    }
    
    for (auto &info : inputStreamDevices_) {
        if (info.device != nullptr && info.device->macAddress_ == mac) {
            int existingPriority = GetPriority(STREAM_USAGE_UNKNOWN, info.sourceType, info.routerType, false);
            int currentPriority = GetPriority(STREAM_USAGE_UNKNOWN, SOURCE_TYPE_INVALID, routerType, isOutputDevice);
            if (existingPriority > currentPriority) {
                return true;
            }
        }
    }
    
    return false;
}

void WirelessConflictHandler::SetSelectedDevices(const std::vector<StreamDeviceInfo> &outputDevices,
    const std::vector<StreamDeviceInfo> &inputDevices)
{
    outputStreamDevices_ = outputDevices;
    inputStreamDevices_ = inputDevices;
}

void WirelessConflictHandler::ClearSelectedDevices()
{
    outputStreamDevices_.clear();
    inputStreamDevices_.clear();
}

} // namespace AudioStandard
} // namespace OHOS
