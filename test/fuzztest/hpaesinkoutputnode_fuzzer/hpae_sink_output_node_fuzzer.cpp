/*
* Copyright (c) 2024-2025 Huawei Device Co., Ltd.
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

#include <fstream>
#include <securec.h>
#include <fuzzer/FuzzedDataProvider.h>
#include "hdi_adapter_factory.h"
#include "hpae_sink_output_node.h"
#include "hpae_source_input_cluster.h"
#include "../fuzz_utils.h"

using namespace std;
using namespace OHOS::AudioStandard::HPAE;

namespace OHOS {
namespace AudioStandard {

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();
const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
const uint32_t DEFAULT_FRAME_LENGTH = 960; // 20ms at 48kHz
const int MAX_LENGTH = 10;
typedef void (*TestPtr)(FuzzedDataProvider &fdp);

static void GetTestNodeInfo(FuzzedDataProvider &fdp, HpaeNodeInfo &nodeInfo)
{
    nodeInfo.nodeId = fdp.ConsumeIntegral<uint32_t>();
    nodeInfo.frameLen = DEFAULT_FRAME_LENGTH;
    std::vector<AudioSamplingRate> sampleRates {
        SAMPLE_RATE_8000,
        SAMPLE_RATE_11025,
        SAMPLE_RATE_12000,
        SAMPLE_RATE_16000,
        SAMPLE_RATE_22050,
        SAMPLE_RATE_24000,
        SAMPLE_RATE_32000,
        SAMPLE_RATE_44100,
        SAMPLE_RATE_48000,
        SAMPLE_RATE_64000,
        SAMPLE_RATE_88200,
        SAMPLE_RATE_96000,
        SAMPLE_RATE_176400,
        SAMPLE_RATE_192000,
        SAMPLE_RATE_384000
    };
    auto randomIdx = fdp.ConsumeIntegral<uint32_t>();
    nodeInfo.samplingRate = sampleRates[randomIdx % sampleRates.size()];
    nodeInfo.channels = static_cast<AudioChannel>(fdp.ConsumeIntegral<uint8_t>());
    nodeInfo.format = static_cast<AudioSampleFormat>(fdp.ConsumeIntegral<uint8_t>());
}

void HpaeSinkOutputNodeHandleRemoteTimingFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    nodeInfo.deviceClass = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    hpaeSinkOutputNode->HandleRemoteTiming();
}

void HpaeSinkOutputNodeDoProcessFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    nodeInfo.deviceClass = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    hpaeSinkOutputNode->DoProcess();
}

void HpaeSinkOutputNodeGetRenderFrameDataFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    hpaeSinkOutputNode->GetRenderFrameData();
}

void HpaeSinkOutputNodeResetFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    hpaeSinkOutputNode->Reset();
}

void HpaeSinkOutputNodeRenderSinkFlushFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    hpaeSinkOutputNode->RenderSinkFlush();
}

void HpaeSinkOutputNodeRenderSinkPauseFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    hpaeSinkOutputNode->RenderSinkPause();
}

void HpaeSinkOutputNodeRenderSinkResetFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    hpaeSinkOutputNode->RenderSinkReset();
}

void HpaeSinkOutputNodeRenderSinkStartFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    hpaeSinkOutputNode->RenderSinkStart();
}

void HpaeSinkOutputNodeUpdateAppsUidFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    std::vector<int32_t> appsUid;
    int32_t uid = fdp.ConsumeIntegral<uint32_t>();
    appsUid.push_back(uid);
    hpaeSinkOutputNode->UpdateAppsUid(appsUid);
    hpaeSinkOutputNode->GetPreOutNum();
}

void HpaeSinkOutputNodeHandlePaPowerFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    IAudioSinkAttr attr;
    attr.adapterName = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    attr.openMicSpeaker =fdp.ConsumeIntegral<uint32_t>();
    attr.format = nodeInfo.format;
    attr.sampleRate = nodeInfo.samplingRate;
    attr.channel = nodeInfo.channels;

    hpaeSinkOutputNode->RenderSinkInit(attr);
    PcmBufferInfo pcmBufferInfo(0, 1, fdp.ConsumeIntegral<uint32_t>());
    HpaePcmBuffer hpaePcmBuffer(pcmBufferInfo);
    hpaeSinkOutputNode->isDisplayPaPowerState_ = fdp.ConsumeBool();
    hpaeSinkOutputNode->HandlePaPower(&hpaePcmBuffer);
}

void HpaeSinkOutputNodeRenderSinkSetPriPaPowerFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    hpaeSinkOutputNode->RenderSinkSetPriPaPower();
}

void HpaeSinkOutputNodeHandleHapticParamFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSinkOutputNode> hpaeSinkOutputNode = std::make_shared<HpaeSinkOutputNode>(nodeInfo);
    if (hpaeSinkOutputNode == nullptr) {
        return;
    }
    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t renderId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSinkOutputNode->audioRendererSink_ = fac.CreateRenderSink(renderId);
    hpaeSinkOutputNode->GetLatency();
    uint64_t syncTime = fdp.ConsumeIntegral<uint64_t>();
    hpaeSinkOutputNode->HandleHapticParam(syncTime);
}

void HpaeSourceInputClusterDoProcessFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::vector<HpaeNodeInfo> nodeInfos;
    nodeInfos.push_back(nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster =
        std::make_shared<HpaeSourceInputCluster>(nodeInfos);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }
    hpaeSourceInputCluster->DoProcess();
}

void HpaeSourceInputClusterResetAllFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }
    hpaeSourceInputCluster->ResetAll();
}

void HpaeSourceInputClusterGetSharedInstanceFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }
    hpaeSourceInputCluster->GetSharedInstance();
}

void HpaeSourceInputClusterGetOutputPortFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }
    hpaeSourceInputCluster->GetOutputPort();
    HpaeNodeInfo nodeInfoTest;
    GetTestNodeInfo(fdp, nodeInfoTest);
    bool isDisConnect = fdp.ConsumeBool();
    hpaeSourceInputCluster->GetOutputPort(nodeInfoTest, isDisConnect);
}

void HpaeSourceInputClusterGetCapturerSourceInstanceFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    std::string deviceClass = fdp.ConsumeBytesAsString(MAX_LENGTH);
    std::string deviceNetId = fdp.ConsumeBytesAsString(MAX_LENGTH);
    SourceType sourceType = static_cast<SourceType>(fdp.ConsumeIntegral<uint32_t>());
    std::string sourceName = fdp.ConsumeBytesAsString(MAX_LENGTH);

    hpaeSourceInputCluster->GetCapturerSourceInstance(deviceClass, deviceNetId, sourceType, sourceName);
}

void HpaeSourceInputClusterCapturerSourceInitFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    IAudioSourceAttr attr;
    hpaeSourceInputCluster->CapturerSourceInit(attr);
}

void HpaeSourceInputClusterCapturerSourcePauseFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    hpaeSourceInputCluster->CapturerSourceDeInit();
    hpaeSourceInputCluster->CapturerSourceFlush();
    hpaeSourceInputCluster->CapturerSourcePause();
}

void HpaeSourceInputClusterCapturerSourceStartFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    hpaeSourceInputCluster->CapturerSourceReset();
    hpaeSourceInputCluster->CapturerSourceResume();
    hpaeSourceInputCluster->CapturerSourceStart();
}

void HpaeSourceInputClusterGetSourceInputNodeTypeFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    hpaeSourceInputCluster->CapturerSourceStop();
    hpaeSourceInputCluster->GetSourceState();
    hpaeSourceInputCluster->GetOutputPortNum();
    HpaeNodeInfo nodeInfoTest;
    GetTestNodeInfo(fdp, nodeInfoTest);
    hpaeSourceInputCluster->GetOutputPortNum(nodeInfoTest);
    hpaeSourceInputCluster->GetSourceInputNodeType();
}

void HpaeSourceInputClusterSetSourceInputNodeTypeFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    HpaeSourceInputNodeType type = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());
    hpaeSourceInputCluster->SetSourceInputNodeType(type);
}

void HpaeSourceInputClusterUpdateAppsUidAndSessionIdFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    int32_t sessionId = fdp.ConsumeIntegral<int32_t>();
    std::vector<int32_t> appsUid;
    appsUid.push_back(uid);
    std::vector<int32_t> sessionsId;
    sessionsId.push_back(sessionId);
    hpaeSourceInputCluster->UpdateAppsUidAndSessionId(appsUid, sessionsId);
}

void HpaeSourceInputClusterGetSourceInputNodeUseCountFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    hpaeSourceInputCluster->GetConverterNodeCount();
    hpaeSourceInputCluster->GetSourceInputNodeUseCount();
}

void HpaeSourceInputClusterWriteCapturerDataFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputCluster> hpaeSourceInputCluster = std::make_shared<HpaeSourceInputCluster>(nodeInfo);
    if (hpaeSourceInputCluster == nullptr) {
        return;
    }

    char data[] = "test_data";
    int32_t length = strlen(data);
    hpaeSourceInputCluster->GetCaptureId();
    hpaeSourceInputCluster->WriteCapturerData(data, length);
}

void HpaeSourceInputNodeByVectorFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::vector<HpaeNodeInfo> nodeInfos;
    nodeInfos.push_back(nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfos);
}

void HpaeSourceInputNodeSetBufferValidFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HpaeSourceBufferType bufferType = static_cast<HpaeSourceBufferType>(fdp.ConsumeIntegral<uint32_t>());
    uint64_t replyBytes = fdp.ConsumeIntegral<uint64_t>();
    hpaeSourceInputNode->SetBufferValid(bufferType, replyBytes);
}

void HpaeSourceInputNodeDoProcessFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->audioCapturerSource_ = fac.CreateCaptureSource(captureId);
    hpaeSourceInputNode->sourceInputNodeType_ = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());

    hpaeSourceInputNode->DoProcess();
}

void HpaeSourceInputNodeCapturerSourceDeInitFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->audioCapturerSource_ = fac.CreateCaptureSource(captureId);
    hpaeSourceInputNode->captureId_ = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->sourceInputNodeType_ = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());
    if (hpaeSourceInputNode->audioCapturerSource_ == nullptr) {
        return;
    }
    IAudioSourceAttr attr;
    hpaeSourceInputNode->audioCapturerSource_->Init(attr);
    hpaeSourceInputNode->CapturerSourceDeInit();
}

void HpaeSourceInputNodeCapturerSourceFlushFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->audioCapturerSource_ = fac.CreateCaptureSource(captureId);
    hpaeSourceInputNode->captureId_ = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->sourceInputNodeType_ = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());
    if (hpaeSourceInputNode->audioCapturerSource_ == nullptr) {
        return;
    }
    IAudioSourceAttr attr;
    hpaeSourceInputNode->audioCapturerSource_->Init(attr);
    hpaeSourceInputNode->CapturerSourceFlush();
}

void HpaeSourceInputNodeCapturerSourcePauseFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->audioCapturerSource_ = fac.CreateCaptureSource(captureId);
    hpaeSourceInputNode->captureId_ = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->sourceInputNodeType_ = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());
    if (hpaeSourceInputNode->audioCapturerSource_ == nullptr) {
        return;
    }
    IAudioSourceAttr attr;
    hpaeSourceInputNode->audioCapturerSource_->Init(attr);
    hpaeSourceInputNode->CapturerSourcePause();
}

void HpaeSourceInputNodeCapturerSourceStartFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->audioCapturerSource_ = fac.CreateCaptureSource(captureId);
    hpaeSourceInputNode->captureId_ = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->sourceInputNodeType_ = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());
    if (hpaeSourceInputNode->audioCapturerSource_ == nullptr) {
        return;
    }
    IAudioSourceAttr attr;
    hpaeSourceInputNode->audioCapturerSource_->Init(attr);
    hpaeSourceInputNode->CapturerSourceStart();
}

void HpaeSourceInputNodeCapturerSourceStopFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->audioCapturerSource_ = fac.CreateCaptureSource(captureId);
    hpaeSourceInputNode->captureId_ = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->sourceInputNodeType_ = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());
    if (hpaeSourceInputNode->audioCapturerSource_ == nullptr) {
        return;
    }
    IAudioSourceAttr attr;
    hpaeSourceInputNode->audioCapturerSource_->Init(attr);
    hpaeSourceInputNode->CapturerSourceStop();
}

void HpaeSourceInputNodeUpdateAppsUidAndSessionIdFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HdiAdapterFactory &fac = HdiAdapterFactory::GetInstance();
    uint32_t captureId = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->audioCapturerSource_ = fac.CreateCaptureSource(captureId);
    hpaeSourceInputNode->captureId_ = fdp.ConsumeIntegral<uint32_t>();
    hpaeSourceInputNode->sourceInputNodeType_ = static_cast<HpaeSourceInputNodeType>(fdp.ConsumeIntegral<uint32_t>());
    if (hpaeSourceInputNode->audioCapturerSource_ == nullptr) {
        return;
    }
    IAudioSourceAttr attr;
    hpaeSourceInputNode->audioCapturerSource_->Init(attr);
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    int32_t sessionId = fdp.ConsumeIntegral<int32_t>();
    std::vector<int32_t> appsUid = {uid};
    std::vector<int32_t> sessionsId = {sessionId};
    hpaeSourceInputNode->UpdateAppsUidAndSessionId(appsUid, sessionsId);
}

void HpaeSourceInputNodeGetOutputPortNumFuzzTest(FuzzedDataProvider &fdp)
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(fdp, nodeInfo);
    std::shared_ptr<HpaeSourceInputNode> hpaeSourceInputNode = std::make_shared<HpaeSourceInputNode>(nodeInfo);
    if (hpaeSourceInputNode == nullptr) {
        return;
    }

    HpaeNodeInfo nodeInfoTest;
    GetTestNodeInfo(fdp, nodeInfoTest);
    hpaeSourceInputNode->GetOutputPortNum(nodeInfoTest);
}

vector<TestPtr> g_testPtrs = {
    HpaeSinkOutputNodeHandleRemoteTimingFuzzTest,
    HpaeSinkOutputNodeDoProcessFuzzTest,
    HpaeSinkOutputNodeGetRenderFrameDataFuzzTest,
    HpaeSinkOutputNodeResetFuzzTest,
    HpaeSinkOutputNodeRenderSinkFlushFuzzTest,
    HpaeSinkOutputNodeRenderSinkPauseFuzzTest,
    HpaeSinkOutputNodeRenderSinkResetFuzzTest,
    HpaeSinkOutputNodeRenderSinkStartFuzzTest,
    HpaeSinkOutputNodeUpdateAppsUidFuzzTest,
    HpaeSinkOutputNodeHandlePaPowerFuzzTest,
    HpaeSinkOutputNodeRenderSinkSetPriPaPowerFuzzTest,
    HpaeSinkOutputNodeHandleHapticParamFuzzTest,
    HpaeSourceInputClusterDoProcessFuzzTest,
    HpaeSourceInputClusterResetAllFuzzTest,
    HpaeSourceInputClusterGetSharedInstanceFuzzTest,
    HpaeSourceInputClusterGetOutputPortFuzzTest,
    HpaeSourceInputClusterGetCapturerSourceInstanceFuzzTest,
    HpaeSourceInputClusterCapturerSourceInitFuzzTest,
    HpaeSourceInputClusterCapturerSourcePauseFuzzTest,
    HpaeSourceInputClusterCapturerSourceStartFuzzTest,
    HpaeSourceInputClusterGetSourceInputNodeTypeFuzzTest,
    HpaeSourceInputClusterSetSourceInputNodeTypeFuzzTest,
    HpaeSourceInputClusterUpdateAppsUidAndSessionIdFuzzTest,
    HpaeSourceInputClusterGetSourceInputNodeUseCountFuzzTest,
    HpaeSourceInputClusterWriteCapturerDataFuzzTest,
    HpaeSourceInputNodeByVectorFuzzTest,
    HpaeSourceInputNodeSetBufferValidFuzzTest,
    HpaeSourceInputNodeDoProcessFuzzTest,
    HpaeSourceInputNodeCapturerSourceDeInitFuzzTest,
    HpaeSourceInputNodeCapturerSourceFlushFuzzTest,
    HpaeSourceInputNodeCapturerSourcePauseFuzzTest,
    HpaeSourceInputNodeCapturerSourceStartFuzzTest,
    HpaeSourceInputNodeCapturerSourceStopFuzzTest,
    HpaeSourceInputNodeUpdateAppsUidAndSessionIdFuzzTest,
    HpaeSourceInputNodeGetOutputPortNumFuzzTest,
};

bool FuzzTest(const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }

    FuzzedDataProvider fdp(rawData, size);

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    uint32_t len = g_testPtrs.size();
    if (len > 0) {
        g_testPtrs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return true;
}
} // namespace AudioStandard
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}