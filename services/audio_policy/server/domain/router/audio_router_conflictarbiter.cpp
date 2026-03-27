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
#define LOG_TAG "AudioRouterConflictArbiter"
#endif

#include "audio_router_conflictarbiter.h"
#include "audio_router_center.h"
#include "router_base.h"
#include "audio_pipe_manager.h"
#include "wireless_conflict_handler.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {
void AudioRouterConflictArbiter::StartArbiterContext()
{
    AudioRouterCenter::GetAudioRouterCenter().ClearConflictHandlers();
    FetchOutputDevices();
    FetchInputDevices();
    SelectOptimalWirelessDevice();
    RegisterConflictHandlers();
}

void AudioRouterConflictArbiter::StopArbiterContext()
{
    AudioRouterCenter::GetAudioRouterCenter().ClearConflictHandlers();
    if (wirelessConflictHandler_ != nullptr) {
        wirelessConflictHandler_->ClearSelectedDevices();
    }
    outputStreamDevices_.clear();
    inputStreamDevices_.clear();
}

void AudioRouterConflictArbiter::FetchOutputDevices()
{
    auto outputDescs = AudioPipeManager::GetPipeManager()->GetAllOutputStreamDescs();
    
    for (auto &desc : outputDescs) {
        if (desc == nullptr) {
            continue;
        }
        
        StreamDeviceInfo deviceInfo;
        deviceInfo.uid = desc->callerUid_;
        deviceInfo.sessionId = desc->sessionId_;
        deviceInfo.streamUsage = desc->streamInfo_.streamUsage;
        
        RouterType routerType = ROUTER_TYPE_NONE;
        auto devices = AudioRouterCenter::GetAudioRouterCenter().FetchOutputDevices(
            deviceInfo.streamUsage, deviceInfo.uid, "Arbiter", routerType);
        if (!devices.empty()) {
            deviceInfo.device = devices.front();
        }
        deviceInfo.routerType = routerType;
        
        outputStreamDevices_.push_back(deviceInfo);
    }
}

void AudioRouterConflictArbiter::FetchInputDevices()
{
    auto inputDescs = AudioPipeManager::GetPipeManager()->GetAllInputStreamDescs();
    
    for (auto &desc : inputDescs) {
        if (desc == nullptr) {
            continue;
        }
        
        StreamDeviceInfo deviceInfo;
        deviceInfo.uid = desc->callerUid_;
        deviceInfo.sessionId = desc->sessionId_;
        deviceInfo.sourceType = desc->streamInfo_.sourceType;
        
        RouterType routerType = ROUTER_TYPE_NONE;
        deviceInfo.device = AudioRouterCenter::GetAudioRouterCenter().FetchInputDevice(
            deviceInfo.sourceType, deviceInfo.uid, deviceInfo.sessionId);
        deviceInfo.routerType = routerType;
        
        inputStreamDevices_.push_back(deviceInfo);
    }
}

void AudioRouterConflictArbiter::SelectOptimalWirelessDevice()
{
}

void AudioRouterConflictArbiter::RegisterConflictHandlers()
{
    wirelessConflictHandler_ = std::make_shared<WirelessConflictHandler>();
    RouterBase::RegisterConflictHandler(wirelessConflictHandler_);
}

} // namespace AudioStandard
} // namespace OHOS
