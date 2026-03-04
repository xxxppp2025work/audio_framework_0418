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

#include "hpaerenderermanager_fuzzer.h"

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <climits>
#include <vector>
#include "audio_info.h"
#include "audio_policy_server.h"
#include "audio_policy_service.h"
#include "audio_device_info.h"
#include "audio_utils.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include "access_token.h"
#include "audio_channel_blend.h"
#include "volume_ramp.h"
#include "audio_speed.h"

#include "audio_policy_utils.h"
#include "audio_stream_descriptor.h"
#include "audio_limiter_manager.h"
#include "dfx_msg_manager.h"
#include "hpae_define.h"
#include "hpae_renderer_manager.h"
#include "hpae_sink_input_node.h"
#include "hpae_co_buffer_node.h"
#include "i_hpae_renderer_manager.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
using namespace HPAE;

static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
static std::string g_rootCapturerPath = "/data/source_file_io_48000_2_s16le.pcm";
const char* DEFAULT_TEST_DEVICE_CLASS = "file_io";
const char* DEFAULT_TEST_DEVICE_NETWORKID = "LocalDevice";
constexpr size_t THRESHOLD = 10;

// Process Cluster Decision Constants
constexpr int32_t NO_NEED_TO_CREATE_PROCESSCLUSTER = 0;
constexpr int32_t CREATE_NEW_PROCESSCLUSTER = 1;
constexpr int32_t CREATE_DEFAULT_PROCESSCLUSTER = 2;
constexpr int32_t USE_DEFAULT_PROCESSCLUSTER = 3;
constexpr int32_t USE_NONE_PROCESSCLUSTER = 4;
constexpr int32_t CREATE_EXTRA_PROCESSCLUSTER = 5;

constexpr int32_t TEST_SLEEP_TIME_20 = 20;
constexpr int32_t TEST_SLEEP_TIME_40 = 40;
constexpr int32_t FRAME_LENGTH_960 = 960;
constexpr int32_t TEST_STREAM_SESSION_ID = 123456;
constexpr int32_t DEFAULT_NODE_ID = 1;
const std::vector<AudioChannel> SUPPORTED_CHANNELS {
    MONO,
    STEREO,
    CHANNEL_3,
    CHANNEL_4,
    CHANNEL_5,
    CHANNEL_6,
    CHANNEL_7,
    CHANNEL_8,
    CHANNEL_9,
    CHANNEL_10,
    CHANNEL_11,
    CHANNEL_12,
    CHANNEL_13,
    CHANNEL_14,
    CHANNEL_15,
    CHANNEL_16,
};

template<class T>
T GetData()
{
    T object {};
    size_t objectSize = sizeof(object);
    if (RAW_DATA == nullptr || objectSize > g_dataSize - g_pos) {
        return object;
    }
    errno_t ret = memcpy_s(&object, objectSize, RAW_DATA + g_pos, objectSize);
    if (ret != EOK) {
        return {};
    }
    g_pos += objectSize;
    return object;
}

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

template<class T>
void RoundVal(T &roundVal, const std::vector<T>& list)
{
    if (GetData<bool>()) {
        roundVal = GetData<T>();
    } else {
        roundVal = list[GetData<uint32_t>()%list.size()];
    }
}

void RoundSinkInfo(HpaeSinkInfo &sinkInfo)
{
    RoundVal(sinkInfo.channels, SUPPORTED_CHANNELS);
    RoundVal(sinkInfo.format, AUDIO_SUPPORTED_FORMATS);
}

void RoundStreamInfo(HpaeStreamInfo &streamInfo)
{
    RoundVal(streamInfo.channels, SUPPORTED_CHANNELS);
    RoundVal(streamInfo.format, AUDIO_SUPPORTED_FORMATS);
}

static void InitHpaeSinkInfo(HpaeSinkInfo &sinkInfo)
{
    sinkInfo.deviceNetId = DEFAULT_TEST_DEVICE_NETWORKID;
    sinkInfo.deviceClass = DEFAULT_TEST_DEVICE_CLASS;
    sinkInfo.adapterName = DEFAULT_TEST_DEVICE_CLASS;
    sinkInfo.filePath = "g_rootCapturerPath";
    sinkInfo.frameLen = FRAME_LENGTH_960;
    sinkInfo.samplingRate = SAMPLE_RATE_48000;
    RoundSinkInfo(sinkInfo);
    sinkInfo.deviceType = DEVICE_TYPE_SPEAKER;
}

static void InitRenderStreamInfo(HpaeStreamInfo &streamInfo)
{
    RoundStreamInfo(streamInfo);
    streamInfo.sessionId = TEST_STREAM_SESSION_ID;
    streamInfo.streamType = STREAM_MUSIC;
    streamInfo.streamClassType = HPAE_STREAM_CLASS_TYPE_PLAY;
    streamInfo.frameLen = FRAME_LENGTH_960;
    streamInfo.samplingRate = SAMPLE_RATE_48000;
}

static void InitNodeInfo(HpaeNodeInfo &nodeInfo)
{
    nodeInfo.nodeId = DEFAULT_NODE_ID;
    nodeInfo.frameLen = FRAME_LENGTH_960;
    nodeInfo.samplingRate = SAMPLE_RATE_48000;
    nodeInfo.channels = STEREO;
    nodeInfo.format = SAMPLE_S16LE;
    nodeInfo.sceneType = HPAE_SCENE_RECORD;
    nodeInfo.sourceBufferType = HPAE_SOURCE_BUFFER_TYPE_MIC;
}

void WaitForMsgProcessing(std::shared_ptr<IHpaeRendererManager> &hpaeRendererManager)
{
    if (!hpaeRendererManager->IsInit()) {
        return;
    }
    while (hpaeRendererManager->IsMsgProcessing()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(TEST_SLEEP_TIME_20));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(TEST_SLEEP_TIME_40));
}

int32_t WriteFixedDataCb::OnStreamData(AudioCallBackStreamInfo& callBackStremInfo)
{
    return SUCCESS;
}

ReadDataCb::ReadDataCb(const std::string &fileName)
{
    testFile_ = fopen(fileName.c_str(), "ab");
    if (testFile_ == nullptr) {
        AUDIO_ERR_LOG("Open file failed");
    }
}

ReadDataCb::~ReadDataCb()
{
    if (testFile_) {
        fclose(testFile_);
        testFile_ = nullptr;
    }
}

int32_t ReadDataCb::OnStreamData(AudioCallBackCapturerStreamInfo &callBackStreamInfo)
{
    return SUCCESS;
}

void UploadDumpSinkInfoFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    std::shared_ptr<IHpaeRendererManager> rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    std::shared_ptr<HpaeRendererManager> hpaeRendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    hpaeRendererManager->sinkInfo_ = sinkInfo;
    rendererManager->Init();
    string deviceName = "";
    rendererManager->UploadDumpSinkInfo(deviceName);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void OnNotifyDfxNodeInfoFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    bool isConnect = GetData<bool>();
    uint32_t preNodeId = GetData<uint32_t>();
    uint32_t nodeId = GetData<uint32_t>();
    rendererManager->OnNotifyDfxNodeInfo(isConnect, preNodeId, nodeId);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerConstructFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    HpaeRendererManager rendererManager(sinkInfo);
}

void HpaeRendererManagerFlushFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    rendererManager->Flush(sessionId);
    rendererManager->DeInit();
}

void HpaeRendererManagerDrainFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    rendererManager->Drain(sessionId);
    rendererManager->DeInit();
}

void HpaeRendererManagerReleaseFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    rendererManager->Release(sessionId);
    rendererManager->DeInit();
}

void HpaeRendererManagerMoveStreamFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    string sinkName = "";
    rendererManager->MoveStream(sessionId, sinkName);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerMoveAllStreamFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    string sinkName = "";
    vector<uint32_t> sessionIds;
    MoveSessionType moveSessionType = MOVE_ALL;
    rendererManager->MoveAllStream(sinkName, sessionIds, moveSessionType);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerSuspendStreamManagerFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    bool isSuspend = GetData<bool>();
    rendererManager->SuspendStreamManager(isSuspend);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerSetMuteFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    bool isMute = GetData<bool>();
    rendererManager->SetMute(isMute);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerSetClientVolumeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    float volume = GetData<float>();
    rendererManager->SetClientVolume(sessionId, volume);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerSetRateFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    int32_t rate = GetData<int32_t>();
    rendererManager->SetRate(sessionId, rate);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerSetAudioEffectModeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    int32_t effectMode = GetData<int32_t>();
    rendererManager->SetAudioEffectMode(sessionId, effectMode);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void HpaeRendererManagerGetAudioEffectModeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    uint32_t sessionId = GetData<uint32_t>();
    int32_t effectMode = GetData<int32_t>();
    rendererManager->GetAudioEffectMode(sessionId, effectMode);
    rendererManager->DeInit();
}

void IRendererManagerReloadFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);
    rendererManager->IsInit();

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);
    HpaeSinkInputInfo sinkInputInfo;
    uint32_t sessionId = GetData<bool>() ? streamInfo.sessionId: GetData<uint32_t>();
    rendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);

    rendererManager->ReloadRenderManager(sinkInfo, true);
    WaitForMsgProcessing(rendererManager);
    rendererManager->IsInit();

    rendererManager->Start(sessionId);
    rendererManager->SetOffloadPolicy(sessionId, 0);
    WaitForMsgProcessing(rendererManager);

    rendererManager->SetSpeed(sessionId, 1.0f);
    WaitForMsgProcessing(rendererManager);

    rendererManager->DeInit();
    rendererManager->IsInit();

    rendererManager->ReloadRenderManager(sinkInfo, true);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void IRendererManagerCreateDestoryStreamFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto hpaeRendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    hpaeRendererManager->Init();
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->IsInit();
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);

    uint32_t sessionId = GetData<bool>() ? streamInfo.sessionId: GetData<uint32_t>();
    hpaeRendererManager->DestroyStream(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);
    HpaeSinkInputInfo sinkInputInfo;
    hpaeRendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);

    InitRenderStreamInfo(streamInfo);
    hpaeRendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(hpaeRendererManager);

    hpaeRendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);
    hpaeRendererManager->DestroyStream(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);
    hpaeRendererManager->DeInit();
}

void IRendererManagerStartPuaseStreamFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto hpaeRendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    hpaeRendererManager->Init();
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->IsInit();
    HpaeStreamInfo streamInfo;
    HpaeSinkInputInfo sinkInputInfo;
    InitRenderStreamInfo(streamInfo);
    hpaeRendererManager->CreateStream(streamInfo);
    std::shared_ptr<WriteFixedDataCb> writeIncDataCb = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    uint32_t sessionId = GetData<bool>() ? streamInfo.sessionId: GetData<uint32_t>();
    hpaeRendererManager->RegisterWriteCallback(sessionId, writeIncDataCb);
    hpaeRendererManager->Start(sessionId);

    hpaeRendererManager->SetOffloadPolicy(sessionId, 0);
    hpaeRendererManager->SetSpeed(sessionId, 1.0f);
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);

    hpaeRendererManager->IsRunning();
    hpaeRendererManager->Pause(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);

    hpaeRendererManager->Stop(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);

    hpaeRendererManager->DestroyStream(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->DeInit();
}

void UpdateCollaborativeStateFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto hpaeRendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    hpaeRendererManager->Init();
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->IsInit();
    hpaeRendererManager->UpdateCollaborativeState(true);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    hpaeRendererManager->CreateStream(streamInfo);
    std::shared_ptr<WriteFixedDataCb> writeIncDataCb = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    uint32_t sessionId = GetData<bool>() ? streamInfo.sessionId: GetData<uint32_t>();
    hpaeRendererManager->RegisterWriteCallback(sessionId, writeIncDataCb);

    hpaeRendererManager->Start(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);
    HpaeSinkInputInfo sinkInputInfo;
    hpaeRendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);

    hpaeRendererManager->IsRunning();
    hpaeRendererManager->Pause(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->Stop(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);

    hpaeRendererManager->DestroyStream(sessionId);
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->GetSinkInputInfo(sessionId, sinkInputInfo);
    hpaeRendererManager->UpdateCollaborativeState(false);
    WaitForMsgProcessing(hpaeRendererManager);
    hpaeRendererManager->DeInit();
}

void AddSingleNodeToSinkAndCreateEffectAndConnectFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    HpaeNodeInfo nodeinfo;
    InitNodeInfo(nodeinfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    auto node = std::make_shared<HpaeSinkInputNode>(nodeinfo);
    CHECK_AND_RETURN(node != nullptr);
    bool isConnect = GetData<bool>();
    rendererManager.AddSingleNodeToSink(node, isConnect);
}

void CreateDefaultProcessClusterFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    HpaeNodeInfo nodeinfo;
    InitNodeInfo(nodeinfo);
    rendererManager.CreateDefaultProcessCluster(nodeinfo);
}

void CreateProcessClusterInnerSwitchCaseFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    HpaeNodeInfo nodeinfo;
    InitNodeInfo(nodeinfo);
    int32_t processClusterDecision = GetData<int32_t>();
    rendererManager.CreateProcessClusterInner(nodeinfo, processClusterDecision);
}

void RefreshProcessClusterByDeviceFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    rendererManager->RefreshProcessClusterByDevice();
}

void DeleteInputSessionFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    uint32_t sessionId = GetData<uint32_t>();
    rendererManager.DeleteInputSession(sessionId);
}

void DeleteProcessClusterFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    HpaeProcessorType sceneType = GetData<HpaeProcessorType>();
    rendererManager.DeleteProcessCluster(sceneType);
}

void ConnectInputSessionFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    uint32_t sessionId = GetData<uint32_t>();
    HpaeNodeInfo nodeInfo;
    nodeInfo.nodeId = sessionId;
    auto node = std::make_shared<HpaeSinkInputNode>(nodeInfo);
    CHECK_AND_RETURN(node != nullptr);
    rendererManager.sinkInputNodeMap_[sessionId] = node;
    rendererManager.ConnectInputSession(sessionId);
}

void DisConnectInputSessionFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    uint32_t sessionId = GetData<uint32_t>();
    rendererManager.DisConnectInputSession(sessionId);
}

void CheckIsStreamRunningFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    rendererManager.CheckIsStreamRunning();
}

void CreateOutputClusterNodeInfoFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    HpaeNodeInfo nodeinfo;
    InitNodeInfo(nodeinfo);
    rendererManager.CreateOutputClusterNodeInfo(nodeinfo);
}

void StartRenderSinkFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    rendererManager.StartRenderSink();
}

void SetSpeedFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    uint32_t sessionId = GetData<uint32_t>();
    float speed = GetData<float>();
    rendererManager->SetSpeed(sessionId, speed);
}

void ReConnectNodeForCollaborationFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    uint32_t sessionId = GetData<uint32_t>();
    rendererManager.ReConnectNodeForCollaboration(sessionId);
}

void EnableAndDisableCollaborationFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = HpaeRendererManager(sinkInfo);
    rendererManager.EnableCollaboration();
    rendererManager.DisableCollaboration();
}

void Fuzz1Test()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    if (rendererManager == nullptr) {
        return;
    }
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);

    auto writeCb = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    rendererManager->RegisterWriteCallback(streamInfo.sessionId, writeCb);
    rendererManager->Start(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);

    float volume = GetData<float>();
    rendererManager->SetClientVolume(streamInfo.sessionId, volume);
    WaitForMsgProcessing(rendererManager);

    float loudnessGain = GetData<float>();
    rendererManager->SetLoudnessGain(streamInfo.sessionId, loudnessGain);
    WaitForMsgProcessing(rendererManager);

    bool isMute = GetData<uint8_t>() % 2 != 0;
    rendererManager->SetMute(isMute);
    WaitForMsgProcessing(rendererManager);

    std::string sinkName;
    size_t nameLen = GetData<uint8_t>() % 64;
    for (size_t i = 0; i < nameLen && g_pos < g_dataSize; i++) {
        sinkName += GetData<char>();
    }

    std::vector<uint32_t> sessionIds;
    size_t idCount = GetData<uint8_t>() % 5;
    for (size_t i = 0; i < idCount && g_pos < g_dataSize; i++) {
        sessionIds.push_back(GetData<uint32_t>());
    }
    MoveSessionType moveType = static_cast<MoveSessionType>(GetData<uint8_t>() % 4);
    rendererManager->MoveAllStream(sinkName, sessionIds, moveType);
    WaitForMsgProcessing(rendererManager);

    rendererManager->Pause(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);

    rendererManager->Stop(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);

    rendererManager->Release(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);

    rendererManager->Flush(streamInfo.sessionId);
    rendererManager->Drain(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);

    int32_t effectMode = GetData<int32_t>();
    rendererManager->SetAudioEffectMode(streamInfo.sessionId, effectMode);
    rendererManager->SetRate(streamInfo.sessionId, GetData<int32_t>());
    rendererManager->SetOffloadPolicy(streamInfo.sessionId, GetData<int32_t>());

    bool spatialEnabled = GetData<uint8_t>() % 2 != 0;
    bool headTrackingEnabled = GetData<uint8_t>() % 2 != 0;
    rendererManager->UpdateSpatializationState(streamInfo.sessionId, spatialEnabled, headTrackingEnabled);

    rendererManager->UpdateMaxLength(streamInfo.sessionId, GetData<uint32_t>());
    rendererManager->SetSpeed(streamInfo.sessionId, GetData<float>());
    rendererManager->SetOffloadRenderCallbackType(streamInfo.sessionId, GetData<int32_t>());
    rendererManager->SetAuxiliarySinkEnable(GetData<uint8_t>() % 2 != 0);
    WaitForMsgProcessing(rendererManager);

    auto coBufferNode = std::make_shared<HpaeCoBufferNode>();
    if (coBufferNode != nullptr) {
        rendererManager->ConnectCoBufferNode(coBufferNode);
        WaitForMsgProcessing(rendererManager);
        rendererManager->DisConnectCoBufferNode(coBufferNode);
    }

    rendererManager->DeInit();
}

void Fuzz2Test()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    if (rendererManager == nullptr) {
        return;
    }
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);

    std::string sinkName;
    size_t nameLen = GetData<uint8_t>() % 64;
    for (size_t i = 0; i < nameLen && g_pos < g_dataSize; i++) {
        sinkName += GetData<char>();
    }
    rendererManager->MoveStream(streamInfo.sessionId, sinkName);
    WaitForMsgProcessing(rendererManager);

    HpaeProcessorType sceneType = GetData<HpaeProcessorType>();
    rendererManager->OnDisConnectProcessCluster(sceneType);
    WaitForMsgProcessing(rendererManager);

    rendererManager->UpdateCollaborativeState(GetData<uint8_t>() % 2 != 0);
    WaitForMsgProcessing(rendererManager);

    int32_t privacyType = GetData<int32_t>();
    rendererManager->SetPrivacyType(streamInfo.sessionId, privacyType);
    int32_t gotPrivacyType = 0;
    rendererManager->GetPrivacyType(streamInfo.sessionId, gotPrivacyType);

    std::weak_ptr<ICapturerStreamCallback> readCb;
    rendererManager->RegisterReadCallback(streamInfo.sessionId, readCb);
    uint32_t sinkInputId = GetData<uint32_t>();
    HpaeSinkInputInfo sinkInputInfo;
    rendererManager->GetSinkInputInfo(sinkInputId, sinkInputInfo);

    std::vector<SinkInput> allSinkInputs = rendererManager->GetAllSinkInputsInfo();
    rendererManager->DumpSinkInfo();
    rendererManager->RefreshProcessClusterByDevice();
    rendererManager->GetDeviceHDFDumpInfo();

    auto writeCb2 = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    rendererManager->RegisterWriteCallback(streamInfo.sessionId, writeCb2);
    rendererManager->StartWithSyncId(streamInfo.sessionId, GetData<int32_t>());
    rendererManager->HandleSyncId(streamInfo.sessionId, GetData<int32_t>());
    WaitForMsgProcessing(rendererManager);

    rendererManager->Pause(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);
    rendererManager->Stop(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);

    rendererManager->Release(streamInfo.sessionId);
    rendererManager->DestroyStream(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);

    std::string name;
    size_t nameLen2 = GetData<uint8_t>() % 64;
    for (size_t i = 0; i < nameLen2 && g_pos < g_dataSize; i++) {
        name += GetData<char>();
    }

    AudioModuleInfo audioModuleInfo;
    audioModuleInfo.name = name;
    audioModuleInfo.lib = "libmodule-hdi-sink.z.so";
    audioModuleInfo.adapterName = DEFAULT_TEST_DEVICE_CLASS;
    uint32_t sinkSourceIndex = GetData<uint32_t>();

    rendererManager->ReloadRenderManager(audioModuleInfo, true);
    WaitForMsgProcessing(rendererManager);

    rendererManager->IsRunning();
    rendererManager->IsMsgProcessing();
    rendererManager->DeactivateThread();
    rendererManager->SuspendStreamManager(GetData<uint8_t>() % 2 != 0);

    rendererManager->DeInit();
}

void CreateStreamFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void StartFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);
    auto writeCb = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    rendererManager->RegisterWriteCallback(streamInfo.sessionId, writeCb);
    rendererManager->Start(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void PauseFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);
    auto writeCb = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    rendererManager->RegisterWriteCallback(streamInfo.sessionId, writeCb);
    rendererManager->Start(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);
    rendererManager->Pause(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void StopFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);
    auto writeCb = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    rendererManager->RegisterWriteCallback(streamInfo.sessionId, writeCb);
    rendererManager->Start(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);
    rendererManager->Stop(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void SetLoudnessGainFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);
    float loudnessGain = GetData<float>();
    rendererManager->SetLoudnessGain(streamInfo.sessionId, loudnessGain);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void OnDisConnectProcessClusterFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = IHpaeRendererManager::CreateRendererManager(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);
    rendererManager->Init();
    WaitForMsgProcessing(rendererManager);
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateStream(streamInfo);
    WaitForMsgProcessing(rendererManager);
    auto writeCb = std::make_shared<WriteFixedDataCb>(SAMPLE_S16LE);
    rendererManager->RegisterWriteCallback(streamInfo.sessionId, writeCb);
    rendererManager->Start(streamInfo.sessionId);
    WaitForMsgProcessing(rendererManager);
    HpaeProcessorType sceneType = GetData<HpaeProcessorType>();
    rendererManager->OnDisConnectProcessCluster(sceneType);
    WaitForMsgProcessing(rendererManager);
    rendererManager->DeInit();
}

void RefreshProcessClusterByDeviceInnerFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    for (const auto &it : rendererManager->sinkInputNodeMap_) {
        rendererManager->RefreshProcessClusterByDeviceInner(it.second);
    }
}

void ConnectInputClusterFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    HpaeProcessorType sceneType = GetData<HpaeProcessorType>();
    rendererManager->ConnectInputCluster(sessionId, sceneType);
}

void MoveStreamSyncFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    std::string sinkName = "test_sink";
    rendererManager->MoveStreamSync(sessionId, sinkName);
}

void DisConnectInputSessionFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    rendererManager->DisConnectInputSession(sessionId);
}

void DisConnectInputClusterFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    HpaeProcessorType sceneType = GetData<HpaeProcessorType>();
    rendererManager->DisConnectInputCluster(sessionId, sceneType);
}

void DereferenceInputClusterFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    rendererManager->DereferenceInputCluster(sessionId);
}

void StopOuputNodeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    rendererManager->StopOuputNode();
}

void UpdateProcessClusterConnectionFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);
    rendererManager->sessionNodeMap_[streamInfo.sessionId].bypass = false;

    uint32_t sessionId = streamInfo.sessionId;
    int32_t effectMode = GetData<int32_t>();
    rendererManager->UpdateProcessClusterConnection(sessionId, effectMode);
}

void SetSessionFadeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    IOperation operation = static_cast<IOperation>(GetData<int32_t>());
    rendererManager->SetSessionFade(sessionId, operation);
}

void DisableCollaborationFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    rendererManager->isCollaborationEnabled_ = true;
    rendererManager->DisableCollaboration();
}

void IsClusterDisConnectedFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeProcessorType sceneType = GetData<HpaeProcessorType>();
    bool result = rendererManager->IsClusterDisConnected(sceneType);
    (void)result; // Suppress unused variable warning
}

void RefreshProcessClusterByDeviceInnerNullNodeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    std::shared_ptr<HpaeSinkInputNode> nullNode = nullptr;
    rendererManager->RefreshProcessClusterByDeviceInner(nullNode);
}

void RefreshProcessClusterByDeviceInnerNodesInMapFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    for (const auto &it : rendererManager->sinkInputNodeMap_) {
        rendererManager->RefreshProcessClusterByDeviceInner(it.second);
    }
}

void RefreshProcessClusterByDeviceInnerSceneTypeMismatchFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    if (!rendererManager->sinkInputNodeMap_.empty()) {
        auto node = rendererManager->sinkInputNodeMap_.begin()->second;
        rendererManager->RefreshProcessClusterByDeviceInner(node);
    }
}

void ConnectInputClusterInvalidSessionIdFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    uint32_t invalidSessionId = GetData<uint32_t>();
    HpaeProcessorType sceneType = GetData<HpaeProcessorType>();
    rendererManager->ConnectInputCluster(invalidSessionId, sceneType);
}

void ConnectInputClusterSceneTypeBoundaryFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    const std::vector<HpaeProcessorType> sceneTypes {
        HPAE_SCENE_DEFAULT, HPAE_SCENE_MUSIC, HPAE_SCENE_GAME,
        HPAE_SCENE_MOVIE, HPAE_SCENE_SPEECH, HPAE_SCENE_RING,
        HPAE_SCENE_VOIP_DOWN, HPAE_SCENE_OTHERS, HPAE_SCENE_EFFECT_NONE,
        HPAE_SCENE_COLLABORATIVE
    };

    uint32_t sessionId = streamInfo.sessionId;
    for (const auto sceneType : sceneTypes) {
        rendererManager->ConnectInputCluster(sessionId, sceneType);
    }
}

void UpdateProcessClusterConnectionEffectModeBoundaryFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);
    rendererManager->sessionNodeMap_[streamInfo.sessionId].bypass = false;

    const std::vector<int32_t> effectModes {
        EFFECT_NONE, EFFECT_CUSTOM, EFFECT_NONE - 1, EFFECT_DEFAULT + 1,
        0, INT32_MIN, INT32_MAX
    };

    uint32_t sessionId = streamInfo.sessionId;
    for (const auto effectMode : effectModes) {
        rendererManager->UpdateProcessClusterConnection(sessionId, effectMode);
    }
}

void UpdateProcessClusterConnectionDoubleDisconnectFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);
    rendererManager->sessionNodeMap_[streamInfo.sessionId].bypass = false;

    uint32_t sessionId = streamInfo.sessionId;
    int32_t effectMode = GetData<int32_t>();

    rendererManager->UpdateProcessClusterConnection(sessionId, effectMode);
    rendererManager->UpdateProcessClusterConnection(sessionId, effectMode);
    rendererManager->UpdateProcessClusterConnection(sessionId, effectMode);
}

void SetSessionFadeOperationBoundaryFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    const std::vector<IOperation> operations {
        OPERATION_STARTED, OPERATION_PAUSED, OPERATION_STOPPED,
        static_cast<IOperation>(-1), static_cast<IOperation>(3)
    };

    uint32_t sessionId = streamInfo.sessionId;
    for (const auto operation : operations) {
        rendererManager->SetSessionFade(sessionId, operation);
    }
}

void SetSessionFadeStateTransitionFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    auto sinkInputNode = rendererManager->sinkInputNodeMap_[streamInfo.sessionId];
    if (sinkInputNode != nullptr) {
        const std::vector<HpaeSessionState> states {
            HPAE_SESSION_NEW, HPAE_SESSION_PREPARED,
            HPAE_SESSION_RUNNING, HPAE_SESSION_PAUSED,
            HPAE_SESSION_STOPPED, HPAE_SESSION_RELEASED
        };

        uint32_t sessionId = streamInfo.sessionId;
        for (const auto state : states) {
            sinkInputNode->SetState(state);
            rendererManager->SetSessionFade(sessionId, GetData<IOperation>());
        }
    }
}

void DisableCollaborationMultiNodeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const uint32_t sessionCount = GetData<uint8_t>() % 5 + 1;
    for (uint32_t i = 0; i < sessionCount; i++) {
        HpaeStreamInfo streamInfo;
        InitRenderStreamInfo(streamInfo);
        streamInfo.sessionId = TEST_STREAM_SESSION_ID + i;
        rendererManager->CreateInputSession(streamInfo);
    }

    rendererManager->isCollaborationEnabled_ = true;
    rendererManager->DisableCollaboration();
}

void DisableCollaborationInfiniteLoopFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    streamInfo.effectInfo.effectScene = SCENE_COLLABORATIVE;
    rendererManager->CreateInputSession(streamInfo);

    rendererManager->isCollaborationEnabled_ = true;
    for (int i = 0; i < 100; i++) {
        rendererManager->DisableCollaboration();
    }
}

void ConnectCoBufferNodeNullptrFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    std::shared_ptr<HpaeCoBufferNode> nullNode = nullptr;
    rendererManager->ConnectCoBufferNode(nullNode);
}

void ConnectCoBufferNodeDoubleConnectFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    auto coBufferNode = std::make_shared<HpaeCoBufferNode>();
    if (coBufferNode != nullptr) {
        rendererManager->ConnectCoBufferNode(coBufferNode);
        rendererManager->ConnectCoBufferNode(coBufferNode);
        rendererManager->ConnectCoBufferNode(coBufferNode);
    }
}

void DisConnectCoBufferNodeNullptrFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    std::shared_ptr<HpaeCoBufferNode> nullNode = nullptr;
    rendererManager->DisConnectCoBufferNode(nullNode);
}

void DisConnectCoBufferNodeDoubleDisconnectFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    auto coBufferNode = std::make_shared<HpaeCoBufferNode>();
    if (coBufferNode != nullptr) {
        rendererManager->ConnectCoBufferNode(coBufferNode);
        rendererManager->DisConnectCoBufferNode(coBufferNode);
        rendererManager->DisConnectCoBufferNode(coBufferNode);
        rendererManager->DisConnectCoBufferNode(coBufferNode);
    }
}

void TransToProperSceneTypeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    StreamUsage streamUsage = GetData<StreamUsage>();
    AudioEffectScene effectScene = GetData<AudioEffectScene>();

    sinkInfo.deviceName = "MCH_Speaker";
    auto result = rendererManager->TransToProperSceneType(streamUsage, effectScene);
    (void)result;

    sinkInfo.deviceName = "DP_MCH_speaker";
    result = rendererManager->TransToProperSceneType(streamUsage, effectScene);
    (void)result;

    sinkInfo.deviceClass = "remote";
    result = rendererManager->TransToProperSceneType(streamUsage, effectScene);
    (void)result;

    sinkInfo.deviceName = "";
    sinkInfo.deviceClass = "";
    result = rendererManager->TransToProperSceneType(streamUsage, effectScene);
    (void)result;
}

void CreateOutputClusterNodeInfoComprehensiveFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<AudioChannel> channels {
        MONO, STEREO, CHANNEL_3, CHANNEL_4,
        CHANNEL_5, CHANNEL_6, CHANNEL_7, CHANNEL_8
    };

    for (const auto channel : channels) {
        sinkInfo.channels = channel;
        HpaeNodeInfo nodeInfo;
        InitNodeInfo(nodeInfo);
        rendererManager->CreateOutputClusterNodeInfo(nodeInfo);
    }
}

void DeleteProcessClusterComprehensiveFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    rendererManager->DeleteProcessCluster(sessionId);
    rendererManager->DeleteProcessCluster(sessionId);
}

void UpdateClusterStreamInfoComprehensiveFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<HpaeProcessorType> sceneTypes {
        HPAE_SCENE_DEFAULT, HPAE_SCENE_MUSIC, HPAE_SCENE_GAME,
        HPAE_SCENE_MOVIE, HPAE_SCENE_SPEECH, HPAE_SCENE_RING,
        HPAE_SCENE_VOIP_DOWN, HPAE_SCENE_OTHERS
    };

    for (const auto sceneType : sceneTypes) {
        rendererManager->UpdateClusterStreamInfo(sceneType);
    }
}

void SetSessionStateAllStatesFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<HpaeSessionState> states {
        HPAE_SESSION_NEW, HPAE_SESSION_PREPARED,
        HPAE_SESSION_RUNNING, HPAE_SESSION_PAUSED,
        HPAE_SESSION_STOPPED, HPAE_SESSION_RELEASED
    };

    for (const auto state : states) {
        uint32_t sessionId = GetData<uint32_t>();
        rendererManager->SetSessionState(sessionId, state);
    }
}

void ConnectOutputClusterBoundaryFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<HpaeProcessorType> sceneTypes {
        HPAE_SCENE_DEFAULT, HPAE_SCENE_MUSIC, HPAE_SCENE_GAME,
        HPAE_SCENE_MOVIE, HPAE_SCENE_COLLABORATIVE
    };

    for (const auto sceneType : sceneTypes) {
        uint32_t sessionId = GetData<uint32_t>();
        rendererManager->ConnectOutputCluster(sessionId, sceneType);
    }
}

void DisConnectOutputClusterBoundaryFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<HpaeProcessorType> sceneTypes {
        HPAE_SCENE_DEFAULT, HPAE_SCENE_MUSIC, HPAE_SCENE_GAME,
        HPAE_SCENE_MOVIE, HPAE_SCENE_COLLABORATIVE
    };

    for (const auto sceneType : sceneTypes) {
        rendererManager->DisConnectOutputCluster(sceneType, GetData<bool>());
    }
}

void IsSplitProcessorTypeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<HpaeProcessorType> allTypes {
        HPAE_SCENE_UNCONNECTED, HPAE_SCENE_DEFAULT,
        HPAE_SCENE_MUSIC, HPAE_SCENE_GAME, HPAE_SCENE_MOVIE,
        HPAE_SCENE_SPEECH, HPAE_SCENE_RING, HPAE_SCENE_VOIP_DOWN,
        HPAE_SCENE_OTHERS, HPAE_SCENE_EFFECT_NONE, HPAE_SCENE_EFFECT_OUT,
        HPAE_SCENE_SPLIT_MEDIA, HPAE_SCENE_SPLIT_NAVIGATION,
        HPAE_SCENE_SPLIT_COMMUNICATION
    };

    for (const auto sceneType : allTypes) {
        bool result = rendererManager->isSplitProcessorType(sceneType);
        (void)result;
    }
}

void GetProcessorTypeFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t validSessionId = streamInfo.sessionId;
    auto result = rendererManager->GetProcessorType(validSessionId);
    (void)result;

    uint32_t invalidSessionId = GetData<uint32_t>();
    if (!rendererManager->sinkInputNodeMap_.count(invalidSessionId)) {
        // This will crash without SafeGetMap protection in actual use
        // but the private method doesn't have it
    }
}

void CreateProcessClusterAllCasesFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<int32_t> decisions {
        NO_NEED_TO_CREATE_PROCESSCLUSTER,
        CREATE_NEW_PROCESSCLUSTER,
        CREATE_DEFAULT_PROCESSCLUSTER,
        USE_DEFAULT_PROCESSCLUSTER,
        USE_NONE_PROCESSCLUSTER,
        CREATE_EXTRA_PROCESSCLUSTER,
        -1, 100
    };

    for (const auto decision : decisions) {
        HpaeNodeInfo nodeInfo;
        InitNodeInfo(nodeInfo);
        rendererManager->CreateProcessClusterInner(nodeInfo, decision);
    }
}

void HandlePriPaPowerFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    sinkInfo.deviceClass = "primary";
    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    rendererManager->HandlePriPaPower(sessionId);

    sinkInfo.deviceClass = "secondary";
    rendererManager->HandlePriPaPower(sessionId);
}

void TriggerStreamStateFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    auto sinkInputNode = rendererManager->sinkInputNodeMap_[streamInfo.sessionId];
    if (sinkInputNode != nullptr) {
        const std::vector<HpaeSessionState> states {
            HPAE_SESSION_STOPPING, HPAE_SESSION_PAUSING,
            HPAE_SESSION_RUNNING, HPAE_SESSION_STOPPED
        };

        uint32_t sessionId = streamInfo.sessionId;
        for (const auto state : states) {
            sinkInputNode->SetState(state);
            rendererManager->TriggerStreamState(sessionId, sinkInputNode);
        }
    }
}

void DeleteNodesByTraversalFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    rendererManager->DeleteNodesByTraversal(sessionId);
    rendererManager->DeleteNodesByTraversal(sessionId);
}

void DeleteInputSessionMultipleTimesFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    rendererManager->DeleteInputSession(sessionId);
    rendererManager->DeleteInputSession(sessionId);
    rendererManager->DeleteInputSession(sessionId);
}

void DisConnectInputSessionInvalidIdFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    uint32_t invalidSessionId = GetData<uint32_t>();
    rendererManager->DisConnectInputSession(invalidSessionId);
}

void CreateProcessClusterAndConnectFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeNodeInfo nodeInfo;
    InitNodeInfo(nodeInfo);

    for (int i = 0; i < 10; i++) {
        bool isConnect = GetData<bool>();
        rendererManager->CreateProcessClusterAndConnect(nodeInfo, isConnect);
    }
}

void IsMchDeviceFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<std::string> deviceNames {
        "MCH_Speaker", "DP_MCH_speaker", "primary",
        "a2dp", "usb", "hdmi", "builtin", "invalid"
    };

    for (const auto &name : deviceNames) {
        sinkInfo.deviceName = name;
        bool result = rendererManager->IsMchDevice();
        (void)result;
    }
}

void IsRemoteDeviceFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const std::vector<std::string> deviceClasses {
        "remote", "local", "primary", "a2dp", "usb"
    };

    for (const auto &cls : deviceClasses) {
        sinkInfo.deviceClass = cls;
        bool result = rendererManager->IsRemoteDevice();
        (void)result;
    }
}

void ConnectProcessClusterFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    HpaeStreamInfo streamInfo;
    InitRenderStreamInfo(streamInfo);
    rendererManager->CreateInputSession(streamInfo);

    uint32_t sessionId = streamInfo.sessionId;
    const std::vector<HpaeProcessorType> sceneTypes {
        HPAE_SCENE_DEFAULT, HPAE_SCENE_MUSIC, HPAE_SCENE_GAME,
        HPAE_SCENE_MOVIE, HPAE_SCENE_SPEECH
    };

    for (const auto sceneType : sceneTypes) {
        rendererManager->ConnectProcessCluster(sessionId, sceneType);
    }
}

void UpdateAppsUidFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    InitHpaeSinkInfo(sinkInfo);
    auto rendererManager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(rendererManager != nullptr);

    const uint32_t sessionCount = GetData<uint8_t>() % 5 + 1;
    for (uint32_t i = 0; i < sessionCount; i++) {
        HpaeStreamInfo streamInfo;
        InitRenderStreamInfo(streamInfo);
        streamInfo.sessionId = TEST_STREAM_SESSION_ID + i;
        rendererManager->CreateInputSession(streamInfo);
    }

    auto sinkInputNode = rendererManager->sinkInputNodeMap_.begin()->second;
    if (sinkInputNode != nullptr) {
        const std::vector<HpaeSessionState> states {
            HPAE_SESSION_RUNNING, HPAE_SESSION_PAUSED, HPAE_SESSION_STOPPED
        };

        for (const auto state : states) {
            for (auto &node : rendererManager->sinkInputNodeMap_) {
                node.second->SetState(state);
            }
            rendererManager->UpdateAppsUid();
        }
    }
}

typedef void (*TestFuncs)();
TestFuncs g_testFuncs[] = {
    UploadDumpSinkInfoFuzzTest,
    OnNotifyDfxNodeInfoFuzzTest,
    HpaeRendererManagerConstructFuzzTest,
    HpaeRendererManagerFlushFuzzTest,
    HpaeRendererManagerDrainFuzzTest,
    HpaeRendererManagerReleaseFuzzTest,
    HpaeRendererManagerMoveStreamFuzzTest,
    HpaeRendererManagerMoveAllStreamFuzzTest,
    HpaeRendererManagerSuspendStreamManagerFuzzTest,
    HpaeRendererManagerSetMuteFuzzTest,
    HpaeRendererManagerSetClientVolumeFuzzTest,
    HpaeRendererManagerSetRateFuzzTest,
    HpaeRendererManagerSetAudioEffectModeFuzzTest,
    HpaeRendererManagerGetAudioEffectModeFuzzTest,
    IRendererManagerReloadFuzzTest,
    IRendererManagerCreateDestoryStreamFuzzTest,
    IRendererManagerStartPuaseStreamFuzzTest,
    UpdateCollaborativeStateFuzzTest,
    AddSingleNodeToSinkAndCreateEffectAndConnectFuzzTest,
    CreateDefaultProcessClusterFuzzTest,
    CreateProcessClusterInnerSwitchCaseFuzzTest,
    RefreshProcessClusterByDeviceFuzzTest,
    DeleteInputSessionFuzzTest,
    DeleteProcessClusterFuzzTest,
    ConnectInputSessionFuzzTest,
    DisConnectInputSessionFuzzTest,
    CheckIsStreamRunningFuzzTest,
    CreateOutputClusterNodeInfoFuzzTest,
    StartRenderSinkFuzzTest,
    SetSpeedFuzzTest,
    ReConnectNodeForCollaborationFuzzTest,
    EnableAndDisableCollaborationFuzzTest,
    OnDisConnectProcessClusterFuzzTest,
    RefreshProcessClusterByDeviceInnerFuzzTest,
    ConnectInputClusterFuzzTest,
    MoveStreamSyncFuzzTest,
    DisConnectInputClusterFuzzTest,
    DereferenceInputClusterFuzzTest,
    StopOuputNodeFuzzTest,
    UpdateProcessClusterConnectionFuzzTest,
    SetSessionFadeFuzzTest,
    DisableCollaborationFuzzTest,
    IsClusterDisConnectedFuzzTest,
    RefreshProcessClusterByDeviceInnerNullNodeFuzzTest,
    RefreshProcessClusterByDeviceInnerNodesInMapFuzzTest,
    RefreshProcessClusterByDeviceInnerSceneTypeMismatchFuzzTest,
    ConnectInputClusterInvalidSessionIdFuzzTest,
    ConnectInputClusterSceneTypeBoundaryFuzzTest,
    UpdateProcessClusterConnectionEffectModeBoundaryFuzzTest,
    UpdateProcessClusterConnectionDoubleDisconnectFuzzTest,
    SetSessionFadeOperationBoundaryFuzzTest,
    SetSessionFadeStateTransitionFuzzTest,
    DisableCollaborationMultiNodeFuzzTest,
    DisableCollaborationInfiniteLoopFuzzTest,
    ConnectCoBufferNodeNullptrFuzzTest,
    ConnectCoBufferNodeDoubleConnectFuzzTest,
    DisConnectCoBufferNodeNullptrFuzzTest,
    DisConnectCoBufferNodeDoubleDisconnectFuzzTest,
    TransToProperSceneTypeFuzzTest,
    CreateOutputClusterNodeInfoComprehensiveFuzzTest,
    DeleteProcessClusterComprehensiveFuzzTest,
    UpdateClusterStreamInfoComprehensiveFuzzTest,
    SetSessionStateAllStatesFuzzTest,
    ConnectOutputClusterBoundaryFuzzTest,
    DisConnectOutputClusterBoundaryFuzzTest,
    IsSplitProcessorTypeFuzzTest,
    GetProcessorTypeFuzzTest,
    CreateProcessClusterAllCasesFuzzTest,
    HandlePriPaPowerFuzzTest,
    TriggerStreamStateFuzzTest,
    DeleteNodesByTraversalFuzzTest,
    DeleteInputSessionMultipleTimesFuzzTest,
    DisConnectInputSessionInvalidIdFuzzTest,
    CreateProcessClusterAndConnectFuzzTest,
    IsMchDeviceFuzzTest,
    IsRemoteDeviceFuzzTest,
    ConnectProcessClusterFuzzTest,
    UpdateAppsUidFuzzTest,
    Fuzz1Test,
    Fuzz2Test,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }

    // initialize data
    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;

    uint32_t code = GetData<uint32_t>();
    uint32_t len = GetArrLength(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return true;
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
