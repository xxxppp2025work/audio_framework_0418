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

#ifndef ST_WIRELESS_CONFLICT_HANDLER_H
#define ST_WIRELESS_CONFLICT_HANDLER_H

#include "conflict_handler.h"
#include <unordered_map>
#include <string>

namespace OHOS {
namespace AudioStandard {
class WirelessConflictHandler : public ConflictHandler {
public:
    WirelessConflictHandler() = default;
    ~WirelessConflictHandler() = default;
    bool Detect(const std::shared_ptr<AudioDeviceDescriptor> &device, RouterType routerType) override;
    void SetSelectedDevice(const std::string &macAddress, RouterType routerType);
    void ClearSelectedDevices();

private:
    std::unordered_map<std::string, RouterType> selectedDevices_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // ST_WIRELESS_CONFLICT_HANDLER_H
