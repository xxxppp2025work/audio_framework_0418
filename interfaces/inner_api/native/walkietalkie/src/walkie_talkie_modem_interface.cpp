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
#define LOG_TAG "WalkieTalkieModemImpl"
#endif

#include "walkie_talkie_modem_interface.h"
#include "audio_errors.h"
#include "audio_common_log.h"

namespace OHOS {
namespace AudioStandard {

std::shared_ptr<WalkieTalkieModemImpl> WalkieTalkieModemImpl::Create()
{
    auto modem = std::make_shared<WalkieTalkieModemImpl>();
    if (modem == nullptr) {
        AUDIO_ERR_LOG("Failed to create WalkieTalkieModemImpl");
        return nullptr;
    }
    
    int32_t ret = modem->Initialize();
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("Failed to initialize modem, ret: %{public}d", ret);
        return nullptr;
    }
    
    return modem;
}

int32_t WalkieTalkieModemImpl::Initialize()
{
    AUDIO_INFO_LOG("Initialize enter");
    
    if (initialized_) {
        AUDIO_WARNING_LOG("Already initialized");
        return SUCCESS;
    }
    
    int32_t ret = ConnectToModem();
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("ConnectToModem failed, ret: %{public}d", ret);
        return ret;
    }
    
    initialized_ = true;
    uplinkActive_ = false;
    downlinkActive_ = false;
    
    AUDIO_INFO_LOG("Initialize success");
    return SUCCESS;
}

int32_t WalkieTalkieModemImpl::Deinitialize()
{
    AUDIO_INFO_LOG("Deinitialize enter");
    
    if (!initialized_) {
        AUDIO_WARNING_LOG("Not initialized");
        return SUCCESS;
    }
    
    if (uplinkActive_) {
        StopUplink();
    }
    
    if (downlinkActive_) {
        StopDownlink();
    }
    
    int32_t ret = DisconnectFromModem();
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("DisconnectFromModem failed, ret: %{public}d", ret);
        return ret;
    }
    
    initialized_ = false;
    modemHandle_ = nullptr;
    
    AUDIO_INFO_LOG("Deinitialize success");
    return SUCCESS;
}

int32_t WalkieTalkieModemImpl::StartUplink()
{
    AUDIO_INFO_LOG("StartUplink enter");
    
    if (!initialized_) {
        AUDIO_ERR_LOG("Not initialized");
        return ERR_INVALID_OPERATION;
    }
    
    if (uplinkActive_) {
        AUDIO_WARNING_LOG("Uplink already active");
        return SUCCESS;
    }
    
    uplinkActive_ = true;
    
    if (audioCallback_ != nullptr) {
        audioCallback_->OnStreamStateChanged(WALKIE_TALKIE_STREAM_UPLINK, WALKIE_TALKIE_STATE_STARTED);
    }
    
    AUDIO_INFO_LOG("StartUplink success");
    return SUCCESS;
}

int32_t WalkieTalkieModemImpl::StopUplink()
{
    AUDIO_INFO_LOG("StopUplink enter");
    
    if (!initialized_) {
        AUDIO_ERR_LOG("Not initialized");
        return ERR_INVALID_OPERATION;
    }
    
    if (!uplinkActive_) {
        AUDIO_WARNING_LOG("Uplink not active");
        return SUCCESS;
    }
    
    uplinkActive_ = false;
    
    if (audioCallback_ != nullptr) {
        audioCallback_->OnStreamStateChanged(WALKIE_TALKIE_STREAM_UPLINK, WALKIE_TALKIE_STATE_STOPPED);
    }
    
    AUDIO_INFO_LOG("StopUplink success");
    return SUCCESS;
}

int32_t WalkieTalkieModemImpl::StartDownlink()
{
    AUDIO_INFO_LOG("StartDownlink enter");
    
    if (!initialized_) {
        AUDIO_ERR_LOG("Not initialized");
        return ERR_INVALID_OPERATION;
    }
    
    if (downlinkActive_) {
        AUDIO_WARNING_LOG("Downlink already active");
        return SUCCESS;
    }
    
    downlinkActive_ = true;
    
    if (audioCallback_ != nullptr) {
        audioCallback_->OnStreamStateChanged(WALKIE_TALKIE_STREAM_DOWNLINK, WALKIE_TALKIE_STATE_STARTED);
    }
    
    AUDIO_INFO_LOG("StartDownlink success");
    return SUCCESS;
}

int32_t WalkieTalkieModemImpl::StopDownlink()
{
    AUDIO_INFO_LOG("StopDownlink enter");
    
    if (!initialized_) {
        AUDIO_ERR_LOG("Not initialized");
        return ERR_INVALID_OPERATION;
    }
    
    if (!downlinkActive_) {
        AUDIO_WARNING_LOG("Downlink not active");
        return SUCCESS;
    }
    
    downlinkActive_ = false;
    
    if (audioCallback_ != nullptr) {
        audioCallback_->OnStreamStateChanged(WALKIE_TALKIE_STREAM_DOWNLINK, WALKIE_TALKIE_STATE_STOPPED);
    }
    
    AUDIO_INFO_LOG("StopDownlink success");
    return SUCCESS;
}

int32_t WalkieTalkieModemImpl::SendUplinkData(const uint8_t *data, size_t size)
{
    if (!initialized_) {
        AUDIO_ERR_LOG("Not initialized");
        return ERR_INVALID_OPERATION;
    }
    
    if (!uplinkActive_) {
        AUDIO_ERR_LOG("Uplink not active");
        return ERR_INVALID_OPERATION;
    }
    
    if (data == nullptr || size == 0) {
        AUDIO_ERR_LOG("Invalid data parameters");
        return ERR_INVALID_PARAM;
    }
    
    ProcessUplinkData(data, size);
    
    return SUCCESS;
}

void WalkieTalkieModemImpl::SetAudioCallback(std::shared_ptr<IWalkieTalkieModemCallback> callback)
{
    audioCallback_ = callback;
    AUDIO_INFO_LOG("SetAudioCallback success");
}

bool WalkieTalkieModemImpl::IsUplinkActive()
{
    return uplinkActive_;
}

bool WalkieTalkieModemImpl::IsDownlinkActive()
{
    return downlinkActive_;
}

void WalkieTalkieModemImpl::OnUplinkDataReady(const uint8_t *data, size_t size)
{
    if (!uplinkActive_) {
        AUDIO_WARNING_LOG("Uplink not active, ignoring data");
        return;
    }
    
    if (audioCallback_ != nullptr) {
        audioCallback_->OnUplinkDataReady(data, size);
    }
}

void WalkieTalkieModemImpl::OnDownlinkDataReady(const uint8_t *data, size_t size)
{
    if (!downlinkActive_) {
        AUDIO_WARNING_LOG("Downlink not active, ignoring data");
        return;
    }
    
    if (audioCallback_ != nullptr) {
        audioCallback_->OnDownlinkDataReady(data, size);
    }
}

void WalkieTalkieModemImpl::OnStreamStateChanged(WalkieTalkieStreamType streamType, WalkieTalkieState state)
{
    if (audioCallback_ != nullptr) {
        audioCallback_->OnStreamStateChanged(streamType, state);
    }
}

void WalkieTalkieModemImpl::OnStreamConflict(WalkieTalkieStreamType streamType, int32_t conflictType)
{
    if (audioCallback_ != nullptr) {
        audioCallback_->OnStreamConflict(streamType, conflictType);
    }
}

int32_t WalkieTalkieModemImpl::ConnectToModem()
{
    AUDIO_INFO_LOG("ConnectToModem enter");
    
    modemHandle_ = reinterpret_cast<void*>(0x12345678);
    
    AUDIO_INFO_LOG("ConnectToModem success");
    return SUCCESS;
}

int32_t WalkieTalkieModemImpl::DisconnectFromModem()
{
    AUDIO_INFO_LOG("DisconnectFromModem enter");
    
    modemHandle_ = nullptr;
    
    AUDIO_INFO_LOG("DisconnectFromModem success");
    return SUCCESS;
}

void WalkieTalkieModemImpl::ProcessUplinkData(const uint8_t *data, size_t size)
{
    AUDIO_DEBUG_LOG("ProcessUplinkData, size: %{public}zu", size);
}

void WalkieTalkieModemImpl::ProcessDownlinkData(const uint8_t *data, size_t size)
{
    AUDIO_DEBUG_LOG("ProcessDownlinkData, size: %{public}zu", size);
}

} 
} 
