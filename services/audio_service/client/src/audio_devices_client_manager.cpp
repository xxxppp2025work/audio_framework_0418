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

#include "audio_utils.h"
#include "audio_log.h"
#include "audio_errors.h"
#include "audio_devices_client_manager.h"

#include "audio_policy_manager.h"
#include "audio_type_convert.h"
#include "client_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
AudioDevicesClientManager &AudioDevicesClientManager::GetInstance()
{
    static AudioDevicesClientManager instance;
    return instance;
}

int32_t AudioDevicesClientManager::SelectOutputDevice(
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors) const
{
    CHECK_AND_RETURN_RET(audioDeviceDescriptors.size() == 1 && audioDeviceDescriptors[0] != nullptr,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid parameter"));
    CHECK_AND_RETURN_RET(audioDeviceDescriptors[0]->deviceRole_ == DeviceRole::OUTPUT_DEVICE,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_DEVICE_ROLE_INVALID, ERR_INVALID_OPERATION, __FUNCTION__,
            "not an output device"));
    sptr<AudioRendererFilter> audioRendererFilter = new(std::nothrow) AudioRendererFilter();
    CHECK_AND_RETURN_RET(audioRendererFilter != nullptr, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_FILTER_CREATE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
        "create renderer filter failed"));
    audioRendererFilter->uid = -1;
    int32_t ret = AudioPolicyManager::GetInstance().SelectOutputDevice(audioRendererFilter, audioDeviceDescriptors);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectOutputDevice failed"));
    return ret;
}

int32_t AudioDevicesClientManager::SelectInputDevice(
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors) const
{
    CHECK_AND_RETURN_RET(audioDeviceDescriptors.size() == 1 && audioDeviceDescriptors[0] != nullptr,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid parameter"));
    CHECK_AND_RETURN_RET(audioDeviceDescriptors[0]->deviceRole_ == DeviceRole::INPUT_DEVICE,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_DEVICE_ROLE_INVALID, ERR_INVALID_OPERATION, __FUNCTION__,
            "not an input device"));
    sptr<AudioCapturerFilter> audioCapturerFilter = new(std::nothrow) AudioCapturerFilter();
    CHECK_AND_RETURN_RET(audioCapturerFilter != nullptr, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_FILTER_CREATE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
        "create capturer filter failed"));
    audioCapturerFilter->uid = -1;
    int32_t ret = AudioPolicyManager::GetInstance().SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectInputDevice failed"));
    return ret;
}

std::string AudioDevicesClientManager::GetSelectedDeviceInfo(int32_t uid, int32_t pid, AudioStreamType streamType) const
{
    return AudioPolicyManager::GetInstance().GetSelectedDeviceInfo(uid, pid, streamType);
}

int32_t AudioDevicesClientManager::SelectOutputDevice(sptr<AudioRendererFilter> audioRendererFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors,
    const int32_t audioDeviceSelectMode) const
{
    // basic check
    CHECK_AND_RETURN_RET(audioRendererFilter != nullptr && !audioDeviceDescriptors.empty(),
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid parameter"));

    size_t validDeviceSize = 1;
    CHECK_AND_RETURN_RET(audioDeviceDescriptors.size() <= validDeviceSize && audioDeviceDescriptors[0] != nullptr,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_OPERATION, __FUNCTION__,
            "device error"));
    audioRendererFilter->streamType = AudioTypeConvert::GetStreamType(audioRendererFilter->rendererInfo.contentType,
        audioRendererFilter->rendererInfo.streamUsage);
    // operation check
    CHECK_AND_RETURN_RET(audioDeviceDescriptors[0]->deviceRole_ == DeviceRole::OUTPUT_DEVICE,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_DEVICE_ROLE_INVALID, ERR_INVALID_OPERATION, __FUNCTION__,
            "not an output device"));

    CHECK_AND_RETURN_RET(audioRendererFilter->uid >= 0 || audioRendererFilter->uid == -1,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid uid"));

    CHECK_AND_RETURN_RET(audioDeviceSelectMode == 0 || audioDeviceSelectMode == 1,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid audioDeviceSelectMode"));

    AUDIO_DEBUG_LOG("[%{public}d] SelectOutputDevice: uid<%{public}d> streamType<%{public}d> device<name:%{public}s> " \
        " audioDeviceSelectMode<%{public}d>", getpid(), audioRendererFilter->uid,
        static_cast<int32_t>(audioRendererFilter->streamType), (audioDeviceDescriptors[0]->networkId_.c_str()),
        audioDeviceSelectMode);

    int32_t ret = AudioPolicyManager::GetInstance().SelectOutputDevice(audioRendererFilter, audioDeviceDescriptors,
        audioDeviceSelectMode);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectOutputDevice failed"));
    return ret;
}

int32_t AudioDevicesClientManager::SelectInputDevice(sptr<AudioCapturerFilter> audioCapturerFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors) const
{
    // basic check
    CHECK_AND_RETURN_RET(audioCapturerFilter != nullptr && !audioDeviceDescriptors.empty(),
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid parameter"));

    size_t validDeviceSize = 1;
    CHECK_AND_RETURN_RET(audioDeviceDescriptors.size() <= validDeviceSize && audioDeviceDescriptors[0] != nullptr,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_OPERATION, __FUNCTION__,
            "device error"));
    // operation chack
    CHECK_AND_RETURN_RET(audioDeviceDescriptors[0]->deviceRole_ == DeviceRole::INPUT_DEVICE,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_DEVICE_ROLE_INVALID, ERR_INVALID_OPERATION, __FUNCTION__,
            "not an input device"));
    CHECK_AND_RETURN_RET(audioCapturerFilter->uid >= 0 || audioCapturerFilter->uid == -1,
        ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid uid"));
    AUDIO_DEBUG_LOG("[%{public}d] SelectInputDevice: uid<%{public}d> device<type:%{public}d>",
        getpid(), audioCapturerFilter->uid, static_cast<int32_t>(audioDeviceDescriptors[0]->deviceType_));

    int32_t ret = AudioPolicyManager::GetInstance().SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SelectInputDevice failed"));
    return ret;
}

// LCOV_EXCL_START
int32_t AudioDevicesClientManager::ExcludeOutputDevices(AudioDeviceUsage audioDevUsage,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors) const
{
    CHECK_AND_RETURN_RET(audioDevUsage == MEDIA_OUTPUT_DEVICES || audioDevUsage == CALL_OUTPUT_DEVICES ||
        audioDevUsage == ALL_MEDIA_DEVICES || audioDevUsage == ALL_CALL_DEVICES, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
        "only support output device"));
    CHECK_AND_RETURN_RET(!audioDeviceDescriptors.empty(), ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__, "empty device list"));
    for (const auto &devDesc : audioDeviceDescriptors) {
        CHECK_AND_RETURN_RET(devDesc != nullptr, ReturnClientFault(
            AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "null device descriptor in list"));
        CHECK_AND_RETURN_RET_LOG(!(devDesc->deviceType_ == DEVICE_TYPE_SPEAKER &&
            devDesc->networkId_ == LOCAL_NETWORK_ID),
            ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
                "speaker can not be excluded"), "invalid parameter: speaker can not be excluded.");
        CHECK_AND_RETURN_RET(devDesc->deviceType_ != DEVICE_TYPE_EARPIECE, ReturnClientFault(
            AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "earpiece can not be excluded"));
    }
    int32_t ret = AudioPolicyManager::GetInstance().ExcludeOutputDevices(audioDevUsage, audioDeviceDescriptors);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "ExcludeOutputDevices failed"));
    return ret;
}

int32_t AudioDevicesClientManager::UnexcludeOutputDevices(AudioDeviceUsage audioDevUsage,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors) const
{
    CHECK_AND_RETURN_RET(audioDevUsage == MEDIA_OUTPUT_DEVICES || audioDevUsage == CALL_OUTPUT_DEVICES ||
        audioDevUsage == ALL_MEDIA_DEVICES || audioDevUsage == ALL_CALL_DEVICES, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
        "only support output device"));
    CHECK_AND_RETURN_RET(!audioDeviceDescriptors.empty(), ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__, "empty device list"));
    for (const auto &devDesc : audioDeviceDescriptors) {
        CHECK_AND_RETURN_RET(devDesc != nullptr, ReturnClientFault(
            AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "null device descriptor in list"));
        CHECK_AND_RETURN_RET_LOG(!(devDesc->deviceType_ == DEVICE_TYPE_SPEAKER &&
            devDesc->networkId_ == LOCAL_NETWORK_ID),
            ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
                "speaker can not be excluded"), "invalid parameter: speaker can not be excluded.");
        CHECK_AND_RETURN_RET(devDesc->deviceType_ != DEVICE_TYPE_EARPIECE, ReturnClientFault(
            AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "earpiece can not be excluded"));
    }
    int32_t ret = AudioPolicyManager::GetInstance().UnexcludeOutputDevices(audioDevUsage, audioDeviceDescriptors);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "UnexcludeOutputDevices failed"));
    return ret;
}

int32_t AudioDevicesClientManager::UnexcludeOutputDevices(AudioDeviceUsage audioDevUsage) const
{
    CHECK_AND_RETURN_RET(audioDevUsage == MEDIA_OUTPUT_DEVICES || audioDevUsage == CALL_OUTPUT_DEVICES ||
        audioDevUsage == ALL_MEDIA_DEVICES || audioDevUsage == ALL_CALL_DEVICES, ReturnClientFault(
        AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
        "only support output device"));
    auto unexcludeOutputDevices = GetExcludedDevices(audioDevUsage);
    if (unexcludeOutputDevices.empty()) {
        return SUCCESS;
    }
    for (const auto &devDesc : unexcludeOutputDevices) {
        CHECK_AND_RETURN_RET(devDesc != nullptr, ReturnClientFault(
            AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "null device descriptor in list"));
        CHECK_AND_RETURN_RET_LOG(!(devDesc->deviceType_ == DEVICE_TYPE_SPEAKER &&
            devDesc->networkId_ == LOCAL_NETWORK_ID),
            ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
                "speaker can not be excluded"), "invalid parameter: speaker can not be excluded.");
        CHECK_AND_RETURN_RET(devDesc->deviceType_ != DEVICE_TYPE_EARPIECE, ReturnClientFault(
            AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "earpiece can not be excluded"));
    }
    int32_t ret = AudioPolicyManager::GetInstance().UnexcludeOutputDevices(audioDevUsage, unexcludeOutputDevices);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "UnexcludeOutputDevices failed"));
    return ret;
}
// LCOV_EXCL_STOP

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioDevicesClientManager::GetExcludedDevices(
    AudioDeviceUsage audioDevUsage) const
{
    return AudioPolicyManager::GetInstance().GetExcludedDevices(audioDevUsage);
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioDevicesClientManager::GetDevices(DeviceFlag deviceFlag)
{
    return AudioPolicyManager::GetInstance().GetDevices(deviceFlag);
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioDevicesClientManager::GetDevicesInner(DeviceFlag deviceFlag)
{
    return AudioPolicyManager::GetInstance().GetDevicesInner(deviceFlag);
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioDevicesClientManager::GetActiveOutputDeviceDescriptors()
{
    AudioRendererInfo rendererInfo;
    return AudioPolicyManager::GetInstance().GetPreferredOutputDeviceDescriptors(rendererInfo);
}

int32_t AudioDevicesClientManager::GetPreferredInputDeviceDescriptors()
{
    AudioCapturerInfo capturerInfo;
    auto dec = AudioPolicyManager::GetInstance().GetPreferredInputDeviceDescriptors(capturerInfo);
    CHECK_AND_RETURN_RET(dec.size() > 0, ReturnClientFault(AudioFaultCode::CTRL_QUERY_UNSUPPORTED,
        ERROR_INVALID_PARAM, __FUNCTION__, "no preferred input device descriptors"));
    return SUCCESS;
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioDevicesClientManager::GetOutputDevice(
    sptr<AudioRendererFilter> audioRendererFilter)
{
    return AudioPolicyManager::GetInstance().GetOutputDevice(audioRendererFilter);
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioDevicesClientManager::GetInputDevice(
    sptr<AudioCapturerFilter> audioCapturerFilter)
{
    return AudioPolicyManager::GetInstance().GetInputDevice(audioCapturerFilter);
}

int32_t AudioDevicesClientManager::SetDeviceActive(DeviceType deviceType, bool flag, const int32_t clientUid) const
{
    int32_t uid = clientUid == -1 ? getuid() : clientUid;
    if (!IsActiveDeviceType(deviceType)) {
        AUDIO_ERR_LOG("device=%{public}d not supported", deviceType);
        return ReturnClientFault(AudioFaultCode::CTRL_CONFIG_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
            "device type not supported");
    }

    /* Call Audio Policy SetDeviceActive */
    int32_t ret = AudioPolicyManager::GetInstance().SetDeviceActive(static_cast<InternalDeviceType>(deviceType),
        flag, uid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL,
        ret, __FUNCTION__, "SetDeviceActive failed"));
    return ret;
}

bool AudioDevicesClientManager::IsDeviceActive(DeviceType deviceType) const
{
    if (!IsActiveDeviceType(deviceType)) {
        AUDIO_ERR_LOG("device=%{public}d not supported", deviceType);
        return ReturnClientFaultBool(AudioFaultCode::CTRL_QUERY_UNSUPPORTED, ERR_NOT_SUPPORTED, __FUNCTION__,
            "device type not supported");
    }

    /* Call Audio Policy IsDeviceActive */
    return (AudioPolicyManager::GetInstance().IsDeviceActive(static_cast<InternalDeviceType>(deviceType)));
}

DeviceType AudioDevicesClientManager::GetActiveOutputDevice()
{
    return AudioPolicyManager::GetInstance().GetActiveOutputDevice();
}

DeviceType AudioDevicesClientManager::GetActiveInputDevice()
{
    return AudioPolicyManager::GetInstance().GetActiveInputDevice();
}

int32_t AudioDevicesClientManager::SetDeviceChangeCallback(const DeviceFlag flag,
    const std::shared_ptr<AudioManagerDeviceChangeCallback>& callback)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    CHECK_AND_RETURN_RET(callback != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_PARAM_NULL,
        ERR_INVALID_PARAM, __FUNCTION__, "callback is nullptr"));

    int32_t clientId = getpid();
    int32_t ret = AudioPolicyManager::GetInstance().SetDeviceChangeCallback(clientId, flag, callback);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL,
        ret, __FUNCTION__, "SetDeviceChangeCallback failed"));
    return ret;
}

int32_t AudioDevicesClientManager::UnsetDeviceChangeCallback(DeviceFlag flag,
    std::shared_ptr<AudioManagerDeviceChangeCallback> cb)
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    int32_t clientId = getpid();
    int32_t ret = AudioPolicyManager::GetInstance().UnsetDeviceChangeCallback(clientId, flag, cb);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL,
        ret, __FUNCTION__, "UnsetDeviceChangeCallback failed"));
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS
