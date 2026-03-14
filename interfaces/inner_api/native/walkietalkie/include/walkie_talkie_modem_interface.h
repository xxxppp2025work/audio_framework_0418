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

#ifndef WALKIE_TALKIE_MODEM_INTERFACE_H
#define WALKIE_TALKIE_MODEM_INTERFACE_H

#include <memory>
#include <vector>

namespace OHOS {
namespace AudioStandard {

enum WalkieTalkieStreamType {
    WALKIE_TALKIE_STREAM_UNKNOWN = 0,
    WALKIE_TALKIE_STREAM_UPLINK = 1,
    WALKIE_TALKIE_STREAM_DOWNLINK = 2,
};

enum WalkieTalkieState {
    WALKIE_TALKIE_STATE_IDLE = 0,
    WALKIE_TALKIE_STATE_CREATED = 1,
    WALKIE_TALKIE_STATE_STARTED = 2,
    WALKIE_TALKIE_STATE_STOPPED = 3,
    WALKIE_TALKIE_STATE_RELEASED = 4,
};

class IWalkieTalkieModemCallback {
public:
    virtual ~IWalkieTalkieModemCallback() = default;
    virtual void OnUplinkDataReady(const uint8_t *data, size_t size) = 0;
    virtual void OnDownlinkDataReady(const uint8_t *data, size_t size) = 0;
    virtual void OnStreamStateChanged(WalkieTalkieStreamType streamType, WalkieTalkieState state) = 0;
    virtual void OnStreamConflict(WalkieTalkieStreamType streamType, int32_t conflictType) = 0;
};

class IWalkieTalkieModemInterface {
public:
    virtual ~IWalkieTalkieModemInterface() = default;
    
    virtual int32_t Initialize() = 0;
    virtual int32_t Deinitialize() = 0;
    virtual int32_t StartUplink() = 0;
    virtual int32_t StopUplink() = 0;
    virtual int32_t StartDownlink() = 0;
    virtual int32_t StopDownlink() = 0;
    virtual int32_t SendUplinkData(const uint8_t *data, size_t size) = 0;
    virtual void SetAudioCallback(std::shared_ptr<IWalkieTalkieModemCallback> callback) = 0;
    virtual bool IsUplinkActive() = 0;
    virtual bool IsDownlinkActive() = 0;
};

class WalkieTalkieModemImpl : public IWalkieTalkieModemInterface,
                               public IWalkieTalkieModemCallback {
public:
    static std::shared_ptr<WalkieTalkieModemImpl> Create();
    
    int32_t Initialize() override;
    int32_t Deinitialize() override;
    int32_t StartUplink() override;
    int32_t StopUplink() override;
    int32_t StartDownlink() override;
    int32_t StopDownlink() override;
    int32_t SendUplinkData(const uint8_t *data, size_t size) override;
    void SetAudioCallback(std::shared_ptr<IWalkieTalkieModemCallback> callback) override;
    bool IsUplinkActive() override;
    bool IsDownlinkActive() override;
    
    void OnUplinkDataReady(const uint8_t *data, size_t size) override;
    void OnDownlinkDataReady(const uint8_t *data, size_t size) override;
    void OnStreamStateChanged(WalkieTalkieStreamType streamType, WalkieTalkieState state) override;
    void OnStreamConflict(WalkieTalkieStreamType streamType, int32_t conflictType) override;
    
private:
    WalkieTalkieModemImpl() = default;
    ~WalkieTalkieModemImpl() = default;
    
    int32_t ConnectToModem();
    int32_t DisconnectFromModem();
    void ProcessUplinkData(const uint8_t *data, size_t size);
    void ProcessDownlinkData(const uint8_t *data, size_t size);
    
    bool initialized_ = false;
    bool uplinkActive_ = false;
    bool downlinkActive_ = false;
    std::shared_ptr<IWalkieTalkieModemCallback> audioCallback_;
    void *modemHandle_ = nullptr;
};

} 
} 
#endif 
