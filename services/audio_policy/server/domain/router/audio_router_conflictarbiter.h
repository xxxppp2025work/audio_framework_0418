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

#ifndef ST_AUDIO_ROUTER_CONFLICT_ARBITER_H
#define ST_AUDIO_ROUTER_CONFLICT_ARBITER_H

#include <vector>
#include <memory>
#include <string>
#include <unordered_map>
#include "audio_pipe_manager.h"
#include "audio_device_descriptor.h"
#include "audio_info.h"
#include "wireless_conflict_handler.h"

namespace OHOS {
namespace AudioStandard {
class AudioRouterConflictArbiter {
public:
    AudioRouterConflictArbiter() {};
    ~AudioRouterConflictArbiter() {};
    void StartArbiterContext();
    void StopArbiterContext();

private:
    void FetchOutputDevices();
    void FetchInputDevices();
    void SelectOptimalWirelessDevice();
    void RegisterConflictHandlers();
    std::shared_ptr<WirelessConflictHandler> wirelessConflictHandler_;
    struct StreamDeviceInfo {
        int32_t uid;
        uint32_t sessionId;
        StreamUsage streamUsage;
        SourceType sourceType;
        std::shared_ptr<AudioDeviceDescriptor> device;
        RouterType routerType;
    };
    std::vector<StreamDeviceInfo> outputStreamDevices_;
    std::vector<StreamDeviceInfo> inputStreamDevices_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // ST_AUDIO_ROUTER_CONFLICT_ARBITER_H
