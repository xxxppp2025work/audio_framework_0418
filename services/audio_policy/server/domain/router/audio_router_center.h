/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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

#ifndef ST_AUDIO_ROUTER_CENTER_H
#define ST_AUDIO_ROUTER_CENTER_H

#include "router_base.h"
#include "user_select_router.h"
#include "privacy_priority_router.h"
#include "public_priority_router.h"
#include "package_filter_router.h"
#include "stream_filter_router.h"
#include "cockpit_phone_router.h"
#include "pair_device_router.h"
#include "default_router.h"
#include "audio_stream_collector.h"
#include "audio_strategy_router_parser.h"
#include "audio_usage_strategy_parser.h"
#include "audio_policy_dump.h"

namespace OHOS {
namespace AudioStandard {

class AudioPolicyDump;

class AudioRouterCenter {
public:
    static AudioRouterCenter& GetAudioRouterCenter()
    {
        static AudioRouterCenter audioRouterCenter;
        return audioRouterCenter;
    }
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> FetchOutputDevices(StreamUsage streamUsage,
        int32_t clientUID, std::string caller, const RouterType &bypassType = RouterType::ROUTER_TYPE_NONE,
        AudioPrivacyType privacyType = PRIVACY_TYPE_PUBLIC);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> FetchDupDevices(const FetchDeviceInfo &fetchDeviceInfo);
    std::shared_ptr<AudioDeviceDescriptor> FetchInputDevice(SourceType sourceType, int32_t clientUID,
        const uint32_t sessionID = 0);
    int32_t SetAudioDeviceRefinerCallback(const sptr<IRemoteObject> &object);
    int32_t UnsetAudioDeviceRefinerCallback();
    bool isCallRenderRouter(StreamUsage streamUsage);
    void SetAlarmFollowRingRouter(const bool flag);

    int32_t GetSplitInfo(std::string &splitInfo);

    int32_t NotifyDistributedOutputChange(bool isRemote);

    bool IsConfigRouterStrategy(SourceType sourceType);

    int32_t SetSplitModeReady();
    bool UpdateVehiclePriority(bool enable);
private:
    AudioRouterCenter(); 

    ~AudioRouterCenter() {}

    shared_ptr<AudioDeviceDescriptor> FetchMediaRenderDevice(StreamUsage streamUsage, int32_t clientUID,
        RouterType &routerType, const std::set<RouterType> &bypassTypeSet);
    shared_ptr<AudioDeviceDescriptor> FetchMediaRenderDevice(FetchDeviceInfo &info,
        RouterType &routerType, const RouterType &bypassType = RouterType::ROUTER_TYPE_NONE);
    shared_ptr<AudioDeviceDescriptor> FetchMediaRenderDevice(StreamUsage streamUsage, int32_t clientUID,
        std::vector<std::unique_ptr<RouterBase>> &routers, const RouterType routerType);
    shared_ptr<AudioDeviceDescriptor> FetchCallRenderDevice(StreamUsage streamUsage, int32_t clientUID,
        RouterType &routerType, const RouterType &bypassType = RouterType::ROUTER_TYPE_NONE,
        const RouterType &bypassWithSco = RouterType::ROUTER_TYPE_NONE);
    bool HasScoDevice();
    vector<shared_ptr<AudioDeviceDescriptor>> FetchRingRenderDevices(StreamUsage streamUsage, int32_t clientUID,
        RouterType &routerType);
    void DealRingRenderRouters(std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs,
        FetchDeviceInfo &info, RouterType &routerType);
    shared_ptr<AudioDeviceDescriptor> FetchCallCaptureDevice(SourceType sourceType, int32_t clientUID,
        RouterType &routerType, const uint32_t sessionID = 0);
    shared_ptr<AudioDeviceDescriptor> FetchRecordCaptureDevice(SourceType sourceType, int32_t clientUID,
        RouterType &routerType, const uint32_t sessionID = 0);
    shared_ptr<AudioDeviceDescriptor> FetchVoiceMessageCaptureDevice(SourceType sourceType, int32_t clientUID,
        RouterType &routerType, const uint32_t sessionID = 0);
    bool NeedSkipSelectAudioOutputDeviceRefined(StreamUsage streamUsage,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs);
    RouterType GetBypassWithSco(AudioScene audioScene);
    bool IsMediaFollowCallStrategy(AudioScene audioScene);
    bool IsAlarmFollowRingStrategy(AudioScene audioScene, StreamUsage streamUsage);
    shared_ptr<AudioDeviceDescriptor> FetchCapturerInputDevice(SourceType sourceType,
        int32_t clientUID, RouterType &routerType, const uint32_t sessionID);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> FetchOutputDevicesInner(FetchDeviceInfo info,
        RouterType &routerType, const RouterType &bypassType,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs);

    std::vector<std::unique_ptr<RouterBase>> mediaRenderRouters_;
    std::vector<std::unique_ptr<RouterBase>> callRenderRouters_;
    std::vector<std::unique_ptr<RouterBase>> callCaptureRouters_;
    std::vector<std::unique_ptr<RouterBase>> ringRenderRouters_;
    std::vector<std::unique_ptr<RouterBase>> toneRenderRouters_;
    std::vector<std::unique_ptr<RouterBase>> recordCaptureRouters_;
    std::vector<std::unique_ptr<RouterBase>> voiceMessageRouters_;

    std::atomic<bool> vehiclePriority_{false};

    unordered_map<StreamUsage, string> renderConfigMap_;
    unordered_map<SourceType, string> capturerConfigMap_;

    sptr<IStandardAudioRoutingManagerListener> audioDeviceRefinerCb_;
    void PostProcessOutPutDeviceLog(std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs,
        FetchDeviceInfo &bak, RouterType &routerType, const FetchDeviceInfo &info);
    std::shared_ptr<AudioDeviceDescriptor> MediaFollowRingStrategy(FetchDeviceInfo &info,
        StreamUsage ringStreamUsage, RouterType &routerType, const RouterType &bypassType);
    bool IsWirelessPrivacyDevice(shared_ptr<AudioDeviceDescriptor> desc);
    bool IsVehicleDevice(shared_ptr<AudioDeviceDescriptor> desc);
private:
    AudioPolicyDump &audioPolicyDump_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // ST_AUDIO_ROUTER_CENTER_H
