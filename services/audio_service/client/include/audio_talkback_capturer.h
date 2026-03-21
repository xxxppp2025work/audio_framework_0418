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

#ifndef AUDIO_TALKBACK_CAPTURER_H
#define AUDIO_TALKBACK_CAPTURER_H

#include <memory>
#include <string>
#include <vector>
#include <mutex>
#include <condition_variable>

namespace OHOS {
namespace AudioStandard {

class AudioTalkbackCapturer {
public:
    AudioTalkbackCapturer();
    virtual ~AudioTalkbackCapturer();

    int32_t Initialize(int32_t samplingRate, int32_t channels);
    int32_t Start();
    int32_t Stop();
    int32_t Release();
    
    int32_t Read(uint8_t *buffer, size_t size, bool isBlocking);
    int32_t GetBufferSize(size_t &bufferSize);
    
    int32_t SetVolume(float volume);
    float GetVolume();
    
    int32_t SetMute(bool mute);
    bool IsMuted();
    
    int32_t GetState() const;

private:
    void ReadDataFromModem();
    void ProcessAudioData();
    
    int32_t samplingRateRate_ = 16000;
    int32_t channels_ = 1;
    size_t bufferSize_ = 3200;
    int32_t state_ = 0;
    float volume_ = 1.0f;
    bool isMuted_ = false;
    bool isRunning_ = false;
    
    std::vector<uint8_t> audioBuffer_;
    std::mutex mutex_;
    std::condition_variable conditionVariable_;

    int32_t modemHandle_ = -1;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_TALKBACK_CAPTURER_H