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

#include "audio_talkback_renderer.h"
#include "audio_errors.h"
#include "audio_common_log.h"

#ifndef LOG_TAG
#define LOG_TAG "AudioTalkbackRenderer"
#endif

namespace OHOS {
namespace AudioStandard {

AudioTalkbackRenderer::AudioTalkbackRenderer()
{
    AUDIO_INFO_LOG("AudioTalkbackRenderer constructor");
}

AudioTalkbackRenderer::~AudioTalkbackRenderer()
{
    AUDIO_INFO_LOG("AudioTalkbackRenderer destructor");
    Release();
}

int32_t AudioTalkbackRenderer::Initialize(int32_t samplingRate, int32_t channels)
{
    AUDIO_INFO_LOG("Initialize: samplingRate=%{public}d, channels=%{public}d", samplingRate, channels);
    
    if (samplingRate <= 0 || channels <= 0) {
        AUDIO_ERR_LOG("Initialize failed: invalid parameters (samplingRate=%{public}d, channels=%{public}d)", 
            samplingRate, channels);
        return ERR_INVALID_PARAM;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (state_ != 0) {
        AUDIO_ERR_LOG("Initialize failed: already initialized (current state=%{public}d)", state_);
        return ERR_ILLEGAL_STATE;
    }
    
    samplingRateRate_ = samplingRate;
    channels_ = channels;
    bufferSize_ = (samplingRate * channels * 2) / 8;
    audioBuffer_.reserve(bufferSize_ * 10);
    
    AUDIO_INFO_LOG("Initialize success: state=%{public}d, bufferSize=%{public}zu", state_, bufferSize_);
    
    state_ = 1;
    
    return SUCCESS;
}

int32_t AudioTalkbackRenderer::Start()
{
    AUDIO_INFO_LOG("Start");
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (state_ != 1) {
        AUDIO_ERR_LOG("Not initialized");
        return ERR_ILLEGAL_STATE;
    }
    
    if (isRunning_) {
        AUDIO_INFO_LOG("Already started");
        return SUCCESS;
    }
    
    isRunning_ = true;
    state_ = 2;
    
    return SUCCESS;
}

int32_t AudioTalkbackRenderer::Stop()
{
    AUDIO_INFO_LOG("Stop");
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (state_ != 2) {
        AUDIO_ERR_LOG("Not started");
        return ERR_ILLEGAL_STATE;
    }
    
    if (!isRunning_) {
        AUDIO_INFO_LOG("Already stopped");
        return SUCCESS;
    }
    
    isRunning_ = false;
    state_ = 3;
    conditionVariable_.notify_all();
    
    return SUCCESS;
}

int32_t AudioTalkbackRenderer::Release()
{
    AUDIO_INFO_LOG("Release");
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (state_ == 0) {
        AUDIO_INFO_LOG("Already released");
        return SUCCESS;
    }
    
    isRunning_ = false;
    state_ = 4;
    audioBuffer_.clear();
    conditionVariable_.notify_all();
    
    return SUCCESS;
}

int32_t AudioTalkbackRenderer::Write(const uint8_t *buffer, size_t size)
{
    CHECK_AND_RETURN_RET_LOG(buffer != nullptr, ERR_INVALID_PARAM, "buffer is null");
    CHECK_AND_RETURN_RET_LOG(size > 0, ERR_INVALID_PARAM, "size is zero");
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (state_ != 2) {
        AUDIO_ERR_LOG("Not started");
        return ERR_ILLEGAL_STATE;
    }
    
    if (isMuted_) {
        return size;
    }
    
    audioBuffer_.insert(audioBuffer_.end(), buffer, buffer + size);
    conditionVariable_.notify_one();
    
    return size;
}

int32_t AudioTalkbackRenderer::GetBufferSize(size_t &bufferSize)
{
    std::lock_guard<std::mutex> lock(mutex_);
    bufferSize = bufferSize_;
    return SUCCESS;
}

int32_t AudioTalkbackRenderer::SetVolume(float volume)
{
    AUDIO_INFO_LOG("SetVolume: %{public}f", volume);
    
    if (volume < 0.0f || volume > 1.0f) {
        AUDIO_ERR_LOG("Invalid volume value");
        return ERR_INVALID_PARAM;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    volume_ = volume;
    
    return SUCCESS;
}

float AudioTalkbackRenderer::GetVolume()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return volume_;
}

int32_t AudioTalkbackRenderer::SetMute(bool mute)
{
    AUDIO_INFO_LOG("SetMute: %{public}d", mute);
    
    std::lock_guard<std::mutex> lock(mutex_);
    isMuted_ = mute;
    
    return SUCCESS;
}

bool AudioTalkbackRenderer::IsMuted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return isMuted_;
}

int32_t AudioTalkbackRenderer::GetState() const
{
    return state_;
}

void AudioTalkbackRenderer::WriteDataToModem()
{
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (!isRunning_ || audioBuffer_.empty()) {
        return;
    }
    
    if (isMuted_) {
        return;
    }
    
    size_t dataSize = audioBuffer_.size();
    if (dataSize > bufferSize_ * 10) {
        dataSize = bufferSize_ * 10;
    }
    
    AUDIO_DEBUG_LOG("WriteDataToModem: writing %{public}zu bytes to modem", dataSize);
}

void AudioTalkbackRenderer::ProcessAudioData()
{
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (!isRunning_ || audioBuffer_.empty()) {
        return;
    }
    
    if (isMuted_) {
        return;
    }
    
    size_t dataSize = audioBuffer_.size();
    if (dataSize > bufferSize_) {
        dataSize = bufferSize_;
    }
    
    AUDIO_DEBUG_LOG("ProcessAudioData: processing %{public}zu bytes", dataSize);
}

} // namespace AudioStandard
} // namespace OHOS