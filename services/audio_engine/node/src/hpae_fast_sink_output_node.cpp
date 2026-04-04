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
#define LOG_TAG "HpaeFastSinkOutputNode"
#endif

#include "hpae_fast_sink_output_node.h"

#include <algorithm>
#include <cinttypes>
#include <chrono>

#include "securec.h"
#include "audio_engine_log.h"
#include "audio_errors.h"
#include "hpae_format_convert.h"
#include "hpae_node_common.h"

namespace OHOS {
namespace AudioStandard {
namespace HPAE {
namespace {
constexpr int64_t AUDIO_NS_PER_SECOND = 1000000000;
constexpr int64_t AUDIO_NS_PER_US = 1000;
constexpr uint32_t WAIT_GET_POS_TIMEOUT_MS = 20;
}

HpaeFastSinkOutputNode::HpaeFastSinkOutputNode(HpaeNodeInfo &nodeInfo)
    : HpaeNode(nodeInfo),
      renderFrameData_(nodeInfo.frameLen * nodeInfo.channels * GetSizeFromFormat(nodeInfo.format))
{
    frameLenMs_ = nodeInfo.samplingRate == 0 ? FRAME_LEN_MS_DEFAULT :
        static_cast<uint32_t>(nodeInfo.frameLen * MILLISECOND_PER_SECOND / nodeInfo.samplingRate);
    readTimeModel_.ConfigSampleRate(nodeInfo.customSampleRate == 0 ? nodeInfo.samplingRate : nodeInfo.customSampleRate);
    writeTimeModel_.ConfigSampleRate(nodeInfo.customSampleRate == 0 ? nodeInfo.samplingRate : nodeInfo.customSampleRate);
#ifdef ENABLE_HIDUMP_DFX
    SetNodeName("hpaeFastSinkOutputNode");
    if (auto callback = GetNodeStatusCallback().lock()) {
        callback->OnNotifyDfxNodeAdmin(true, GetNodeInfo());
    }
#endif
}

HpaeFastSinkOutputNode::~HpaeFastSinkOutputNode()
{
    StopUpdateThread();
#ifdef ENABLE_HIDUMP_DFX
    if (auto callback = GetNodeStatusCallback().lock()) {
        callback->OnNotifyDfxNodeAdmin(false, GetNodeInfo());
    }
#endif
}

void HpaeFastSinkOutputNode::DoProcess()
{
    Trace trace("HpaeFastSinkOutputNode::DoProcess " + GetTraceInfo());
    CHECK_AND_RETURN_LOG(audioRendererSink_ != nullptr, "audioRendererSink_ is nullptr");
    CHECK_AND_RETURN_LOG(dstAudioBuffer_ != nullptr, "dstAudioBuffer_ is nullptr");
    CHECK_AND_RETURN(!CheckIfSuspend());

    int64_t wakeUpTime = ClockTime::GetCurNano();
    int64_t curTime = wakeUpTime;
    uint64_t curWritePos = dstAudioBuffer_->GetCurWriteFrame();

    if (needReSyncPosition_.load()) {
        ReSyncPosition();
        needReSyncPosition_.store(false);
        wakeUpTime = ClockTime::GetCurNano();
    }

    CheckTimeAndBufferReady(curWritePos, wakeUpTime, curTime);
    HpaePcmBuffer *pcmBuffer = nullptr;
    CHECK_AND_RETURN_LOG(GetRenderFrameDataInner(pcmBuffer), "GetRenderFrameDataInner failed");
    CHECK_AND_RETURN_LOG(WriteToDeviceBuffer(pcmBuffer, curWritePos) == SUCCESS, "WriteToDeviceBuffer failed");
    CHECK_AND_RETURN_LOG(PrepareNextLoop(curWritePos, wakeUpTime), "PrepareNextLoop failed");
}

bool HpaeFastSinkOutputNode::Reset()
{
    const auto preOutputMap = inputStream_.GetPreOutputMap();
    for (const auto &preOutput : preOutputMap) {
        inputStream_.DisConnect(preOutput.first);
    }
    return true;
}

bool HpaeFastSinkOutputNode::ResetAll()
{
    const auto preOutputMap = inputStream_.GetPreOutputMap();
    for (const auto &preOutput : preOutputMap) {
        std::shared_ptr<HpaeNode> hpaeNode = preOutput.second;
        if (hpaeNode != nullptr && hpaeNode->ResetAll()) {
            inputStream_.DisConnect(preOutput.first);
        }
    }
    return true;
}

void HpaeFastSinkOutputNode::Connect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode)
{
    inputStream_.Connect(preNode->GetSharedInstance(), preNode->GetOutputPort());
#ifdef ENABLE_HIDUMP_DFX
    if (auto callback = GetNodeStatusCallback().lock()) {
        callback->OnNotifyDfxNodeInfo(true, GetNodeId(), preNode->GetSharedInstance()->GetNodeId());
    }
#endif
}

void HpaeFastSinkOutputNode::DisConnect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode)
{
    inputStream_.DisConnect(preNode->GetOutputPort());
#ifdef ENABLE_HIDUMP_DFX
    if (auto callback = GetNodeStatusCallback().lock()) {
        callback->OnNotifyDfxNodeInfo(false, GetNodeId(), preNode->GetSharedInstance()->GetNodeId());
    }
#endif
}

int32_t HpaeFastSinkOutputNode::GetRendererSinkInstance(const std::string &deviceClass, const std::string &deviceNetId)
{
    std::string idInfo = deviceNetId.empty() ? HDI_ID_INFO_DEFAULT : deviceNetId;
    renderId_ = HdiAdapterManager::GetInstance().GetRenderIdByDeviceClass(deviceClass, idInfo, true);
    audioRendererSink_ = HdiAdapterManager::GetInstance().GetRenderSink(renderId_, true);
    if (audioRendererSink_ == nullptr) {
        HdiAdapterManager::GetInstance().ReleaseId(renderId_);
        renderId_ = HDI_INVALID_ID;
        return ERROR;
    }
    return SUCCESS;
}

int32_t HpaeFastSinkOutputNode::RendererSinkInit(IAudioSinkAttr &attr)
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, ERR_ILLEGAL_STATE, "audioRendererSink_ is nullptr");
    sinkOutAttr_ = attr;
    if (audioRendererSink_->IsInited()) {
        SetSinkState(STREAM_MANAGER_IDLE);
        return SUCCESS;
    }
    int32_t ret = audioRendererSink_->Init(attr);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "audioRendererSink init failed");
    SetSinkState(STREAM_MANAGER_IDLE);
    return SUCCESS;
}

int32_t HpaeFastSinkOutputNode::RendererSinkDeInit()
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, ERR_ILLEGAL_STATE, "audioRendererSink_ is nullptr");
    StopUpdateThread();
    audioRendererSink_->DeInit();
    audioRendererSink_ = nullptr;
    if (renderId_ != HDI_INVALID_ID) {
        HdiAdapterManager::GetInstance().ReleaseId(renderId_);
        renderId_ = HDI_INVALID_ID;
    }
    dstAudioBuffer_ = nullptr;
    SetSinkState(STREAM_MANAGER_RELEASED);
    return SUCCESS;
}

int32_t HpaeFastSinkOutputNode::RendererSinkFlush()
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, ERR_ILLEGAL_STATE, "audioRendererSink_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(dstAudioBuffer_ != nullptr, ERR_ILLEGAL_STATE, "dstAudioBuffer_ is nullptr");
    int32_t ret = audioRendererSink_->Flush();
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Flush failed");
    dstAudioBuffer_->ResetCurReadWritePos(0, 0);
    needReSyncPosition_.store(true);
    return SUCCESS;
}

int32_t HpaeFastSinkOutputNode::RendererSinkStart()
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, ERR_ILLEGAL_STATE, "audioRendererSink_ is nullptr");
    int32_t ret = audioRendererSink_->Start();
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Start failed");
    SetSinkState(STREAM_MANAGER_RUNNING);
    timeoutStopCount_ = 0;
    lastWriteTime_ = ClockTime::GetCurNano();
    stopUpdateThread_.store(false);
    AsyncGetPosTime();
    return SUCCESS;
}

int32_t HpaeFastSinkOutputNode::RendererSinkStop()
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, ERR_ILLEGAL_STATE, "audioRendererSink_ is nullptr");
    int32_t ret = audioRendererSink_->Stop();
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Stop failed");
    StopUpdateThread();
    SetSinkState(STREAM_MANAGER_SUSPENDED);
    return SUCCESS;
}

size_t HpaeFastSinkOutputNode::GetPreOutNum()
{
    return inputStream_.GetPreOutputNum();
}

StreamManagerState HpaeFastSinkOutputNode::GetSinkState()
{
    return state_.load();
}

int32_t HpaeFastSinkOutputNode::SetSinkState(StreamManagerState sinkState)
{
    state_.store(sinkState);
    return SUCCESS;
}

uint32_t HpaeFastSinkOutputNode::GetLatency()
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, 0, "audioRendererSink_ is nullptr");
    uint32_t latency = 0;
    if (audioRendererSink_->GetLatency(latency) != SUCCESS) {
        return 0;
    }
    return latency;
}

const char *HpaeFastSinkOutputNode::GetRenderFrameData()
{
    return renderFrameData_.empty() ? nullptr : renderFrameData_.data();
}

int32_t HpaeFastSinkOutputNode::SetTimeoutStopThd(uint32_t timeoutThdMs)
{
    timeoutThdFrames_ = frameLenMs_ == 0 ? TIME_OUT_STOP_THD_DEFAULT_FRAME : (timeoutThdMs / frameLenMs_);
    if (timeoutThdFrames_ == 0) {
        timeoutThdFrames_ = 1;
    }
    return SUCCESS;
}

int32_t HpaeFastSinkOutputNode::UpdateAppsUid(const std::vector<int32_t> &appsUid)
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, ERR_ILLEGAL_STATE, "audioRendererSink_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_->IsInited(), ERR_ILLEGAL_STATE, "audioRendererSink_ not init");
    appsUid_ = appsUid;
    return audioRendererSink_->UpdateAppsUid(appsUid);
}

int32_t HpaeFastSinkOutputNode::UpdataAppUid(const std::vector<int32_t> &appsUid)
{
    return UpdateAppsUid(appsUid);
}

int32_t HpaeFastSinkOutputNode::PrepareDeviceBuffer(const AudioDeviceDescriptor &deviceInfo)
{
    deviceInfo_ = deviceInfo;
    CHECK_AND_RETURN_RET_LOG(GetAdapterBufferInfo(deviceInfo) == SUCCESS, ERR_OPERATION_FAILED,
        "GetAdapterBufferInfo failed");
    InitAudioBuffer(true);
    readTimeModel_.SetSpanCount(dstSpanSizeInframe_);
    writeTimeModel_.SetSpanCount(dstSpanSizeInframe_);
    return SUCCESS;
}

int32_t HpaeFastSinkOutputNode::PrpareDeviceBuffer(const AudioDeviceDescriptor &deviceInfo)
{
    return PrepareDeviceBuffer(deviceInfo);
}

bool HpaeFastSinkOutputNode::TriggerPrepareNextLoop()
{
    CHECK_AND_RETURN_RET_LOG(dstAudioBuffer_ != nullptr, false, "dstAudioBuffer_ is nullptr");
    uint64_t curWritePos = dstAudioBuffer_->GetCurWriteFrame();
    int64_t wakeUpTime = ClockTime::GetCurNano();
    return PrepareNextLoop(curWritePos, wakeUpTime);
}

bool HpaeFastSinkOutputNode::TriggerPrepareNextLoop(uint64_t curWritePos, int64_t &wakeUpTime)
{
    return PrepareNextLoop(curWritePos, wakeUpTime);
}

bool HpaeFastSinkOutputNode::IsCheckingSuspend() const
{
    return isCheckingSuspend_.load();
}

int32_t HpaeFastSinkOutputNode::GetAdapterBufferInfo(const AudioDeviceDescriptor &deviceInfo)
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, ERR_ILLEGAL_STATE, "audioRendererSink_ is nullptr");
    int32_t ret = audioRendererSink_->GetMmapBufferInfo(dstBufferFd_, dstTotalSizeInframe_, dstSpanSizeInframe_,
        dstByteSizePerFrame_, syncInfoSize_);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetMmapBufferInfo failed");
    dstSpanSizeInByte_ = static_cast<size_t>(dstSpanSizeInframe_) * dstByteSizePerFrame_;
    AUDIO_INFO_LOG("device:%{public}d fd:%{public}d total:%{public}u span:%{public}u byte:%{public}u sync:%{public}u",
        deviceInfo.deviceType_, dstBufferFd_, dstTotalSizeInframe_, dstSpanSizeInframe_, dstByteSizePerFrame_,
        syncInfoSize_);
    return SUCCESS;
}

void HpaeFastSinkOutputNode::InitAudioBuffer(bool resetReadWritePos)
{
    CHECK_AND_RETURN_LOG(dstBufferFd_ != INVALID_FD, "dstBufferFd_ is invalid");
    auto bufferHolder = syncInfoSize_ == 0 ? AUDIO_SERVER_ONLY : AUDIO_SERVER_ONLY_WITH_SYNC;
    dstAudioBuffer_ = OHAudioBuffer::CreateFromRemote(dstTotalSizeInframe_, dstSpanSizeInframe_, dstByteSizePerFrame_,
        bufferHolder, dstBufferFd_);
    CHECK_AND_RETURN_LOG(dstAudioBuffer_ != nullptr, "CreateFromRemote failed");
    if (resetReadWritePos) {
        dstAudioBuffer_->ResetCurReadWritePos(0, 0);
    }
}

bool HpaeFastSinkOutputNode::CheckIfSuspend()
{
    if (GetPreOutNum() == 0) {
        isCheckingSuspend_.store(true);
        timeoutStopCount_++;
        if (timeoutStopCount_ > timeoutThdFrames_ && GetSinkState() == STREAM_MANAGER_RUNNING) {
            AUDIO_INFO_LOG("timeout stop sink");
            RendererSinkStop();
        }
        return true;
    }
    timeoutStopCount_ = 0;
    isCheckingSuspend_.store(false);
    return false;
}

void HpaeFastSinkOutputNode::ReSyncPosition()
{
    uint64_t frame = 0;
    int64_t nanoTime = 0;
    if (!GetDeviceHandleInfo(frame, nanoTime)) {
        return;
    }
    readTimeModel_.ResetFrameStamp(frame, nanoTime);
    writeTimeModel_.ResetFrameStamp(frame, nanoTime);
    posInFrame_.store(frame);
    timeInNano_.store(nanoTime);
    if (dstAudioBuffer_ != nullptr) {
        dstAudioBuffer_->SetHandleInfo(frame, nanoTime);
    }
}

bool HpaeFastSinkOutputNode::GetDeviceHandleInfo(uint64_t &frames, int64_t &nanoTime)
{
    CHECK_AND_RETURN_RET_LOG(audioRendererSink_ != nullptr, false, "audioRendererSink_ is nullptr");
    int64_t timeSec = 0;
    int64_t timeNanoSec = 0;
    int32_t ret = audioRendererSink_->GetMmapHandlePosition(frames, timeSec, timeNanoSec);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, false, "GetMmapHandlePosition failed");
    nanoTime = timeSec * AUDIO_NS_PER_SECOND + timeNanoSec;
    auto result = readTimeModel_.UpdataFrameStamp(frames, nanoTime);
    if (result == NEED_MODIFY) {
        readTimeModel_.ResetFrameStamp(frames, nanoTime);
    }
    posInFrame_.store(frames);
    timeInNano_.store(nanoTime);
    if (dstAudioBuffer_ != nullptr) {
        dstAudioBuffer_->SetHandleInfo(frames, nanoTime);
    }
    return true;
}

bool HpaeFastSinkOutputNode::CheckAllBufferReady(int64_t checkTime, uint64_t curWritePos)
{
    if (dstAudioBuffer_ == nullptr) {
        return false;
    }
    int64_t predictWakeupTime = GetPredictNextReadTime(curWritePos) + WRITE_TO_HDI_AHEAD_TIME_NS;
    return predictWakeupTime <= checkTime;
}

void HpaeFastSinkOutputNode::CheckTimeAndBufferReady(uint64_t &curWritePos, int64_t &wakeUpTime, int64_t &curTime)
{
    if (curTime - wakeUpTime > THREE_MILLISECOND_DURATION_NS) {
        AUDIO_WARNING_LOG("Wake up cost %{public}" PRId64 " ms", (curTime - wakeUpTime) / AUDIO_NS_PER_US);
    }
    if (!CheckAllBufferReady(wakeUpTime, curWritePos)) {
        curTime = ClockTime::GetCurNano();
    }
}

bool HpaeFastSinkOutputNode::PrepareNextLoop(uint64_t curWritePos, int64_t &wakeUpTime)
{
    CHECK_AND_RETURN_RET_LOG(dstAudioBuffer_ != nullptr, false, "dstAudioBuffer_ is nullptr");
    CheckSyncInfo(curWritePos);
    wakeUpTime = GetPredictNextReadTime(curWritePos + dstSpanSizeInframe_) + WRITE_TO_HDI_AHEAD_TIME_NS;
    CheckWakeUpTime(wakeUpTime);
    return true;
}

int64_t HpaeFastSinkOutputNode::GetPredictNextReadTime(uint64_t posInFrame)
{
    int64_t predictWakeupTime = readTimeModel_.GetTimeOfPos(posInFrame);
    if (predictWakeupTime <= 0) {
        return ClockTime::GetCurNano() + ONE_MILLISECOND_DURATION_NS;
    }
    return predictWakeupTime;
}

void HpaeFastSinkOutputNode::CheckWakeUpTime(int64_t &wakeUpTime)
{
    int64_t curTime = ClockTime::GetCurNano();
    if (wakeUpTime - curTime > MAX_WAKEUP_TIME_NS) {
        wakeUpTime = curTime + RELATIVE_SLEEP_TIME_NS;
    }
}

void HpaeFastSinkOutputNode::AsyncGetPosTime()
{
    if (updatePosTimeThread_.joinable()) {
        return;
    }
    updatePosTimeThread_ = std::thread([this]() {
        while (!stopUpdateThread_.load()) {
            uint64_t frames = 0;
            int64_t nanoTime = 0;
            (void)GetDeviceHandleInfo(frames, nanoTime);
            std::unique_lock<std::mutex> lock(updateThreadLock_);
            updateThreadCV_.wait_for(lock, std::chrono::milliseconds(WAIT_GET_POS_TIMEOUT_MS),
                [this]() { return stopUpdateThread_.load(); });
        }
    });
}

void HpaeFastSinkOutputNode::AysncGetPosTime()
{
    AsyncGetPosTime();
}

void HpaeFastSinkOutputNode::CheckJank(uint64_t curWritePos)
{
    (void)curWritePos;
    if (lastWriteTime_ == 0) {
        return;
    }
    int64_t cost = (ClockTime::GetCurNano() - lastWriteTime_) / AUDIO_NS_PER_US;
    if (cost > static_cast<int64_t>(frameLenMs_) * MILLISECOND_PER_SECOND) {
        AUDIO_WARNING_LOG("Fast sink output jank detected, cost %{public}" PRId64 " us", cost);
    }
}

void HpaeFastSinkOutputNode::CheckSyncInfo(uint64_t curWritePos)
{
    uint64_t frame = posInFrame_.load();
    int64_t nanoTime = timeInNano_.load();
    if (dstAudioBuffer_ != nullptr) {
        dstAudioBuffer_->SetHandleInfo(frame, nanoTime);
        dstAudioBuffer_->SetCurWriteFrame(curWritePos);
    }
}

bool HpaeFastSinkOutputNode::GetRenderFrameDataInner(HpaePcmBuffer *&pcmBuffer)
{
    std::vector<HpaePcmBuffer *> &outputVec = inputStream_.ReadPreOutputData();
    CHECK_AND_RETURN_RET(!outputVec.empty(), false);
    pcmBuffer = outputVec.front();
    CHECK_AND_RETURN_RET_LOG(pcmBuffer != nullptr, false, "pcmBuffer is nullptr");
    size_t convertSize = std::min(renderFrameData_.size(), static_cast<size_t>(
        pcmBuffer->GetChannelCount() * pcmBuffer->GetFrameLen() * GetSizeFromFormat(GetBitWidth())));
    CHECK_AND_RETURN_RET(convertSize > 0, false);
    ConvertFromFloat(GetBitWidth(), pcmBuffer->GetChannelCount() * pcmBuffer->GetFrameLen(),
        pcmBuffer->GetPcmDataBuffer(), renderFrameData_.data());
    return true;
}

int32_t HpaeFastSinkOutputNode::WriteToDeviceBuffer(HpaePcmBuffer *pcmBuffer, uint64_t curWritePos)
{
    CHECK_AND_RETURN_RET_LOG(dstAudioBuffer_ != nullptr, ERR_ILLEGAL_STATE, "dstAudioBuffer_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(dstSpanSizeInByte_ > 0, ERR_INVALID_PARAM, "dstSpanSizeInByte_ is invalid");
    CHECK_AND_RETURN_RET_LOG(pcmBuffer != nullptr, ERR_INVALID_PARAM, "pcmBuffer is nullptr");

    BufferDesc writeBuf = {};
    int32_t ret = dstAudioBuffer_->GetWriteBuffer(curWritePos, writeBuf);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetWriteBuffer failed");

    size_t writeSize = std::min(renderFrameData_.size(), writeBuf.bufLength);
    if (writeSize == 0) {
        return ERR_INVALID_PARAM;
    }
    ret = memcpy_s(writeBuf.buffer, writeBuf.bufLength, renderFrameData_.data(), writeSize);
    CHECK_AND_RETURN_RET_LOG(ret == EOK, ERROR, "memcpy_s failed");
    writeBuf.dataLength = writeSize;

    // The real DSP-buffer pacing will be completed with the future fast renderer manager/cluster integration.
    dstAudioBuffer_->SetCurWriteFrame(curWritePos + dstSpanSizeInframe_);
    lastWriteTime_ = ClockTime::GetCurNano();
    return SUCCESS;
}

void HpaeFastSinkOutputNode::StopUpdateThread()
{
    stopUpdateThread_.store(true);
    updateThreadCV_.notify_all();
    if (updatePosTimeThread_.joinable()) {
        updatePosTimeThread_.join();
    }
}

} // namespace HPAE
} // namespace AudioStandard
} // namespace OHOS
