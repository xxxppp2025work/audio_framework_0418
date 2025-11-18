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

#include "audio_engine_manager.h"

#include "audio_common_log.h"
#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {

static sptr<IStandardAudioService> AudioEngineClientManager::gServerProxy = nullptr;
static sptr<IAudioEngineCallbackHandle> AudioEngineClientManager::gCallbackHandle = nullptr;
static std::mutex AudioEngineClientManager::gServerProxyLock;

static sptr<IStandardAudioService> GetAudioServiceProxy()
{
    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    CHECK_AND_RETURN_RET_LOG(samgr != nullptr, nullptr, "get samgr failed");

    // Use block mode to handle server not starting case
    sptr<IRemoteObject> object = samgr->GetSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID);
    CHECK_AND_RETURN_RET_LOG(object != nullptr, nullptr, "get audio sa remote object failed");

    sptr<IStandardAudioService> proxy = iface_cast<IStandardAudioService>(object);
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, nullptr, "cast interface failed");
    return proxy;
}

const sptr<IStandardAudioService> AudioEngineClientManager::InitAndGetAudioServiceProxy()
{
    sptr<IStandardAudioService> proxy = nullptr;
    {
        std::lock_guard<std::mutex> lock(gServerProxyLock);

        // TODO: check binder valid, if invalid, reset proxy
        // if (isbinderalive) ...

        if (gServerProxy == nullptr) {
            proxy = GetAudioServiceProxy();
            CHECK_AND_RETURN_RET(proxy != nullptr, nullptr);

            sptr<IRemoteObject> object = proxy->AsObject();
            // TODO: AddDeathRecipient here

            if (gCallbackHandle != nullptr) {
                gCallbackHandle = new AudioEngineCallbackHandle();
            }
            proxy->RegisterCallbackHandle(gCallbackHandle);

            // Update global variable after all error cases
            gServerProxy = proxy;
        }
        proxy = gServerProxy;
    }
    return proxy;
}

int32_t AudioEngineClientManager::GetCurrentOutputPipeChangeInfos(
    std::vector<std::shared_ptr<AudioOutputPipeInfo>> &pipeChangeInfos)
{
    const sptr<IStandardAudioService> proxy = GetAudioServiceProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_IPC, "can not get audio proxy");

    int32_t status = SUCCESS;
    Errcode err = proxy->GetCurrentOutputPipeChangeInfos(pipeChangeInfos, status);
    CHECK_AND_RETURN_RET_LOG(err != NO_ERROR, ERR_IPC, "ipc call failed");
    return status;
}

int32_t AudioEngineClientManager::RegisterOutputPipeChangeCallback(std::shared_ptr<AudioOutputPipeCallback> &callback)
{
    const sptr<IStandardAudioService> proxy = GetAudioServiceProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_IPC, "can not get audio proxy");

    sptr<AudioEngineCallbackHandle> handle = GetCallbackHandle();
    CHECK_AND_RETURN_RET_LOG(handle != nullptr, ERR_INIT_FAILED, "callback handle invalid");
    bool needUpdate = handle->AddOutputPipeChangeCallback(callback);
    if (needUpdate) {
        proxy->SetCallbackHandleEnable(CALLBACK_OUTPUT_PIPE_CHANGE, true);
    }
    return SUCCESS;
}

int32_t AudioEngineClientManager::UnregisterOutputPipeChangeCallback(std::shared_ptr<AudioOutputPipeCallback> &callback)
{
    const sptr<IStandardAudioService> proxy = GetAudioServiceProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_IPC, "can not get audio proxy");

    sptr<AudioEngineCallbackHandle> handle = GetCallbackHandle();
    CHECK_AND_RETURN_RET_LOG(handle != nullptr, ERR_INIT_FAILED, "callback handle invalid");
    bool needUpdate = handle->RemoveOutputPipeChangeCallback(callback);
    if (needUpdate) {
        proxy->SetCallbackHandleEnable(CALLBACK_OUTPUT_PIPE_CHANGE, false);
    }
    return SUCCESS;
}

} // namespace AudioStandard
} // namespace OHOS
