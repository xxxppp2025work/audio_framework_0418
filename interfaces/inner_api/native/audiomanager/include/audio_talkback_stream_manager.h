/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with License.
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

#ifndef AUDIO_TALKBACK_STREAM_MANAGER_H
#define AUDIO_TALKBACK_STREAM_MANAGER_H

#include <memory>
#include <string>
#include <vector>
#include <mutex>

namespace OHOS {
namespace AudioStandard {

enum TalkbackStreamType {
    TALKBACK_STREAM_TYPE_INVALID = -1,
    TALKBACK_STREAM_TYPE_UPLINK = 0,
    TALKBACK_STREAM_TYPE_DOWNLINK = 1,
};

enum TalkbackStreamState {
    TALKBACK_STREAM_STATE_IDLE = 0,
    TALKBACK_STREAM_STATE_CREATED = 1,
    TALKBACK_STREAM_STATE_STARTED = 2,
    TALKBACK_STREAM_STATE_STOPPED = 3,
    TALKBACK_STREAM_STATE_RELEASED = 4,
};

class TalkbackStreamCallback {
public:
    virtual ~TalkbackStreamCallback() = default;
    
    virtual void OnTalkbackStreamStateChange(TalkbackStreamType type, TalkbackStreamState state) = 0;
    virtual void OnTalkbackStreamError(TalkbackStreamType type, int32_t errorCode) = 0;
};

class AudioTalkbackStreamManager {
public:
    AudioTalkbackStreamManager();
    virtual ~AudioTalkbackStreamManager();

    static AudioTalkbackStreamManager *GetInstance();

    int32_t CreateTalkbackStream(TalkbackStreamType type, int32_t samplingRate, int32_t channels);
    int32_t StartTalkbackStream(TalkbackStreamType type);
    int32_t StopTalkbackStream(TalkbackStreamType type);
    int32_t ReleaseTalkbackStream(TalkbackStreamType type);
    
    int32_t SetTalkbackStreamCallback(const std::shared_ptr<TalkbackStreamCallback> &callback);
    
    int32_t WriteTalkbackData(const uint8_t *data, size_t size);
    int32_t ReadTalkbackData(uint8_t *data, size_t size, bool isBlocking);
    
    TalkbackStreamState GetTalkbackStreamState(TalkbackStreamType type);
    
    int32_t SetTalkbackVolume(float volume);
    float GetTalkbackVolume();
    
    int32_t SetTalkbackMute(bool mute);
    bool IsTalkbackMuted();
    
    uint32_t GetRouteFlag(TalkbackStreamType type);

private:
    TalkbackStreamState uplinkState_ = TALKBACK_STREAM_STATE_IDLE;
    TalkbackStreamState downlinkState_ = TALKBACK_STREAM_STATE_IDLE;
    std::shared_ptr<TalkbackStreamCallback> callback_;
    float volume_ = 1.0f;
    bool isMuted_ = false;
    std::mutex mutex_;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_TALKBACK_STREAM_MANAGER_H