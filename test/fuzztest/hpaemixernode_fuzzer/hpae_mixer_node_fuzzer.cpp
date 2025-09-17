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

#include "hpae_format_convert.h"
#include "hpae_mixer_node.h"
#include "hpae_node_common.h"
#include "hpae_pcm_dumper.h"
#include "hpae_process_cluster.h"
#include "hpae_sink_input_node.h"
#include "../fuzz_utils.h"

using namespace std;
using namespace OHOS::AudioStandard::HPAE;

namespace OHOS {
namespace AudioStandard {

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();
const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
const uint32_t DEFAULT_FRAME_LENGTH = 960; // 20ms at 48kHz
const uint32_t DEFAULT_CHANNEL_COUNT = 2;
const uint32_t DEFAULT_SAMPLE_RATE = 48000;
const uint32_t TEST_ID = 1243;
const size_t MAX_BUNDLE_NAME_LENGTH = 64;
static const uint8_t* RAW_DATA = nullptr;
static size_t g_dataSize = 0;
typedef void (*TestPtr)();

constexpr AudioSamplingRate VALID_SAMPLING_RATES[] = {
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

static void GetTestNodeInfo(HpaeNodeInfo &nodeInfo)
{
    nodeInfo.nodeId = TEST_ID;
    nodeInfo.frameLen = DEFAULT_FRAME_LENGTH;
    nodeInfo.samplingRate = SAMPLE_RATE_48000;
    nodeInfo.channels = STEREO;
    nodeInfo.format = SAMPLE_F32LE;
}

PcmBufferInfo CreateBufferInfo(uint32_t frames, bool multiFrames = false)
{
    PcmBufferInfo info;
    info.ch = DEFAULT_CHANNEL_COUNT;
    info.frameLen = DEFAULT_FRAME_LENGTH;
    info.rate = DEFAULT_SAMPLE_RATE;
    info.frames = frames;
    info.isMultiFrames = multiFrames;
    return info;
}

void HpaeMixerNodeSignalProcessFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeMixerNode> hpaeMixerNode = std::make_shared<HpaeMixerNode>(nodeInfo);
    if (hpaeMixerNode == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t ch = provider.ConsumeIntegralInRange<uint32_t>(1, CHANNEL_16);
    uint32_t framelen = provider.ConsumeIntegralInRange<uint32_t>(1, DEFAULT_FRAME_LENGTH);
    uint32_t rate = provider.ConsumeIntegral<uint32_t>();
    PcmBufferInfo pcmBufferInfo(ch, framelen, rate);
    HpaePcmBuffer hpaePcmBuffer(pcmBufferInfo);
    std::vector<HpaePcmBuffer *> inputs;
    inputs.push_back(&hpaePcmBuffer);
    hpaeMixerNode->SignalProcess(inputs);
}

void HpaeMixerNodeCheckUpdateInfoFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeMixerNode> hpaeMixerNode = std::make_shared<HpaeMixerNode>(nodeInfo);
    if (hpaeMixerNode == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t ch = provider.ConsumeIntegralInRange<uint32_t>(1, CHANNEL_16);
    uint32_t framelen = provider.ConsumeIntegralInRange<uint32_t>(1, DEFAULT_FRAME_LENGTH);
    uint32_t rate = provider.ConsumeIntegral<uint32_t>();
    PcmBufferInfo pcmBufferInfo(ch, framelen, rate);
    HpaePcmBuffer hpaePcmBuffer(pcmBufferInfo);
    hpaeMixerNode->CheckUpdateInfo(&hpaePcmBuffer);
}

void HpaeMixerNodeCheckUpdateInfoForDisConnectAndDrainProcessFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeMixerNode> hpaeMixerNode = std::make_shared<HpaeMixerNode>(nodeInfo);
    if (hpaeMixerNode == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t frame = provider.ConsumeIntegral<uint32_t>();
    hpaeMixerNode->pcmBufferInfo_ = CreateBufferInfo(frame);
    hpaeMixerNode->CheckUpdateInfoForDisConnect();
    hpaeMixerNode->DrainProcess();
}

void HpaeNodeCommonTransStreamTypeToSceneTypeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(STREAM_DEFAULT, STREAM_ALL);
    AudioStreamType streamType = static_cast<AudioStreamType>(rawValue);
    TransStreamTypeToSceneType(streamType);
}

void HpaeNodeCommonTransNodeInfoForCollaborationFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(SCENE_OTHERS, SCENE_COLLABORATIVE);
    nodeInfo.effectInfo.effectScene = static_cast<AudioEffectScene>(rawValue);
    bool isCollaborationEnabled = provider.ConsumeBool();
    TransNodeInfoForCollaboration(nodeInfo, isCollaborationEnabled);
}

void HpaeNodeCommonTransSourceTypeToSceneTypeFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(SOURCE_TYPE_INVALID, SOURCE_TYPE_MAX);
    SourceType sourceType = static_cast<SourceType>(rawValue);
    TransSourceTypeToSceneType(sourceType);
}

void HpaeNodeCommonCheckSceneTypeNeedMicRefFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(HPAE_SCENE_DEFAULT, HPAE_SCENE_RECOGNITION);
    HpaeProcessorType processorType = static_cast<HpaeProcessorType>(rawValue);
    CheckSceneTypeNeedEc(processorType);
    CheckSceneTypeNeedMicRef(processorType);
}

void HpaeNodeCommonTransProcessType2EnhanceSceneFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(HPAE_SCENE_DEFAULT, HPAE_SCENE_RECOGNITION);
    HpaeProcessorType processorType = static_cast<HpaeProcessorType>(rawValue);
    TransProcessType2EnhanceScene(processorType);
}

void HpaeNodeCommonConvertUsToFrameCountFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint64_t usTime = provider.ConsumeIntegral<uint64_t>();
    ConvertUsToFrameCount(usTime, nodeInfo);
}

void HpaeNodeCommonConvertDatalenToUsFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    size_t bufferSize = provider.ConsumeIntegral<size_t>();
    ConvertDatalenToUs(bufferSize, nodeInfo);
}

void HpaeNodeCommonAdjustMchSinkInfoFuzzTest()
{
    AudioModuleInfo audioModuleInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    audioModuleInfo.channelLayout = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    HpaeSinkInfo sinkInfo;
    sinkInfo.deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    bool isTestString = provider.ConsumeBool();
    if (isTestString) {
        sinkInfo.deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    }

    AdjustMchSinkInfo(audioModuleInfo, sinkInfo);
}

void HpaeNodeCommonCheckSourceInfoIsDifferentFuzzTest()
{
    HpaeSourceInfo oldInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    oldInfo.sourceId = provider.ConsumeIntegral<uint32_t>();
    oldInfo.deviceNetId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    oldInfo.deviceClass = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    oldInfo.adapterName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    oldInfo.sourceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    int32_t rawValue1 = provider.ConsumeIntegralInRange<int32_t>(SOURCE_TYPE_INVALID, SOURCE_TYPE_MAX);
    oldInfo.sourceType = static_cast<SourceType>(rawValue1);
    oldInfo.filePath = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    oldInfo.deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    HpaeSourceInfo info;
    info.sourceId = provider.ConsumeIntegral<uint32_t>();
    info.deviceNetId = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    info.deviceClass = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    info.adapterName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    info.sourceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    int32_t rawValue2 = provider.ConsumeIntegralInRange<int32_t>(SOURCE_TYPE_INVALID, SOURCE_TYPE_MAX);
    oldInfo.sourceType = static_cast<SourceType>(rawValue2);
    info.filePath = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    info.deviceName = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);

    CheckSourceInfoIsDifferent(info, oldInfo);
}

void HpaeNodeCommonRecoverNodeInfoForCollaborationFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(SCENE_OTHERS, SCENE_COLLABORATIVE);
    nodeInfo.effectInfo.effectScene = static_cast<AudioEffectScene>(rawValue);

    RecoverNodeInfoForCollaboration(nodeInfo);
}

void HpaeProcessClusterDoConnectGetOpsFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }
    hpaeProcessCluster->DoProcess();
    hpaeProcessCluster->ResetAll();
    hpaeProcessCluster->GetGainNodeCount();
    hpaeProcessCluster->GetConverterNodeCount();
    hpaeProcessCluster->ConnectMixerNode();
    hpaeProcessCluster->renderEffectNode_ = std::make_shared<HpaeRenderEffectNode>(nodeInfo);
    hpaeProcessCluster->DisConnectMixerNode();
    hpaeProcessCluster->isConnectedToOutputCluster = provider.ConsumeBool();
    hpaeProcessCluster->GetConnectedFlag();
    hpaeProcessCluster->SetupAudioLimiter();
}

void HpaeProcessClusterCreateGainNodeFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    HpaeNodeInfo preNodeInfo;
    GetTestNodeInfo(preNodeInfo);
    hpaeProcessCluster->CreateGainNode(sessionId, preNodeInfo);
}

void HpaeProcessClusterCreateConverterNodeFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    HpaeNodeInfo preNodeInfo;
    GetTestNodeInfo(preNodeInfo);
    hpaeProcessCluster->CreateConverterNode(sessionId, preNodeInfo);
}

void HpaeProcessClusterCreateLoudnessGainNodeFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    HpaeNodeInfo preNodeInfo;
    GetTestNodeInfo(preNodeInfo);
    hpaeProcessCluster->CreateLoudnessGainNode(sessionId, preNodeInfo);
}

void HpaeProcessClusterConnectFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }

    std::shared_ptr<HpaeSinkInputNode> hpaeSinkInputNode = std::make_shared<HpaeSinkInputNode>(nodeInfo);
    if (hpaeSinkInputNode == nullptr) {
        return;
    }
    hpaeProcessCluster->Connect(hpaeSinkInputNode);
}

void HpaeProcessClusterGetNodeInputFormatInfoFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }
    AudioBasicFormat basicFormat;
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    hpaeProcessCluster->GetNodeInputFormatInfo(sessionId, basicFormat);
}

void HpaeProcessClusterAudioRendererStopFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }
    HpaeNodeInfo nodeInfoTest;
    GetTestNodeInfo(nodeInfoTest);
    hpaeProcessCluster->AudioRendererStart(nodeInfoTest);
    hpaeProcessCluster->AudioRendererStop(nodeInfoTest);
}

void HpaeProcessClusterGetConverterNodeByIdFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    HpaeSinkInfo dummySinkInfo;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    dummySinkInfo.sinkId = provider.ConsumeIntegral<uint32_t>();
    std::shared_ptr<HpaeProcessCluster> hpaeProcessCluster =
        std::make_shared<HpaeProcessCluster>(nodeInfo, dummySinkInfo);
    if (hpaeProcessCluster == nullptr) {
        return;
    }
    uint32_t sessionId = provider.ConsumeIntegral<uint32_t>();
    hpaeProcessCluster->GetGainNodeById(sessionId);
    hpaeProcessCluster->GetConverterNodeById(sessionId);
}

void HpaeRenderEffectNodeProcessSplitReconfigOpsFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeRenderEffectNode> hpaeRenderEffectNode = std::make_shared<HpaeRenderEffectNode>(nodeInfo);
    if (hpaeRenderEffectNode == nullptr) {
        return;
    }
    hpaeRenderEffectNode->SplitCollaborativeData();
    hpaeRenderEffectNode->ReconfigOutputBuffer();
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    hpaeRenderEffectNode->sceneType_ = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    hpaeRenderEffectNode->enableProcess_ = provider.ConsumeBool();
    bool isTestString = provider.ConsumeBool();
    if (isTestString) {
        hpaeRenderEffectNode->sceneType_ = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);
    }
    hpaeRenderEffectNode->DoProcess();
}

void HpaeRenderEffectNodeSignalProcessFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeRenderEffectNode> hpaeRenderEffectNode = std::make_shared<HpaeRenderEffectNode>(nodeInfo);
    if (hpaeRenderEffectNode == nullptr) {
        return;
    }

    std::vector<HpaePcmBuffer *> inputs;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    uint32_t ch = provider.ConsumeIntegralInRange<uint32_t>(1, CHANNEL_16);
    uint32_t framelen = provider.ConsumeIntegralInRange<uint32_t>(1, DEFAULT_FRAME_LENGTH);
    uint32_t rate = provider.ConsumeIntegral<uint32_t>();
    PcmBufferInfo pcmBufferInfo(ch, framelen, rate);
    HpaePcmBuffer hpaePcmBuffer(pcmBufferInfo);
    inputs.emplace_back(&hpaePcmBuffer);
    bool isClear = provider.ConsumeBool();
    if (isClear) {
        inputs.clear();
    }
    hpaeRenderEffectNode->SignalProcess(inputs);
}

void HpaeRenderEffectNodeAudioRendererStartFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeRenderEffectNode> hpaeRenderEffectNode = std::make_shared<HpaeRenderEffectNode>(nodeInfo);
    if (hpaeRenderEffectNode == nullptr) {
        return;
    }

    HpaeNodeInfo nodeInfoTest;
    GetTestNodeInfo(nodeInfoTest);
    hpaeRenderEffectNode->AudioRendererStart(nodeInfoTest);
    hpaeRenderEffectNode->AudioRendererStop(nodeInfoTest);
}

void HpaeRenderEffectNodeUpdateAudioEffectChainInfoFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeRenderEffectNode> hpaeRenderEffectNode = std::make_shared<HpaeRenderEffectNode>(nodeInfo);
    if (hpaeRenderEffectNode == nullptr) {
        return;
    }

    HpaeNodeInfo nodeInfoTest;
    GetTestNodeInfo(nodeInfoTest);
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(SCENE_OTHERS, SCENE_COLLABORATIVE);
    nodeInfoTest.effectInfo.effectScene = static_cast<AudioEffectScene>(rawValue);
    hpaeRenderEffectNode->UpdateAudioEffectChainInfo(nodeInfoTest);
}

void HpaeRenderEffectNodeGetExpectedInputChannelInfoFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeRenderEffectNode> hpaeRenderEffectNode = std::make_shared<HpaeRenderEffectNode>(nodeInfo);
    if (hpaeRenderEffectNode == nullptr) {
        return;
    }
    AudioBasicFormat basicFormat;
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(SAMPLE_U8, SAMPLE_F32LE);
    basicFormat.format = static_cast<AudioSampleFormat>(rawValue);
    size_t rateIndex = provider.ConsumeIntegralInRange<size_t>(0, size(VALID_SAMPLING_RATES) - 1);
    basicFormat.rate = VALID_SAMPLING_RATES[rateIndex];
    hpaeRenderEffectNode->GetExpectedInputChannelInfo(basicFormat);
}

void HpaeRenderEffectNodeIsByPassEffectZeroVolumeFuzzTest()
{
    HpaeNodeInfo nodeInfo;
    GetTestNodeInfo(nodeInfo);
    std::shared_ptr<HpaeRenderEffectNode> hpaeRenderEffectNode = std::make_shared<HpaeRenderEffectNode>(nodeInfo);
    if (hpaeRenderEffectNode == nullptr) {
        return;
    }
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    hpaeRenderEffectNode->isDisplayEffectZeroVolume_ = provider.ConsumeBool();
    uint32_t ch = provider.ConsumeIntegralInRange<uint32_t>(1, CHANNEL_16);
    uint32_t framelen = provider.ConsumeIntegralInRange<uint32_t>(1, DEFAULT_FRAME_LENGTH);
    uint32_t rate = provider.ConsumeIntegralInRange<uint32_t>(1, SAMPLE_RATE_384000);
    PcmBufferInfo pcmBufferInfo(ch, framelen, rate);
    HpaePcmBuffer hpaePcmBuffer(pcmBufferInfo);
    hpaeRenderEffectNode->IsByPassEffectZeroVolume(&hpaePcmBuffer);
}

void ConvertToFloatFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(SAMPLE_U8, SAMPLE_F32LE);
    AudioSampleFormat format = static_cast<AudioSampleFormat>(rawValue);
    float dst[1] = {0};
    if (format == SAMPLE_U8) {
        uint8_t src[1] = {provider.ConsumeIntegral<uint8_t>()};
        ConvertToFloat(format, 1, src, dst);
    } else if (format == SAMPLE_S16LE) {
        int16_t src[1] = {provider.ConsumeIntegral<int16_t>()};
        ConvertToFloat(format, 1, src, dst);
    } else if (format == SAMPLE_S24LE) {
        uint8_t src[4] = {provider.ConsumeIntegral<uint8_t>()};
        ConvertToFloat(format, 1, src, dst);
    } else if (format == SAMPLE_S32LE) {
        int32_t src[1] = {provider.ConsumeIntegral<int32_t>()};
        ConvertToFloat(format, 1, src, dst);
    } else {
        float src[1] = {provider.ConsumeFloatingPoint<float>()};
        ConvertToFloat(format, 1, src, dst);
    }
}

void ConvertFromFloatFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    int32_t rawValue = provider.ConsumeIntegralInRange<int32_t>(SAMPLE_U8, SAMPLE_F32LE);
    AudioSampleFormat format = static_cast<AudioSampleFormat>(rawValue);
    float src[1] = {provider.ConsumeFloatingPoint<float>()};
    if (format == SAMPLE_U8) {
        uint8_t dst[1] = {0};
        ConvertFromFloat(format, 1, src, dst);
    } else if (format == SAMPLE_S16LE) {
        int16_t dst[1] = {0};
        ConvertFromFloat(format, 1, src, dst);
    } else if (format == SAMPLE_S24LE) {
        uint8_t dst[4] = {0};
        ConvertFromFloat(format, 1, src, dst);
    } else if (format == SAMPLE_S32LE) {
        int32_t dst[1] = {0};
        ConvertFromFloat(format, 1, src, dst);
    } else {
        float dst[1] = {0};
        ConvertFromFloat(format, 1, src, dst);
    }
}

void HpaePcmDumperDumpFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string testFilePath = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);;
    HpaePcmDumper dumper(testFilePath);
    int8_t buffer[] = {0, provider.ConsumeIntegral<int8_t>()};
    int32_t length = sizeof(buffer) / sizeof(buffer[0]);
    dumper.Dump(buffer, length);
}

void HpaePcmDumperCheckAndReopenHandleFuzzTest()
{
    FuzzedDataProvider provider(RAW_DATA, g_dataSize);
    std::string testFilePath = provider.ConsumeRandomLengthString(MAX_BUNDLE_NAME_LENGTH);;
    HpaePcmDumper dumper(testFilePath);
    dumper.CheckAndReopenHandle();
}

vector<TestPtr> g_testPtrs = {
    HpaeMixerNodeSignalProcessFuzzTest,
    HpaeMixerNodeCheckUpdateInfoFuzzTest,
    HpaeMixerNodeCheckUpdateInfoForDisConnectAndDrainProcessFuzzTest,
    HpaeNodeCommonTransStreamTypeToSceneTypeFuzzTest,
    HpaeNodeCommonTransNodeInfoForCollaborationFuzzTest,
    HpaeNodeCommonTransSourceTypeToSceneTypeFuzzTest,
    HpaeNodeCommonCheckSceneTypeNeedMicRefFuzzTest,
    HpaeNodeCommonTransProcessType2EnhanceSceneFuzzTest,
    HpaeNodeCommonConvertUsToFrameCountFuzzTest,
    HpaeNodeCommonConvertDatalenToUsFuzzTest,
    HpaeNodeCommonAdjustMchSinkInfoFuzzTest,
    HpaeNodeCommonCheckSourceInfoIsDifferentFuzzTest,
    HpaeNodeCommonRecoverNodeInfoForCollaborationFuzzTest,
    HpaeProcessClusterCreateGainNodeFuzzTest,
    HpaeProcessClusterCreateConverterNodeFuzzTest,
    HpaeProcessClusterCreateLoudnessGainNodeFuzzTest,
    HpaeProcessClusterConnectFuzzTest,
    HpaeProcessClusterGetNodeInputFormatInfoFuzzTest,
    HpaeProcessClusterAudioRendererStopFuzzTest,
    HpaeProcessClusterGetConverterNodeByIdFuzzTest,
    HpaeRenderEffectNodeSignalProcessFuzzTest,
    HpaeRenderEffectNodeAudioRendererStartFuzzTest,
    HpaeRenderEffectNodeUpdateAudioEffectChainInfoFuzzTest,
    HpaeRenderEffectNodeGetExpectedInputChannelInfoFuzzTest,
    HpaeRenderEffectNodeIsByPassEffectZeroVolumeFuzzTest,
    ConvertToFloatFuzzTest,
    ConvertFromFloatFuzzTest,
    HpaePcmDumperDumpFuzzTest,
    HpaePcmDumperCheckAndReopenHandleFuzzTest,
};

} // namespace AudioStandard
} // namesapce OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::g_fuzzUtils.fuzzTest(data, size, OHOS::AudioStandard::g_testPtrs);
    return 0;
}