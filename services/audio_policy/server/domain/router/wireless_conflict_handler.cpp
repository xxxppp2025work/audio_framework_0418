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
bool WirelessConflictHandler::Detect(const std::shared_ptr<AudioDeviceDescriptor> &device, RouterType routerType)
{
    if (device == nullptr || device->macAddress_.empty()) {
        return false;
    }

    auto it = selectedDevices_.find(device->macAddress_);
    if (it == selectedDevices_.end()) {
        return false;
    }

    return it->second != routerType;
}

void WirelessConflictHandler::SetSelectedDevice(const std::string &macAddress, RouterType routerType)
{
    if (!macAddress.empty()) {
        selectedDevices_[macAddress] = routerType;
    }
}

void WirelessConflictHandler::ClearSelectedDevices()
{
    selectedDevices_.clear();
}

} // namespace AudioStandard
} // namespace OHOS
