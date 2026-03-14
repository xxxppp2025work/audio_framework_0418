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

#ifndef WALKIE_TALKIE_MANAGER_H
#define WALKIE_TALKIE_MANAGER_H

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "audio_stream_info.h"
#include "audio_info.h"
#include "i_stream_manager.h"
#include "i_renderer_stream.h"
#include "i_capturer_stream.h"
#include "i_stream.h"
#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {

enum WalkieTalkieStreamType {
    WALKIE_TALKIE_STREAM_UNKNOWN = 0,
    WALKIE_TALKIE_STREAM_UPLINK = 1,
    WALKIE_TALKIE_STREAM_DOWNLINK = 2,
};

enum WalkieTalkieConflictType {
    WALKIE_TALKIE_CONFLICT_NONE = 0,
    WALKIE_TALKIE_CONFLICT_VOIP = 1,
    WALKIE_TALKIE_CONFLICT_VOICE_CALL = 2,
    WALKIE_TALKIE_CONFLICT_WAKEUP = 3,
};

enum WalkieTalkieState {
    WALKIE_TALKIE_STATE_IDLE = 0,
    WALKIE_TALKIE_STATE_CREATED = 1,
    WALKIE_TALKIE_STATE_STARTED = 2,
    WALKIE_TALKIE_STATE_STOPPED = 3,
    WALKIE_TALKIE_STATE_RELEASED = 4,
};

struct WalkieTalkieStreamConfig {
    WalkieTalkieStreamType streamType;
    AudioStreamParams streamParams;
    AudioRendererInfo rendererInfo;
    AudioCapturerInfo capturerInfo;
    uint32_t sessionId;
};

struct WalkieTalkieStreamContext {
    WalkieTalkieStreamConfig config;
    WalkieTalkieState state;
    std::shared_ptr<IRendererStream> rendererStream;
    std::shared_ptr<ICapturerStream> capturerStream;
    uint32_t streamIndex;
};

class IWalkieTalkieModemCallback {
public:
    virtual ~IWalkieTalkieModemCallback() = default;
    virtual void OnUplinkDataReady(const uint8_t *data, size_t size) = 0;
    virtual void OnDownlinkDataReady(const uint8_t *data, size_t size) = 0;
    virtual void OnStreamStateChanged(WalkieTalkieStreamType streamType, WalkieTalkieState state) = 0;
    virtual void OnStreamConflict(WalkieTalkieStreamType streamType, int32_t conflictType) = 0;
};

class IWalkieTalkieManager {
public:
    virtual ~IWalkieTalkieManager() = default;
    
    virtual int32_t CreateUplinkStream(const WalkieTalkieStreamConfig &config) = 0;
    virtual int32_t CreateDownlinkStream(const WalkieTalkieStreamConfig &config) = 0;
    virtual int32_t StartStream(uint32_t sessionId) = 0;
    virtual int32_t StopStream(uint32_t sessionId) = 0;
    virtual int32_t ReleaseStream(uint32_t sessionId) = 0;
    virtual int32_t SelectPath(uint32_t sessionId, const std::string &deviceName) = 0;
    virtual WalkieTalkieState GetStreamState(uint32_t sessionId) = 0;
    virtual void SetModemCallback(std::shared_ptr<IWalkieTalkieModemCallback> callback) = 0;
    
    virtual int32_t WriteUplinkData(uint32_t sessionId, const uint8_t *data, size_t size) = 0;
    virtual int32_t WriteDownlinkData(uint32_t sessionId, const uint8_t *data, size_t size) = 0;
};

class WalkieTalkieManager : public IWalkieTalkieManager, public IWalkieTalkieModemCallback,
    public std::enable_shared_from_this<WalkieTalkieManager> {
    friend class WalkieTalkieStreamCallback;

public:
    static WalkieTalkieManager &GetInstance();
    static std::shared_ptr<WalkieTalkieManager> GetInstanceShared();
    
    int32_t CreateUplinkStream(const WalkieTalkieStreamConfig &config) override;
    int32_t CreateDownlinkStream(const WalkieTalkieStreamConfig &config) override;
    int32_t StartStream(uint32_t sessionId) override;
    int32_t StopStream(uint32_t sessionId) override;
    int32_t ReleaseStream(uint32_t sessionId) override;
    int32_t SelectPath(uint32_t sessionId, const std::string &deviceName) override;
    WalkieTalkieState GetStreamState(uint32_t sessionId) override;
    void SetModemCallback(std::shared_ptr<IWalkieTalkieModemCallback> callback) override;
    
    void HandleVoipOrVoiceCallStart();
    void HandleWakeupStart();
    
    void OnUplinkDataReady(const uint8_t *data, size_t size) override;
    void OnDownlinkDataReady(const uint8_t *data, size_t size) override;
    void OnStreamStateChanged(WalkieTalkieStreamType streamType, WalkieTalkieState state) override;
    void OnStreamConflict(WalkieTalkieStreamType streamType, int32_t conflictType) override;
    
    int32_t WriteUplinkData(uint32_t sessionId, const uint8_t *data, size_t size) override;
    int32_t WriteDownlinkData(uint32_t sessionId, const uint8_t *data, size_t size) override;
    
private:
    WalkieTalkieManager();
    ~WalkieTalkieManager() = default;
    WalkieTalkieManager(const WalkieTalkieManager &) = delete;
    WalkieTalkieManager &operator=(const WalkieTalkieManager &) = delete;
    
    int32_t CreateStreamInternal(const WalkieTalkieStreamConfig &config);
    int32_t StartStreamInternal(std::shared_ptr<WalkieTalkieStreamContext> &context);
    int32_t StopStreamInternal(std::shared_ptr<WalkieTalkieStreamContext> &context);
    int32_t ReleaseStreamInternal(std::shared_ptr<WalkieTalkieStreamContext> &context);
    
    int32_t CheckStreamConflict(const WalkieTalkieStreamConfig &config);
    bool HasActiveVoip();
    bool HasActiveVoiceCall();
    bool HasActiveWakeup();
    void ForceCloseAllWalkieTalkieStreams();
    void LoadWalkieTalkieSink();
    void UnloadWalkieTalkieSink();
    
    std::mutex mutex_;
    std::unordered_map<uint32_t, std::shared_ptr<WalkieTalkieStreamContext>> streamContexts_;
    std::shared_ptr<IWalkieTalkieModemCallback> modemCallback_;
    bool isWalkieTalkieSinkLoad_ = false;
    uint32_t nextSessionId_ = 100000;
};

class WalkieTalkieStreamCallback : public IWriteCallback, public IReadCallback,
    public std::enable_shared_from_this<WalkieTalkieStreamCallback> {
public:
    explicit WalkieTalkieStreamCallback(std::weak_ptr<WalkieTalkieManager> manager, uint32_t sessionId);
    ~WalkieTalkieStreamCallback() = default;
    
    int32_t OnWriteData(size_t length) override;
    int32_t OnWriteData(int8_t *inputData, size_t requestDataLen) override;
    int32_t GetAvailableSize(size_t &length) override;
    int32_t OnReadData(size_t length) override;
    int32_t OnReadData(int8_t *outputData, size_t requestDataLen) override;
    
private:
    std::weak_ptr<WalkieTalkieManager> manager_;
    uint32_t sessionId_;
};

} 
} 
#endif 
