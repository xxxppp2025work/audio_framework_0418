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
#ifndef AUDIO_POLICY_CONFIG_MANAGER_H
#define AUDIO_POLICY_CONFIG_MANAGER_H

#include <string>
#include "singleton.h"
#include "audio_group_handle.h"
#include "audio_info.h"
#include "audio_device_descriptor.h"
#include "audio_utils.h"
#include "audio_errors.h"
#include "audio_definition_adapter_info.h"
#include "audio_device_manager.h"

namespace OHOS {
namespace AudioStandard {

class AudioPolicyConfigManager {
public:
    static AudioPolicyConfigManager& GetInstance()
    {
        static AudioPolicyConfigManager instance;
        return instance;
    }
    bool Init(bool isRefresh = false);
    
    void OnAudioPolicyConfigXmlParsingCompleted();

    // custom parser callback
    void OnXmlParsingCompleted(const std::unordered_map<ClassType, std::list<AudioModuleInfo>> &xmldata);
    void OnAudioLatencyParsed(uint64_t latency);
    void OnFastFormatParsed(AudioSampleFormat format);
    void OnSinkLatencyParsed(uint32_t latency);
    void OnVolumeGroupParsed(std::unordered_map<std::string, std::string>& volumeGroupData);
    void OnInterruptGroupParsed(std::unordered_map<std::string, std::string>& interruptGroupData);
    void OnGlobalConfigsParsed(PolicyGlobalConfigs &globalConfigs);
    void OnVoipConfigParsed(bool enableFastVoip);
    void OnUpdateRouteSupport(bool isSupported);
    void OnUpdateAnahsSupport(std::string anahsShowType);
    void OnUpdateEac3Support(bool isSupported);
    void OnHasEarpiece();
    void OnMultSupMode(bool supportMultSupMode);
    void OnSupportUltraFast(bool supportUltraFast);

    void SetEcEnableState(bool ecEnableState);
    
    // update
    void SetNormalVoipFlag(const bool &normalVoipFlag);
    void UpdateStreamPropInfo(const std::string &adapterName, const std::string &pipeName,
        const std::list<DeviceStreamInfo> &deviceStreamInfo, const std::list<std::string> &supportDevices);
    void ClearStreamPropInfo(const std::string &adapterName, const std::string &pipeName);
    void UpdateDynamicCapturerConfig(ClassType type, const AudioModuleInfo moduleInfo);

    // query
    bool GetModuleListByType(ClassType type, std::list<AudioModuleInfo>& moduleList);
    void GetDeviceClassInfo(std::unordered_map<ClassType, std::list<AudioModuleInfo>> &deviceClassInfo);
    std::string GetGroupName(const std::string& deviceName, const GroupType type);
    int32_t GetMaxRendererInstances();
    int32_t GetMaxCapturersInstances();
    int32_t GetMaxFastRenderersInstances();
    bool IsSupportInnerCaptureOffload();
    int32_t GetVoipRendererFlag(const std::string &sinkPortName, const std::string &networkId,
        const AudioSamplingRate &samplingRate);
    bool GetNormalVoipFlag();
    int32_t GetAudioLatencyFromXml() const;
    AudioSampleFormat GetFastFormat() const;
    uint32_t GetSinkLatencyFromXml() const;
    void GetAudioAdapterInfos(std::unordered_map<AudioAdapterType, std::shared_ptr<PolicyAdapterInfo>> &adapterInfoMap);
    void GetVolumeGroupData(std::unordered_map<std::string, std::string>& volumeGroupData);
    void GetInterruptGroupData(std::unordered_map<std::string, std::string>& interruptGroupData);
    void GetGlobalConfigs(PolicyGlobalConfigs &globalConfigs);
    bool GetVoipConfig();
    bool GetUpdateRouteSupport();
    bool GetAdapterInfoFlag();
    bool GetAdapterInfoByType(AudioAdapterType type, std::shared_ptr<PolicyAdapterInfo> &info);
    bool GetHasEarpiece();
    bool GetUltraFastFlag();
    bool IsFastStreamSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc);
    bool GetFastStreamSupport(AudioStreamInfo &streamInfo, std::shared_ptr<AdapterDeviceInfo> &deviceInfo);
    uint32_t GetStreamPropInfoSize(const std::string &adapterName, const std::string &pipeName);

    uint32_t GetRouteFlag(std::shared_ptr<AudioStreamDescriptor> &desc);
    void GetStreamPropInfo(std::shared_ptr<AudioStreamDescriptor> &desc, std::shared_ptr<PipeStreamPropInfo> &info);
#ifdef MULTI_BUS_ENABLE
    void GetStreamPropInfo(std::shared_ptr<AudioStreamDescriptor> &desc, std::shared_ptr<PipeStreamPropInfo> &info,
                           const std::vector<std::string> &busAddresses);
#endif
    std::shared_ptr<PipeStreamPropInfo> GetStreamPropInfoFromPipe(std::shared_ptr<AdapterPipeInfo> &info,
        const AudioStreamInfo &streamInfo);
    bool MatchStreamPropInfo(std::shared_ptr<PipeStreamPropInfo> &info,
        std::shared_ptr<AdapterPipeInfo> &adapterPipeInfo, const AudioStreamInfo &streamInfo);
    bool SupportImplicitConversion(uint32_t routeFlag);
    void GetTargetSourceTypeAndMatchingFlag(SourceType source, bool &useMatchingPropInfo);
    DirectPlaybackMode GetDirectPlaybackSupport(std::shared_ptr<AudioDeviceDescriptor> desc,
        const AudioStreamInfo &streamInfo);
    bool GetPlaybackStreamSupport(AudioStreamInfo &streamInfo, uint32_t flag,
        std::shared_ptr<AudioDeviceDescriptor> &audioDeviceDesc);
    bool IsMultichannelPlaybackSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc);
    bool IsDirectPlaybackSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, int32_t usage);
    bool IsOffloadPlaybackSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, int32_t usage);
    bool IsStreamPropMatch(const AudioStreamInfo &streamInfo, std::list<std::shared_ptr<PipeStreamPropInfo>> &infos);
    bool GetSupportMultSupMode();
    bool PreferMultiChannelPipe(std::shared_ptr<AudioStreamDescriptor> &desc);
    std::shared_ptr<PipeStreamPropInfo> GetStreamPropInfoForMultiChannel(
        std::shared_ptr<AudioStreamDescriptor> &desc, std::shared_ptr<AdapterPipeInfo> &info,
        AudioChannelLayout channelLayout);
    AudioPolicyConfigData &GetAudioPolicyConfigData() const { return audioPolicyConfig_; }

    AudioPolicyConfigManager() : audioDeviceManager_(AudioDeviceManager::GetAudioDeviceManager()),
        audioPolicyConfig_(AudioPolicyConfigData::GetInstance())
    {
    }
    ~AudioPolicyConfigManager()
    {
    }
private:
    void UpdateStreamSampleInfo(std::shared_ptr<AudioStreamDescriptor> desc,
                                AudioStreamInfo &streamInfo);
    void UpdateBasicStreamInfo(std::shared_ptr<AudioStreamDescriptor> desc, std::shared_ptr<AdapterPipeInfo> pipeInfo,
        AudioStreamInfo &streamInfo);
    void GetStreamPropInfoForRecord(std::shared_ptr<AudioStreamDescriptor> desc,
        std::shared_ptr<AdapterPipeInfo> adapterPipeInfo, std::shared_ptr<PipeStreamPropInfo> &info,
        const AudioStreamInfo &streamInfo);
    std::shared_ptr<AdapterPipeInfo> GetNormalRecordAdapterInfo(std::shared_ptr<AudioStreamDescriptor> desc);
    std::list<std::shared_ptr<PipeStreamPropInfo>> SelectStreamPropInfo(
        std::list<std::shared_ptr<PipeStreamPropInfo>> &streamPropInfos,
        const std::function<bool(std::shared_ptr<PipeStreamPropInfo>)> &limitFunc);
    void SortStreamPropInfosBySampleRate(std::list<std::shared_ptr<PipeStreamPropInfo>> &dynamicStreamPropInfos);
    std::shared_ptr<PipeStreamPropInfo> GetSuitableStreamPropInfo(const AudioSampleFormat &format,
        uint32_t sampleRate, std::list<std::shared_ptr<PipeStreamPropInfo>> &dynamicStreamPropInfos);
    std::shared_ptr<PipeStreamPropInfo> GetDynamicStreamPropInfoFromPipe(std::shared_ptr<AdapterPipeInfo> &info,
        AudioStreamInfo matchStreamInfo);
    AudioSampleFormat ParseFormat(const std::string format);
    void CheckDynamicCapturerConfig(std::shared_ptr<AudioStreamDescriptor> desc,
        std::shared_ptr<PipeStreamPropInfo> &info);
    std::shared_ptr<PipeStreamPropInfo> GetDynamicStreamPropInfoFromPipeForViVid(
        std::shared_ptr<AdapterPipeInfo> &info, AudioStreamInfo streamInfo);
    std::shared_ptr<PipeStreamPropInfo> GetAvailableStreamPropInfo(
        std::shared_ptr<AudioStreamDescriptor> desc,
        std::shared_ptr<AdapterPipeInfo> adapterPipeInfo);

    bool xmlHasLoaded_ = false;
    bool ecEnableState_ = false;

    std::unordered_map<ClassType, std::list<AudioModuleInfo>> deviceClassInfo_ = {};
    std::unordered_map<ClassType, AudioModuleInfo> dynamicCapturerConfig_ = {};
    bool hasEarpiece_ = false;
    bool isUpdateRouteSupported_ = true;
    bool isSupportEac3_ = false;
    std::unordered_map<std::string, std::string> volumeGroupData_;
    std::unordered_map<std::string, std::string> interruptGroupData_;
    PolicyGlobalConfigs globalConfigs_;
    bool enableFastVoip_ = false;
    uint64_t audioLatencyInMsec_ = 50;
    uint32_t sinkLatencyInMsec_ {0};
    AudioSampleFormat fastFormat_ = SAMPLE_S16LE;
    bool normalVoipFlag_ = false;
    bool supportMultSupMode_ = false;
    bool supportUltraFast_ = false;

    std::atomic<bool> isAdapterInfoMap_ = false;
    AudioDeviceManager &audioDeviceManager_;

    AudioPolicyConfigData &audioPolicyConfig_;

    std::optional<float> isSupportInnerCaptureOffload_ = std::nullopt;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_POLICY_CONFIG_MANAGER_H
	Line 7347: 03-23 22:40:07.547  1503 10044 I C02B82/media_service/AudioCapturer: StreamClientState for Capturer::Release. id 100003
	Line 7348: 03-23 22:40:07.547   873   889 I C02B87/audio_server/AudioInterruptService: [DeactivateAudioInterrupt]sessionId: 100003 pid: 9890 streamType: -1 usage: 0 source: 0
	Line 7349: 03-23 22:40:07.547   873   889 W C02B87/audio_server/AudioSessionService: [IsAudioSessionActivated]The audio seesion of pid 9890 is not found!
	Line 7350: 03-23 22:40:07.547   873   889 I C02B8B/audio_server/AudioInterruptDfxCollector: [FlushDfxMsg]FlushDfxMsg..., index=100003, appUid=20020085, size=3
	Line 7355: 03-23 22:40:07.548   873   889 I C02B86/audio_server/AudioService: [RemoveCapturer]Capturer: 100003 will be removed.
	Line 7356: 03-23 22:40:07.548   873   889 W C02B86/audio_server/AudioService: [RemoveIdFromMuteControlSet]Session id 100003 not in the set
	Line 7357: 03-23 22:40:07.548   873   889 I C02B86/audio_server/CapturerInServer: [Release]Start release capturer
	Line 7358: 03-23 22:40:07.548   873   889 I C02B83/audio_server/AudioStreamMonitor: [DeleteCheckForMonitor]Find checker and delete, sessionId = 100003
	Line 7359: 03-23 22:40:07.548   873   889 I C02B83/audio_server/AudioStreamMonitor: [DeleteCheckForMonitor]Can not find checker, sessionId = 100003
	Line 7360: 03-23 22:40:07.548   873   889 I C02B88/audio_server/HpaeCapturerStreamImpl: [Release][100003] Enter
	Line 7361: 03-23 22:40:07.548   873   889 I C02B88/audio_server/HpaeAdapterManager: [ReleaseCapturer]Release the last stream
	Line 7362: 03-23 22:40:07.548   873   889 I C02B8B/audio_server/AudioCoreServiceEntry: [UpdateSessionOperation]withlock sessionId 100003, operation OPERATION_RELEASE, msg MSG_DEFAULT
	Line 7363: 03-23 22:40:07.548   873   889 I C02B87/audio_server/AudioUsrSelectManager: [UpdateRecordDeviceInfo]UpdateRecordDeviceInfo updateType:5
	Line 7364: 03-23 22:40:07.548   873   889 I C02B84/audio_server/AudioPipeManager: [RemoveClient]Cur pipe list size 2, sessionId 100003
	Line 7365: 03-23 22:40:07.548   873   889 I C02B8B/audio_server/AudioCoreServicePrivate: [DeleteSessionId]DeleteSessionId: 100003
	Line 7366: 03-23 22:40:07.548   873   889 I C02B8B/audio_server/AudioCoreService: [ReloadCaptureSession]prepare reload session: 100003 with operation: 3
	Line 7367: 03-23 22:40:07.548   873   889 E C02B8B/audio_server/AudioCoreService: [ReloadCaptureSession]The session of 100003 is special or no stream, no need reload.
	Line 7368: 03-23 22:40:07.548   873   889 W C02B86/audio_server/CapturerInServer: [TurnOffMicIndicator]MicIndicator:already off, Stream:100003
	Line 7369: 03-23 22:40:07.548   873  1522 I C02B88/audio_server/HpaeManager: [operator()]DestroyStream streamClassType 1, sessionId 100003
	Line 7370: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeCapturerManager: [DeleteOutputSession]delete output node:100003, source name:primary
	Line 7371: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/IHpaeCapturerManager: [OnNotifyDfxNodeAdmin]Remove node, nodeName:hpaeSourceOutputNode nodeId:124
	Line 7372: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeDfxMapTree: [RemoveNode]Remove node 124 success
	Line 7374: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeSourceProcessCluster: [GetOutputPort]sourceOutput:[1_48000_2_1_0] mixerNode:[1_48000_2_1_0]
	Line 7375: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeSourceProcessCluster: [GetOutputPort]Config of sourceOutputNode is same with capture mixerNode
	Line 7376: 03-23 22:40:07.548   873 10048 E C02B88/audio_server/HpaeSourceOutputNode: [DisConnectWithInfo]100003 has disconnected with preNode
	Line 7378: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeSourceInputCluster: [GetOutputPort]sourceinput:[1_48000_2_1_0] preNodeKey:[1_48000_2_1_0]
	Line 7379: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeSourceInputCluster: [GetOutputPort]sourceInputNode is same as preNode
	Line 7380: 03-23 22:40:07.548   873 10048 E C02B85/audio_server/HpaeMixerNode: [DisConnectWithInfo]HpaeMixerNode[127] has disconnected with preNode
	Line 7381: 03-23 22:40:07.548   873 10048 E C02B88/audio_server/HpaeSourceProcessCluster: [CaptureEffectRelease]captureEffectNode_ is nullptr
	Line 7382: 03-23 22:40:07.548   873 10048 E C02B88/audio_server/HpaeCapturerManager: [CaptureEffectRelease]sceneType[21] release failed
	Line 7383: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeSourceProcessCluster: [~HpaeSourceProcessCluster]NodeId: 125 NodeName: HpaeSourceProcessCluster destructed.
	Line 7384: 03-23 22:40:07.548   873 10048 I C02B85/audio_server/HpaeMixerNode: [~HpaeMixerNode]NodeId: 127 NodeName: hpaeMixerNode destructed.
	Line 7385: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/IHpaeCapturerManager: [OnNotifyDfxNodeAdmin]Remove node, nodeName:hpaeMixerNode nodeId:127
	Line 7386: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeDfxMapTree: [RemoveNode]Remove node 127 success
	Line 7387: 03-23 22:40:07.548   873 10048 E C02B88/audio_server/HpaeCapturerManager: [CapturerSourceStopForRemote]not remote source
	Line 7388: 03-23 22:40:07.548   873 10048 E C02B88/audio_server/HpaeCapturerManager: [CapturerSourceStop]capturer source is already stopped
	Line 7389: 03-23 22:40:07.548   873   889 I C02B87/audio_server/AudioPolicyServer: [GetAppVolumeLevel]GetAppVolumeLevel appUid : 0
	Line 7390: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/HpaeSourceOutputNode: [~HpaeSourceOutputNode]NodeId: 124 NodeName: hpaeSourceOutputNode destructed.
	Line 7391: 03-23 22:40:07.548   873 10048 I C02B88/audio_server/IHpaeCapturerManager: [OnNotifyDfxNodeAdmin]Remove node, nodeName:hpaeSourceOutputNode nodeId:124
	Line 7392: 03-23 22:40:07.548   873   889 I C02B83/audio_server/AudioStreamCollector: [UpdateCapturerStream] client 20020085 state 4 session 100003
	Line 7393: 03-23 22:40:07.548   873 10048 W C02B88/audio_server/HpaeDfxMapTree: [RemoveNode]Node 124 not found
	Line 7394: 03-23 22:40:07.548   873   889 I C02B8B/audio_server/AudioBluetoothManager: [TryUpdateScoCategoryNoLock]current device: 00:00:**:**:**:00 is invalid
	Line 7395: 03-23 22:40:07.548   873   889 I C02B8B/audio_server/AudioCoreServicePrivate: [UpdateTracker][ADeviceEvent] fetch device for capturer stream 100003 released
	Line 7396: 03-23 22:40:07.548   873   889 I C02B87/audio_server/AudioDeviceManager: [RemoveSelectedInputDevice]AudioDeviceManager::RemoveSelectedInputDevice 100003
	Line 7397: 03-23 22:40:07.548   873   889 I C02B8B/audio_server/AudioCoreService: [FetchInputDeviceAndRoute][DeviceFetchStart] by UpdateTracker for 0 input streams, in devices device type:id:role:(category:constate:enable:exceptionflag:deviceusage) 1:3:2 15:2:1 2:1:2 
	Line 7398: 03-23 22:40:07.549   873   889 I C02B87/audio_server/AudioDeviceManager: [IsConnectedDevices]Connected list device type:id:role:(category:constate:enable:exceptionflag:deviceusage) 1:3:2 15:2:1 2:1:2 
	Line 7399: 03-23 22:40:07.549   873   889 I  02B87/audio_server/AudioRouterCenter: [FetchInputDevice]source:0 uid:-1 fetch type:15 id:2 router:1
	Line 7400: 03-23 22:40:07.549   873  9633 I C02B8B/audio_server/AudioCoreService: [OnCapturerSessionRemoved]sessionid:100003
	Line 7401: 03-23 22:40:07.549   873  9633 I C02B8B/audio_server/AudioCoreService: [OnCapturerSessionRemoved]Sessionid:100003 not added, directly placed into capturerSessionIdisRemovedSet_
	Line 7404: 03-23 22:40:07.549   873 10093 I C02B87/audio_server/AudioBaikaliSupervisor: [HandleAudioCaptureChangeCallback]start