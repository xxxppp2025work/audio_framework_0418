/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "PolicyHandler"
#endif

#include "policy_handler.h"

#include <iomanip>
#include <thread>

#include "audio_fault_code.h"
#include "audio_errors.h"
#include "audio_common_log.h"
#include "audio_utils.h"
#include "audio_mute_factor_manager.h"
#include "server_fault_reporter.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
namespace OHOS {
namespace AudioStandard {
namespace {
inline int32_t ReturnPolicyHandlerFault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "PolicyHandler");
}

template<typename T>
inline T ReturnPolicyHandlerFaultDefault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const T &defaultValue, const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnDefault<T>(faultCode, errCode, funcName, defaultValue, extraInfo,
        "PolicyHandler");
}
}

PolicyHandler& PolicyHandler::GetInstance()
{
    static PolicyHandler PolicyHandler;

    return PolicyHandler;
}

PolicyHandler::PolicyHandler()
{
    AUDIO_INFO_LOG("PolicyHandler()");
}

PolicyHandler::~PolicyHandler()
{
    volumeVector_ = nullptr;
    sharedAbsVolumeScene_ = nullptr;
    sharedSleAbsVolumeScene_ = nullptr;
    policyVolumeMap_ = nullptr;
    iPolicyProvider_ = nullptr;
    AUDIO_INFO_LOG("~PolicyHandler()");
}

void PolicyHandler::Dump(std::string &dumpString)
{
    AUDIO_INFO_LOG("PolicyHandler dump begin");
    if (iPolicyProvider_ == nullptr || policyVolumeMap_ == nullptr || volumeVector_ == nullptr) {
        dumpString += "PolicyHandler is null...\n";
        AUDIO_INFO_LOG("nothing to dump");
        return;
    }
    // dump active output device
    AppendFormat(dumpString, "  - active output device: %d\n", deviceType_);
    // dump volume
    for (size_t i = 0; i < IPolicyProvider::GetVolumeVectorSize(); i++) {
        AppendFormat(dumpString, "  streamtype: %d ", g_volumeIndexVector[i].first);
        AppendFormat(dumpString, "  device: %d ", g_volumeIndexVector[i].second);
        AppendFormat(dumpString, "  isMute: %s ", (volumeVector_[i].isMute ? "true" : "false"));
        AppendFormat(dumpString, "  volFloat: %f ", volumeVector_[i].volumeFloat);
        AppendFormat(dumpString, "  volint: %u \n", volumeVector_[i].volumeInt);
    }
    if (sharedAbsVolumeScene_ == nullptr) {
        dumpString += "sharedAbsVolumeScene_ is null...\n";
        AUDIO_INFO_LOG("sharedAbsVolumeScene_ is null");
        return;
    }
    AppendFormat(dumpString, "  sharedAbsVolumeScene: %s \n", (*sharedAbsVolumeScene_ ? "true" : "false"));
    if (sharedSleAbsVolumeScene_ == nullptr) {
        dumpString += "sharedSleAbsVolumeScene_ is null...\n";
        AUDIO_INFO_LOG("sharedSleAbsVolumeScene_ is null");
        return;
    }
    AppendFormat(dumpString, "  sharedSleAbsVolumeScene: %s \n", (*sharedSleAbsVolumeScene_ ? "true" : "false"));
}

bool PolicyHandler::ConfigPolicyProvider(const sptr<IPolicyProviderIpc> policyProvider)
{
    if (policyProvider == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_CREATE_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            false, "ConfigPolicyProvider failed with null provider");
    }
    if (iPolicyProvider_ == nullptr) {
        iPolicyProvider_ = policyProvider;
    } else {
        AUDIO_ERR_LOG("Provider is already configed!");
        return false;
    }
    bool ret = InitVolumeMap();
    AUDIO_INFO_LOG("ConfigPolicyProvider end and InitVolumeMap %{public}s", (ret ? "SUCCESS" : "FAILED"));
    return ret;
}

bool PolicyHandler::GetProcessDeviceInfo(const AudioProcessConfig &config, bool lockFlag,
    AudioDeviceDescriptor &deviceInfo)
{
    // send the config to AudioPolicyServer and get the device info.
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, false, "GetProcessDeviceInfo failed with null provider");
    }
    int32_t ret = iPolicyProvider_->GetProcessDeviceInfo(config, lockFlag, deviceInfo);
    if (ret != SUCCESS) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
            false, "GetProcessDeviceInfo failed");
    }
    return true;
}

bool PolicyHandler::GetRemoteDeviceName(const std::string &deviceId, std::string &deviceName)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, false, "GetRemoteDeviceName failed with null provider");
    }
    int32_t ret = iPolicyProvider_->GetRemoteDeviceName(deviceId, deviceName);
    if (ret != SUCCESS) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ret, __FUNCTION__,
            false, "GetRemoteDeviceName failed");
    }
    return true;
}

bool PolicyHandler::InitVolumeMap()
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, false, "InitVolumeMap failed with null provider");
    }
    iPolicyProvider_->InitSharedVolume(policyVolumeMap_);
    if (policyVolumeMap_ == nullptr || policyVolumeMap_->GetBase() == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_CREATE_DEPENDENCY_NULL, ERROR, __FUNCTION__,
            false, "InitSharedVolume failed");
    }
    size_t mapSize = IPolicyProvider::GetVolumeVectorSize() * sizeof(Volume) + sizeof(bool) + sizeof(bool);
    if (policyVolumeMap_->GetSize() != mapSize) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_RESULT_INVALID, ERROR, __FUNCTION__,
            false, "InitSharedVolume size mismatch");
    }
    volumeVector_ = reinterpret_cast<Volume *>(policyVolumeMap_->GetBase());
    sharedAbsVolumeScene_ = reinterpret_cast<bool *>(policyVolumeMap_->GetBase()) +
        IPolicyProvider::GetVolumeVectorSize() * sizeof(Volume);
    sharedSleAbsVolumeScene_ = reinterpret_cast<bool *>(policyVolumeMap_->GetBase()) +
        IPolicyProvider::GetVolumeVectorSize() * sizeof(Volume) + sizeof(bool);
    AUDIO_INFO_LOG("InitSharedVolume success.");
    return true;
}

bool PolicyHandler::GetSharedVolume(AudioVolumeType streamType, DeviceType deviceType, Volume &vol)
{
    if (iPolicyProvider_ == nullptr || volumeVector_ == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, false, "GetSharedVolume failed not configed");
    }
    size_t index = 0;
    if (!IPolicyProvider::GetVolumeIndex(streamType, GetVolumeGroupForDevice(deviceType), index) ||
        index >= IPolicyProvider::GetVolumeVectorSize()) {
        return false;
    }
    float mdmMuteFactor = AudioMuteFactorManager::GetInstance().GetMdmMuteStatus();
    vol.isMute = volumeVector_[index].isMute;
    vol.volumeFloat = volumeVector_[index].volumeFloat * mdmMuteFactor;
    vol.volumeInt = volumeVector_[index].volumeInt;
    return true;
}

void PolicyHandler::SetActiveOutputDevice(DeviceType deviceType)
{
    AUDIO_INFO_LOG("device[%{public}d].", deviceType);
    deviceType_ = deviceType;
}

DeviceType PolicyHandler::GetActiveOutPutDevice()
{
    return deviceType_;
}

int32_t PolicyHandler::NotifyCapturerAdded(AudioCapturerInfo capturerInfo, AudioStreamInfo streamInfo,
    uint32_t sessionId)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->NotifyCapturerAdded(capturerInfo, streamInfo, sessionId);
}

int32_t PolicyHandler::NotifyWakeUpCapturerRemoved()
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_STOP_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->NotifyWakeUpCapturerRemoved();
}

bool PolicyHandler::IsAbsVolumeSupported()
{
    if (iPolicyProvider_ == nullptr || sharedAbsVolumeScene_ == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, false, "abs volume scene failed not configed");
    }

    return *sharedAbsVolumeScene_;
}

bool PolicyHandler::IsSleAbsVolumeSupported()
{
    if (iPolicyProvider_ == nullptr || sharedSleAbsVolumeScene_ == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, false, "sle abs volume scene failed not configed");
    }

    return *sharedSleAbsVolumeScene_;
}

int32_t PolicyHandler::NearlinkGetRenderPosition(uint32_t &delayValue)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->NearlinkGetRenderPosition(delayValue);
}

bool PolicyHandler::GetHighResolutionExist()
{
    return isHighResolutionExist_;
}

void PolicyHandler::SetHighResolutionExist(bool isHighResExist)
{
    isHighResolutionExist_ = isHighResExist;
}

int32_t PolicyHandler::GetAndSaveClientType(uint32_t uid, const std::string &bundleName)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->GetAndSaveClientType(uid, bundleName);
}

int32_t PolicyHandler::GetMaxRendererInstances()
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    int32_t ret = ERROR;
    iPolicyProvider_->GetMaxRendererInstances(ret);
    return ret;
}

bool PolicyHandler::IsSupportInnerCaptureOffload()
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFaultDefault<bool>(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERROR,
            __FUNCTION__, false, "iPolicyProvider_ is nullptr");
    }
    bool ret = false;
    iPolicyProvider_->IsSupportInnerCaptureOffload(ret);
    return ret;
}

int32_t PolicyHandler::NotifyCapturerRemoved(uint64_t sessionId)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_STOP_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->NotifyCapturerRemoved(sessionId);
}

#ifdef HAS_FEATURE_INNERCAPTURER
int32_t PolicyHandler::LoadModernInnerCapSink(int32_t innerCapId)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->LoadModernInnerCapSink(innerCapId);
}

int32_t PolicyHandler::UnloadModernInnerCapSink(int32_t innerCapId)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_STOP_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->UnloadModernInnerCapSink(innerCapId);
}

int32_t PolicyHandler::LoadModernOffloadCapSource()
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->LoadModernOffloadCapSource();
}

int32_t PolicyHandler::UnloadModernOffloadCapSource()
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_STOP_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->UnloadModernOffloadCapSource();
}
#endif

int32_t PolicyHandler::ClearAudioFocusBySessionID(const int32_t &sessionID)
{
    if (iPolicyProvider_ == nullptr) {
        return ReturnPolicyHandlerFault(AudioFaultCode::CTRL_STOP_SERVICE_UNAVAILABLE, ERROR, __FUNCTION__,
            "iPolicyProvider_ is nullptr");
    }
    return iPolicyProvider_->ClearAudioFocusBySessionID(sessionID);
}
} // namespace AudioStandard
} // namespace OHOS
