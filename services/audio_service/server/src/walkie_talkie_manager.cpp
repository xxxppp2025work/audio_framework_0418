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
#define LOG_TAG "WalkieTalkieManager"
#endif

#include "walkie_talkie_manager.h"
#include "audio_errors.h"
#include "audio_info.h"
#include "audio_stream_info.h"
#include "audio_source_type.h"
#include "audio_buffer_desc.h"
#include "i_stream_manager.h"
#include "audio_service_log.h"
#include "audio_stream_collector.h"

namespace OHOS {
namespace AudioStandard {

WalkieTalkieManager::WalkieTalkieManager() : nextSessionId_(MIN_STREAMID)
{
    AUDIO_INFO_LOG("WalkieTalkieManager constructor");
}

WalkieTalkieManager &WalkieTalkieManager::GetInstance()
{
    static WalkieTalkieManager instance;
    return instance;
}

std::shared_ptr<WalkieTalkieManager> WalkieTalkieManager::GetInstanceShared()
{
    static std::shared_ptr<WalkieTalkieManager> instance = std::shared_ptr<WalkieTalkieManager>(&GetInstance(), [](WalkieTalkieManager*) {});
    return instance;
}

int32_t WalkieTalkieManager::CreateUplinkStream(const WalkieTalkieStreamConfig &config)
{
    AUDIO_INFO_LOG("CreateUplinkStream enter");
    WalkieTalkieStreamConfig uplinkConfig = config;
    uplinkConfig.streamType = WALKIE_TALKIE_STREAM_UPLINK;
    return CreateStreamInternal(uplinkConfig);
}

int32_t WalkieTalkieManager::CreateDownlinkStream(const WalkieTalkieStreamConfig &config)
{
    AUDIO_INFO_LOG("CreateDownlinkStream enter");
    WalkieTalkieStreamConfig downlinkConfig = config;
    downlinkConfig.streamType = WALKIE_TALKIE_STREAM_DOWNLINK;
    return CreateStreamInternal(downlinkConfig);
}

int32_t WalkieTalkieManager::CheckStreamConflict(const WalkieTalkieStreamConfig &config)
{
    if (HasActiveVoip()) {
        AUDIO_WARNING_LOG("WalkieTalkie conflict: VOIP is active");
        return WALKIE_TALKIE_CONFLICT_VOIP;
    }

    if (HasActiveVoiceCall()) {
        AUDIO_WARNING_LOG("WalkieTalkie conflict: VoiceCall is active");
        return WALKIE_TALKIE_CONFLICT_VOICE_CALL;
    }

    if (config.streamType == WALKIE_TALKIE_STREAM_UPLINK && HasActiveWakeup()) {
        AUDIO_WARNING_LOG("WalkieTalkie uplink conflict: Wakeup is active");
        return WALKIE_TALKIE_CONFLICT_WAKEUP;
    }
    return WALKIE_TALKIE_CONFLICT_NONE;
}

bool WalkieTalkieManager::HasActiveVoip()
{
    auto &streamCollector = AudioStreamCollector::GetAudioStreamCollector();
    
    bool hasVoipRenderer = streamCollector.HasVoipRendererStream();
    bool hasVoipCapturer = streamCollector.IsVoipStreamActive();
    return hasVoipRenderer || hasVoipCapturer;
}

bool WalkieTalkieManager::HasActiveVoiceCall()
{
    auto &streamCollector = AudioStreamCollector::GetAudioStreamCollector();

    return streamCollector.IsVoiceCallActive();
}

bool WalkieTalkieManager::HasActiveWakeup()
{
    auto &streamCollector = AudioStreamCollector::GetAudioStreamCollector();
    
    SourceType runningSourceType = streamCollector.GetRunningSourceTypeNoUltrasonic();
    return runningSourceType == SOURCE_TYPE_WAKEUP;
}

void WalkieTalkieManager::ForceCloseAllWalkieTalkieStreams()
{
    AUDIO_INFO_LOG("ForceCloseAllWalkieTalkieStreams enter");
    
    std::vector<uint32_t> sessionIds;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto &pair : streamContexts_) {
            sessionIds.push_back(pair.first);
        }
    }
    
    for (auto sessionId : sessionIds) {
        StopStream(sessionId);
        ReleaseStream(sessionId);
    }
    
    if (isWalkieTalkieSinkLoad_) {
        UnloadWalkieTalkieSink();
    }
    
    AUDIO_INFO_LOG("ForceCloseAllWalkieTalkieStreams exit");
}

void WalkieTalkieManager::HandleVoipOrVoiceCallStart()
{
    AUDIO_INFO_LOG("HandleVoipOrVoiceCallStart: Force close all WalkieTalkie streams");
    ForceCloseAllWalkieTalkieStreams();
}

void WalkieTalkieManager::HandleWakeupStart()
{
    AUDIO_INFO_LOG("HandleWakeupStart: Force close WalkieTalkie uplink if exists");
    
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto &pair : streamContexts_) {
        auto context = pair.second;
        if (context->config.streamType == WALKIE_TALKIE_STREAM_UPLINK &&
            context->state == WALKIE_TALKIE_STATE_STARTED) {
            AUDIO_INFO_LOG("Stop WalkieTalkie uplink stream: %{public}u", pair.first);
            StopStreamInternal(context);
            context->state = WALKIE_TALKIE_STATE_STOPPED;
            
            if (modemCallback_ != nullptr) {
                modemCallback_->OnStreamStateChanged(context->config.streamType, context->state);
                modemCallback_->OnStreamConflict(context->config.streamType, WALKIE_TALKIE_CONFLICT_WAKEUP);
            }
        }
    }
}

int32_t WalkieTalkieManager::CreateStreamInternal(const WalkieTalkieStreamConfig &config)
{
    AUDIO_INFO_LOG("CreateStreamInternal enter, streamType: %{public}d", config.streamType);
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    int32_t conflictType = CheckStreamConflict(config);
    if (conflictType != WALKIE_TALKIE_CONFLICT_NONE) {
        AUDIO_ERR_LOG("CreateStreamInternal failed due to conflict: %{public}d", conflictType);
        if (modemCallback_ != nullptr) {
            modemCallback_->OnStreamConflict(config.streamType, conflictType);
        }
        return ERR_ILLEGAL_STATE;
    }
    
    bool loadedSinkForThisCreate = false;
    if (config.streamType == WALKIE_TALKIE_STREAM_UPLINK && !isWalkieTalkieSinkLoad_) {
        LoadWalkieTalkieSink();
        loadedSinkForThisCreate = true;
    }
    
    uint32_t sessionId = nextSessionId_++;
    
    auto context = std::make_shared<WalkieTalkieStreamContext>();
    context->config = config;
    context->state = WALKIE_TALKIE_STATE_CREATED;
    context->streamIndex = 0;
    
    AudioProcessConfig processConfig;
    processConfig.streamInfo.samplingRate = static_cast<AudioSamplingRate>(config.streamParams.samplingRate);
    processConfig.streamInfo.encoding = static_cast<AudioEncodingType>(config.streamParams.encoding);
    processConfig.streamInfo.format = static_cast<AudioSampleFormat>(config.streamParams.format);
    processConfig.streamInfo.channels = static_cast<AudioChannel>(config.streamParams.channels);
    processConfig.streamInfo.channelLayout = static_cast<AudioChannelLayout>(config.streamParams.channelLayout);
    processConfig.streamType = static_cast<AudioStreamType>(config.streamType);
    processConfig.originalSessionId = sessionId;

    if (config.streamType == WALKIE_TALKIE_STREAM_DOWNLINK) {
        processConfig.audioMode = AUDIO_MODE_PLAYBACK;
        processConfig.rendererInfo = config.rendererInfo;
        processConfig.rendererInfo.streamUsage = STREAM_USAGE_WALKIE_TALKIE;
        
        IStreamManager &manager = IStreamManager::GetPlaybackManager();
        int32_t ret = manager.CreateRender(processConfig, context->rendererStream);
        if (ret != SUCCESS || context->rendererStream == nullptr) {
            AUDIO_ERR_LOG("CreateRender failed, ret: %{public}d", ret);
            if (loadedSinkForThisCreate) {
                UnloadWalkieTalkieSink();
            }
            return ERR_OPERATION_FAILED;
        }
        context->streamIndex = sessionId;
        
        auto callback = std::make_shared<WalkieTalkieStreamCallback>(GetInstanceShared(), sessionId);
        context->rendererStream->RegisterWriteCallback(std::weak_ptr<WalkieTalkieStreamCallback>(callback));
    } else if (config.streamType == WALKIE_TALKIE_STREAM_UPLINK) {
        processConfig.capturerInfo = config.capturerInfo;
        processConfig.capturerInfo.sourceType = SOURCE_TYPE_WALKIE_TALKIE;
        processConfig.capturerInfo.capturerFlags = AUDIO_FLAG_NORMAL;
        processConfig.audioMode = AUDIO_MODE_RECORD;
        
        IStreamManager &manager = IStreamManager::GetRecorderManager();
        int32_t ret = manager.CreateCapturer(processConfig, context->capturerStream);
        if (ret != SUCCESS || context->capturerStream == nullptr) {
            AUDIO_ERR_LOG("CreateCapturer failed, ret: %{public}d", ret);
            if (loadedSinkForThisCreate) {
                UnloadWalkieTalkieSink();
            }
            return ERR_OPERATION_FAILED;
        }
        context->streamIndex = sessionId;
        
        auto callback = std::make_shared<WalkieTalkieStreamCallback>(GetInstanceShared(), sessionId);
        context->capturerStream->RegisterReadCallback(std::weak_ptr<WalkieTalkieStreamCallback>(callback));
    }
    
    context->config.sessionId = sessionId;
    streamContexts_[sessionId] = context;
    
    AUDIO_INFO_LOG("CreateStreamInternal success, sessionId: %{public}u", sessionId);
    return sessionId;
}

int32_t WalkieTalkieManager::StartStream(uint32_t sessionId)
{
    AUDIO_INFO_LOG("StartStream enter, sessionId: %{public}u", sessionId);
    
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = streamContexts_.find(sessionId);
    if (it == streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    if (context->state != WALKIE_TALKIE_STATE_CREATED) {
        AUDIO_ERR_LOG("Invalid state, current state: %{public}d", context->state);
        return ERR_INVALID_OPERATION;
    }
    
    int32_t ret = StartStreamInternal(context);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("StartStreamInternal failed, ret: %{public}d", ret);
        return ret;
    }
    
    context->state = WALKIE_TALKIE_STATE_STARTED;
    
    if (modemCallback_ != nullptr) {
        modemCallback_->OnStreamStateChanged(context->config.streamType, context->state);
    }
    
    AUDIO_INFO_LOG("StartStream success, sessionId: %{public}u", sessionId);
    return SUCCESS;
}

int32_t WalkieTalkieManager::StartStreamInternal(std::shared_ptr<WalkieTalkieStreamContext> &context)
{
    if (context->config.streamType == WALKIE_TALKIE_STREAM_DOWNLINK) {
        if (context->rendererStream != nullptr) {
            IStreamManager &manager = IStreamManager::GetPlaybackManager();
            return manager.StartRender(context->streamIndex);
        }
    } else if (context->config.streamType == WALKIE_TALKIE_STREAM_UPLINK) {
        if (context->capturerStream != nullptr) {
            return context->capturerStream->Start();
        }
    }
    return ERR_INVALID_OPERATION;
}
    } else if (context->config.streamType == WALKIE_TALKIE_STREAM_UPLINK) {
        if (context->capturerStream != nullptr) {
            IStreamManager &manager = IStreamManager::GetRecorderManager();
            return manager.StartCapturer(context->streamIndex);
        }
    }
    return ERR_INVALID_OPERATION;
}

int32_t WalkieTalkieManager::StopStream(uint32_t sessionId)
{
    AUDIO_INFO_LOG("StopStream enter, sessionId: %{public}u", sessionId);
    
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = streamContexts_.find(sessionId);
    if (it == streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    if (context->state != WALKIE_TALKIE_STATE_STARTED) {
        AUDIO_ERR_LOG("Invalid state, current state: %{public}d", context->state);
        return ERR_INVALID_OPERATION;
    }
    
    int32_t ret = StopStreamInternal(context);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("StopStreamInternal failed, ret: %{public}d", ret);
        return ret;
    }
    
    context->state = WALKIE_TALKIE_STATE_STOPPED;
    
    if (modemCallback_ != nullptr) {
        modemCallback_->OnStreamStateChanged(context->config.streamType, context->state);
    }
    
    AUDIO_INFO_LOG("StopStream success, sessionId: %{public}u", sessionId);
    return SUCCESS;
}

int32_t WalkieTalkieManager::StopStreamInternal(std::shared_ptr<WalkieTalkieStreamContext> &context)
{
    if (context->config.streamType == WALKIE_TALKIE_STREAM_DOWNLINK) {
        if (context->rendererStream != nullptr) {
            IStreamManager &manager = IStreamManager::GetPlaybackManager();
            return manager.StopRender(context->streamIndex);
        }
    } else if (context->config.streamType == WALKIE_TALKIE_STREAM_UPLINK) {
        if (context->capturerStream != nullptr) {
            return context->capturerStream->Stop();
        }
    }
    return ERR_INVALID_OPERATION;
}

int32_t WalkieTalkieManager::ReleaseStream(uint32_t sessionId)
{
    AUDIO_INFO_LOG("ReleaseStream enter, sessionId: %{public}u", sessionId);
    
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = streamContexts_.find(sessionId);
    if (it == streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    
    int32_t ret = ReleaseStreamInternal(context);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("ReleaseStreamInternal failed, ret: %{public}d", ret);
        return ret;
    }
    
    context->state = WALKIE_TALKIE_STATE_RELEASED;
    streamContexts_.erase(it);
    
    bool hasUplinklink = false;
    for (auto &pair : streamContexts_) {
        if (pair.second->config.streamType == WALKIE_TALKIE_STREAM_UPLINK) {
            hasUplinklink = true;
            break;
        }
    }
    
    if (!hasUplinklink && isWalkieTalkieSinkLoad_) {
        UnloadWalkieTalkieSink();
    }
    
    if (modemCallback_ != nullptr) {
        modemCallback_->OnStreamStateChanged(context->config.streamType, context->state);
    }
    
    AUDIO_INFO_LOG("ReleaseStream success, sessionId: %{public}u", sessionId);
    return SUCCESS;
}

int32_t WalkieTalkieManager::ReleaseStreamInternal(std::shared_ptr<WalkieTalkieStreamContext> &context)
{
    if (context->config.streamType == WALKIE_TALKIE_STREAM_DOWNLINK) {
        if (context->rendererStream != nullptr) {
            IStreamManager &manager = IStreamManager::GetPlaybackManager();
            return manager.ReleaseRender(context->streamIndex);
        }
    } else if (context->config.streamType == WALKIE_TALKIE_STREAM_UPLINK) {
        if (context->capturerStream != nullptr) {
            IStreamManager &manager = IStreamManager::GetRecorderManager();
            return manager.ReleaseCapturer(context->streamIndex);
        }
    }
    return ERR_INVALID_OPERATION;
}

int32_t WalkieTalkieManager::SelectPath(uint32_t sessionId, const std::string &deviceName)
{
    AUDIO_INFO_LOG("SelectPath enter, sessionId: %{public}u, deviceName: %{public}s", sessionId, deviceName.c_str());
    
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = streamContexts_.find(sessionId);
    if (it == streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    if (context->state == WALKIE_TALKIE_STATE_RELEASED) {
        AUDIO_ERR_LOG("Stream already released");
        return ERR_INVALID_OPERATION;
    }
    
    if (deviceName.empty()) {
        AUDIO_ERR_LOG("SelectPath failed, deviceName is empty");
        return ERR_INVALID_PARAM;
    }
    
    // Route selection is handled by audio policy based on walkie-talkie stream usage/source type.
    AUDIO_INFO_LOG("SelectPath success, sessionId: %{public}u", sessionId);
    return SUCCESS;
}

WalkieTalkieState WalkieTalkieManager::GetStreamState(uint32_t sessionId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = streamContexts_.find(sessionId);
    if (it == streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId);
        return WALKIE_TALKIE_STATE_IDLE;
    }
    
    return it->second->state;
}

void WalkieTalkieManager::SetModemCallback(std::shared_ptr<IWalkieTalkieModemCallback> callback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    modemCallback_ = callback;
    AUDIO_INFO_LOG("SetModemCallback success");
}

void WalkieTalkieManager::OnUplinkDataReady(const uint8_t *data, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (data == nullptr || size == 0) {
        AUDIO_ERR_LOG("Invalid data parameters");
        return;
    }
    
    if (modemCallback_ != nullptr) {
        modemCallback_->OnUplinkDataReady(data, size);
    }
}

void WalkieTalkieManager::OnDownlinkDataReady(const uint8_t *data, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (data == nullptr || size == 0) {
        AUDIO_ERR_LOG("Invalid data parameters");
        return;
    }
    
    if (modemCallback_ != nullptr) {
        modemCallback_->OnDownlinkDataReady(data, size);
    }
}

void WalkieTalkieManager::OnStreamStateChanged(WalkieTalkieStreamType streamType, WalkieTalkieState state)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (modemCallback_ != nullptr) {
        modemCallback_->OnStreamStateChanged(streamType, state);
    }
}

void WalkieTalkieManager::OnStreamConflict(WalkieTalkieStreamType streamType, int32_t conflictType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (modemCallback_ != nullptr) {
        modemCallback_->OnStreamConflict(streamType, conflictType);
    }
}

int32_t WalkieTalkieManager::WriteUplinkData(uint32_t sessionId, const uint8_t *data, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = streamContexts_.find(sessionId);
    if (it == streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    if (context->config.streamType != WALKIE_TALKIE_STREAM_UPLINK) {
        AUDIO_ERR_LOG("Invalid stream type for uplink data");
        return ERR_INVALID_OPERATION;
    }
    
    if (context->state != WALKIE_TALKIE_STATE_STARTED) {
        AUDIO_ERR_LOG("Stream not started, current state: %{public}d", context->state);
        return ERR_INVALID_OPERATION;
    }
    
    if (data == nullptr || size == 0) {
        AUDIO_ERR_LOG("Invalid data parameters");
        return ERR_INVALID_PARAM;
    }
    
    if (context->capturerStream != nullptr) {
        BufferDesc bufferDesc;
        bufferDesc.buffer = const_cast<uint8_t*>(data);
        bufferDesc.bufLength = size;
        bufferDesc.dataLength = size;
        
        int32_t ret = context->capturerStream->EnqueueBuffer(bufferDesc);
        return ret >= 0 ? SUCCESS : ret;
    }
    
    return ERR_INVALID_OPERATION;
}

int32_t WalkieTalkieManager::WriteDownlinkData(uint32_t sessionId, const uint8_t *data, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = streamContexts_.find(sessionId);
    if (it == streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    if (context->config.streamType != WALKIE_TALKIE_STREAM_DOWNLINK) {
        AUDIO_ERR_LOG("Invalid stream type for downlink data");
        return ERR_INVALID_OPERATION;
    }
    
    if (context->state != WALKIE_TALKIE_STATE_STARTED) {
        AUDIO_ERR_LOG("Stream not started, current state: %{public}d", context->state);
        return ERR_INVALID_OPERATION;
    }
    
    if (data == nullptr || size == 0) {
        AUDIO_ERR_LOG("Invalid data parameters");
        return ERR_INVALID_PARAM;
    }
    
    if (context->rendererStream != nullptr) {
        BufferDesc bufferDesc;
        bufferDesc.buffer = const_cast<uint8_t*>(data);
        bufferDesc.bufLength = size;
        bufferDesc.dataLength = size;
        
        int32_t ret = context->rendererStream->EnqueueBuffer(bufferDesc);
        return ret >= 0 ? SUCCESS : ret;
    }
    
    return ERR_INVALID_OPERATION;
}

void WalkieTalkieManager::LoadWalkieTalkieSink()
{
    AUDIO_INFO_LOG("LoadWalkieTalkieSink enter");
    isWalkieTalkieSinkLoad_ = true;
    AUDIO_INFO_LOG("LoadWalkieTalkieSink success");
}

void WalkieTalkieManager::UnloadWalkieTalkieSink()
{
    AUDIO_INFO_LOG("UnloadWalkieTalkieSink enter");
    isWalkieTalkieSinkLoad_ = false;
    AUDIO_INFO_LOG("UnloadWalkieTalkieSink success");
}

WalkieTalkieStreamCallback::WalkieTalkieStreamCallback(std::weak_ptr<WalkieTalkieManager> manager, uint32_t sessionId)
    : manager_(manager), sessionId_(sessionId)
{
    AUDIO_INFO_LOG("WalkieTalkieStreamCallback constructor, sessionId: %{public}u", sessionId);
}

int32_t WalkieTalkieStreamCallback::OnWriteData(size_t length)
{
    return SUCCESS;
}

int32_t WalkieTalkieStreamCallback::OnWriteData(int8_t *inputData, size_t requestDataLen)
{
    if (inputData == nullptr || requestDataLen == 0) {
        return ERR_INVALID_PARAM;
    }
    
    auto manager = manager_.lock();
    if (manager == nullptr) {
        AUDIO_ERR_LOG("WalkieTalkieManager is null");
        return ERR_INVALID_OPERATION;
    }
    
    std::lock_guard<std::mutex> lock(manager->mutex_);
    
    auto it = manager->streamContexts_.find(sessionId_);
    if (it == manager->streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId_);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    if (context->config.streamType != WALKIE_TALKIE_STREAM_DOWNLINK) {
        AUDIO_ERR_LOG("Invalid stream type for downlink data");
        return ERR_INVALID_OPERATION;
    }
    
    if (context->state != WALKIE_TALKIE_STATE_STARTED) {
        AUDIO_ERR_LOG("Stream not started, current state: %{public}d", context->state);
        return ERR_INVALID_OPERATION;
    }
    
    if (manager->modemCallback_ != nullptr) {
        manager->modemCallback_->OnDownlinkDataReady(reinterpret_cast<const uint8_t*>(inputData), requestDataLen);
    }
    
    return requestDataLen;
}

int32_t WalkieTalkieStreamCallback::GetAvailableSize(size_t &length)
{
    length = 4096;
    return SUCCESS;
}

int32_t WalkieTalkieStreamCallback::OnReadData(size_t length)
{
    return SUCCESS;
}

int32_t WalkieTalkieStreamCallback::OnReadData(int8_t *outputData, size_t requestDataLen)
{
    if (outputData == nullptr || requestDataLen == 0) {
        return ERR_INVALID_PARAM;
    }
    
    auto manager = manager_.lock();
    if (manager == nullptr) {
        AUDIO_ERR_LOG("WalkieTalkieManager is null");
        return ERR_INVALID_OPERATION;
    }
    
    std::lock_guard<std::mutex> lock(manager->mutex_);
    
    auto it = manager->streamContexts_.find(sessionId_);
    if (it == manager->streamContexts_.end()) {
        AUDIO_ERR_LOG("Session not found, sessionId: %{public}u", sessionId_);
        return ERR_INVALID_OPERATION;
    }
    
    auto context = it->second;
    if (context->config.streamType != WALKIE_TALKIE_STREAM_UPLINK) {
        AUDIO_ERR_LOG("Invalid stream type for uplink data");
        return ERR_INVALID_OPERATION;
    }
    
    if (context->state != WALKIE_TALKIE_STATE_STARTED) {
        AUDIO_ERR_LOG("Stream not started, current state: %{public}d", context->state);
        return ERR_INVALID_OPERATION;
    }
    
    if (manager->modemCallback_ != nullptr) {
        manager->modemCallback_->OnUplinkDataReady(reinterpret_cast<const uint8_t*>(outputData), requestDataLen);
    }
    
    return requestDataLen;
}

} 
} 
