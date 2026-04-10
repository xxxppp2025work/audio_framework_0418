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




From 19186e08d36f6bf809f094d7c12cfbecad77ae4c Mon Sep 17 00:00:00 2001
From: maobin 30053149 <maobin15@huawei.com>
Date: Fri, 10 Apr 2026 09:13:32 +0800
Subject: [PATCH] TicketNo:DTS0000000000000 Description:add audio_track
 Team:SP_XA_DRV Feature or Bugfix:Feature Binary Source:No
 PrivateCode(Yes/No):No

Change-Id: Iaac3e67b98aca233ac40a53bdb97490e335cba4b
---
 .../include/audio_capturer_private.h          |  1 +
 .../audiocapturer/src/audio_capturer.cpp      | 54 +++++++++++-
 .../include/audio_capturer_types.h            | 88 +++++++++++++++++++
 .../audio_system_client_engine_manager.h      |  9 ++
 .../include/audio_system_manager.h            | 11 +++
 .../audio_system_client_engine_manager.cpp    |  8 ++
 .../idl/IStandardAudioService.idl             |  2 +
 .../libaudio_process_service.versionscript    |  1 +
 .../server/include/audio_server.h             | 31 +++++++
 .../audio_service/server/src/audio_server.cpp | 50 ++++++++++-
 10 files changed, 250 insertions(+), 5 deletions(-)
 create mode 100644 interfaces/inner_api/native/audiocommon/include/audio_capturer_types.h

diff --git a/frameworks/native/audiocapturer/include/audio_capturer_private.h b/frameworks/native/audiocapturer/include/audio_capturer_private.h
index e5252ae6cf8..117a1d1fc0a 100644
--- a/frameworks/native/audiocapturer/include/audio_capturer_private.h
+++ b/frameworks/native/audiocapturer/include/audio_capturer_private.h
@@ -207,6 +207,7 @@ private:
     bool IsRestoreOrStopNeeded();
     bool RestartAudioStream(std::shared_ptr<IAudioStream> newAudioStream,
         CapturerState previousState);
+    void CheckStartResultAndReport(bool result);
 
     std::shared_ptr<InputDeviceChangeWithInfoCallbackImpl> inputDeviceChangeCallback_ = nullptr;
     bool isSwitching_ = false;
diff --git a/frameworks/native/audiocapturer/src/audio_capturer.cpp b/frameworks/native/audiocapturer/src/audio_capturer.cpp
index d9971d0171d..18a2dd6c871 100644
--- a/frameworks/native/audiocapturer/src/audio_capturer.cpp
+++ b/frameworks/native/audiocapturer/src/audio_capturer.cpp
@@ -31,6 +31,8 @@
 #include "audio_stream_descriptor.h"
 #include "audio_info.h"
 #include "app_bundle_manager.h"
+#include "audio_system_client_engine_manager.h"
+#include "audio_capturer_types.h"
 
 #undef LOG_DOMAIN
 #define LOG_DOMAIN 0xD002B82
@@ -441,11 +443,43 @@ static inline void FillCreateCapturerParams(AudioCapturerParams &params, const A
     FillMicInParams(params, capturerOptions.micInStreamInfo);
 }
 
+static void ReportWakeupEvent(SourceType sourceType,
+    int32_t stage, int32_t wakeupResult, int32_t wakeupErrCode)
+{
+    CHECK_AND_RETURN((sourceType == SOURCE_TYPE_WAKEUP || sourceType == SOURCE_TYPE_VOICE_RECOGNITION ||
+        sourceType == SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT));
+    AUDIO_INFO_LOG("sourceType: %{public}d, stage: %{public}d, result: %{public}d",
+        sourceType, stage, wakeupResult);
+    AudioWakeupTrackInfo audioWakeupTrackInfo;
+    audioWakeupTrackInfo.stage = static_cast<AudioWakeupStageCode>(stage);
+    audioWakeupTrackInfo.result = static_cast<AudioWakeupResult>(wakeupResult);
+    audioWakeupTrackInfo.errCode = static_cast<AudioWakeupErrorCode>(wakeupErrCode);
+    AudioSystemClientEngineManager::GetInstance().ReportWakeupEvent(audioWakeupTrackInfo);
+}
+
+static void InitializeCapturer(std::shared_ptr<AudioCapturerPrivate>& capturer,
+    const AudioCapturerOptions& capturerOptions)
+{
+    if (capturer != nullptr && AudioChannel::CHANNEL_3 == capturerOptions.streamInfo.channels) {
+        capturer->isChannelChange_ = true;
+    }
+
+    AudioWakeupErrorCode errCode = (capturer == nullptr)
+                    ? WAKEUP_TRACK_FWK_CREATE_ERROR
+                    : WAKEUP_TRACK_FWK_NO_ERROR;
+    AudioWakeupResult result = (capturer == nullptr)
+                        ? WAKEUP_RESULT_FAIL
+                        : WAKEUP_RESULT_DEFAULT;
+    ReportWakeupEvent(capturerOptions.capturerInfo.sourceType,
+        STAGE_FWK_CREATE_EXIT, result, errCode);
+}
+
 std::shared_ptr<AudioCapturer> AudioCapturer::CreateCapturer(const AudioCapturerOptions &capturerOptions,
     const AppInfo &appInfo)
 {
     Trace trace("KeyAction AudioCapturer::Create");
     auto sourceType = capturerOptions.capturerInfo.sourceType;
+    ReportWakeupEvent(sourceType, STAGE_FWK_CREATE_ENTER, WAKEUP_RESULT_DEFAULT, WAKEUP_TRACK_FWK_NO_ERROR);
     if (sourceType == SOURCE_TYPE_VIRTUAL_CAPTURE) {
         AUDIO_ERR_LOG("Invalid sourceType %{public}d!", sourceType);
         return nullptr;
@@ -492,9 +526,7 @@ std::shared_ptr<AudioCapturer> AudioCapturer::CreateCapturer(const AudioCapturer
         AudioCapturer::SendCapturerCreateError(sourceType, ERR_OPERATION_FAILED);
         capturer = nullptr;
     }
-    if (capturer != nullptr && AudioChannel::CHANNEL_3 == capturerOptions.streamInfo.channels) {
-        capturer->isChannelChange_ = true;
-    }
+    InitializeCapturer(capturer, capturerOptions);
     return capturer;
 }
 
@@ -1154,6 +1186,18 @@ int32_t AudioCapturerPrivate::AsyncCheckAudioCapturer(std::string callingFunc)
     return SUCCESS;
 }
 
+void AudioCapturerPrivate::CheckStartResultAndReport(bool result)
+{
+    AudioWakeupErrorCode errCode = (result == true)
+                                ? WAKEUP_TRACK_FWK_NO_ERROR
+                                : WAKEUP_TRACK_FWK_START_ERROR;
+    AudioWakeupResult wakeupResult = (result == true)
+                                ? WAKEUP_RESULT_DEFAULT
+                                : WAKEUP_RESULT_FAIL;
+    ReportWakeupEvent(audioInterrupt_.audioFocusType.sourceType,
+        STAGE_FWK_START_EXIT, wakeupResult, errCode);
+}
+
 int32_t AudioCapturerPrivate::StartImpl()
 {
     AsyncCheckAudioCapturer("Start");
@@ -1164,6 +1208,8 @@ int32_t AudioCapturerPrivate::StartImpl()
     }
     HILOG_COMM_INFO("StreamClientState for Capturer::Start. id %{public}u, sourceType: %{public}d",
         sessionID_, audioInterrupt_.audioFocusType.sourceType);
+    ReportWakeupEvent(audioInterrupt_.audioFocusType.sourceType, STAGE_FWK_START_ENTER,
+        WAKEUP_RESULT_DEFAULT, WAKEUP_TRACK_FWK_NO_ERROR);
 
     CapturerState state = GetStatusInner();
     CHECK_AND_RETURN_RET_LOG((state == CAPTURER_PREPARED) || (state == CAPTURER_STOPPED) || (state == CAPTURER_PAUSED),
@@ -1194,7 +1240,7 @@ int32_t AudioCapturerPrivate::StartImpl()
             AUDIO_WARNING_LOG("DeactivateAudioInterrupt Failed");
         }
     }
-
+    CheckStartResultAndReport(result);
     return result ? SUCCESS : ERROR;
 }
 
diff --git a/interfaces/inner_api/native/audiocommon/include/audio_capturer_types.h b/interfaces/inner_api/native/audiocommon/include/audio_capturer_types.h
new file mode 100644
index 00000000000..119f242f2c4
--- /dev/null
+++ b/interfaces/inner_api/native/audiocommon/include/audio_capturer_types.h
@@ -0,0 +1,88 @@
+/*
+ * Copyright (c) 2026 Huawei Device Co., Ltd.
+ * Licensed under the Apache License, Version 2.0 (the "License");
+ * you may not use this file except in compliance with the License.
+ * You may obtain a copy of the License at
+ *
+ *     http://www.apache.org/licenses/LICENSE-2.0
+ *
+ * Unless required by applicable law or agreed to in writing, software
+ * distributed under the License is distributed on an "AS IS" BASIS,
+ * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
+ * See the License for the specific language governing permissions and
+ * limitations under the License.
+ */
+#ifndef AUDIO_CAPTURER_TYPES_H
+#define AUDIO_CAPTURER_TYPES_H
+
+#ifdef __MUSL__
+#include <stdint.h>
+#endif // __MUSL__
+
+#include <cmath>
+#include <limits>
+#include <string>
+#include <vector>
+#include <array>
+#include <unistd.h>
+#include <unordered_map>
+#include <parcel.h>
+#include <audio_source_type.h>
+#include <audio_device_info.h>
+#include "audio_pipe_types.h"
+#include <audio_interrupt_info.h>
+#include <audio_session_info.h>
+#include <audio_stream_info.h>
+#include <audio_asr.h>
+#include "audio_shared_memory.h"
+
+namespace OHOS {
+namespace AudioStandard {
+enum AudioWakeupStageCode {
+    STAGE_FWK_CREATE_ENTER  = 0x0100,    /* fwk stage start */
+    STAGE_FWK_CREATE_EXIT   = 0x015F,
+    STAGE_FWK_START_ENTER   = 0x0160,
+    STAGE_FWK_START_EXIT    = 0x01AF,    /* fwk stage end */
+    STAGE_FWK_END           = 0x01FF,
+};
+
+enum AudioWakeupErrorCode {
+    WAKEUP_TRACK_FWK_NO_ERROR = 0x1000,
+    WAKEUP_TRACK_FWK_CREATE_ERROR,
+    WAKEUP_TRACK_FWK_START_ERROR
+};
+
+enum AudioWakeupResult {
+    WAKEUP_RESULT_DEFAULT,
+    WAKEUP_RESULT_SUCC,
+    WAKEUP_RESULT_FAIL
+};
+
+struct AudioWakeupTrackInfo : public Parcelable  {
+    enum AudioWakeupStageCode stage;
+    enum AudioWakeupResult result;
+    enum AudioWakeupErrorCode errCode;
+
+    bool Marshalling(Parcel &parcel) const override
+    {
+        return parcel.WriteInt32(stage) &&
+               parcel.WriteInt32(result) &&
+               parcel.WriteInt32(errCode);
+    }
+
+    static AudioWakeupTrackInfo *Unmarshalling(Parcel &parcel)
+    {
+        auto audioWakeupTrackInfo = new(std::nothrow) AudioWakeupTrackInfo();
+        if (audioWakeupTrackInfo == nullptr) {
+            return nullptr;
+        }
+
+        audioWakeupTrackInfo->stage = static_cast<AudioWakeupStageCode>(parcel.ReadInt32());
+        audioWakeupTrackInfo->result = static_cast<AudioWakeupResult>(parcel.ReadInt32());
+        audioWakeupTrackInfo->errCode = static_cast<AudioWakeupErrorCode>(parcel.ReadInt32());
+        return audioWakeupTrackInfo;
+    }
+};
+} // namespace AudioStandard
+} // namespace OHOS
+#endif // AUDIO_CAPTURER_TYPES_H
\ No newline at end of file
diff --git a/interfaces/inner_api/native/audiomanager/include/audio_system_client_engine_manager.h b/interfaces/inner_api/native/audiomanager/include/audio_system_client_engine_manager.h
index 5d56f8d5d45..7a9b593ea1f 100644
--- a/interfaces/inner_api/native/audiomanager/include/audio_system_client_engine_manager.h
+++ b/interfaces/inner_api/native/audiomanager/include/audio_system_client_engine_manager.h
@@ -16,6 +16,7 @@
 #ifndef AUDIO_SYSTEM_CLIENT_ENGINE_MANAGER_H
 #define AUDIO_SYSTEM_CLIENT_ENGINE_MANAGER_H
 #include "audio_interrupt_types.h"
+#include "audio_capturer_types.h"
 
 namespace OHOS {
 namespace AudioStandard {
@@ -181,6 +182,14 @@ public:
      * @since 26
      */
     int32_t ReportPlaybackCaptureUserChoice(uint32_t sessionId, bool isAllowed);
+
+    /**
+     * @brief Report wakeup stage, result and errCode.
+     *
+     * @param audioWakeupTrackInfo Wakeup track info, include stage, result and errCode.
+     * @since 26
+     */
+    int32_t ReportWakeupEvent(const AudioWakeupTrackInfo &audioWakeupTrackInfo);
 private:
     AudioSystemClientEngineManager() = default;
     ~AudioSystemClientEngineManager() = default;
diff --git a/interfaces/inner_api/native/audiomanager/include/audio_system_manager.h b/interfaces/inner_api/native/audiomanager/include/audio_system_manager.h
index 2725b479469..c192f7d7fb8 100644
--- a/interfaces/inner_api/native/audiomanager/include/audio_system_manager.h
+++ b/interfaces/inner_api/native/audiomanager/include/audio_system_manager.h
@@ -23,6 +23,7 @@
 #include "audio_routing_manager.h"
 
 #include "audio_workgroup_client_manager.h"
+#include "audio_capturer_types.h"
 
 namespace OHOS {
 namespace AudioStandard {
@@ -1584,6 +1585,16 @@ public:
      * @since 26
      */
     int32_t ReportPlaybackCaptureUserChoice(uint32_t sessionId, bool isAllowed);
+
+    /**
+     * @brief Report wakeup stage, result and errCode.
+     *
+     * @param stage Wakeup stage.
+     * @param wakeupResult Wakeup result.
+     * @param wakeupErrCode Wakeup error code.
+     * @since 26
+     */
+    int32_t ReportWakeupEvent(const AudioWakeupTrackInfo &audioWakeupTrackInfo);
 private:
     AudioSystemManager();
     virtual ~AudioSystemManager();
diff --git a/services/audio_service/client/src/audio_system_client_engine_manager.cpp b/services/audio_service/client/src/audio_system_client_engine_manager.cpp
index 9ea16cdfdb8..2368f4dd716 100644
--- a/services/audio_service/client/src/audio_system_client_engine_manager.cpp
+++ b/services/audio_service/client/src/audio_system_client_engine_manager.cpp
@@ -190,5 +190,13 @@ int32_t AudioSystemClientEngineManager::ReportPlaybackCaptureUserChoice(uint32_t
     int32_t res = gasp->ReportPlaybackCaptureUserChoice(sessionId, isAllowed);
     return res;
 }
+
+int32_t AudioSystemClientEngineManager::ReportWakeupEvent(const AudioWakeupTrackInfo &audioWakeupTrackInfo)
+{
+    const sptr<IStandardAudioService> gasp = AudioServiceProxy::GetAudioSystemManagerProxy();
+    CHECK_AND_RETURN_RET_LOG(gasp != nullptr, ERR_INVALID_PARAM, "Audio service unavailable.");
+    int32_t res = gasp->ReportWakeupEvent(audioWakeupTrackInfo);
+    return res;
+}
 } // namespace AudioStandard
 } // namespace OHOS
diff --git a/services/audio_service/idl/IStandardAudioService.idl b/services/audio_service/idl/IStandardAudioService.idl
index b3dc4c9ca86..a4fae4c551d 100644
--- a/services/audio_service/idl/IStandardAudioService.idl
+++ b/services/audio_service/idl/IStandardAudioService.idl
@@ -35,6 +35,7 @@ sequenceable audio_stutter..OHOS.AudioStandard.DataTransferMonitorParam;
 sequenceable audio_interrupt_info..OHOS.AudioStandard.InterruptEventInternal;
 sequenceable audio_engine_callback_types..OHOS.AudioStandard.AudioOutputPipeInfo;
 sequenceable audio_engine_callback_types..OHOS.AudioStandard.AudioInputPipeInfo;
+sequenceable audio_capturer_types..OHOS.AudioStandard.AudioWakeupTrackInfo;
 
 interface IStandardAudioService {
     [ipccode 0] void GetAudioParameter([in] String key, [out] String value);
@@ -149,6 +150,7 @@ interface IStandardAudioService {
     void ReleaseActiveDeviceRoute([in] int deviceType, [in] int deviceFlag, [in] String networkId);
     void SetAuxiliarySinkEnable([in] boolean isEnabled);
     void ReportPlaybackCaptureUserChoice([in] unsigned int sessionId, [in] boolean isAllowed);
+    [oneway] void ReportWakeupEvent([in] AudioWakeupTrackInfo audioWakeupTrackInfo);
     // WARNING: above functions correspond with AudioServerInterfaceCode
 
     // undefined in AudioServerInterfaceCode
diff --git a/services/audio_service/libaudio_process_service.versionscript b/services/audio_service/libaudio_process_service.versionscript
index bddf95522e9..368df901dce 100644
--- a/services/audio_service/libaudio_process_service.versionscript
+++ b/services/audio_service/libaudio_process_service.versionscript
@@ -88,6 +88,7 @@
     *RequestUserPrivacyAuthority*;
     *ReportPlaybackCaptureUserChoice*;
     *CheckInnerCapVoIP*;
+    *ReportWakeupEvent*;
   local:
     *;
 };
diff --git a/services/audio_service/server/include/audio_server.h b/services/audio_service/server/include/audio_server.h
index fb8269a62d6..f5e7a4c9d87 100644
--- a/services/audio_service/server/include/audio_server.h
+++ b/services/audio_service/server/include/audio_server.h
@@ -44,9 +44,37 @@
 #include "iaudio_engine_callback_handle.h"
 #include "audio_engine_callback_types.h"
 #include "audio_stream_types.h"
+#include "audio_capturer_types.h"
 
 namespace OHOS {
 namespace AudioStandard {
+
+enum WakeupStageCode {
+    STAGE_CREATE_ENTER  = 0x0100,    /* fwk stage start */
+    STAGE_CREATE_EXIT   = 0x015F,
+    STAGE_START_ENTER   = 0x0160,
+    STAGE_START_EXIT    = 0x01AF,    /* fwk stage end */
+    STAGE_END           = 0x01FF,
+};
+
+enum WakeupErrorCode {
+    WAKEUP_NO_ERROR = 0x1000,
+    WAKEUP_CREATE_ERROR,
+    WAKEUP_START_ERROR
+};
+
+enum WakeupResult {
+    RESULT_DEFAULT,
+    RESULT_SUCC,
+    RESULT_FAIL
+};
+
+struct WakeupTrackInfo {
+    enum WakeupStageCode stage;
+    enum WakeupResult result;
+    enum WakeupErrorCode errCode;
+};
+
 class PipeInfoGuard {
 public:
     PipeInfoGuard(uint32_t sessionId);
@@ -298,6 +326,7 @@ public:
     int32_t SetAuxiliarySinkEnable(bool isEnabled) override;
     int32_t ReportPlaybackCaptureUserChoice(uint32_t sessionId, bool isAllowed) override;
     int32_t CheckInnerCapVoIP(uint32_t sessionId) override;
+    int32_t ReportWakeupEvent(const AudioWakeupTrackInfo &audioWakeupTrackInfo) override;
 
 protected:
     void OnAddSystemAbility(int32_t systemAbilityId, const std::string& deviceId) override;
@@ -473,6 +502,8 @@ private:
     int32_t SetAudioBalanceValueInner(bool isAudioBalanceEnable, float audioBalance);
     void OnStartExpansion();
     bool AudioParameterValueCheck(const std::string &key, const std::string &value);
+    void HapReportWakeupEvent(const std::string &key,
+        const std::vector<std::pair<std::string, std::string>> &kvpairs);
 
 private:
     static constexpr int32_t MEDIA_SERVICE_UID = 1013;
diff --git a/services/audio_service/server/src/audio_server.cpp b/services/audio_service/server/src/audio_server.cpp
index fa4b2382744..8173ffb9d94 100644
--- a/services/audio_service/server/src/audio_server.cpp
+++ b/services/audio_service/server/src/audio_server.cpp
@@ -26,6 +26,8 @@
 #include <thread>
 #include <unordered_map>
 #include <vector>
+#include <sys/ioctl.h>
+#include <fcntl.h>
 
 #include "bundle_mgr_interface.h"
 #include "bundle_mgr_proxy.h"
@@ -78,6 +80,7 @@ extern "C" {
 #endif // SUPPORT_OLD_ENGINE
 using namespace std;
 
+#define IOCTL_AUDIO_WAKEUP_TRACK_REPORT_CMD          _IO('A', 0x02)
 namespace OHOS {
 namespace AudioStandard {
 constexpr int32_t UID_MSDP_SA = 6699;
@@ -94,12 +97,15 @@ const std::string PCM_DUMP_KEY = "PCM_DUMP";
 const std::string EFFECT_LIVE_KEY = "hpae_effect";
 const std::string HOME_MUSIC_KEY = "HomeMusic";
 const std::string ZONE_ID_CHANGE = "zone_id_change";
+const std::string MAIN_KEY_DFX = "dfx";
+const std::string SUB_KEY_UPDATE_WAKEUP_TRACE_RESULT = "update_wakeup_trace_result";
 constexpr int32_t UID_FOUNDATION_SA = 5523;
 const unsigned int TIME_OUT_SECONDS = 10;
 const char* DUMP_AUDIO_PERMISSION = "ohos.permission.DUMP_AUDIO";
 const char* MANAGE_INTELLIGENT_VOICE_PERMISSION = "ohos.permission.MANAGE_INTELLIGENT_VOICE";
 const char* CAST_AUDIO_OUTPUT_PERMISSION = "ohos.permission.CAST_AUDIO_OUTPUT";
 const char* CAPTURE_PLAYBACK_PERMISSION = "ohos.permission.CAPTURE_PLAYBACK";
+static constexpr char WAKEUP_TRACK_FILE_PATCH[] = "/dev/audio_wakeup_track";
 static const std::vector<StreamUsage> STREAMS_NEED_VERIFY_SYSTEM_PERMISSION = {
     STREAM_USAGE_SYSTEM,
     STREAM_USAGE_DTMF,
@@ -833,6 +839,33 @@ bool AudioServer::SetEffectLiveParameter(const std::vector<std::pair<std::string
 }
 // LCOV_EXCL_STOP
 
+void AudioServer::HapReportWakeupEvent(const std::string &key,
+    const std::vector<std::pair<std::string, std::string>> &kvpairs)
+{
+    CHECK_AND_RETURN(key == MAIN_KEY_DFX);
+    for (const auto &kvPair : kvpairs) {
+        CHECK_AND_CONTINUE(kvPair.first == SUB_KEY_UPDATE_WAKEUP_TRACE_RESULT);
+        nlohmann::json json;
+        CHECK_AND_BREAK_LOG(nlohmann::json::accept(kvPair.second) == true,
+            "Failed to parse dfx: invalid JSON format");
+        json = nlohmann::json::parse(kvPair.second);
+        CHECK_AND_BREAK_LOG((json.contains("stage") && json.contains("result") && json.contains("errCode")),
+            "Failed to parse update_wakeup_trace_result: contains check error");
+        std::string stageStr = json["stage"].get<std::string>();
+        std::string resultStr = json["result"].get<std::string>();
+        std::string errCodeStr = json["errCode"].get<std::string>();
+
+        AudioWakeupTrackInfo audioWakeupTrackInfo;
+        audioWakeupTrackInfo.stage = static_cast<AudioWakeupStageCode>(std::stoi(stageStr, nullptr, 0));
+        audioWakeupTrackInfo.result = static_cast<AudioWakeupResult>(std::stoi(resultStr, nullptr, 0));
+        audioWakeupTrackInfo.errCode = static_cast<AudioWakeupErrorCode>(std::stoi(errCodeStr, nullptr, 0));
+        AUDIO_INFO_LOG("stage=%{public}d, result=%{public}d, errCode=%{public}d",
+            audioWakeupTrackInfo.stage, audioWakeupTrackInfo.result, audioWakeupTrackInfo.errCode);
+        ReportWakeupEvent(audioWakeupTrackInfo);
+        break;
+    }
+}
+
 int32_t AudioServer::SetExtraParameters(const std::string &key,
     const std::vector<StringPair> &kvpairs)
 {
@@ -866,7 +899,7 @@ int32_t AudioServer::SetExtraParameters(const std::string &key,
         CHECK_AND_RETURN_RET_LOG(ret, ERROR, "set audiodump parameters failed");
         return SUCCESS;
     }
-
+    HapReportWakeupEvent(key, newPair);
     CHECK_AND_RETURN_RET_LOG(!CacheExtraParameters(key, newPair), ERROR, "cached");
 
     if (audioParameterKeys.empty()) {
@@ -3556,6 +3589,21 @@ int32_t AudioServer::CheckInnerCapVoIP(uint32_t sessionId)
     AudioService::GetInstance()->CheckInnerCapVoIP(sessionId);
     return SUCCESS;
 }
+
+int32_t AudioServer::ReportWakeupEvent(const AudioWakeupTrackInfo &audioWakeupTrackInfo)
+{
+    int32_t fd = open(WAKEUP_TRACK_FILE_PATCH, O_RDWR | O_NONBLOCK, 0);
+    CHECK_AND_RETURN_RET_LOG(fd >= 0, ERR_OPERATION_FAILED,
+        "Open audio_wakeup_track err, errno: %{public}d (%{public}s)", errno, strerror(errno));
+    WakeupTrackInfo wakeupTrackInfo;
+    wakeupTrackInfo.stage = static_cast<WakeupStageCode>(audioWakeupTrackInfo.stage);
+    wakeupTrackInfo.result = static_cast<WakeupResult>(audioWakeupTrackInfo.result);
+    wakeupTrackInfo.errCode = static_cast<WakeupErrorCode>(audioWakeupTrackInfo.errCode);
+    int32_t ret = ioctl(fd,  IOCTL_AUDIO_WAKEUP_TRACK_REPORT_CMD, &wakeupTrackInfo);
+    CHECK_AND_CALL_FUNC_RETURN_RET(ret >= 0, ERR_OPERATION_FAILED, (void)close(fd));
+    (void)close(fd);
+    return SUCCESS;
+}
 // LCOV_EXCL_STOP
 } // namespace AudioStandard
 } // namespace OHOS
-- 
2.51.2.huawei.11

