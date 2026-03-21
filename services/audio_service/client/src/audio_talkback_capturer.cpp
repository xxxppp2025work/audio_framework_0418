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

#include "audio_talkback_capturer.h"
#include "audio_errors.h"
#include "audio_common_log.h"

#ifndef LOG_TAG
#define LOG_TAG "AudioTalkbackCapturer"
#endif

namespace OHOS {
namespace AudioStandard {

AudioTalkbackCapturer::AudioTalkbackCapturer()
{
    AUDIO_INFO_LOG("AudioTalkbackCapturer constructor");
}

AudioTalkbackCapturer::~AudioTalkbackCapturer()
{
    AUDIO_INFO_LOG("AudioTalkbackCapturer destructor");
    Release();
}

int32_t AudioTalkbackCapturer::Initialize(int32_t samplingRate, int32_t channels)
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

int32_t AudioTalkbackCapturer::Start()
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

int32_t AudioTalkbackCapturer::Stop()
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

int32_t AudioTalkbackCapturer::Release()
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

int32_t AudioTalkbackCapturer::Read(uint8_t *buffer, size_t size, bool isBlocking)
{
    CHECK_AND_RETURN_RET_LOG(buffer != nullptr, ERR_INVALID_PARAM, "buffer is null");
    CHECK_AND_RETURN_RET_LOG(size > 0, ERR_INVALID_PARAM, "size is zero");
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (state_ != 2) {
        AUDIO_ERR_LOG("Not started");
        return ERR_ILLEGAL_STATE;
    }
    
    if (isBlocking) {
        conditionVariable_.wait(lock, [this] { 
            return audioBuffer_.size() >= size || !isRunning_; 
        });
    }
    
    if (!isRunning_) {
        return ERR_OPERATION_FAILED;
    }
    
    if (audioBuffer_.size() < size) {
        size = audioBuffer_.size();
    }
    
    if (size > 0) {
        memcpy(buffer, audioBuffer_.data(), size);
        audioBuffer_.erase(audioBuffer_.begin(), audioBuffer_.begin() + size);
    }
    
    return size;
}

int32_t AudioTalkbackCapturer::GetBufferSize(size_t &bufferSize)
{
    std::lock_guard<std::mutex> lock(mutex_);
    bufferSize = bufferSize_;
    return SUCCESS;
}

int32_t AudioTalkbackCapturer::SetVolume(float volume)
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

float AudioTalkbackCapturer::GetVolume()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return volume_;
}

int32_t AudioTalkbackCapturer::SetMute(bool mute)
{
    AUDIO_INFO_LOG("SetMute: %{public}d", mute);
    
    std::lock_guard<std::mutex> lock(mutex_);
    isMuted_ = mute;
    
    return SUCCESS;
}

bool AudioTalkbackCapturer::IsMuted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return isMuted_;
}

int32_t AudioTalkbackCapturer::GetState() const
{
    return state_;
}

void AudioTalkbackCapturer::ReadDataFromModem()
{
    if (!isRunning_) {
        return;
    }
    
    if (isMuted_) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (audioBuffer_.size() >= bufferSize_ * 10) {
        AUDIO_DEBUG_LOG("ReadDataFromModem: buffer full, skip reading");
        return;
;
    }
    
    uint8_t silenceData[bufferSize_];
    memset(silenceData, 0, bufferSize_);
    
    audioBuffer_.insert(audioBuffer_.end(), silenceData, silenceData + bufferSize_);
    conditionVariable_.notify_one();
    
    AUDIO_DEBUG_LOG("ReadDataFromModem: added %{public}zu bytes silence", bufferSize_);
}

void AudioTalkbackCapturer::ProcessAudioData()
{
    if (!isRunning_ || audioBuffer_.empty()) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    size_t dataSize = audioBuffer_.size();
    if (dataSize > bufferSize_) {
        dataSize = bufferSize_;
    }
    
    AUDIO_DEBUG_LOG("ProcessAudioData: processing %{public}zu bytes", dataSize);
}
    
    if (isMuted_) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (audioBuffer_.size() >= bufferSize_ * 10) {
        AUDIO_DEBUG_LOG("ReadDataFromModem: buffer full, skip reading");
        return;
    }
    
    uint8_t tempBuffer[bufferSize_];
    
    memset(tempBuffer, 0, bufferSize_);
    
    lock.unlock();
    
    if (bytesRead > 0) {
        std::lock_guard<std::mutex> writeLock(mutex_);
        audioBuffer_.insert(audioBuffer_.end(), tempBuffer, tempBuffer + bufferSize_);
        conditionVariable_.notify_one();
        
        AUDIO_DEBUG_LOG("ReadDataFromModem: added %{public}zu bytes silence", bufferSize_);
    }
}
    
    if (isMuted_) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (audioBuffer_.size() >= bufferSize_ * 10) {
        AUDIO_DEBUG_LOG("ReadDataFromModem: buffer full, skip reading");
        return;
    }
    
    uint8_t silenceData[bufferSize_];
    memset(silenceData, 0, bufferSize_);
    
    audioBuffer_.insert(audioBuffer_.end(), silenceData, silenceData + bufferSize_);
    conditionVariable_.notify_one();
    
    AUDIO_DEBUG_LOG("ReadDataFromModem: added %{public}zu bytes silence", bufferSize_);
}
    
    if (isMuted_) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (audioBuffer_.size() >= bufferSize_ * 10) {
        AUDIO_DEBUG_LOG("ReadDataFromModem: buffer full, skip reading");
        return;
    }
    
    uint8_t silenceData[bufferSize_];
    memset(silenceData, 0, bufferSize_);
    
    audioBuffer_.insert(audioBuffer_.end(), silenceData, silenceData + bufferSize_);
    conditionVariable_.notify_one();
    
    AUDIO_DEBUG_LOG("ReadDataFromModem: added %{public}zu bytes silence", bufferSize_);
}

void AudioTalkbackCapturer::ProcessAudioData()
{
    if (!isRunning_ || audioBuffer_.empty()) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    size_t dataSize = audioBuffer_.size();
    if (dataSize > bufferSize_) {
        dataSize = bufferSize_;
    }
    
    AUDIO_DEBUG_LOG("ProcessAudioData: processing %{public}zu bytes", dataSize);
}
    
    if (isMuted_) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    uint8_t tempBuffer[bufferSize_];
    int32_t bytesRead = bufferSize_;
    
    if (bytesRead > 0) {
        std::lock_guard<std::mutex> writeLock(mutex_);
        audioBuffer_.insert(audioBuffer_.end(), tempBuffer, tempBuffer + bytesRead);
        conditionVariable_.notify_one();
    }
}

void AudioTalkbackCapturer::ProcessAudioData()
{
}

} // namespace AudioStandard
} // namespace OHOS