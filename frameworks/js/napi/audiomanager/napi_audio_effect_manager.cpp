/*
 * Copyright (c) 2024-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "NapiAudioEffectMgr"
#endif

#include <algorithm>

#include "napi_audio_effect_manager.h"
#include "napi_audio_error.h"
#include "napi_param_utils.h"
#include "napi_audio_enum.h"
#include "audio_errors.h"
#include "audio_manager_log.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
using namespace HiviewDFX;
static __thread napi_ref g_effectMgrConstructor = nullptr;

namespace {
constexpr uint32_t MAX_NOISE_REDUCTION_MODE_NUM = 8;

static bool IsValidNoiseReductionModeValue(int32_t mode)
{
    return mode == static_cast<int32_t>(NOISE_REDUCTION_MODE_FIDELITY) ||
        mode == static_cast<int32_t>(NOISE_REDUCTION_MODE_WIND_NOISE_CANCEL) ||
        mode == static_cast<int32_t>(NOISE_REDUCTION_MODE_BALANCED) ||
        mode == static_cast<int32_t>(NOISE_REDUCTION_MODE_PURE_VOCALS);
}

static napi_status ParseNoiseReductionDevice(
    napi_env env, napi_value deviceArg, std::shared_ptr<AudioDeviceDescriptor> &device)
{
    napi_valuetype valueType = napi_undefined;
    if (napi_typeof(env, deviceArg, &valueType) != napi_ok || valueType != napi_object) {
        return napi_invalid_arg;
    }
    bool argTransFlag = true;
    device = std::make_shared<AudioDeviceDescriptor>();
    CHECK_AND_RETURN_RET_LOG(device != nullptr, napi_invalid_arg, "No memory for device");
    napi_status status = NapiParamUtils::GetAudioDeviceDescriptor(env, device, argTransFlag, deviceArg);
    if (status != napi_ok || !argTransFlag) {
        return napi_invalid_arg;
    }
    return napi_ok;
}

static napi_status ParseNoiseReductionCapability(
    napi_env env, napi_value capabilityArg, NoiseReductionCapability &capability)
{
    napi_valuetype valueType = napi_undefined;
    if (napi_typeof(env, capabilityArg, &valueType) != napi_ok || valueType != napi_object) {
        return napi_invalid_arg;
    }
    napi_value deviceValue = nullptr;
    if (napi_get_named_property(env, capabilityArg, "device", &deviceValue) != napi_ok) {
        return napi_invalid_arg;
    }
    CHECK_AND_RETURN_RET(ParseNoiseReductionDevice(env, deviceValue, capability.device) == napi_ok, napi_invalid_arg);
    napi_value modesValue = nullptr;
    if (napi_get_named_property(env, capabilityArg, "supportedModes", &modesValue) != napi_ok) {
        return napi_invalid_arg;
    }
    bool isArray = false;
    if (napi_is_array(env, modesValue, &isArray) != napi_ok || !isArray) {
        return napi_invalid_arg;
    }
    uint32_t modeNum = 0;
    if (napi_get_array_length(env, modesValue, &modeNum) != napi_ok || modeNum == 0 ||
        modeNum > MAX_NOISE_REDUCTION_MODE_NUM) {
        return napi_invalid_arg;
    }
    capability.supportedModes.clear();
    capability.supportedModes.reserve(modeNum);
    for (uint32_t i = 0; i < modeNum; ++i) {
        napi_value modeArg = nullptr;
        if (napi_get_element(env, modesValue, i, &modeArg) != napi_ok) {
            return napi_invalid_arg;
        }
        int32_t modeValue = static_cast<int32_t>(NOISE_REDUCTION_MODE_BALANCED);
        if (NapiParamUtils::GetValueInt32(env, modeValue, modeArg) != napi_ok ||
            !IsValidNoiseReductionModeValue(modeValue)) {
            return napi_invalid_arg;
        }
        capability.supportedModes.emplace_back(static_cast<NoiseReductionMode>(modeValue));
    }
    return napi_ok;
}

static napi_status BuildNoiseReductionModeArray(
    napi_env env, const std::vector<NoiseReductionMode> &modes, napi_value &result)
{
    napi_status status = napi_create_array_with_length(env, modes.size(), &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create mode array failed");
    for (size_t i = 0; i < modes.size(); ++i) {
        napi_value modeValue = nullptr;
        status = NapiParamUtils::SetValueInt32(env, static_cast<int32_t>(modes[i]), modeValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create mode value failed");
        status = napi_set_element(env, result, i, modeValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set mode value failed");
    }
    return napi_ok;
}
} // namespace

NapiAudioEffectMgr::NapiAudioEffectMgr()
    : env_(nullptr), audioEffectMngr_(nullptr) {}

NapiAudioEffectMgr::~NapiAudioEffectMgr() = default;

void NapiAudioEffectMgr::Destructor(napi_env env, void *nativeObject, void *finalizeHint)
{
    if (nativeObject != nullptr) {
        auto obj = static_cast<NapiAudioEffectMgr *>(nativeObject);
        ObjectRefMap<NapiAudioEffectMgr>::DecreaseRef(obj);
    }
    AUDIO_INFO_LOG("Destructor is successful");
}

napi_value NapiAudioEffectMgr::Construct(napi_env env, napi_callback_info info)
{
    AUDIO_DEBUG_LOG("Construct");
    napi_status status;
    napi_value result = nullptr;
    NapiParamUtils::GetUndefinedValue(env);

    size_t argc = ARGS_TWO;
    napi_value argv[ARGS_TWO] = {0};
    napi_value thisVar = nullptr;
    void *data = nullptr;
    napi_get_cb_info(env, info, &argc, argv, &thisVar, &data);
    unique_ptr<NapiAudioEffectMgr> napiEffectMgr = make_unique<NapiAudioEffectMgr>();
    CHECK_AND_RETURN_RET_LOG(napiEffectMgr != nullptr, result, "No memory");

    napiEffectMgr->env_ = env;
    napiEffectMgr->audioEffectMngr_ = AudioEffectManager::GetInstance();
    napiEffectMgr->cachedClientId_ = getpid();
    ObjectRefMap<NapiAudioEffectMgr>::Insert(napiEffectMgr.get());

    status = napi_wrap(env, thisVar, static_cast<void*>(napiEffectMgr.get()),
        NapiAudioEffectMgr::Destructor, nullptr, nullptr);
    if (status != napi_ok) {
        ObjectRefMap<NapiAudioEffectMgr>::Erase(napiEffectMgr.get());
        return result;
    }
    napiEffectMgr.release();
    return thisVar;
}

napi_value NapiAudioEffectMgr::Init(napi_env env, napi_value exports)
{
    napi_status status;
    napi_value constructor;
    napi_value result = nullptr;
    const int32_t refCount = ARGS_ONE;
    napi_get_undefined(env, &result);

    napi_property_descriptor audio_effect_mgr_properties[] = {
        DECLARE_NAPI_FUNCTION("getSupportedAudioEffectProperty", GetSupportedAudioEffectProperty),
        DECLARE_NAPI_FUNCTION("getAudioEffectProperty", GetAudioEffectProperty),
        DECLARE_NAPI_FUNCTION("setAudioEffectProperty", SetAudioEffectProperty),
        DECLARE_NAPI_FUNCTION("setNoiseReductionMode", SetNoiseReductionMode),
        DECLARE_NAPI_FUNCTION("getNoiseReductionMode", GetNoiseReductionMode),
        DECLARE_NAPI_FUNCTION("getSupportedNoiseReductionModes", GetSupportedNoiseReductionModes),
        DECLARE_NAPI_FUNCTION("isExternalDeviceSupported", IsExternalDeviceSupported),
        DECLARE_NAPI_FUNCTION("updateDeviceNoiseReductionCapability", UpdateDeviceNoiseReductionCapability),
        DECLARE_NAPI_FUNCTION("onNoiseReductionSettingChange", OnNoiseReductionSettingChange),
        DECLARE_NAPI_FUNCTION("offNoiseReductionSettingChange", OffNoiseReductionSettingChange),
    };

    status = napi_define_class(env, AUDIO_EFFECT_MGR_NAPI_CLASS_NAME.c_str(), NAPI_AUTO_LENGTH, Construct, nullptr,
        sizeof(audio_effect_mgr_properties) / sizeof(audio_effect_mgr_properties[PARAM0]),
        audio_effect_mgr_properties, &constructor);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, result, "napi_define_class fail");

    status = napi_create_reference(env, constructor, refCount, &g_effectMgrConstructor);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, result, "napi_create_reference fail");
    status = napi_set_named_property(env, exports, AUDIO_EFFECT_MGR_NAPI_CLASS_NAME.c_str(), constructor);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, result, "napi_set_named_property fail");
    return exports;
}

napi_value NapiAudioEffectMgr::CreateEffectManagerWrapper(napi_env env)
{
    napi_status status;
    napi_value result = nullptr;
    napi_value constructor;

    status = napi_get_reference_value(env, g_effectMgrConstructor, &constructor);
    if (status != napi_ok) {
        AUDIO_ERR_LOG("Failed in CreateEffectManagerWrapper, %{public}d", status);
        goto fail;
    }
    status = napi_new_instance(env, constructor, PARAM0, nullptr, &result);
    if (status != napi_ok) {
        AUDIO_ERR_LOG("napi_new_instance failed, status:%{public}d", status);
        goto fail;
    }
    return result;

fail:
    napi_get_undefined(env, &result);
    return result;
}

NapiAudioEffectMgr* NapiAudioEffectMgr::GetParamWithSync(const napi_env &env, napi_callback_info info,
    size_t &argc, napi_value *args)
{
    napi_status status;
    NapiAudioEffectMgr *napiEffectMgr = nullptr;
    napi_value jsThis = nullptr;
    status = napi_get_cb_info(env, info, &argc, args, &jsThis, nullptr);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok && jsThis != nullptr, nullptr,
        "GetParamWithSync fail to napi_get_cb_info");

    status = napi_unwrap(env, jsThis, (void **)&napiEffectMgr);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, nullptr, "napi_unwrap failed");
    CHECK_AND_RETURN_RET_LOG(napiEffectMgr != nullptr && napiEffectMgr->audioEffectMngr_  !=
        nullptr, napiEffectMgr, "GetParamWithSync fail to napi_unwrap");
    return napiEffectMgr;
}

bool NapiAudioEffectMgr::IsSameCallback(napi_env env, napi_value callback, napi_ref refCallback)
{
    napi_value copyValue = nullptr;
    CHECK_AND_RETURN_RET_LOG(napi_get_reference_value(env, refCallback, &copyValue) == napi_ok, false,
        "napi_get_reference_value failed");
    bool isEquals = false;
    CHECK_AND_RETURN_RET_LOG(napi_strict_equals(env, callback, copyValue, &isEquals) == napi_ok, false,
        "napi_strict_equals failed");
    return isEquals;
}

std::string NapiAudioEffectMgr::BuildNoiseReductionDeviceKey(const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    if (device == nullptr) {
        return "";
    }
    return std::to_string(static_cast<int32_t>(device->deviceType_)) + "." + device->macAddress_ + "." +
        device->networkId_;
}

void NapiAudioEffectMgr::NotifyNoiseReductionSettingChange(NapiAudioEffectMgr *napiEffectMgr,
    const std::shared_ptr<AudioDeviceDescriptor> &device, NoiseReductionMode mode)
{
    CHECK_AND_RETURN_LOG(napiEffectMgr != nullptr && napiEffectMgr->env_ != nullptr, "napiEffectMgr is invalid");
    std::string deviceKey = BuildNoiseReductionDeviceKey(device);
    napi_value action = nullptr;
    if (napi_create_object(napiEffectMgr->env_, &action) != napi_ok) {
        return;
    }
    if (device != nullptr) {
        napi_value deviceValue = nullptr;
        if (NapiParamUtils::SetDeviceDescriptor(napiEffectMgr->env_, *device, deviceValue) == napi_ok) {
            napi_set_named_property(napiEffectMgr->env_, action, "device", deviceValue);
        }
    }
    napi_value modeValue = nullptr;
    NapiParamUtils::SetValueInt32(napiEffectMgr->env_, static_cast<int32_t>(mode), modeValue);
    napi_set_named_property(napiEffectMgr->env_, action, "noiseReductionMode", modeValue);
    napi_value appName = nullptr;
    NapiParamUtils::SetValueString(napiEffectMgr->env_, "", appName);
    napi_set_named_property(napiEffectMgr->env_, action, "appName", appName);

    std::vector<std::shared_ptr<AutoRef>> callbackList;
    {
        std::lock_guard<std::mutex> lock(napiEffectMgr->noiseReductionCallbackMutex_);
        for (const auto &item : napiEffectMgr->noiseReductionCallbackList_) {
            if (item.first == deviceKey && item.second != nullptr) {
                callbackList.emplace_back(item.second);
            }
        }
    }
    for (const auto &item : callbackList) {
        if (item == nullptr || item->cb_ == nullptr) {
            continue;
        }
        napi_value callback = nullptr;
        if (napi_get_reference_value(napiEffectMgr->env_, item->cb_, &callback) != napi_ok) {
            continue;
        }
        napi_value args[ARGS_ONE] = {action};
        napi_value result = nullptr;
        napi_value undefined = NapiParamUtils::GetUndefinedValue(napiEffectMgr->env_);
        napi_call_function(napiEffectMgr->env_, undefined, callback, ARGS_ONE, args, &result);
    }
}

napi_value NapiAudioEffectMgr::GetSupportedAudioEffectProperty(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = PARAM0;
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, nullptr);
    CHECK_AND_RETURN_RET_LOG(argc == PARAM0 && napiEffectMgr != nullptr && napiEffectMgr->audioEffectMngr_ != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_SYSTEM,
        "incorrect parameter types: The type of options must be empty"), "argcCount invalid");

    AudioEffectPropertyArrayV3 propertyArray = {};
    int32_t ret = napiEffectMgr->audioEffectMngr_->GetSupportedAudioEffectProperty(propertyArray);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_OK,  NapiAudioError::ThrowErrorAndReturn(env, ret,
        "interface operation failed"), "get support audio effect property failure!");

    napi_status status = NapiParamUtils::SetEffectProperty(env, propertyArray, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, NapiAudioError::ThrowErrorAndReturn(env,
        NAPI_ERR_SYSTEM, "Combining property data fail"), "fill support effect property failed");

    return result;
}

napi_value NapiAudioEffectMgr::GetAudioEffectProperty(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = PARAM0;
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, nullptr);
    CHECK_AND_RETURN_RET_LOG(argc == PARAM0 && napiEffectMgr != nullptr && napiEffectMgr->audioEffectMngr_ != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_SYSTEM,
        "incorrect parameter types: The type of options must be empty"), "argcCount invalid");

    AudioEffectPropertyArrayV3 propertyArray = {};
    int32_t ret = napiEffectMgr->audioEffectMngr_->GetAudioEffectProperty(propertyArray);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_OK,  NapiAudioError::ThrowErrorAndReturn(env, ret,
        "interface operation failed"), "get audio enhance property failure!");

    napi_status status = NapiParamUtils::SetEffectProperty(env, propertyArray, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, NapiAudioError::ThrowErrorAndReturn(env,
        NAPI_ERR_SYSTEM, "combining property data fail"), "fill effect property failed");

    return result;
}

napi_value NapiAudioEffectMgr::SetAudioEffectProperty(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = ARGS_ONE;
    napi_value args[ARGS_ONE] = {};
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, args);
    CHECK_AND_RETURN_RET_LOG(argc == ARGS_ONE && napiEffectMgr != nullptr &&
        napiEffectMgr->audioEffectMngr_ != nullptr, NapiAudioError::ThrowErrorAndReturn(env,
        NAPI_ERR_INPUT_INVALID,
        "parameter verification failed: mandatory parameters are left unspecified"), "argcCount invalid");

    napi_valuetype valueType = napi_undefined;
    napi_typeof(env, args[PARAM0], &valueType);
    CHECK_AND_RETURN_RET_LOG(valueType == napi_object, NapiAudioError::ThrowErrorAndReturn(env,
        NAPI_ERR_INPUT_INVALID,
        "incorrect parameter types: The type of options must be array"), "invaild valueType");

    AudioEffectPropertyArrayV3 propertyArray = {};
    napi_status status = NapiParamUtils::GetEffectPropertyArray(env, propertyArray, args[PARAM0]);
    CHECK_AND_RETURN_RET_LOG(propertyArray.property.size() > 0,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: mandatory parameters are left unspecified"), "status or arguments error");

    CHECK_AND_RETURN_RET_LOG(status == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: mandatory parameters are left unspecified"), "status or arguments error");

    int32_t ret = napiEffectMgr->audioEffectMngr_->SetAudioEffectProperty(propertyArray);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_OK,  NapiAudioError::ThrowErrorAndReturn(env, ret,
        "interface operation failed"), "set audio effect property failure!");

    return result;
}

napi_value NapiAudioEffectMgr::SetNoiseReductionMode(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = ARGS_THREE;
    napi_value args[ARGS_THREE] = {};
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, args);
    CHECK_AND_RETURN_RET_LOG(argc == ARGS_THREE && napiEffectMgr != nullptr &&
        napiEffectMgr->audioEffectMngr_ != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INPUT_INVALID,
        "parameter verification failed: mandatory parameters are left unspecified"), "argc invalid");

    int32_t clientUid = 0;
    CHECK_AND_RETURN_RET_LOG(NapiParamUtils::GetValueInt32(env, clientUid, args[PARAM0]) == napi_ok && clientUid >= 0,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of clientUid is invalid"), "Invalid clientUid");

    std::shared_ptr<AudioDeviceDescriptor> device = nullptr;
    CHECK_AND_RETURN_RET_LOG(ParseNoiseReductionDevice(env, args[PARAM1], device) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of device must be interface AudioDeviceDescriptor"),
        "Invalid device");

    int32_t modeValue = static_cast<int32_t>(NOISE_REDUCTION_MODE_BALANCED);
    CHECK_AND_RETURN_RET_LOG(NapiParamUtils::GetValueInt32(env, modeValue, args[PARAM2]) == napi_ok &&
        IsValidNoiseReductionModeValue(modeValue), NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of noiseReductionMode is invalid"), "Invalid mode");

    NoiseReductionMode mode = static_cast<NoiseReductionMode>(modeValue);
    int32_t ret = napiEffectMgr->audioEffectMngr_->SetNoiseReductionMode(clientUid, device, mode);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_OK, NapiAudioError::ThrowErrorAndReturn(env, ret,
        "interface operation failed"), "set noise reduction mode failed");
    NotifyNoiseReductionSettingChange(napiEffectMgr, device, mode);
    return result;
}

napi_value NapiAudioEffectMgr::GetNoiseReductionMode(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = ARGS_TWO;
    napi_value args[ARGS_TWO] = {};
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, args);
    CHECK_AND_RETURN_RET_LOG(argc == ARGS_TWO && napiEffectMgr != nullptr && napiEffectMgr->audioEffectMngr_ != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INPUT_INVALID,
        "parameter verification failed: mandatory parameters are left unspecified"), "argc invalid");

    int32_t clientUid = 0;
    CHECK_AND_RETURN_RET_LOG(NapiParamUtils::GetValueInt32(env, clientUid, args[PARAM0]) == napi_ok && clientUid >= 0,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of clientUid is invalid"), "Invalid clientUid");

    std::shared_ptr<AudioDeviceDescriptor> device = nullptr;
    CHECK_AND_RETURN_RET_LOG(ParseNoiseReductionDevice(env, args[PARAM1], device) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of device must be interface AudioDeviceDescriptor"),
        "Invalid device");

    NoiseReductionMode mode = NOISE_REDUCTION_MODE_BALANCED;
    int32_t ret = napiEffectMgr->audioEffectMngr_->GetNoiseReductionMode(clientUid, device, mode);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_OK, NapiAudioError::ThrowErrorAndReturn(env, ret,
        "interface operation failed"), "get noise reduction mode failed");
    NapiParamUtils::SetValueInt32(env, static_cast<int32_t>(mode), result);
    return result;
}

napi_value NapiAudioEffectMgr::GetSupportedNoiseReductionModes(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = ARGS_ONE;
    napi_value args[ARGS_ONE] = {};
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, args);
    CHECK_AND_RETURN_RET_LOG(argc == ARGS_ONE && napiEffectMgr != nullptr && napiEffectMgr->audioEffectMngr_ != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INPUT_INVALID,
        "parameter verification failed: mandatory parameters are left unspecified"), "argc invalid");

    std::shared_ptr<AudioDeviceDescriptor> device = nullptr;
    CHECK_AND_RETURN_RET_LOG(ParseNoiseReductionDevice(env, args[PARAM0], device) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of device must be interface AudioDeviceDescriptor"),
        "Invalid device");

    std::vector<NoiseReductionMode> modes;
    int32_t ret = napiEffectMgr->audioEffectMngr_->GetSupportedNoiseReductionModes(device, modes);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_OK, NapiAudioError::ThrowErrorAndReturn(env, ret,
        "interface operation failed"), "get supported noise reduction modes failed");
    CHECK_AND_RETURN_RET_LOG(BuildNoiseReductionModeArray(env, modes, result) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_SYSTEM, "Combining mode data fail"),
        "Build mode array failed");
    return result;
}

napi_value NapiAudioEffectMgr::IsExternalDeviceSupported(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = PARAM0;
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, nullptr);
    CHECK_AND_RETURN_RET_LOG(argc == PARAM0 && napiEffectMgr != nullptr && napiEffectMgr->audioEffectMngr_ != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INPUT_INVALID,
        "incorrect parameter types: The type of options must be empty"), "argc invalid");

    bool isSupported = napiEffectMgr->audioEffectMngr_->IsExternalDeviceSupported();
    NapiParamUtils::SetValueBoolean(env, isSupported, result);
    return result;
}

napi_value NapiAudioEffectMgr::UpdateDeviceNoiseReductionCapability(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    size_t argc = ARGS_ONE;
    napi_value args[ARGS_ONE] = {};
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, args);
    CHECK_AND_RETURN_RET_LOG(argc == ARGS_ONE && napiEffectMgr != nullptr && napiEffectMgr->audioEffectMngr_ != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INPUT_INVALID,
        "parameter verification failed: mandatory parameters are left unspecified"), "argc invalid");

    NoiseReductionCapability capability;
    CHECK_AND_RETURN_RET_LOG(ParseNoiseReductionCapability(env, args[PARAM0], capability) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of capability is invalid"), "Invalid capability");

    int32_t ret = napiEffectMgr->audioEffectMngr_->UpdateDeviceNoiseReductionCapability(capability);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_OK, NapiAudioError::ThrowErrorAndReturn(env, ret,
        "interface operation failed"), "update capability failed");
    return result;
}

napi_value NapiAudioEffectMgr::OnNoiseReductionSettingChange(napi_env env, napi_callback_info info)
{
    napi_value result = NapiParamUtils::GetUndefinedValue(env);
    size_t argc = ARGS_TWO;
    napi_value args[ARGS_TWO] = {};
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, args);
    CHECK_AND_RETURN_RET_LOG(argc == ARGS_TWO && napiEffectMgr != nullptr, NapiAudioError::ThrowErrorAndReturn(env,
        NAPI_ERR_INPUT_INVALID, "parameter verification failed: mandatory parameters are left unspecified"),
        "argc invalid");

    std::shared_ptr<AudioDeviceDescriptor> device = nullptr;
    CHECK_AND_RETURN_RET_LOG(ParseNoiseReductionDevice(env, args[PARAM0], device) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of device must be interface AudioDeviceDescriptor"),
        "Invalid device");
    napi_valuetype cbType = napi_undefined;
    CHECK_AND_RETURN_RET_LOG(napi_typeof(env, args[PARAM1], &cbType) == napi_ok && cbType == napi_function,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "incorrect parameter types: The type of callback must be function"), "Invalid callback");

    napi_ref callbackRef = nullptr;
    CHECK_AND_RETURN_RET_LOG(napi_create_reference(env, args[PARAM1], ARGS_ONE, &callbackRef) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_SYSTEM, "create callback reference failed"),
        "Create callback reference failed");
    std::string deviceKey = BuildNoiseReductionDeviceKey(device);
    std::lock_guard<std::mutex> lock(napiEffectMgr->noiseReductionCallbackMutex_);
    for (const auto &item : napiEffectMgr->noiseReductionCallbackList_) {
        if (item.first == deviceKey && item.second != nullptr &&
            IsSameCallback(env, args[PARAM1], item.second->cb_)) {
            napi_delete_reference(env, callbackRef);
            return result;
        }
    }
    napiEffectMgr->noiseReductionCallbackList_.emplace_back(deviceKey,
        std::make_shared<AutoRef>(env, callbackRef, "OnNoiseReductionSettingChange"));
    return result;
}

napi_value NapiAudioEffectMgr::OffNoiseReductionSettingChange(napi_env env, napi_callback_info info)
{
    napi_value result = NapiParamUtils::GetUndefinedValue(env);
    size_t argc = ARGS_TWO;
    napi_value args[ARGS_TWO] = {};
    auto *napiEffectMgr = GetParamWithSync(env, info, argc, args);
    CHECK_AND_RETURN_RET_LOG(argc >= ARGS_ONE && argc <= ARGS_TWO && napiEffectMgr != nullptr,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INPUT_INVALID,
        "parameter verification failed: mandatory parameters are left unspecified"), "argc invalid");

    std::shared_ptr<AudioDeviceDescriptor> device = nullptr;
    CHECK_AND_RETURN_RET_LOG(ParseNoiseReductionDevice(env, args[PARAM0], device) == napi_ok,
        NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
        "parameter verification failed: The param of device must be interface AudioDeviceDescriptor"),
        "Invalid device");
    if (argc == ARGS_TWO) {
        napi_valuetype cbType = napi_undefined;
        CHECK_AND_RETURN_RET_LOG(napi_typeof(env, args[PARAM1], &cbType) == napi_ok && cbType == napi_function,
            NapiAudioError::ThrowErrorAndReturn(env, NAPI_ERR_INVALID_PARAM,
            "incorrect parameter types: The type of callback must be function"), "Invalid callback");
    }

    std::string deviceKey = BuildNoiseReductionDeviceKey(device);
    std::lock_guard<std::mutex> lock(napiEffectMgr->noiseReductionCallbackMutex_);
    for (auto it = napiEffectMgr->noiseReductionCallbackList_.begin();
        it != napiEffectMgr->noiseReductionCallbackList_.end();) {
        bool removeRef = it->first == deviceKey && (argc == ARGS_ONE ||
            (it->second != nullptr && IsSameCallback(env, args[PARAM1], it->second->cb_)));
        if (!removeRef) {
            ++it;
            continue;
        }
        it = napiEffectMgr->noiseReductionCallbackList_.erase(it);
    }
    return result;
}

}  // namespace AudioStandard
}  // namespace OHOS
