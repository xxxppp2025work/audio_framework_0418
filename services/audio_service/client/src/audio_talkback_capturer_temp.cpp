void AudioTalkbackCapturer::ReadDataFromModem()
{
    if (!) {
        return;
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
