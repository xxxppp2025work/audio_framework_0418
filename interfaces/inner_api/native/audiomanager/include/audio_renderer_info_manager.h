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
 
#ifndef ST_AUDIO_RENDERER_INFO_MANAGER_H
#define ST_AUDIO_RENDERER_INFO_MANAGER_H
 
#include "audio_stutter.h"
#include "standard_audio_server_manager_listener_stub.h"
 
namespace OHOS {
namespace AudioStandard {
class AudioRendererDataTransferStateChangeCallback {
public:
    virtual ~AudioRendererDataTransferStateChangeCallback() = default;
 
    virtual void OnDataTransferStateChange(const AudioRendererDataTransferStateChangeInfo &info) = 0;
 
    virtual void OnMuteStateChange(const int32_t &uid, const uint32_t &sessionId, const bool &isMuted) = 0;
};
 
class AudioRendererListenerStubImpl : public StandardAudioServerManagerListenerStub {
public:
    int32_t AddDataTransferStateChangeCallback(const DataTransferMonitorParam &param,
        std::shared_ptr<AudioRendererDataTransferStateChangeCallback> cb);
    std::vector<int32_t> RemoveDataTransferStateChangeCallback(
        std::shared_ptr<AudioRendererDataTransferStateChangeCallback> cb);
    int32_t OnAudioParameterChange(const std::string &networkId, int32_t key, const std::string& condition,
        const std::string& value) override { return 0; }
    int32_t OnCapturerState(bool isActive) override { return 0; }
    int32_t OnWakeupClose() override { return 0; }
    int32_t OnDataTransferStateChange(int32_t callbackId,
        const AudioRendererDataTransferStateChangeInfo &info) override;
    int32_t OnMuteStateChange(int32_t callbackId, int32_t uid, uint32_t sessionId, bool isMuted) override;
private:
    using ParamPair = std::pair<DataTransferMonitorParam,
        std::shared_ptr<AudioRendererDataTransferStateChangeCallback>>;
    int32_t callbackId_ = 0;
    std::mutex stateChangeMutex_;
    std::unordered_map<int32_t, ParamPair> stateChangeCallbackMap_;
};
 
class AudioRendererInfoManager {
public:
    static AudioRendererInfoManager *GetInstance();
    static void AudioServerDied(pid_t pid, pid_t uid);
    /**
     * @brief registers the renderer data transfer callback listener
     *
     * @param param {@link DataTransferMonitorParam}
     * @return Returns {@link SUCCESS} if callback registration is successful; returns an error code
     * defined in {@link audio_errors.h} otherwise.
     * @since 20
     */
    int32_t RegisterRendererDataTransferCallback(const DataTransferMonitorParam &param,
        const std::shared_ptr<AudioRendererDataTransferStateChangeCallback> &callback);
 
    /**
     * @brief Unregisters the renderer data transfer callback listener
     *
     * @param param {@link DataTransferMonitorParam}
     * @return Returns {@link SUCCESS} if callback unregistration is successful; returns an error code
     * defined in {@link audio_errors.h} otherwise.
     * @since 20
     */
    int32_t UnregisterRendererDataTransferCallback(
        const std::shared_ptr<AudioRendererDataTransferStateChangeCallback> &callback);
 
    /**
    * @brief Get stream volume by sessionId.
    *
    * @param sessionId stream sessionId.
    * @param volume return stream volume.
    * @return Returns {@link SUCCESS} if the operation is successfully.
    * @test
    */
    int32_t GetVolumeBySessionId(const uint32_t &sessionId, float &volume);
private:
    AudioRendererInfoManager() = default;
    virtual ~AudioRendererInfoManager() = default;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // ST_AUDIO_RENDERER_INFO_MANAGER_H