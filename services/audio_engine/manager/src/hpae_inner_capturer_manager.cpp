/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "HpaeInnerCapturerManager"
#endif
#include "audio_stream_info.h"
#include "audio_errors.h"
#include "audio_utils.h"
#include "hpae_node_common.h"
#include "hpae_inner_capturer_manager.h"
#include "audio_engine_log.h"
#include "hpae_message_queue_monitor.h"
#include "hpae_stream_move_monitor.h"

namespace OHOS {
namespace AudioStandard {
namespace HPAE {
// todo sinkInfo
HpaeInnerCapturerManager::HpaeInnerCapturerManager(HpaeSinkInfo &sinkInfo)
    : sinkInfo_(sinkInfo), hpaeNoLockQueue_(CURRENT_REQUEST_COUNT)
{}

HpaeInnerCapturerManager::~HpaeInnerCapturerManager()
{
    AUDIO_INFO_LOG("destructor");
    if (isInit_.load()) {
        DeInit();
    }
}

int32_t HpaeInnerCapturerManager::AddNodeToSink(const std::shared_ptr<HpaeSinkInputNode> &node)
{
    auto request = [this, node]() {
        AddSingleNodeToSinkInner(node);
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

void HpaeInnerCapturerManager::AddSingleNodeToSinkInner(const std::shared_ptr<HpaeSinkInputNode> &node, bool isConnect)
{
    HpaeNodeInfo nodeInfo = node->GetNodeInfo();
    uint32_t streamId = nodeInfo.streamId;
    Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::AddSingleNodeToSinkInner");
    HILOG_COMM_INFO("[FinishMove] session :%{public}u to sink:%{public}s, sceneType is %{public}d",
        streamId, sinkInfo_.deviceClass.c_str(), node->GetSceneType());
    sinkInputNodeMap_[streamId] = node;
    nodeInfo.deviceClass = sinkInfo_.deviceClass;
    nodeInfo.deviceNetId = sinkInfo_.deviceNetId;
    nodeInfo.sceneType = HPAE_SCENE_EFFECT_NONE;
    nodeInfo.statusCallback = weak_from_this();
    sinkInputNodeMap_[streamId]->SetNodeInfo(nodeInfo);
    SetSessionStateForRenderer(streamId, node->GetState());
    rendererSessionNodeMap_[streamId].sceneType = nodeInfo.sceneType;
    sceneTypeToProcessClusterCount_++;
#ifdef ENABLE_HIDUMP_DFX
    OnNotifyDfxNodeAdmin(true, nodeInfo);
#endif
    if (!SafeGetMap(rendererSceneClusterMap_, nodeInfo.sceneType)) {
        rendererSceneClusterMap_[nodeInfo.sceneType] = std::make_shared<HpaeProcessCluster>(nodeInfo, sinkInfo_);
    }

    rendererSceneClusterMap_[nodeInfo.sceneType]->CreateNodes(sinkInputNodeMap_[streamId]);
    
    if (!isConnect) {
        AUDIO_INFO_LOG("[FinishMove] not need connect session:%{public}d", streamId);
        return;
    }

    if (node->GetState() == HPAE_SESSION_RUNNING) {
        AUDIO_INFO_LOG("[FinishMove] session:%{public}u connect to sink:%{public}s",
            streamId, sinkInfo_.deviceClass.c_str());
        ConnectRendererInputSessionInner(streamId);
    }
}

int32_t HpaeInnerCapturerManager::AddAllNodesToSink(
    const std::vector<std::shared_ptr<HpaeSinkInputNode>> &sinkInputs, bool isConnect)
{
    auto request = [this, sinkInputs, isConnect]() {
        for (const auto &it : sinkInputs) {
            AddSingleNodeToSinkInner(it, isConnect);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

void HpaeInnerCapturerManager::MoveAllStreamToNewSinkInner(const std::string &sinkName,
    const std::vector<uint32_t>& moveIds, MoveSessionType moveType)
{
    Trace trace("HpaeInnerCapturerManager::MoveAllStreamToNewSinkInner[" + sinkName + "]");
    std::string name = sinkName;
    std::vector<std::shared_ptr<HpaeSinkInputNode>> sinkInputs;
    std::vector<uint32_t> streamIds;
    std::string idStr;
    for (const auto &it : sinkInputNodeMap_) {
        if (!rendererSessionNodeMap_[it.first].isMoveAble) {
            AUDIO_INFO_LOG("move session:%{public}u failed, session is not moveable.", it.first);
            continue;
        }
        if (moveType == MOVE_ALL || std::find(moveIds.begin(), moveIds.end(), it.first) != moveIds.end()) {
            sinkInputs.emplace_back(it.second);
            streamIds.emplace_back(it.first);
            idStr.append("[");
            idStr.append(std::to_string(it.first));
            idStr.append("],");
        }
    }
    for (const auto &it : streamIds) {
        CHECK_AND_CONTINUE_LOG(SafeGetMap(sinkInputNodeMap_, it),
            "streamId: %{public}u can not found in sinkInputNodeMap", it);
        TriggerStreamState(it, sinkInputNodeMap_[it]);
        DeleteRendererInputSessionInner(it);
    }
    HILOG_COMM_INFO("StartMove] session:%{public}s to sink name:%{public}s, move type:%{public}d",
        idStr.c_str(), name.c_str(), moveType);
    if (moveType == MOVE_ALL) {
        TriggerSyncCallback(MOVE_ALL_SINK_INPUT, sinkInputs, name, moveType);
    } else {
        TriggerCallback(MOVE_ALL_SINK_INPUT, sinkInputs, name, moveType);
    }
}

int32_t HpaeInnerCapturerManager::MoveAllStream(const std::string &sinkName, const std::vector<uint32_t>& streamIds,
    MoveSessionType moveType)
{
    if (!IsInit()) {
        AUDIO_INFO_LOG("sink is not init ,use sync mode move to:%{public}s.", sinkName.c_str());
        MoveAllStreamToNewSinkInner(sinkName, streamIds, moveType);
    } else {
        AUDIO_INFO_LOG("sink is init ,use async mode move to:%{public}s.", sinkName.c_str());
        auto request = [this, sinkName, streamIds, moveType]() {
            MoveAllStreamToNewSinkInner(sinkName, streamIds, moveType);
        };
        SendRequestInner(request, __func__);
    }
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::MoveStream(uint32_t streamId, const std::string &sinkName)
{
    AUDIO_INFO_LOG("move session:%{public}d,sink name:%{public}s", streamId, sinkName.c_str());
    auto request = [this, streamId, sinkName]() {
        if (!SafeGetMap(sinkInputNodeMap_, streamId)) {
            AUDIO_ERR_LOG("[StartMove] session:%{public}u failed,can not find session,move %{public}s --> %{public}s",
                streamId, sinkInfo_.deviceName.c_str(), sinkName.c_str());
            TriggerCallback(MOVE_SESSION_FAILED, HPAE_STREAM_CLASS_TYPE_PLAY, streamId, MOVE_SINGLE, sinkName);
            HpaeStreamMoveMonitor::ReportStreamMoveException(0, streamId, HPAE_STREAM_CLASS_TYPE_PLAY,
                "innercapture", sinkName, "not find session node");
            return;
        }
        if (sinkName.empty()) {
            AUDIO_ERR_LOG("[StartMove] session:%{public}u failed,sinkName is empty", streamId);
            TriggerCallback(MOVE_SESSION_FAILED, HPAE_STREAM_CLASS_TYPE_PLAY, streamId, MOVE_SINGLE, sinkName);
            HpaeStreamMoveMonitor::ReportStreamMoveException(sinkInputNodeMap_[streamId]->GetAppUid(), streamId,
                HPAE_STREAM_CLASS_TYPE_PLAY, "innercapture", sinkName, "sinkName is empty");
            return;
        }

        AUDIO_INFO_LOG("[StartMove] session: %{public}u,sink [%{public}s] --> [%{public}s]",
            streamId, sinkInfo_.deviceName.c_str(), sinkName.c_str());
        std::shared_ptr<HpaeSinkInputNode> inputNode = sinkInputNodeMap_[streamId];
        TriggerStreamState(streamId, inputNode);
        DeleteRendererInputSessionInner(streamId);
        std::string name = sinkName;
        TriggerCallback(MOVE_SINK_INPUT, inputNode, name);
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::CreateStream(const HpaeStreamInfo &streamInfo)
{
    if (!IsInit()) {
        AUDIO_INFO_LOG("not init");
        return ERR_INVALID_OPERATION;
    }
    int32_t checkRet = CheckStreamInfo(streamInfo);
    if (checkRet != SUCCESS) {
        return checkRet;
    }
    auto request = [this, streamInfo]() {
        if (streamInfo.streamClassType == HPAE_STREAM_CLASS_TYPE_PLAY) {
            Trace trace("HpaeInnerCapturerManager::CreateRendererStream id[" +
                std::to_string(streamInfo.streamId) + "]");
            HILOG_COMM_INFO("CreateCapRendererStream streamId: %{public}d", streamInfo.streamId);
            CreateRendererInputSessionInner(streamInfo);
            SetSessionStateForRenderer(streamInfo.streamId, HPAE_SESSION_PREPARED);
            sinkInputNodeMap_[streamInfo.streamId]->SetState(HPAE_SESSION_PREPARED);
            rendererSessionNodeMap_[streamInfo.streamId].isMoveAble = streamInfo.isMoveAble;
        } else if (streamInfo.streamClassType == HPAE_STREAM_CLASS_TYPE_RECORD) {
            Trace trace("HpaeInnerCapturerManager::CreateCapturerStream id[" +
                std::to_string(streamInfo.streamId) + "]");
            HILOG_COMM_INFO("CreateCapCapturerStream streamId: %{public}d", streamInfo.streamId);
            CreateCapturerInputSessionInner(streamInfo);
            SetSessionStateForCapturer(streamInfo.streamId, HPAE_SESSION_PREPARED);
            capturerSessionNodeMap_[streamInfo.streamId].isMoveAble = streamInfo.isMoveAble;
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::DestroyStream(uint32_t streamId)
{
    if (!IsInit()) {
        return ERR_INVALID_OPERATION;
    }
    auto request = [this, streamId]() {
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId) ||
            SafeGetMap(sourceOutputNodeMap_, streamId),
            "no find streamId in sinkInputNodeMap and sourceOutputNodeMap");
        AUDIO_INFO_LOG("DestroyStream streamId %{public}u", streamId);
        if (SafeGetMap(sinkInputNodeMap_, streamId)) {
            Trace trace("HpaeInnerCapturerManager::DestroyRendererStream id[" + std::to_string(streamId) + "]");
            AUDIO_INFO_LOG("DestroyCapRendererStream streamId: %{public}d", streamId);
            DeleteRendererInputSessionInner(streamId);
        } else if (SafeGetMap(sourceOutputNodeMap_, streamId)) {
            Trace trace("HpaeInnerCapturerManager::DestroyCapturerStream id[" + std::to_string(streamId) + "]");
            AUDIO_INFO_LOG("DestroyCapCapturerStream streamId: %{public}d", streamId);
            DeleteCapturerInputSessionInner(streamId);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

void HpaeInnerCapturerManager::StopOuputNode()
{
    if (hpaeInnerCapSinkNode_  != nullptr) {
        hpaeInnerCapSinkNode_->InnerCapturerSinkDeInit();
        hpaeInnerCapSinkNode_->ResetAll();
        hpaeInnerCapSinkNode_ = nullptr;
    }
}
 
int32_t HpaeInnerCapturerManager::ReloadRenderManager(const HpaeSinkInfo &sinkInfo, bool isReload)
{
    if (!IsInit()) {
        hpaeSignalProcessThread_ = std::make_unique<HpaeSignalProcessThread>();
    }
    auto request = [this, sinkInfo, isReload]() {
        AUDIO_INFO_LOG("reload inner capture");
        StopOuputNode();
        for (const auto &it: sinkInputNodeMap_) {
            CHECK_AND_CONTINUE_LOG(it.second != nullptr, "streamId: %{public}u can not found in sinkInputNodeMap",
                it.first);
            TriggerStreamState(it.first, it.second);
            DeleteRendererInputNodeSession(it.second);
        }

        sinkInfo_ = sinkInfo;
        InitSinkInner(isReload);

        for (const auto &it: sinkInputNodeMap_) {
            HpaeProcessorType processorType =  it.second->GetSceneType();
            HpaeNodeInfo nodeInfo = it.second->GetNodeInfo();
            if (!SafeGetMap(rendererSceneClusterMap_, processorType)) {
                rendererSceneClusterMap_[processorType] = std::make_shared<HpaeProcessCluster>(nodeInfo, sinkInfo_);
                rendererSceneClusterMap_[processorType]->CreateNodes(it.second);
            }
            if (it.second->GetState() == HPAE_SESSION_RUNNING) {
                ConnectRendererInputSessionInner(it.first);
            }
        }
    };
    SendRequestInner(request, __func__, true);
    if (!IsInit()) {
        hpaeSignalProcessThread_->ActivateThread(shared_from_this());
    }
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::Init(bool isReload)
{
    hpaeSignalProcessThread_ = std::make_unique<HpaeSignalProcessThread>();
    auto request = [this, isReload] {
        Trace trace("HpaeInnerCapturerManager::Init");
        InitSinkInner(isReload);
    };
    SendRequestInner(request, __func__, true);
    hpaeSignalProcessThread_->ActivateThread(shared_from_this());
    return SUCCESS;
}
 
int32_t HpaeInnerCapturerManager::InitSinkInner(bool isReload)
{
    Trace trace("HpaeInnerCapturerManager::InitSinkInner");
    int32_t checkRet = CheckFramelen(sinkInfo_);
    if (checkRet != SUCCESS) {
        TriggerCallback(isReload ? RELOAD_AUDIO_SINK_RESULT : INIT_DEVICE_RESULT,
                        sinkInfo_.deviceName, ERR_INVALID_PARAM);
        return checkRet;
    }
    HpaeNodeInfo nodeInfo;
    nodeInfo.channels = sinkInfo_.channels;
    nodeInfo.format = sinkInfo_.format;
    nodeInfo.frameLen = sinkInfo_.frameLen;
    nodeInfo.nodeId = 0;
    nodeInfo.samplingRate = sinkInfo_.samplingRate;
    nodeInfo.sceneType = HPAE_SCENE_EFFECT_OUT;
    nodeInfo.deviceClass = sinkInfo_.deviceClass;
    nodeInfo.statusCallback = weak_from_this();
    hpaeInnerCapSinkNode_ = std::make_unique<HpaeInnerCapSinkNode>(nodeInfo);
    AUDIO_INFO_LOG("Init innerCapSinkNode");
    hpaeInnerCapSinkNode_->InnerCapturerSinkInit();
    isInit_.store(true);
    TriggerCallback(isReload ? RELOAD_AUDIO_SINK_RESULT :INIT_DEVICE_RESULT, sinkInfo_.deviceName, SUCCESS);
    return SUCCESS;
}

bool HpaeInnerCapturerManager::DeactivateThread()
{
    if (hpaeSignalProcessThread_ != nullptr) {
        hpaeSignalProcessThread_->DeactivateThread();
        hpaeSignalProcessThread_ = nullptr;
    }
    hpaeNoLockQueue_.HandleRequests();
    return true;
}

int32_t HpaeInnerCapturerManager::DeInit(bool isMoveDefault)
{
    Trace trace("HpaeInnerCapturerManager::DeInit[" + std::to_string(isMoveDefault) + "]");
    if (hpaeSignalProcessThread_ != nullptr) {
        hpaeSignalProcessThread_->DeactivateThread();
        hpaeSignalProcessThread_ = nullptr;
    }
    hpaeNoLockQueue_.HandleRequests();
    int32_t ret = SUCCESS;
    StopOuputNode();
    isInit_.store(false);
    if (isMoveDefault) {
        std::string sinkName = "";
        std::vector<uint32_t> ids;
        AUDIO_INFO_LOG("move all sink to default sink");
        MoveAllStreamToNewSinkInner(sinkName, ids, MOVE_ALL);
    }
    return ret;
}

int32_t HpaeInnerCapturerManager::Start(uint32_t streamId)
{
    auto request = [this, streamId]() {
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId) ||
            SafeGetMap(sourceOutputNodeMap_, streamId),\
            "no find streamId in sinkInputNodeMap and sourceOutputNodeMap");
        if (SafeGetMap(sinkInputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::StartRendererStream");
            AUDIO_INFO_LOG("StartCapRendererStream streamId %{public}u", streamId);
            sinkInputNodeMap_[streamId]->SetState(HPAE_SESSION_RUNNING);
            ConnectRendererInputSessionInner(streamId);
            SetSessionStateForRenderer(streamId, HPAE_SESSION_RUNNING);
            SetSessionFade(streamId, OPERATION_STARTED);
        } else if (SafeGetMap(sourceOutputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::StartCapturerStream");
            AUDIO_INFO_LOG("StartCapCapturerStream streamId %{public}u", streamId);
            if (hpaeInnerCapSinkNode_->GetSinkState() != STREAM_MANAGER_RUNNING) {
                hpaeInnerCapSinkNode_->InnerCapturerSinkStart();
            }
            sourceOutputNodeMap_[streamId]->SetState(HPAE_SESSION_RUNNING);
            ConnectCapturerOutputSessionInner(streamId);
            SetSessionStateForCapturer(streamId, HPAE_SESSION_RUNNING);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::Pause(uint32_t streamId)
{
    auto request = [this, streamId]() {
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId) ||
            SafeGetMap(sourceOutputNodeMap_, streamId),
            "no find streamId in sinkInputNodeMap and sourceOutputNodeMap");
        if (SafeGetMap(sinkInputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::PauseRendererStream");
            AUDIO_INFO_LOG("PauseCapRendererStream streamId %{public}u", streamId);
            if (!SetSessionFade(streamId, OPERATION_PAUSED)) {
                DisConnectRendererInputSessionInner(streamId);
            }
        } else if (SafeGetMap(sourceOutputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::PauseCapturerStream");
            AUDIO_INFO_LOG("PauseCapCapturerStream streamId %{public}u", streamId);
            DisConnectCapturerInputSessionInner(streamId);
            SetSessionStateForCapturer(streamId, HPAE_SESSION_PAUSED);
            TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_RECORD, streamId,
                HPAE_SESSION_PAUSED, OPERATION_PAUSED);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::Flush(uint32_t streamId)
{
    auto request = [this, streamId]() {
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId) ||
            SafeGetMap(sourceOutputNodeMap_, streamId),\
            "no find streamId in sinkInputNodeMap and sourceOutputNodeMap");
        if (SafeGetMap(sinkInputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::FlushRendererStream");
            AUDIO_INFO_LOG("FlushCapRendererStream streamId %{public}u", streamId);
            CHECK_AND_RETURN_LOG(rendererSessionNodeMap_.find(streamId) != rendererSessionNodeMap_.end(),
                "Flush not find streamId %{public}u", streamId);
            sinkInputNodeMap_[streamId]->Flush();
        } else if (SafeGetMap(sourceOutputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::FlushCapturerStream");
            AUDIO_INFO_LOG("FlushCapCapturerStream streamId %{public}u", streamId);
            CHECK_AND_RETURN_LOG(capturerSessionNodeMap_.find(streamId) != capturerSessionNodeMap_.end(),
                "Flush not find streamId %{public}u", streamId);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::Drain(uint32_t streamId)
{
    auto request = [this, streamId]() {
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId) ||
            SafeGetMap(sourceOutputNodeMap_, streamId),
            "no find streamId in sinkInputNodeMap and sourceOutputNodeMap");
        if (SafeGetMap(sinkInputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::DrainRendererStream");
            AUDIO_INFO_LOG("DrainCapRendererStream streamId %{public}u", streamId);
            CHECK_AND_RETURN_LOG(rendererSessionNodeMap_.find(streamId) != rendererSessionNodeMap_.end(),
                "Drain not find streamId %{public}u", streamId);
            sinkInputNodeMap_[streamId]->Drain();
            if (rendererSessionNodeMap_[streamId].state != HPAE_SESSION_RUNNING) {
                AUDIO_INFO_LOG("TriggerCallback Drain streamId %{public}u", streamId);
                TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_PLAY, streamId,
                    rendererSessionNodeMap_[streamId].state, OPERATION_DRAINED);
            }
        } else if (SafeGetMap(sourceOutputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::DrainCapturerStream");
            AUDIO_INFO_LOG("DrainCapCapturerStream streamId %{public}u", streamId);
            CHECK_AND_RETURN_LOG(capturerSessionNodeMap_.find(streamId) != capturerSessionNodeMap_.end(),
                "Drain not find streamId %{public}u", streamId);
            TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_RECORD, streamId,
                capturerSessionNodeMap_[streamId].state, OPERATION_DRAINED);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::Stop(uint32_t streamId)
{
    auto request = [this, streamId]() {
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId) ||
            SafeGetMap(sourceOutputNodeMap_, streamId),\
            "no find streamId in sinkInputNodeMap and sourceOutputNodeMap");
        if (SafeGetMap(sinkInputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::StopRendererStream");
            AUDIO_INFO_LOG("StopCapRendererStream streamId %{public}u", streamId);
            if (!SetSessionFade(streamId, OPERATION_STOPPED)) {
                DisConnectRendererInputSessionInner(streamId);
            }
        } else if (SafeGetMap(sourceOutputNodeMap_, streamId)) {
            Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::StopCapturerStream");
            AUDIO_INFO_LOG("StopCapCapturerStream streamId %{public}u", streamId);
            DisConnectCapturerInputSessionInner(streamId);
            SetSessionStateForCapturer(streamId, HPAE_SESSION_STOPPED);
            TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_RECORD, streamId,
                HPAE_SESSION_STOPPED, OPERATION_STOPPED);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::Release(uint32_t streamId)
{
    return DestroyStream(streamId);
}

int32_t HpaeInnerCapturerManager::SuspendStreamManager(bool isSuspend)
{
    Trace trace("HpaeInnerCapturerManager::SuspendStreamManager: " + std::to_string(isSuspend));
    auto request = [this, isSuspend]() {
        CHECK_AND_RETURN_LOG(hpaeInnerCapSinkNode_ != nullptr, "inner sink node is nullptr");
        if (isSuspend) {
            // todo fadout
            hpaeInnerCapSinkNode_->InnerCapturerSinkStop();
        } else {
            // todo fadout
            hpaeInnerCapSinkNode_->InnerCapturerSinkStart();
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::StopManager()
{
    Trace trace("StopManager");
    auto request = [this] {
        CHECK_AND_RETURN_LOG(hpaeInnerCapSinkNode_ != nullptr, "inner sink node is nullptr");
        hpaeInnerCapSinkNode_->InnerCapturerSinkStop();
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::SetMute(bool isMute)
{
    Trace trace("HpaeInnerCapturerManager::SetMute: " + std::to_string(isMute));
    auto request = [this, isMute]() {
        if (hpaeInnerCapSinkNode_ != nullptr) {
            hpaeInnerCapSinkNode_->SetMute(isMute);
        } else {
            AUDIO_INFO_LOG("hapeInnerCapSinkNode_ is nullptr");
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

void HpaeInnerCapturerManager::Process()
{
    Trace trace("HpaeInnerCapturerManager::Process");
    if (hpaeInnerCapSinkNode_ != nullptr && !sourceOutputNodeMap_.empty() && IsRunning()) {
        for (const auto& sourceOutputNodePair : sourceOutputNodeMap_) {
            if (capturerSessionNodeMap_[sourceOutputNodePair.first].state == HPAE_SESSION_RUNNING) {
                sourceOutputNodePair.second->DoProcess();
            }
        }
    }
}

void HpaeInnerCapturerManager::HandleMsg()
{
    hpaeNoLockQueue_.HandleRequests();
}

bool HpaeInnerCapturerManager::IsInit()
{
    return isInit_.load();
}

bool HpaeInnerCapturerManager::IsRunning(void)
{
    if (hpaeInnerCapSinkNode_ != nullptr && hpaeSignalProcessThread_ != nullptr) {
        return hpaeSignalProcessThread_->IsRunning() && hpaeInnerCapSinkNode_->GetSinkState() ==
            STREAM_MANAGER_RUNNING;
    } else {
        return false;
    }
}

bool HpaeInnerCapturerManager::IsMsgProcessing()
{
    return !hpaeNoLockQueue_.IsFinishProcess();
}

int32_t HpaeInnerCapturerManager::SetClientVolume(uint32_t streamId, float volume)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::SetRate(uint32_t streamId, int32_t rate)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::SetAudioEffectMode(uint32_t streamId, int32_t effectMode)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::GetAudioEffectMode(uint32_t streamId, int32_t &effectMode)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::SetPrivacyType(uint32_t streamId, int32_t privacyType)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::GetPrivacyType(uint32_t streamId, int32_t &privacyType)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::RegisterWriteCallback(uint32_t streamId,
    const std::weak_ptr<IStreamCallback> &callback)
{
    auto request = [this, streamId, callback]() {
        AUDIO_INFO_LOG("RegisterWriteCallback streamId %{public}u", streamId);
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId) ||
            SafeGetMap(sourceOutputNodeMap_, streamId),\
            "no find streamId in sinkInputNodeMap and sourceOutputNodeMap");
        if (SafeGetMap(sinkInputNodeMap_, streamId)) {
            sinkInputNodeMap_[streamId]->RegisterWriteCallback(callback);
        }
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

size_t HpaeInnerCapturerManager::GetWritableSize(uint32_t streamId)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::UpdateSpatializationState(
    uint32_t streamId, bool spatializationEnabled, bool headTrackingEnabled)
{
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::UpdateMaxLength(uint32_t streamId, uint32_t maxLength)
{
    return SUCCESS;
}

std::vector<SinkInput> HpaeInnerCapturerManager::GetAllSinkInputsInfo()
{
    std::vector<SinkInput> sinkInputs;
    return sinkInputs;
}

int32_t HpaeInnerCapturerManager::GetSinkInputInfo(uint32_t streamId, HpaeSinkInputInfo &sinkInputInfo)
{
    if (!SafeGetMap(sinkInputNodeMap_, streamId)) {
        return ERR_INVALID_OPERATION;
    }
    sinkInputInfo.nodeInfo = sinkInputNodeMap_[streamId]->GetNodeInfo();
    sinkInputInfo.rendererSessionInfo = rendererSessionNodeMap_[streamId];
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::RefreshProcessClusterByDevice()
{
    return SUCCESS;
}

HpaeSinkInfo HpaeInnerCapturerManager::GetSinkInfo()
{
    return sinkInfo_;
}

void HpaeInnerCapturerManager::OnFadeDone(uint32_t streamId)
{
    auto request = [this, streamId]() {
        Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::OnFadeDone");
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId),
            "Fade done, not find streamId %{public}u", streamId);
        CHECK_AND_RETURN_LOG(sinkInputNodeMap_[streamId]->GetState() != HPAE_SESSION_RUNNING,
            "no need disconnect renderer input session, %{public}u is running", streamId);
        DisConnectRendererInputSessionInner(streamId);
        IOperation operation = sinkInputNodeMap_[streamId]->GetState() == HPAE_SESSION_STOPPING ?
            OPERATION_STOPPED : OPERATION_PAUSED;
        HpaeSessionState state = operation == OPERATION_STOPPED ? HPAE_SESSION_STOPPED : HPAE_SESSION_PAUSED;
        SetSessionStateForRenderer(streamId, state);
        sinkInputNodeMap_[streamId]->SetState(state);
        TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_PLAY, streamId, state, operation);
    };
    SendRequestInner(request, __func__);
}

void HpaeInnerCapturerManager::OnNodeStatusUpdate(uint32_t streamId, IOperation operation)
{
    CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId), "no find streamId in sinkInputNodeMap");
    TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_PLAY, streamId,
        rendererSessionNodeMap_[streamId].state, operation);
}

int32_t HpaeInnerCapturerManager::RegisterReadCallback(uint32_t streamId,
    const std::weak_ptr<ICapturerStreamCallback> &callback)
{
    auto request = [this, streamId, callback]() {
        CHECK_AND_RETURN_LOG(SafeGetMap(sourceOutputNodeMap_, streamId), "no find streamId in sourceOutputNodeMap");
        AUDIO_INFO_LOG("RegisterReadCallback streamId %{public}u", streamId);
        sourceOutputNodeMap_[streamId]->RegisterReadCallback(callback);
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::GetSourceOutputInfo(uint32_t streamId, HpaeSourceOutputInfo &sourceOutputInfo)
{
    if (!SafeGetMap(sourceOutputNodeMap_, streamId)) {
        return ERR_INVALID_OPERATION;
    }
    sourceOutputInfo.nodeInfo = sourceOutputNodeMap_[streamId]->GetNodeInfo();
    sourceOutputInfo.capturerSessionInfo = capturerSessionNodeMap_[streamId];
    return SUCCESS;
}

std::vector<SourceOutput> HpaeInnerCapturerManager::GetAllSourceOutputsInfo()
{
    // to do
    std::vector<SourceOutput> sourceOutputs;
    return sourceOutputs;
}

int32_t HpaeInnerCapturerManager::CreateRendererInputSessionInner(const HpaeStreamInfo &streamInfo)
{
    Trace trace("[" + std::to_string(streamInfo.streamId) +
        "]HpaeInnerCapturerManager::CreateRendererInputSessionInner");
    HpaeNodeInfo nodeInfo;
    ConfigNodeInfo(nodeInfo, streamInfo);
    nodeInfo.nodeId = GetSinkInputNodeIdInner();
    nodeInfo.sceneType = HPAE_SCENE_EFFECT_NONE;
    nodeInfo.statusCallback = weak_from_this();
    nodeInfo.deviceClass = sinkInfo_.deviceClass;
    nodeInfo.deviceNetId = sinkInfo_.deviceNetId;
    AUDIO_INFO_LOG("nodeInfo.channels %{public}d, nodeInfo.format %{public}hhu, nodeInfo.frameLen %{public}d",
        nodeInfo.channels, nodeInfo.format, nodeInfo.frameLen);
    sinkInputNodeMap_[streamInfo.streamId] = std::make_shared<HpaeSinkInputNode>(nodeInfo);

    if (!SafeGetMap(rendererSceneClusterMap_, nodeInfo.sceneType)) {
        rendererSceneClusterMap_[nodeInfo.sceneType] = std::make_shared<HpaeProcessCluster>(nodeInfo, sinkInfo_);
        if (rendererSceneClusterMap_[nodeInfo.sceneType]->SetupAudioLimiter() != SUCCESS) {
            AUDIO_ERR_LOG("SetupAudioLimiter failed, streamId %{public}u", nodeInfo.streamId);
        }
    }
    rendererSceneClusterMap_[nodeInfo.sceneType]->CreateNodes(sinkInputNodeMap_[streamInfo.streamId]);
    sceneTypeToProcessClusterCount_++;
    // todo change nodeInfo
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::CreateCapturerInputSessionInner(const HpaeStreamInfo &streamInfo)
{
    Trace trace("[" + std::to_string(streamInfo.streamId) +
        "]HpaeInnerCapturerManager::CreateCapturerInputSessionInner");
    HpaeNodeInfo nodeInfo;
    ConfigNodeInfo(nodeInfo, streamInfo);
    nodeInfo.sceneType = HPAE_SCENE_EFFECT_NONE;
    nodeInfo.statusCallback = weak_from_this();
    nodeInfo.deviceClass = sinkInfo_.deviceClass;
    nodeInfo.deviceNetId = sinkInfo_.deviceNetId;
    AUDIO_INFO_LOG("nodeInfo.channels %{public}d, nodeInfo.format %{public}hhu, nodeInfo.frameLen %{public}d",
        nodeInfo.channels, nodeInfo.format, nodeInfo.frameLen);
    sourceOutputNodeMap_[streamInfo.streamId] = std::make_shared<HpaeSourceOutputNode>(nodeInfo);
    HpaeNodeInfo outputNodeInfo = hpaeInnerCapSinkNode_->GetNodeInfo();
    // todo change nodeInfo
    capturerAudioFormatConverterNodeMap_[streamInfo.streamId] =
        std::make_shared<HpaeAudioFormatConverterNode>(outputNodeInfo, nodeInfo);
    capturerAudioFormatConverterNodeMap_[streamInfo.streamId]->SetSourceNode(true);
    capturerSessionNodeMap_[streamInfo.streamId].sceneType = nodeInfo.sceneType;
    return SUCCESS;
}

void HpaeInnerCapturerManager::DeleteRendererInputNodeSession(const std::shared_ptr<HpaeSinkInputNode> &sinkInputNode)
{
    HpaeProcessorType sceneType = sinkInputNode->GetSceneType();
    if (SafeGetMap(rendererSceneClusterMap_, sceneType)) {
        uint32_t streamId = sinkInputNode->GetStreamId()();
        rendererSceneClusterMap_[sceneType]->DisConnect(sinkInputNode);
        if (rendererSceneClusterMap_[sceneType]->DestroyNodes(streamId) != SUCCESS) {
            AUDIO_WARNING_LOG("SessionId %{public}u, Nodes not found in innerCapture sceneCluster, cant destroy nodes",
                streamId);
        }
        sceneTypeToProcessClusterCount_--;
        if (sceneTypeToProcessClusterCount_ == 0) {
            HILOG_COMM_INFO("[DeleteRendererInputNodeSession]need to erase rendererSceneCluster, "
                "last stream: %{public}u", streamId);
        } else {
            AUDIO_INFO_LOG("%{public}u is not last stream, no need erase rendererSceneCluster", streamId);
        }
    }
}

int32_t HpaeInnerCapturerManager::DeleteRendererInputSessionInner(uint32_t streamId)
{
    Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::DeleteRendererInputSessionInner");
    auto sinkInputNode = SafeGetMap(sinkInputNodeMap_, streamId);
    CHECK_AND_RETURN_RET_LOG(sinkInputNode != nullptr, SUCCESS,
        "streamId %{public}u can not find in sinkInputNodeMap_.", streamId);
    DeleteRendererInputNodeSession(sinkInputNode);
#ifdef ENABLE_HIDUMP_DFX
    OnNotifyDfxNodeAdmin(false, sinkInputNode->GetNodeInfo());
#endif
    sinkInputNodeMap_.erase(streamId);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::DeleteCapturerInputSessionInner(uint32_t streamId)
{
    Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::DeleteCapturerInputSessionInner");
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(sourceOutputNodeMap_, streamId), SUCCESS,
        "streamId %{public}u can not find in sourceOutputNodeMap_.", streamId);
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(capturerAudioFormatConverterNodeMap_, streamId), SUCCESS,
        "streamId %{public}u can not find in capturerAudioFormatConverterNodeMap_.", streamId);
    // no need process cluster
    sourceOutputNodeMap_[streamId]->DisConnect(capturerAudioFormatConverterNodeMap_[streamId]);
    capturerAudioFormatConverterNodeMap_[streamId]->DisConnect(hpaeInnerCapSinkNode_);
    if (hpaeInnerCapSinkNode_->GetOutputPortNum() == 0) {
        hpaeInnerCapSinkNode_->InnerCapturerSinkStop();
    }
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::ConnectRendererInputSessionInner(uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(sinkInputNodeMap_, streamId), ERR_INVALID_PARAM,
        "streamId %{public}u can not find in sinkInputNodeMap_.", streamId);
    CHECK_AND_RETURN_RET_LOG(sinkInputNodeMap_[streamId]->GetState() == HPAE_SESSION_RUNNING, SUCCESS,
        "sink input node is running");
    HpaeProcessorType sceneType = sinkInputNodeMap_[streamId]->GetSceneType();
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(rendererSceneClusterMap_, sceneType), SUCCESS,
        "miss corresponding process cluster for scene type %{public}d", sceneType);
    // todo check if connect process cluster
    hpaeInnerCapSinkNode_->Connect(rendererSceneClusterMap_[sceneType]);
    CHECK_AND_RETURN_RET_LOG(rendererSceneClusterMap_[sceneType]->CheckNodes(streamId) == SUCCESS, ERROR,
        "SessionId %{public}u, Nodes not found in innerCapture sceneCluster, cant connect nodes", streamId);
    rendererSceneClusterMap_[sceneType]->Connect(sinkInputNodeMap_[streamId]);
    rendererSceneClusterMap_[sceneType]->SetLoudnessGain(streamId, sinkInputNodeMap_[streamId]->GetLoudnessGain());
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::ConnectCapturerOutputSessionInner(uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(sourceOutputNodeMap_, streamId), ERR_INVALID_PARAM,
        "streamId %{public}u can not find in sourceOutputCLusterMap.", streamId);
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(capturerAudioFormatConverterNodeMap_, streamId),
        ERR_INVALID_PARAM,
        "streamId %{public}u can not find in capturerAudioFormatConverterNodeMap_.", streamId);
    // todo connect gain node
    capturerAudioFormatConverterNodeMap_[streamId]->Connect(hpaeInnerCapSinkNode_);
    sourceOutputNodeMap_[streamId]->Connect(capturerAudioFormatConverterNodeMap_[streamId]);
    return SUCCESS;
}

void HpaeInnerCapturerManager::OnDisConnectProcessCluster(HpaeProcessorType sceneType)
{
    auto request = [this, sceneType]() {
        AUDIO_INFO_LOG("mixerNode trigger callback");
        if (SafeGetMap(rendererSceneClusterMap_, sceneType) &&
            rendererSceneClusterMap_[sceneType]->GetPreOutNum() == 0) {
            rendererSceneClusterMap_[sceneType]->DisConnectMixerNode();
            hpaeInnerCapSinkNode_->DisConnect(rendererSceneClusterMap_[sceneType]);
        }

        if (sceneTypeToProcessClusterCount_ == 0) {
            rendererSceneClusterMap_.erase(sceneType);
            AUDIO_INFO_LOG("erase rendererSceneCluster sceneType[%{public}d]", sceneType);
        } else {
            AUDIO_INFO_LOG("no need erase rendererSceneCluster sceneType[%{public}d]", sceneType);
        }
    };
    SendRequestInner(request, __func__);
}

int32_t HpaeInnerCapturerManager::DisConnectRendererInputSessionInner(uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(sinkInputNodeMap_, streamId), SUCCESS,
        "streamId %{public}u can not find in sinkInputNodeMap_.", streamId);
    HpaeProcessorType sceneType = sinkInputNodeMap_[streamId]->GetSceneType();
    if (SafeGetMap(rendererSceneClusterMap_, sceneType)) {
        rendererSceneClusterMap_[sceneType]->DisConnect(sinkInputNodeMap_[streamId]);
    }
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::DisConnectCapturerInputSessionInner(uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(sourceOutputNodeMap_, streamId), SUCCESS,
        "streamId %{public}u can not find in sourceOutputNodeMap_.", streamId);
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(capturerAudioFormatConverterNodeMap_, streamId), SUCCESS,
        "streamId %{public}u can not find in capturerAudioFormatConverterNodeMap_.", streamId);
    sourceOutputNodeMap_[streamId]->DisConnect(capturerAudioFormatConverterNodeMap_[streamId]);
    capturerAudioFormatConverterNodeMap_[streamId]->DisConnect(hpaeInnerCapSinkNode_);
    if (hpaeInnerCapSinkNode_->GetOutputPortNum() == 0) {
        hpaeInnerCapSinkNode_->InnerCapturerSinkStop();
    }
    return SUCCESS;
}

void HpaeInnerCapturerManager::SetSessionStateForRenderer(uint32_t streamId, HpaeSessionState renderState)
{
    rendererSessionNodeMap_[streamId].state = renderState;
}

void HpaeInnerCapturerManager::SetSessionStateForCapturer(uint32_t streamId, HpaeSessionState capturerState)
{
    capturerSessionNodeMap_[streamId].state = capturerState;
}

void HpaeInnerCapturerManager::SendRequestInner(Request &&request, const std::string &funcName, bool isInit)
{
    if (!isInit && !IsInit()) {
        AUDIO_INFO_LOG("not init, %{public}s excute failed", funcName.c_str());
        HpaeMessageQueueMonitor::ReportMessageQueueException(HPAE_INNER_CAPTURE_MANAGER_TYPE,
            funcName, "HpaeInnerCapturerManager not init");
        return;
    }
    hpaeNoLockQueue_.PushRequest(std::move(request));
    if (hpaeSignalProcessThread_ == nullptr) {
        AUDIO_INFO_LOG("hpaeSignalProcessThread_  inner capturer sink is nullptr, %{public}s excute failed",
            funcName.c_str());
        HpaeMessageQueueMonitor::ReportMessageQueueException(HPAE_INNER_CAPTURE_MANAGER_TYPE, funcName,
            "thread is nullptr");
        return;
    }
    hpaeSignalProcessThread_->Notify();
}

uint32_t HpaeInnerCapturerManager::GetSinkInputNodeIdInner()
{
    return sinkInputNodeCounter_++;
}

std::string HpaeInnerCapturerManager::GetThreadName()
{
    if (sinkInfo_.deviceName == "RemoteCastInnerCapturer") {
        AUDIO_INFO_LOG("threadName is RemoteCast");
        return "RemoteCast";
    }
    std::string threadName = "InnerCap";
    for (auto ch : sinkInfo_.deviceName) {
        if (ch >= '0' && ch <= '9') {
            threadName += ch;
        }
    }
    AUDIO_INFO_LOG("threadName change to %{public}s", threadName.c_str());
    return threadName;
}

std::string HpaeInnerCapturerManager::GetDeviceHDFDumpInfo()
{
    std::string config;
    TransDeviceInfoToString(sinkInfo_, config);
    return config;
}

int32_t HpaeInnerCapturerManager::SetLoudnessGain(uint32_t streamId, float loudnessGain)
{
    auto request = [this, streamId, loudnessGain]() {
        AUDIO_INFO_LOG("set loudnessGain %{public}f to streamId %{public}d", loudnessGain, streamId);
        std::shared_ptr<HpaeSinkInputNode> sinkInputNode = SafeGetMap(sinkInputNodeMap_, streamId);
        CHECK_AND_RETURN_LOG(sinkInputNode != nullptr,
            "session with Id %{public}d not in sinkInputNodeMap_", streamId);
        sinkInputNode->SetLoudnessGain(loudnessGain);

        HpaeProcessorType processorType = sinkInputNodeMap_[streamId]->GetSceneType();
        std::shared_ptr<HpaeProcessCluster> processCluster = SafeGetMap(rendererSceneClusterMap_, processorType);
        CHECK_AND_RETURN_LOG(processCluster != nullptr,
            "processCluster with sceneType %{public}d not exists", processorType);
        processCluster->SetLoudnessGain(streamId, loudnessGain);
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::DumpSinkInfo()
{
    CHECK_AND_RETURN_RET_LOG(IsInit(), ERR_ILLEGAL_STATE, "HpaeInnerCapturerManager not init");
    auto request = [this]() {
        AUDIO_INFO_LOG("DumpSinkInfo deviceName %{public}s", sinkInfo_.deviceName.c_str());
        UploadDumpSinkInfo(sinkInfo_.deviceName);
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

int32_t HpaeInnerCapturerManager::SetOffloadPolicy(uint32_t streamId, int32_t state)
{
    auto request = [this, streamId, state]() {
        Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::SetOffloadPolicy");
        AUDIO_INFO_LOG("SetOffloadPolicy streamId %{public}u, deviceName %{public}s, state %{public}d", streamId,
            sinkInfo_.deviceName.c_str(), state);
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId), "not find streamId %{public}u", streamId);
        sinkInputNodeMap_[streamId]->SetOffloadEnabled(state != OFFLOAD_DEFAULT);
    };
    SendRequestInner(request, __func__);
    return SUCCESS;
}

void HpaeInnerCapturerManager::SetSpeed(uint32_t streamId, float speed)
{
    auto request = [this, streamId, speed]() {
        Trace trace("[" + std::to_string(streamId) + "]HpaeInnerCapturerManager::SetSpeed");
        AUDIO_INFO_LOG("SetSpeed streamId %{public}u, deviceName %{public}s, speed %{public}f", streamId,
            sinkInfo_.deviceName.c_str(), speed);
        CHECK_AND_RETURN_LOG(SafeGetMap(sinkInputNodeMap_, streamId), "not find streamId %{public}u", streamId);
        sinkInputNodeMap_[streamId]->SetSpeed(speed);
    };
    SendRequestInner(request, __func__);
}

bool HpaeInnerCapturerManager::SetSessionFade(uint32_t streamId, IOperation operation)
{
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(sinkInputNodeMap_, streamId), false,
        "can not get input node of session %{public}u", streamId);
    HpaeProcessorType sceneType = sinkInputNodeMap_[streamId]->GetSceneType();
    CHECK_AND_RETURN_RET_LOG(SafeGetMap(rendererSceneClusterMap_, sceneType), false,
        "not fonnd sceneType: %{public}d in rendererSceneClusterMap", sceneType);

    std::shared_ptr<HpaeGainNode> sessionGainNode = nullptr;
    sessionGainNode = rendererSceneClusterMap_[sceneType]->GetGainNodeById(streamId);
    if (sessionGainNode == nullptr || !IsRunning()) {
        AUDIO_WARNING_LOG("session %{public}d do not have gain node or sink no running", streamId);
        if (operation != OPERATION_STARTED) {
            HpaeSessionState state = operation == OPERATION_STOPPED ? HPAE_SESSION_STOPPED : HPAE_SESSION_PAUSED;
            SetSessionStateForRenderer(streamId, state);
            sinkInputNodeMap_[streamId]->SetState(state);
            TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_PLAY, streamId, state, operation);
        }
        return false;
    }
    AUDIO_INFO_LOG("get gain node of session %{public}d operation %{public}d.", streamId, operation);

    if (sinkInputNodeMap_[streamId]->GetState() != HPAE_SESSION_STOPPING &&
        sinkInputNodeMap_[streamId]->GetState() != HPAE_SESSION_PAUSING) {
        sessionGainNode->SetFadeState(operation);
    }

    if (operation != OPERATION_STARTED) {
        HpaeSessionState state = operation == OPERATION_STOPPED ? HPAE_SESSION_STOPPING : HPAE_SESSION_PAUSING;
        SetSessionStateForRenderer(streamId, state);
        sinkInputNodeMap_[streamId]->SetState(state);
    }
    return true;
}

void HpaeInnerCapturerManager::TriggerStreamState(uint32_t streamId,
    const std::shared_ptr<HpaeSinkInputNode> &inputNode)
{
    HpaeSessionState inputState = inputNode->GetState();
    if (inputState == HPAE_SESSION_STOPPING || inputState == HPAE_SESSION_PAUSING) {
        HpaeSessionState state = inputState == HPAE_SESSION_PAUSING ? HPAE_SESSION_PAUSED : HPAE_SESSION_STOPPED;
        IOperation operation = inputState == HPAE_SESSION_PAUSING ? OPERATION_PAUSED : OPERATION_STOPPED;
        SetSessionStateForRenderer(streamId, state);
        inputNode->SetState(state);
        TriggerCallback(UPDATE_STATUS, HPAE_STREAM_CLASS_TYPE_PLAY, streamId, state, operation);
    }
}
}  // namespace HPAE
}  // namespace AudioStandard
}  // namespace OHOS