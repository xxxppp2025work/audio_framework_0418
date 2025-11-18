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

#ifndef AUDIO_ENGINE_MANAGER_H
#define AUDIO_ENGINE_MANAGER_H

#include <mutex>
#include <vector>
#include "singleton.h"
#include "parcel.h"
#include "audio_info.h"

namespace OHOS {
namespace AudioStandard {

enum AudioPipeChangeType : int32_t {
    PIPE_CHANGE_TYPE_PIPE_STATE = 0,
    PIPE_CHANGE_TYPE_PIPE_STREAM,
    PIPE_CHANGE_TYPE_PIPE_DEVICE,
};

struct RendererStreamInfo {
    uint32_t streamId_ = STREAM_ID_INVALID;

    RendererState state_ = RENDERER_INVALID;

    StreamUsage usage_ = STREAM_USAGE_INVALID;
};

class AudioOutputPipeInfo {
public:
    bool Marshalling(Parcel &parcel) const override;
    static AudioOutputPipeInfo *Unmarshalling(Parcel &parcel);

private:
    uint32_t id_ = HDI_INVALID_ID;

    AudioPipeRole role_ = PIPE_ROLE_OUTPUT;

    std::vector<DeviceType> devices = {};

    std::vector<std::shared_ptr<RendererStreamInfo>> streams = {};
};

class AudioOutputPipeCallback {
public:
    virtual ~AudioPipeStateCallback() = default;
    /**
     * Event for pipe state change, including pipe state, stream state and audio device change.
     */
    virtual void OnOutputPipeChange(AudioPipeChangeType changeType,
        std::shared_ptr<AudioOutputPipeInfo>> &changedPipeInfo) = 0;
}

class AudioEngineManager {
    DECLARE_DELAYED_SINGLETON(AudioEngineManager)
public:
    int32_t GetCurrentOutputPipeChangeInfos(
        std::vector<std::shared_ptr<AudioOutputPipeInfo>> &pipeChangeInfos);
    int32_t RegisterOutputPipeChangeCallback(std::shared_ptr<AudioOutputPipeCallback> &callback);
    int32_t UnregisterOutputPipeChangeCallback(std::shared_ptr<AudioOutputPipeCallback> &callback);

private:
    std::mutex lock_;
};

} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_ENGINE_MANAGER_H
