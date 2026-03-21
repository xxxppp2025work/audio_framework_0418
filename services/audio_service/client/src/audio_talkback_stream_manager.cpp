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

#include "audio_talkback_stream_manager.h"
#include "audio_errors.h"
#include "audio_common_log.h"

#ifndef LOG_TAG
#define LOG_TAG "AudioTalkbackStreamManager"
#endif

namespace OHOS {
namespace AudioStandard {

AudioTalkbackStreamManager::AudioTalkbackStreamManager()
{
    AUDIO_INFO_LOG("AudioTalkbackStreamManager: constructor");
}

AudioTalkbackStreamManager::~AudioTalkbackStreamManager()
{
    AUDIO_INFO_LOG("AudioTalkbackStreamManager: destructor");
    AUDIO_INFO_LOG("  Release uplink and downlink streams");
    ReleaseTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    ReleaseTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK);
    AUDIO_INFO_LOG("AudioTalkbackStreamManager: destructor completed");
}

AudioTalkbackStreamManager *AudioTalkbackStreamManager::GetInstance()
{
    static AudioTalkbackStreamManager audioTalkbackStreamManager;
    AUDIO_INFO_LOG("AudioTalkbackStreamManager: GetInstance called");
    return &audioTalkbackStreamManager;
}

int32_t AudioTalkbackStreamManager::CreateTalkbackStream(TalkbackStreamType type, int32_t samplingRate, int32_t channels)
{
    AUDIO_INFO_LOG("CreateTalkbackStream:CreateTalkbackStream: type=%{public}d, samplingRate=%{public}d, channels=%{public}d", 
        type, samplingRate, channels);
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (type == TALKBACK_STREAM_TYPE_INVALID) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: invalid stream type=%{public}d", type);
        return ERR_INVALID_PARAM;
    }
    
    if (CheckVoipOrCellularConflict(type)) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: VOIP or cellular call conflict detected");
        return ERR_ILLEGAL_STATE;
    }
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALK_BACK_STREAM_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALK_BACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALK_BACK_STREAM_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream: return SUCCESS");
    return SUCCESS;
}
    
    if (CheckVoipOrCellularConflict(type)) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: VOIP or cellular call conflict detected");
        return ERR_ILLEGAL_STATE;
    }
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream return SUCCESS");
    return SUCCESS;
}
    
    if (CheckVoipOrCellularConflict(type)) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: VOIP or cellular call conflict detected");
        return ERR_ILLEGAL_STATE;
    }
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALK_BACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream: return SUCCESS");
    return SUCCESS;
}
    
    if (CheckVoipOrCellularConflict(type)) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: VOIP or cellular call conflict detected");
        return ERR_ILLEGAL_STATE;
    }
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream return SUCCESS");
    return SUCCESS;
}
    
    if (CheckVoipOrCellularConflict(type)) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: VOIP or cellular call conflict detected");
        return ERR_ILLEGAL_STATE;
    }
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream return SUCCESS");
    return SUCCESS;
}
    
    if (CheckVoipOrCellularConflict(type)) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: VOIP or cellular call conflict) detected");
        return ERR_ILLEGAL_STATE;
    }
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream return SUCCESS");
    return SUCCESS;
}
    
    if (CheckVoipOrCellularConflict()) {
        AUDIO_ERR_LOG("CreateTalkbackStream failed: VOIP or cellular call conflict detected");
        return ERR_ILLEGAL_STATE;
    }
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream: return SUCCESS");
    return SUCCESS;
}
    
    uint32_t routeFlag = GetRouteFlag(type);
    AUDIO_INFO_LOG("CreateTalkbackStream: routeFlag=0x%{public}x", routeFlag);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: uplink stream already created (state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: uplink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_IDLE) {
            AUDIO_ERR_LOG("CreateTalkbackStream failed: downlink stream already created (state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_CREATED;
        AUDIO_INFO_LOG("CreateTalkbackStream: downlink stream created successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("CreateTalkbackStream: return SUCCESS");
    return SUCCESS;
}

int32_t AudioTalkbackStreamManager::StartTalkbackStream(TalkbackStreamType type)
{
    AUDIO_INFO_LOG("StartTalkbackStream: type=%{public}d", type);
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (type == TALKBACK_STREAM_TYPE_INVALID) {
        AUDIO_ERR_LOG("StartTalkbackStream failed: invalid stream type=%{public}d", type);
        return ERR_INVALID_PARAM;
    }
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_CREATED) {
            AUDIO_ERR_LOG("StartTalkbackStream failed: uplink stream not created (current state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_STARTED;
        AUDIO_INFO_LOG("StartTalkbackStream: uplink stream started successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_CREATED) {
            AUDIO_ERR_LOG("StartTalkbackStream failed: downlink stream not created (current state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_STARTED;
        AUDIO_INFO_LOG("StartTalkbackStream: downlink stream started successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("StartTalkbackStream: return SUCCESS");
    return SUCCESS;
}

int32_t AudioTalkbackStreamManager::StopTalkbackStream(TalkbackStreamType type)
{
    AUDIO_INFO_LOG("StopTalkbackStream: type=%{public}d", type);
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (type == TALKBACK_STREAM_TYPE_INVALID) {
        AUDIO_ERR_LOG("StopTalkbackStream failed: invalid stream type=%{public}d", type);
        return ERR_INVALID_PARAM;
    }
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ != TALKBACK_STREAM_STATE_STARTED) {
            AUDIO_ERR_LOG("StopTalkbackStream failed: uplink stream not started (current state=%{public}d)", uplinkState_);
            return ERR_ILLEGAL_STATE;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_STOPPED;
        AUDIO_INFO_LOG("StopTalkbackStream: uplink stream stopped successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ != TALKBACK_STREAM_STATE_STARTED) {
            AUDIO_ERR_LOG("StopTalkbackStream failed: downlink stream not started (current state=%{public}d)", downlinkState_);
            return ERR_ILLEGAL_STATE;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_STOPPED;
        AUDIO_INFO_LOG("StopTalkbackStream: downlink stream stopped successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    return SUCCESS;
}

int32_t AudioTalkbackStreamManager::ReleaseTalkbackStream(TalkbackStreamType type)
{
    AUDIO_INFO_LOG("ReleaseTalkbackStream: type=%{public}d", type);
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (type == TALKBACK_STREAM_TYPE_INVALID) {
        AUDIO_ERR_LOG("ReleaseTalkbackStream failed: invalid stream type=%{public}d", type);
        return ERR_INVALID_PARAM;
    }
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ == TALKBACK_STREAM_STATE_IDLE || 
            uplinkState_ == TALKBACK_STREAM_STATE_RELEASED) {
            AUDIO_INFO_LOG("ReleaseTalkbackStream: uplink stream already released (state=%{public}d)", uplinkState_);
            return SUCCESS;
        }
        uplinkState_ = TALKBACK_STREAM_STATE_RELEASED;
        AUDIO_INFO_LOG("ReleaseTalkbackStream: uplink stream released successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ == TALKBACK_STREAM_STATE_IDLE || 
            downlinkState_ == TALKBACK_STREAM_STATE_RELEASED) {
            AUDIO_INFO_LOG("ReleaseTalkbackStream: downlink stream already released (state=%{public}d)", downlinkState_);
            return SUCCESS;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_RELEASED;
        AUDIO_INFO_LOG("ReleaseTalkbackStream: downlink stream released successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    AUDIO_INFO_LOG("ReleaseTalkbackStream: return SUCCESS");
    return SUCCESS;
}
    
    if (type == TalkbackStreamType::TALKBACK_STREAM_TYPE_UPLINK) {
        if (uplinkState_ == TalkbackStreamState::TALKBACK_STREAM_STATE_IDLE || 
            uplinkState_ == TalkbackStreamState::TALKBACK_STREAM_STATE_RELEASED) {
            AUDIO_INFO_LOG("ReleaseTalkbackStream: uplink stream already released (state=%{public}d)", uplinkState_);
            return SUCCESS;
        }
        uplinkState_ = TalkbackStreamState::TALKBACK_STREAM_STATE_RELEASED;
        AUDIO_INFO_LOG("ReleaseTalkbackStream: uplink stream released successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TalkbackStreamType::TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ == TalkbackStreamState::TALKBACK_STREAM_STATE_IDLE || 
            downlinkState_ == TalkbackStreamState::TALKBACK_STREAM_STATE_RELEASED) {
            AUDIO_INFO_LOG("ReleaseTalkbackStream: downlink stream already released (state=%{public}d)", downlinkState_);
            return SUCCESS;
        }
        downlinkState_ = TalkbackStreamState::TALKBACK_STREAM_STATE_RELEASED;
        AUDIO_INFO_LOG("ReleaseTalkbackStream: downlink stream released successfully");
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
        uplinkState_ = TALKBACK_STREAM_STATE_RELEASED;
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, uplinkState_);
        }
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        if (downlinkState_ == TALKBACK_STREAM_STATE_IDLE || 
            downlinkState_ == TALKBACK_STREAM_STATE_RELEASED) {
            AUDIO_INFO_LOG("Downlink stream already released");
            return SUCCESS;
        }
        downlinkState_ = TALKBACK_STREAM_STATE_RELEASED;
        if (callback_) {
            callback_->OnTalkbackStreamStateChange(type, downlinkState_);
        }
    }
    
    return SUCCESS;
}

int32_t AudioTalkbackStreamManager::SetTalkbackStreamCallback(
    const std::shared_ptr<TalkbackStreamCallback> &callback)
{
    AUDIO_INFO_LOG("SetTalkbackStreamCallback");
    
    std::lock_guard<std::mutex> lock(mutex_);
    callback_ = callback;
    
    AUDIO_INFO_LOG("SetTalkbackStreamCallback: callback set successfully");
    
    return SUCCESS;
}

int32_t AudioTalkbackStreamManager::WriteTalkbackData(const uint8_t *data, size_t size)
{
    CHECK_AND_RETURN_RET_LOG(data != nullptr, ERR_INVALID_PARAM, "data is null");
    CHECK_AND_RETURN_RET_LOG(size > 0, ERR_INVALID_PARAM, "size is zero");
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (downlinkState_ != TALKBACK_STREAM_STATE_STARTED) {
        AUDIO_ERR_LOG("Downlink stream not started");
        return ERR_ILLEGAL_STATE;
    }
    
    if (isMuted_) {
        return size;
    }
    
    return SUCCESS;
}

int32_t AudioTalkbackStreamManager::ReadTalkbackData(uint8_t *data, size_t size, bool isBlocking)
{
    CHECK_AND_RETURN_RET_LOG(data != nullptr, ERR_INVALID_PARAM, "data is null");
    CHECK_AND_RETURN_RET_LOG(size > 0, ERR_INVALID_PARAM, "size is zero");
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (uplinkState_ != TALKBACK_STREAM_STATE_STARTED) {
        AUDIO_ERR_LOG("Uplink stream not yet started");
        return ERR_ILLEGAL_STATE;
    }
    
    return SUCCESS;
}

TalkbackStreamState AudioTalkbackStreamManager::GetTalkbackStreamState(TalkbackStreamType type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        return uplinkState_;
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        return downlinkState_;
    }
    
    return TALKBACK_STREAM_STATE_IDLE;
}

int32_t AudioTalkbackStreamManager::SetTalkbackVolume(float volume)
{
    AUDIO_INFO_LOG("SetTalkbackVolume: %{public}f", volume);
    
    if (volume < 0.0f || volume > 1.0f) {
        AUDIO_ERR_LOG("Invalid volume value");
        return ERR_INVALID_PARAM;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    volume_ = volume;
    
    return SUCCESS;
}

float AudioTalkbackStreamManager::GetTalkbackVolume()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return volume_;
}

int32_t AudioTalkbackStreamManager::SetTalkbackMute(bool mute)
{
    AUDIO_INFO_LOG("SetTalkbackMute: %{public}d", mute);
    
    std::lock_guard<std::mutex> lock(mutex_);
    isMuted_ = mute;
    
    return SUCCESS;
}

bool AudioTalkbackStreamManager::IsTalkbackMuted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return isMuted_;
}

uint32_t AudioTalkbackStreamManager::GetRouteFlag(TalkbackStreamType type)
{
    if (type == TALKBACK_STREAM_TYPE_UPLINK) {
        return AUDIO_INPUT_FLAG_INTERPHONE;
    } else if (type == TALKBACK_STREAM_TYPE_DOWNLINK) {
        return AUDIO_OUTPUT_FLAG_INTERPHONE;
    }
    
    return AUDIO_FLAG_NONE;
}

} // namespace AudioStandard
} // namespace OHOS