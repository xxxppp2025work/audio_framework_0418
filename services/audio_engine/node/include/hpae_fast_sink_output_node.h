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

#ifndef HPAE_FAST_SINK_OUTPUT_NODE_H
#define HPAE_FAST_SINK_OUTPUT_NODE_H

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "audio_device_descriptor.h"
#include "audio_info.h"
#include "audio_stream_info.h"
#include "audio_utils.h"
#include "common/hdi_adapter_info.h"
#include "hpae_msg_channel.h"
#include "hpae_node.h"
#include "hpae_pcm_buffer.h"
#include "linear_pos_time_model.h"
#include "manager/hdi_adapter_manager.h"
#include "oh_audio_buffer.h"
#include "sink/i_audio_render_sink.h"

namespace OHOS {
namespace AudioStandard {
namespace HPAE {

class HpaeFastSinkOutputNode : public InputNode<HpaePcmBuffer *> {
public:
    explicit HpaeFastSinkOutputNode(HpaeNodeInfo &nodeInfo);
    ~HpaeFastSinkOutputNode() override;

    void DoProcess() override;
    bool Reset() override;
    bool ResetAll() override;
    void Connect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode) override;
    void DisConnect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode) override;

    int32_t GetRendererSinkInstance(const std::string &deviceClass, const std::string &deviceNetId);
    int32_t RendererSinkInit(IAudioSinkAttr &attr);
    int32_t RendererSinkDeInit();
    int32_t RendererSinkFlush();
    int32_t RendererSinkStart();
    int32_t RendererSinkStop();

    size_t GetPreOutNum();
    StreamManagerState GetSinkState();
    int32_t SetSinkState(StreamManagerState sinkState);
    uint32_t GetLatency();
    const char *GetRenderFrameData();
    int32_t SetTimeoutStopThd(uint32_t timeoutThdMs);
    int32_t UpdateAppsUid(const std::vector<int32_t> &appsUid);
    int32_t UpdataAppUid(const std::vector<int32_t> &appsUid);

    int32_t PrepareDeviceBuffer(const AudioDeviceDescriptor &deviceInfo);
    int32_t PrpareDeviceBuffer(const AudioDeviceDescriptor &deviceInfo);
    bool TriggerPrepareNextLoop();
    bool TriggerPrepareNextLoop(uint64_t curWritePos, int64_t &wakeUpTime);
    bool IsCheckingSuspend() const;

private:
    int32_t GetAdapterBufferInfo(const AudioDeviceDescriptor &deviceInfo);
    void InitAudioBuffer(bool resetReadWritePos);
    bool CheckIfSuspend();
    void ReSyncPosition();
    bool GetDeviceHandleInfo(uint64_t &frames, int64_t &nanoTime);
    bool CheckAllBufferReady(int64_t checkTime, uint64_t curWritePos);
    void CheckTimeAndBufferReady(uint64_t &curWritePos, int64_t &wakeUpTime, int64_t &curTime);
    bool PrepareNextLoop(uint64_t curWritePos, int64_t &wakeUpTime);
    int64_t GetPredictNextReadTime(uint64_t posInFrame);
    void CheckWakeUpTime(int64_t &wakeUpTime);
    void AysncGetPosTime();
    void AsyncGetPosTime();
    void CheckJank(uint64_t curWritePos);
    void CheckSyncInfo(uint64_t curWritePos);
    bool GetRenderFrameDataInner(HpaePcmBuffer *&pcmBuffer);
    int32_t WriteToDeviceBuffer(HpaePcmBuffer *pcmBuffer, uint64_t curWritePos);
    void StopUpdateThread();

private:
    static constexpr int64_t ONE_MILLISECOND_DURATION_NS = 1000000;
    static constexpr int64_t THREE_MILLISECOND_DURATION_NS = 3000000;
    static constexpr int64_t RELATIVE_SLEEP_TIME_NS = 5000000;
    static constexpr int64_t MAX_WAKEUP_TIME_NS = 2000000000;
    static constexpr int64_t WRITE_TO_HDI_AHEAD_TIME_NS = -1000000;
    static constexpr uint32_t FRAME_LEN_MS_DEFAULT = 20;
    static constexpr uint32_t TIME_OUT_STOP_THD_DEFAULT_FRAME = 150;
    static constexpr uint32_t INVALID_FD_VALUE = static_cast<uint32_t>(-1);

    InputPort<HpaePcmBuffer *> inputStream_;
    std::vector<char, AlignedAllocator<char, 16>> renderFrameData_;

    std::shared_ptr<IAudioRenderSink> audioRendererSink_ = nullptr;
    std::shared_ptr<OHAudioBuffer> dstAudioBuffer_ = nullptr;

    AudioDeviceDescriptor deviceInfo_ = AudioDeviceDescriptor(AudioDeviceDescriptor::DEVICE_INFO);
    IAudioSinkAttr sinkOutAttr_ = {};

    LinearPosTimeModel readTimeModel_;
    LinearPosTimeModel writeTimeModel_;

    std::atomic<StreamManagerState> state_ = STREAM_MANAGER_NEW;
    std::atomic<bool> stopUpdateThread_ = false;
    std::atomic<bool> needReSyncPosition_ = true;
    std::atomic<bool> isCheckingSuspend_ = false;
    std::atomic<uint64_t> posInFrame_ = 0;
    std::atomic<int64_t> timeInNano_ = 0;

    uint32_t renderId_ = HDI_INVALID_ID;
    int dstBufferFd_ = INVALID_FD;
    uint32_t dstTotalSizeInframe_ = 0;
    uint32_t dstSpanSizeInframe_ = 0;
    uint32_t dstByteSizePerFrame_ = 0;
    size_t dstSpanSizeInByte_ = 0;
    uint32_t syncInfoSize_ = 0;

    uint32_t frameLenMs_ = FRAME_LEN_MS_DEFAULT;
    uint32_t timeoutThdFrames_ = TIME_OUT_STOP_THD_DEFAULT_FRAME;
    uint32_t timeoutStopCount_ = 0;
    int64_t lastWriteTime_ = 0;

    std::thread updatePosTimeThread_;
    std::mutex updateThreadLock_;
    std::condition_variable updateThreadCV_;
};

} // namespace HPAE
} // namespace AudioStandard
} // namespace OHOS

#endif // HPAE_FAST_SINK_OUTPUT_NODE_H
