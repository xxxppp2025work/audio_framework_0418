/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
#ifndef NAPI_AUDIO_MANAGER_H
#define NAPI_AUDIO_MANAGER_H

#include <iostream>
#include <map>
#include <vector>
#include "napi/native_api.h"
#include "napi/native_node_api.h"
#include "napi_async_work.h"
#include "audio_policy_interface.h"
#include "audio_system_manager.h"

namespace OHOS {
namespace AudioStandard {
inline const std::string NAPI_AUDIO_MNGR_CLASS_NAME = "AudioManager";
inline const std::string VOLUME_CHANGE_CALLBACK_NAME = "volumeChange";

class NapiAudioManager {
public:
    NapiAudioManager();
    ~NapiAudioManager();

    static napi_value Init(napi_env env, napi_value exports);
    static napi_status InitNapiAudioManager(napi_env env, napi_value &constructor);

private:
struct AudioManagerAsyncContext : public ContextBase {
    int32_t volType;
    int32_t volLevel;
    int32_t deviceType;
    int32_t ringMode;
    int32_t scene;
    int32_t deviceFlag;
    int32_t intValue;
    int32_t focusType;
    int32_t groupId;
    bool isMute;
    bool isActive;
    bool isTrue;
    std::string key;
    std::string valueStr;
    std::string networkId;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescriptors;
    std::vector<sptr<VolumeGroupInfo>> volumeGroupInfos;
    std::vector<std::pair<std::string, std::string>> subKvpairs;
    std::vector<std::string> subKeys;
};
    static NapiAudioManager* GetParamWithSync(const napi_env &env, napi_callback_info info,
    size_t &argc, napi_value *args);
    static bool CheckContextStatus(std::shared_ptr<AudioManagerAsyncContext> context);
    static bool CheckAudioManagerStatus(NapiAudioManager *napi,
        std::shared_ptr<AudioManagerAsyncContext> context);
    static void ReportWakeupEvent(std::shared_ptr<AudioManagerAsyncContext> context);
    static void Destructor(napi_env env, void *nativeObject, void *finalizeHint);
    static napi_value Construct(napi_env env, napi_callback_info info);
    static napi_value CreateAudioManagerWrapper(napi_env env);
    static napi_value GetAudioManager(napi_env env, napi_callback_info info);
    static napi_value SetVolume(napi_env env, napi_callback_info info);
    static napi_value GetVolume(napi_env env, napi_callback_info info);
    static napi_value GetMaxVolume(napi_env env, napi_callback_info info);
    static napi_value GetMinVolume(napi_env env, napi_callback_info info);
    static napi_value GetDevices(napi_env env, napi_callback_info info);
    static napi_value SetStreamMute(napi_env env, napi_callback_info info);
    static napi_value IsStreamMute(napi_env env, napi_callback_info info);
    static napi_value IsStreamActive(napi_env env, napi_callback_info info);
    static napi_value SetRingerMode(napi_env env, napi_callback_info info);
    static napi_value GetRingerMode(napi_env env, napi_callback_info info);
    static napi_value SetAudioScene(napi_env env, napi_callback_info info);
    static napi_value GetAudioScene(napi_env env, napi_callback_info info);
    static napi_value GetAudioSceneSync(napi_env env, napi_callback_info info);
    static napi_value SetDeviceActive(napi_env env, napi_callback_info info);
    static napi_value IsDeviceActive(napi_env env, napi_callback_info info);
    static napi_value SetAudioParameter(napi_env env, napi_callback_info info);
    static napi_value GetAudioParameter(napi_env env, napi_callback_info info);
    static napi_value SetExtraParameters(napi_env env, napi_callback_info info);
    static napi_value GetExtraParameters(napi_env env, napi_callback_info info);
    static napi_value SetMicrophoneMute(napi_env env, napi_callback_info info);
    static napi_value IsMicrophoneMute(napi_env env, napi_callback_info info);
    static napi_value RequestIndependentInterrupt(napi_env env, napi_callback_info info);
    static napi_value AbandonIndependentInterrupt(napi_env env, napi_callback_info info);
    static napi_value GetEffectManager(napi_env env, napi_callback_info info);
    static napi_value GetStreamManager(napi_env env, napi_callback_info info);
#if !defined(ANDROID_PLATFORM) && !defined(IOS_PLATFORM)
    static napi_value GetSessionManager(napi_env env, napi_callback_info info);
#endif
    static napi_value GetRoutingManager(napi_env env, napi_callback_info info);
    static napi_value GetVolumeManager(napi_env env, napi_callback_info info);
    static napi_value GetInterruptManager(napi_env env, napi_callback_info info);
    static napi_value GetSpatializationManager(napi_env env, napi_callback_info info);
    static napi_value GetCollaborativeManager(napi_env env, napi_callback_info info);
    static napi_value DisableSafeMediaVolume(napi_env env, napi_callback_info info);
    static napi_value On(napi_env env, napi_callback_info info);
    static napi_value Off(napi_env env, napi_callback_info info);
    static void UnregisterDeviceChangeCallback(napi_env env, napi_value callback, NapiAudioManager *audioMgrNapi);
    template<typename T> static void UnregisterInterruptCallback(napi_env env, const T &argv,
        const size_t argCount, NapiAudioManager *napiAudioManager);
    static void UnregisterAudioSceneChangeCallback(napi_env env, napi_value callback, NapiAudioManager *audioMgrNapi);
    static napi_value RegisterCallback(napi_env env, napi_value jsThis,
        napi_value *argv, size_t argc, const std::string &cbName);
    template<typename T> static void RegisterInterruptCallback(napi_env env, const T &argv,
    NapiAudioManager *napiAudioManager);
    template<typename T> static void RegisterRingerModeCallback(napi_env env, const T &argv,
    NapiAudioManager *napiAudioManager);
    template<typename T> static void RegisterVolumeChangeCallback(napi_env env, const T &argv,
    NapiAudioManager *napiAudioManager);
    template<typename T> static void RegisterDeviceChangeCallback(napi_env env, const T &argv,
    NapiAudioManager *napiAudioManager);
    template<typename T> static void RegisterAudioSceneChangeCallback(napi_env env, const T &argv,
        size_t argc, NapiAudioManager *napiAudioManager);

    AudioSystemManager *audioMngr_;
    int32_t cachedClientId_ = -1;
    std::shared_ptr<AudioManagerDeviceChangeCallback> deviceChangeCallbackNapi_ = nullptr;
    std::shared_ptr<AudioManagerCallback> interruptCallbackNapi_ = nullptr;
    std::shared_ptr<AudioRingerModeCallback> ringerModecallbackNapi_ = nullptr;
    std::shared_ptr<VolumeKeyEventCallback> volumeKeyEventCallbackNapi_ = nullptr;
    std::shared_ptr<AudioManagerAudioSceneChangedCallback> audioSceneChangedCallbackNapi_ = nullptr;
    napi_env env_;
};
}  // namespace AudioStandard
}  // namespace OHOS
#endif /* NAPI_AUDIO_MANAGER_H */

04-10 11:21:28.867  9729  9729 I C05400/com.huawei.hmos.aibase/TravelMobilityCommonNapi: JsSmartMobilityStatus# JsSmartMobilityStatus enter.
04-10 11:21:28.867  9729  9729 W A00010/com.huawei.hmos.aibase/WakeupResultHandlerImpl: mainProcess wakeupVassistant start parameter detail voice_wakeup, wakeup_long_take_anim, wakeup_kws3_the_first_stage isOneshot: false
04-10 11:21:28.867  9729  9729 E C02B84/com.huawei.hmos.aibase/NapiAudioManager: [SetExtraParameters][maobin] main key: dfx
04-10 11:21:28.867  9729  9729 I C01320/com.huawei.hmos.aibase/JSENV: startServiceExtensionAbility
04-10 11:21:28.867  9729  9729 I C01342/com.huawei.hmos.aibase/ServiceExt: [JSEC1218]called
04-10 11:21:28.867  9729 13257 E C02B8B/com.huawei.hmos.aibase/AudioSystemManager: [SetExtraParameters][maobin] main key: dfx
04-10 11:21:28.867  9729  9729 W A00010/com.huawei.hmos.aibase/CoordinatorInstance: mainProcess enter startCoordination
04-10 11:21:28.867  9729  9729 W A00010/com.huawei.hmos.aibase/WakeupInfoParser: Energy: 54.24
04-10 11:21:28.867  9729  9729 W A00010/com.huawei.hmos.aibase/WakeupInfoParser: VprConfidence: 5
04-10 11:21:28.867  9729  9729 W A00010/com.huawei.hmos.aibase/CoordinatorUtils: buildCoordinatorSceneInfo
04-10 11:21:28.867  9729  9729 W A00010/com.huawei.hmos.aibase/CoordinatorUtils: buildSceneInfo:deviceName: phone,deviceType: 50,
04-10 11:21:28.867  9729  9729 W A00010/com.huawei.hmos.aibase/CoordinatorUtils:        voiceAbsoluteEnergy: 54.24,VoiceConfidence: 5,inRadio: 1
04-10 11:21:28.867  9729 11511 I C01342/com.huawei.hmos.aibase/ServiceExt: [AMC375]name:WakeupServiceExtAbility com.huawei.hmos.vassistant, userId=-1.
04-10 11:21:28.867  9729  9729 I A00001/com.huawei.hmos.aibase/WakeUp_SceneInfo: lowerPriority :: 1775791288867
04-10 11:21:28.867  9729  9729 I A00001/com.huawei.hmos.aibase/WakeUp_SceneInfo: minWakeupDelay :: 0
04-10 11:21:28.867  9729  9729 I A00001/com.huawei.hmos.aibase/WakeUp_SceneInfo: maxWakeupDelay :: 0
04-10 11:21:28.867  9729  9729 W A00001/com.huawei.hmos.aibase/WakeUp_WakeupCoordinator: 2026-04-01 1.0.0.800=================start::wake up=================
04-10 11:21:28.867  9729  9729 I A00001/com.huawei.hmos.aibase/WakeUp_WakeupCoordinator: canWakeUp::voiceAbsoluteEnergy = 54.24; spatial spectrum = 0
04-10 11:21:28.868   796  7869 E C02B87/audio_server/AudioServer: [VerifyClientPermission]Permission denied [tid:537693957], [ohos.permission.MODIFY_AUDIO_SETTINGS] for uid:20020100 tokenId:0
04-10 11:21:28.868   796  7869 E C02B87/audio_server/AudioServer: [SetExtraParameters]set extra parameters failed: no permission.
sk-f96ba611fb404935983908cabe02f996