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
#define LOG_TAG "HWDecodingRendererStream"
#endif

#include "hw_decoding_renderer_impl.h"

#include "securec.h"
#include "audio_fault_code.h"
#include "audio_errors.h"
#include "audio_utils.h"
#include "audio_volume.h"
#include "common/hdi_adapter_info.h"
#include "manager/hdi_adapter_manager.h"
#include "server_fault_reporter.h"
#include "sink/i_audio_render_sink.h"

// placed at the end to take effect
#include "audio_renderer_log.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr uint64_t MOCK_LATENCY_US = 100000; // 100ms
const std::string HW_DECODING_SINK = "hw_decoding";

inline int32_t ReturnHwDecodingFault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "HWDecodingRendererStream");
}
}
HWDecodingRendererStream::HWDecodingRendererStream(AudioProcessConfig &processConfig)
    : processConfig_(processConfig)
{
    AUDIO_INFO_LOG("ctor");
}

HWDecodingRendererStream::~HWDecodingRendererStream()
{
    AUDIO_INFO_LOG("destor");
    HdiAdapterManager::GetInstance().ReleaseId(renderId_);
}

int32_t HWDecodingRendererStream::Init()
{
    Trace trace("HWDecodingRendererStream::InitParams");

    AudioStreamInfo streamInfo = processConfig_.streamInfo;
    AUDIO_INFO_LOG("encoding:%{public}s rate:%{public}d channels:%{public}u, formats:%{public}d",
        EncodingTypeStr(streamInfo.encoding).c_str(), streamInfo.samplingRate, streamInfo.channels, streamInfo.format);
    int32_t ret = InitSink(streamInfo);
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_CREATE_STREAM_FAIL, ret, __FUNCTION__, "InitSink failed");
    }
    ret = InitBuffer();
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_CREATE_BUFFER_FAIL, ret, __FUNCTION__, "InitBuffer failed");
    }
    return SUCCESS;
}

int32_t HWDecodingRendererStream::InitSink(AudioStreamInfo streamInfo)
{
    std::lock_guard<std::mutex> lock(sinkMutex_);
    IAudioSinkAttr attr = {};
    attr.adapterName = "dp";
    attr.encodingType = streamInfo.encoding; // used for HW decoding
    attr.sampleRate = static_cast<uint32_t>(streamInfo.samplingRate);
    attr.channel = static_cast<uint32_t>(streamInfo.channels);
    attr.format = streamInfo.format;
    attr.channelLayout = static_cast<uint64_t>(streamInfo.channelLayout);
    attr.deviceType = DEVICE_TYPE_DP; // in plan
    attr.volume = 1.0f;
    attr.openMicSpeaker = 1;
    std::string sinkName = HW_DECODING_SINK;
    AUDIO_INFO_LOG("sinkName:%{public}s,device:%{public}d,sample rate:%{public}d,format:%{public}d,channel:%{public}d",
        sinkName.c_str(), attr.deviceType, attr.sampleRate, attr.format, attr.channel);

    renderId_ = HdiAdapterManager::GetInstance().GetId(HDI_ID_BASE_RENDER, HDI_ID_TYPE_HWDECODE, sinkName, true);
    sink_ = HdiAdapterManager::GetInstance().GetRenderSink(renderId_, true);
    int32_t ret = IsSinkInitted(attr);
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_CREATE_STREAM_FAIL, ret, __FUNCTION__,
            "sink is not inited");
    }

    return SUCCESS;
}

int32_t HWDecodingRendererStream::IsSinkInitted(IAudioSinkAttr &attr)
{
    if (sink_ == nullptr) {
        AUDIO_ERR_LOG("sink is null or sink init failed!");
        HdiAdapterManager::GetInstance().ReleaseId(renderId_);
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_CREATE_DEPENDENCY_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is nullptr");
    }
    if (sink_->Init(attr) != SUCCESS) {
        AUDIO_ERR_LOG("sink is null or sink init failed!");
        HdiAdapterManager::GetInstance().ReleaseId(renderId_);
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_CREATE_STREAM_FAIL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink init failed");
    }

    float volume = 1.0f;
    sink_->SetVolume(volume, volume);
    return SUCCESS;
}

int32_t HWDecodingRendererStream::InitBuffer()
{
    // in plan: use different size for each encoding type
    rawBuffer_ = std::make_unique<uint8_t []>(FIXED_BUFFER_SIZE);
    bufferSize_ = FIXED_BUFFER_SIZE;
    if (rawBuffer_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_CREATE_BUFFER_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
            "rawBuffer allocation failed");
    }
    return SUCCESS;
}

void HWDecodingRendererStream::NotifyOperation(IOperation operation)
{
    std::shared_ptr<IStatusCallback> statusCallback = statusCallback_.lock();
    CHECK_AND_RETURN_LOG(statusCallback != nullptr, "statusCallback is null");
    statusCallback->OnStatusUpdate(operation);
}

int32_t HWDecodingRendererStream::Start()
{
    Trace trace("HWDecodingRendererStream::Start::" + std::to_string(streamIndex_));
    AUDIO_INFO_LOG("in %{public}d", streamIndex_);

    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_START_DEPENDENCY_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    int32_t ret = sink_->Start();
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_START_STREAM_FAIL, ret, __FUNCTION__, "Start failed");
    }
    lock.unlock();

    // call with out lock
    NotifyOperation(OPERATION_STARTED);

    return SUCCESS;
}

int32_t HWDecodingRendererStream::Pause(bool isStandby)
{
    Trace trace("HWDecodingRendererStream::Pause::" + std::to_string(streamIndex_));
    AUDIO_INFO_LOG("in %{public}d", streamIndex_);

    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_PAUSE_INSTANCE_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    int32_t ret = sink_->Pause();
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_PAUSE_STREAM_FAIL, ret, __FUNCTION__, "Pause failed");
    }
    lock.unlock();

    // call with out lock
    NotifyOperation(OPERATION_PAUSED);

    return SUCCESS;
}

int32_t HWDecodingRendererStream::Flush()
{
    Trace trace("HWDecodingRendererStream::Flush::" + std::to_string(streamIndex_));
    AUDIO_INFO_LOG("in %{public}d", streamIndex_);
    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_FLUSH_INSTANCE_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    int32_t ret = sink_->Flush();
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_FLUSH_STREAM_FAIL, ret, __FUNCTION__, "Flush failed");
    }
    lock.unlock();

    // call with out lock
    NotifyOperation(OPERATION_FLUSHED);

    return SUCCESS;
}

int32_t HWDecodingRendererStream::Drain(bool stopFlag)
{
    Trace trace("HWDecodingRendererStream::Drain::" + std::to_string(streamIndex_));
    AUDIO_INFO_LOG("in %{public}d", streamIndex_);
    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_STOP_INSTANCE_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    sink_->Drain(AUDIO_DRAIN_ALL);
    lock.unlock();

    NotifyOperation(OPERATION_DRAINED);
    return SUCCESS;
}

int32_t HWDecodingRendererStream::Stop()
{
    Trace trace("HWDecodingRendererStream::Stop::" + std::to_string(streamIndex_));
    AUDIO_INFO_LOG("in %{public}d", streamIndex_);
    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_STOP_INSTANCE_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    int32_t ret = sink_->Stop();
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_STOP_STREAM_FAIL, ret, __FUNCTION__, "Stop failed");
    }
    lock.unlock();

    NotifyOperation(OPERATION_STOPPED);
    return SUCCESS;
}

int32_t HWDecodingRendererStream::Release()
{
    Trace trace("HWDecodingRendererStream::Release::" + std::to_string(streamIndex_));
    AUDIO_INFO_LOG("in %{public}d", streamIndex_);

    std::lock_guard<std::mutex> lock(sinkMutex_);
    if (sink_ != nullptr) {
        sink_->Stop();
        sink_->DeInit();
        sink_ = nullptr;
    }
    HdiAdapterManager::GetInstance().ReleaseId(renderId_);

    NotifyOperation(OPERATION_RELEASED);
    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetStreamFramesWritten(uint64_t &framesWritten)
{
    framesWritten = writtenFrameCount_;
    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetCurrentTimeStamp(uint64_t &timestamp)
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetCurrentPosition(uint64_t &framePosition, uint64_t &timestamp, uint64_t &latency,
    int32_t base)
{
    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    int64_t timeSec = 0;
    int64_t timeNanoSec = 0;
    int32_t ret = sink_->GetPresentationPosition(framePosition, timeSec, timeNanoSec);
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
            "GetPresentationPosition failed");
    }
    timestamp = timeSec * SECOND_TO_NANOSECOND + timeNanoSec;
    lock.unlock();
    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetLatency(uint64_t &latency)
{
    latency = MOCK_LATENCY_US;
    return SUCCESS;
}

int32_t HWDecodingRendererStream::SetRate(int32_t rate)
{
    AUDIO_WARNING_LOG("not support");
    return ReturnHwDecodingFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
        "SetRate not support");
}

int32_t HWDecodingRendererStream::SetAudioEffectMode(int32_t effectMode)
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetAudioEffectMode(int32_t &effectMode)
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::SetPrivacyType(int32_t privacyType)
{
    privacyType_ = privacyType;
    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetPrivacyType(int32_t &privacyType)
{
    privacyType = privacyType_;
    return SUCCESS;
}

int32_t HWDecodingRendererStream::SetSpeed(float speed)
{
    AUDIO_INFO_LOG("set speed to %{public}f", speed);
    Trace trace("HWDecodingRendererStream::SetSpeed::" + std::to_string(speed));
    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    sink_->SetSpeed(speed);
    lock.unlock();
    return SUCCESS;
}

void HWDecodingRendererStream::RegisterStatusCallback(const std::weak_ptr<IStatusCallback> &callback)
{
    statusCallback_ = callback;
}

void HWDecodingRendererStream::RegisterWriteCallback(const std::weak_ptr<IWriteCallback> &callback)
{
    writeCallback_ = callback;
}

BufferDesc HWDecodingRendererStream::DequeueBuffer(size_t length)
{
    Trace trace("HWDecodingRendererStream::DequeueBuffer");

    BufferDesc bufferDesc = {};
    bufferDesc.buffer = rawBuffer_.get() + sizeof(HWDecodingInfo);
    bufferDesc.dataLength = 0;
    bufferDesc.bufLength = bufferSize_ - sizeof(HWDecodingInfo);
    bufferDesc.syncFramePts = 0;

    return bufferDesc;
}

int32_t HWDecodingRendererStream::EnqueueBuffer(const BufferDesc &bufferDesc)
{
    Trace trace("HWDecodingRendererStream::EnqueueBuffer[" + std::to_string(streamIndex_) + "]length:" +
        std::to_string(bufferDesc.dataLength) + " pts:" + std::to_string(bufferDesc.syncFramePts));
    // prepare buffer
    size_t length = bufferDesc.dataLength + sizeof(HWDecodingInfo);
    if (length > bufferSize_ || bufferDesc.dataLength == 0) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_SEND_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid enqueue buffer length");
    }

    // fill HWDecodingInfo info
    HWDecodingInfo *info = reinterpret_cast<HWDecodingInfo *>(rawBuffer_.get());
    info->pts = bufferDesc.syncFramePts;
    info->size = bufferDesc.dataLength;
    info->optCode = 0;

    // fill buffer data
    auto ret = memcpy_s(reinterpret_cast<void *>(rawBuffer_.get() + sizeof(HWDecodingInfo)),
        (bufferSize_ - sizeof(HWDecodingInfo)), static_cast<void *>(bufferDesc.buffer), bufferDesc.dataLength);
    if (ret != EOK) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_SEND_COPY_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
            "memcpy_s failed");
    }

    // call write data
    WatchTimeout guard("call write hdi RenderFrame", AUDIO_NS_PER_SECOND); // timeout: 1s
    std::unique_lock<std::mutex> lock(sinkMutex_);
    if (sink_ == nullptr) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_SEND_DEPENDENCY_NULL, ERR_INVALID_HANDLE, __FUNCTION__,
            "sink is not inited");
    }
    uint64_t written = 0;
    int32_t result = sink_->RenderFrame(*reinterpret_cast<char *>(rawBuffer_.get()), length, written);
    if (result != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_SEND_NO_SOUND, result, __FUNCTION__,
            "RenderFrame failed");
    }

    writtenFrameCount_++;

    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetMinimumBufferSize(size_t &minBufferSize) const
{
    return SUCCESS;
}

void HWDecodingRendererStream::GetByteSizePerFrame(size_t &byteSizePerFrame) const
{
    AudioStreamInfo streamInfo = processConfig_.streamInfo;
    byteSizePerFrame = Util::GetSamplePerFrame(streamInfo.format) * streamInfo.channels;
}

void HWDecodingRendererStream::GetSpanSizePerFrame(size_t &spanSizeInFrame) const
{
    AudioStreamInfo streamInfo = processConfig_.streamInfo;
    size_t byteSizePerFrame = Util::GetSamplePerFrame(streamInfo.format) * streamInfo.channels;
    byteSizePerFrame = byteSizePerFrame == 0 ? 1 : byteSizePerFrame;
    // use buffer size
    spanSizeInFrame = bufferSize_ / byteSizePerFrame;
    AUDIO_INFO_LOG("spanSizeInFrame is %{public}zu", spanSizeInFrame);
}

void HWDecodingRendererStream::SetStreamIndex(uint32_t index)
{
    AUDIO_INFO_LOG("Using sessionId %{public}d", index);
    streamIndex_ = index;
}

void HWDecodingRendererStream::AbortCallback(int32_t abortTimes)
{
}

uint32_t HWDecodingRendererStream::GetStreamIndex()
{
    return streamIndex_;
}

// offload
int32_t HWDecodingRendererStream::SetOffloadMode(int32_t state, bool isAppBack)
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::UnsetOffloadMode()
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::GetOffloadApproximatelyCacheTime(uint64_t &timestamp, uint64_t &paWriteIndex,
    uint64_t &cacheTimeDsp, uint64_t &cacheTimePa)
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::OffloadSetVolume()
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::SetOffloadDataCallbackState(int32_t state)
{
    AUDIO_WARNING_LOG("SetOffloadDataCallbackState not support");
    return ReturnHwDecodingFault(AudioFaultCode::PLAY_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
        "SetOffloadDataCallbackState not support");
}

size_t HWDecodingRendererStream::GetWritableSize()
{
    size_t availSize = bufferSize_ - sizeof(HWDecodingInfo);
    return availSize;
}

int32_t HWDecodingRendererStream::UpdateSpatializationState(bool spatializationEnabled, bool headTrackingEnabled)
{
    return SUCCESS;
}

AudioProcessConfig HWDecodingRendererStream::GetAudioProcessConfig() const noexcept
{
    return processConfig_;
}

int32_t HWDecodingRendererStream::Peek(std::vector<char> *audioBuffer, int32_t &index)
{
    // do nothing, peek is useless for HW decoding.
    return SUCCESS;
}

int32_t HWDecodingRendererStream::ReturnIndex(int32_t index)
{
    return SUCCESS;
}

int32_t HWDecodingRendererStream::SetClientVolume(float clientVolume)
{
    AUDIO_INFO_LOG("clientVolume: %{public}f", clientVolume);
    // in plan
    return SUCCESS;
}

int32_t HWDecodingRendererStream::SetLoudnessGain(float loudnessGain)
{
    AUDIO_WARNING_LOG("SetLoudnessGain only for hpae renderer stream");
    return ReturnHwDecodingFault(AudioFaultCode::PLAY_VOLUME_USAGE_UNSUPPORTED, ERR_PRO_STREAM_NOT_SUPPORTED,
        __FUNCTION__, "SetLoudnessGain only for hpae renderer stream");
}

int32_t HWDecodingRendererStream::UpdateMaxLength(uint32_t maxLength)
{
    return SUCCESS;
}

void HWDecodingRendererStream::BlockStream() noexcept
{
}

void HWDecodingRendererStream::SetSendDataEnabled(bool enabled)
{
}

int32_t HWDecodingRendererStream::GetLatencyWithFlag(uint64_t &latency, LatencyFlag flag)
{
    latency = 0;
    bool needHardware = (flag & LATENCY_FLAG_HARDWARE) != 0;
    CHECK_AND_RETURN_RET(needHardware, SUCCESS);
    std::function<int32_t (uint32_t &)> fetcher;
    {
        std::lock_guard<std::mutex> lock(sinkLatencyFetcherMutex_);
        fetcher = sinkLatencyFetcher_;
    }
    if (!fetcher) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_QUERY_DEPENDENCY_NULL, ERR_OPERATION_FAILED, __FUNCTION__,
            "sinkLatencyFetcher is null");
    }
    uint32_t latencyMs = 0;
    int32_t ret = fetcher(latencyMs);
    if (ret != SUCCESS) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
            "fetcher get latency failed");
    }
    latency = static_cast<uint64_t>(latencyMs * AUDIO_US_PER_MS);
    return SUCCESS;
}

int32_t HWDecodingRendererStream::RegisterSinkLatencyFetcher(
    const std::function<int32_t (uint32_t &)> &fetcher)
{
    if (!fetcher) {
        return ReturnHwDecodingFault(AudioFaultCode::PLAY_QUERY_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "fetcher is null");
    }
    std::lock_guard<std::mutex> lock(sinkLatencyFetcherMutex_);
    sinkLatencyFetcher_ = fetcher;
    return SUCCESS;
}
} // namespace AudioStandard
} // namespace OHOS
