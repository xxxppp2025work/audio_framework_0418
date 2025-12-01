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
 
#ifndef LOG_TAG
#define LOG_TAG "AudioRendererInfoManager"
#endif
 
#include "audio_renderer_info_manager.h"
 
#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "audio_server_death_recipient.h"
#include "system_ability_definition.h"
#include "istandard_audio_service.h"
#include "audio_common_log.h"
#include "audio_errors.h"
#include "audio_utils.h"
 
namespace OHOS {
namespace AudioStandard {
using namespace std;
mutex g_asProxyMutex;
mutex g_audioListenerMutex;
sptr<IStandardAudioService> g_asProxy = nullptr;
sptr<AudioRendererListenerStubImpl> g_audioListener = nullptr;
constexpr unsigned int XCOLLIE_TIME_OUT_SECONDS = 10;
constexpr int32_t MAX_REGISTER_COUNT = 10;
inline const sptr<IStandardAudioService> GetAudioRendererInfoManagerProxy()
{
    AudioXCollie xcollieGetAudioRendererInfoManagerProxy("GetAudioRendererInfoManagerProxy", XCOLLIE_TIME_OUT_SECONDS,
         nullptr, nullptr, AUDIO_XCOLLIE_FLAG_LOG);
    lock_guard<mutex> lock(g_asProxyMutex);
    if (g_asProxy == nullptr) {
        AudioXCollie xcollieGetSystemAbilityManager("GetSystemAbilityManager", XCOLLIE_TIME_OUT_SECONDS,
             nullptr, nullptr, AUDIO_XCOLLIE_FLAG_LOG);
        auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        CHECK_AND_RETURN_RET_LOG(samgr != nullptr, nullptr, "get sa manager failed");
        xcollieGetSystemAbilityManager.CancelXCollieTimer();
 
        AudioXCollie xcollieGetSystemAbility("GetSystemAbility", XCOLLIE_TIME_OUT_SECONDS);
        sptr<IRemoteObject> object = samgr->GetSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID);
        CHECK_AND_RETURN_RET_LOG(object != nullptr, nullptr, "get audio service remote object failed");
        g_asProxy = iface_cast<IStandardAudioService>(object);
        CHECK_AND_RETURN_RET_LOG(g_asProxy != nullptr, nullptr, "get audio service proxy failed");
        xcollieGetSystemAbility.CancelXCollieTimer();
 
        // register death recipent to restore proxy
        sptr<AudioServerDeathRecipient> asDeathRecipient =
            new(std::nothrow) AudioServerDeathRecipient(getpid(), getuid());
        if (asDeathRecipient != nullptr) {
            asDeathRecipient->SetNotifyCb([] (pid_t pid, pid_t uid) {
                AudioRendererInfoManager::AudioServerDied(pid, uid);
            });
            bool result = object->AddDeathRecipient(asDeathRecipient);
            if (!result) {
                AUDIO_ERR_LOG("failed to add deathRecipient");
            }
        }
    }
    sptr<IStandardAudioService> gasp = g_asProxy;
    return gasp;
}
 
int32_t AudioRendererListenerStubImpl::AddDataTransferStateChangeCallback(const DataTransferMonitorParam &param,
    std::shared_ptr<AudioRendererDataTransferStateChangeCallback> cb)
{
    std::lock_guard<std::mutex> lock(stateChangeMutex_);
    if (stateChangeCallbackMap_.size() >= MAX_REGISTER_COUNT) {
        return -1;
    }
 
    for (auto it = stateChangeCallbackMap_.begin(); it != stateChangeCallbackMap_.end(); ++it) {
        if (it->second.first == param && it->second.second == cb) {
            return it->first;
        }
    }
 
    ++callbackId_;
    stateChangeCallbackMap_[callbackId_] = std::make_pair(param, cb);
    return callbackId_;
}
 
std::vector<int32_t> AudioRendererListenerStubImpl::RemoveDataTransferStateChangeCallback(
    std::shared_ptr<AudioRendererDataTransferStateChangeCallback> cb)
{
    std::lock_guard<std::mutex> lock(stateChangeMutex_);
    std::vector<int32_t> callbackIds;
    for (auto it = stateChangeCallbackMap_.begin(); it != stateChangeCallbackMap_.end();) {
        if (it->second.second == cb) {
            callbackIds.push_back(it->first);
            it = stateChangeCallbackMap_.erase(it);
        } else {
            ++it;
        }
    }
 
    return callbackIds;
}
 
int32_t AudioRendererListenerStubImpl::OnDataTransferStateChange(int32_t callbackId,
    const AudioRendererDataTransferStateChangeInfo &info)
{
    std::shared_ptr<AudioRendererDataTransferStateChangeCallback> callback = nullptr;
    std::unique_lock<std::mutex> lock(stateChangeMutex_);
    auto it = stateChangeCallbackMap_.find(callbackId);
    CHECK_AND_RETURN_RET(it != stateChangeCallbackMap_.end(), SUCCESS);
    callback = stateChangeCallbackMap_[callbackId].second;
    lock.unlock();
    CHECK_AND_RETURN_RET(callback != nullptr, SUCCESS);
    callback->OnDataTransferStateChange(info);
 
    return SUCCESS;
}
 
int32_t AudioRendererListenerStubImpl::OnMuteStateChange(int32_t callbackId, int32_t uid,
    uint32_t sessionId, bool isMuted)
{
    std::shared_ptr<AudioRendererDataTransferStateChangeCallback> callback = nullptr;
    std::unique_lock<std::mutex> lock(stateChangeMutex_);
    auto it = stateChangeCallbackMap_.find(callbackId);
    CHECK_AND_RETURN_RET(it != stateChangeCallbackMap_.end(), SUCCESS);
    callback = stateChangeCallbackMap_[callbackId].second;
    lock.unlock();
    CHECK_AND_RETURN_RET(callback != nullptr, SUCCESS);
    callback->OnMuteStateChange(uid, sessionId, isMuted);
 
    return SUCCESS;
}
 
AudioRendererInfoManager *AudioRendererInfoManager::GetInstance()
{
    static AudioRendererInfoManager audioRendererInfoManager;
    return &audioRendererInfoManager;
}
 
void AudioRendererInfoManager::AudioServerDied(pid_t pid, pid_t uid)
{
    AUDIO_INFO_LOG("audio server died, will restore proxy in next call");
    lock_guard<mutex> lock(g_asProxyMutex);
    g_asProxy = nullptr;
    g_audioListener = nullptr;
}
 
int32_t AudioRendererInfoManager::RegisterRendererDataTransferCallback(const DataTransferMonitorParam &param,
    const std::shared_ptr<AudioRendererDataTransferStateChangeCallback> &callback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, ERROR_INVALID_PARAM, "callback is null");
    const sptr<IStandardAudioService> gasp = GetAudioRendererInfoManagerProxy();
    CHECK_AND_RETURN_RET_LOG(gasp != nullptr, ERROR, "Audio service unavailable.");
 
    int32_t ret = SUCCESS;
    lock_guard<mutex> lock(g_audioListenerMutex);
    if (g_audioListener == nullptr) {
        g_audioListener = new(std::nothrow) AudioRendererListenerStubImpl();
        if (g_audioListener == nullptr) {
            AUDIO_ERR_LOG("g_audioListener is null");
            return ERROR;
        }
 
        sptr<IRemoteObject> object = g_audioListener->AsObject();
        if (object == nullptr) {
            AUDIO_ERR_LOG("as object result is null");
            g_audioListener = nullptr;
            return ERROR;
        }
 
        ret = gasp->RegisterDataTransferCallback(object);
        if (ret != SUCCESS) {
            AUDIO_ERR_LOG("ret: %{public}d", ret);
            g_audioListener = nullptr;
            return ERROR_INVALID_PARAM;
        }
    }
 
    auto callbackId = g_audioListener->AddDataTransferStateChangeCallback(param, callback);
    CHECK_AND_RETURN_RET_LOG(callbackId != -1, ERROR_SYSTEM, "out of max register count");
    ret = gasp->RegisterDataTransferMonitorParam(callbackId, param);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ERROR_INVALID_PARAM, "ret: %{public}d", ret);
    return ret;
}
 
int32_t AudioRendererInfoManager::UnregisterRendererDataTransferCallback(
    const std::shared_ptr<AudioRendererDataTransferStateChangeCallback> &callback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, ERROR_INVALID_PARAM, "callback is null");
    const sptr<IStandardAudioService> gasp = GetAudioRendererInfoManagerProxy();
    CHECK_AND_RETURN_RET_LOG(gasp != nullptr, ERROR, "Audio service unavailable.");
 
    lock_guard<mutex> lock(g_audioListenerMutex);
    CHECK_AND_RETURN_RET_LOG(g_audioListener != nullptr, ERROR_INVALID_PARAM, "audio listener is null");
    auto callbackIds = g_audioListener->RemoveDataTransferStateChangeCallback(callback);
 
    for (auto callbackId : callbackIds) {
        gasp->UnregisterDataTransferMonitorParam(callbackId);
    }
 
    return SUCCESS;
}
 
int32_t AudioRendererInfoManager::GetVolumeBySessionId(const uint32_t &sessionId, float &volume)
{
    const sptr<IStandardAudioService> gasp = GetAudioRendererInfoManagerProxy();
    CHECK_AND_RETURN_RET_LOG(gasp != nullptr, ERR_INVALID_PARAM, "Audio service unavailable.");
    std::string identity = IPCSkeleton::ResetCallingIdentity();
    int32_t ret = gasp->GetVolumeBySessionId(sessionId, volume);
    IPCSkeleton::SetCallingIdentity(identity);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "failed: %{public}d", ret);
    return ret;
}
} // namespace AudioStandard
} // namespace OHOS