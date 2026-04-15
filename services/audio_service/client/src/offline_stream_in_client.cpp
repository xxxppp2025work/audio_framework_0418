/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#define LOG_TAG "OfflineStreamInClient"
#endif

#include "offline_stream_in_client.h"
#include <mutex>

#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "system_ability_definition.h"
#include "audio_service_log.h"
#include "audio_errors.h"
#include "istandard_audio_service.h"
#include "client_fault_reporter.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {
namespace {
mutex g_audioServerProxyMutex;
static const sptr<IStandardAudioService> GetAudioServerProxy()
{
    AUDIO_DEBUG_LOG("[Policy Service] Start get audio policy service proxy.");
    std::lock_guard<std::mutex> lock(g_audioServerProxyMutex);
    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    CHECK_AND_RETURN_RET_LOG(samgr != nullptr, ReportClientFaultAndReturnDefault<sptr<IStandardAudioService>>(
        AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE, ERR_OPERATION_FAILED, __FUNCTION__, nullptr,
        "[Policy Service] Get samgr failed"), "[Policy Service] Get samgr failed.");

    sptr<IRemoteObject> object = samgr->GetSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID);
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ReportClientFaultAndReturnDefault<sptr<IStandardAudioService>>(
        AudioFaultCode::CTRL_QUERY_DEPENDENCY_NULL, ERR_OPERATION_FAILED, __FUNCTION__, nullptr,
        "[Policy Service] audio service remote object is NULL"),
        "[Policy Service] audio service remote object is NULL.");

    sptr<IStandardAudioService> gsp = iface_cast<IStandardAudioService>(object);
    CHECK_AND_RETURN_RET_LOG(gsp != nullptr, ReportClientFaultAndReturnDefault<sptr<IStandardAudioService>>(
        AudioFaultCode::CTRL_QUERY_RESULT_INVALID, ERR_OPERATION_FAILED, __FUNCTION__, nullptr,
        "[Policy Service] init gsp is NULL"),
        "[Policy Service] init gsp is NULL.");
    return gsp;
}
}

shared_ptr<OfflineStreamInClient> OfflineStreamInClient::Create()
{
    sptr<IStandardAudioService> gasp = GetAudioServerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReportClientFaultAndReturnDefault<std::shared_ptr<OfflineStreamInClient>>(
        AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE, ERR_OPERATION_FAILED, __FUNCTION__, nullptr,
        "Create failed, can not get service"));
    int32_t errCode = 0;
    sptr<IRemoteObject> ipcProxy;
    gasp->CreateIpcOfflineStream(errCode, ipcProxy);
    CHECK_AND_RETURN_RET(errCode == 0, ReportClientFaultAndReturnDefault<std::shared_ptr<OfflineStreamInClient>>(
        AudioFaultCode::CTRL_CREATE_EXECUTE_FAIL, errCode, __FUNCTION__, nullptr, "Create offline stream failed"));
    CHECK_AND_RETURN_RET(ipcProxy != nullptr,
        ReportClientFaultAndReturnDefault<std::shared_ptr<OfflineStreamInClient>>(
            AudioFaultCode::CTRL_CREATE_DEPENDENCY_NULL, ERR_OPERATION_FAILED, __FUNCTION__, nullptr,
            "Create failed with null ipcProxy"));
    sptr<IIpcOfflineStream> iOfflineStreamProxy = iface_cast<IIpcOfflineStream>(ipcProxy);
    CHECK_AND_RETURN_RET(iOfflineStreamProxy != nullptr,
        ReportClientFaultAndReturnDefault<std::shared_ptr<OfflineStreamInClient>>(
            AudioFaultCode::CTRL_CREATE_RESULT_INVALID, ERR_OPERATION_FAILED, __FUNCTION__, nullptr,
            "Create failed when iface_cast"));
    shared_ptr<OfflineStreamInClient> stream = make_shared<OfflineStreamInClient>(iOfflineStreamProxy);
    return stream;
}

int32_t OfflineStreamInClient::GetOfflineAudioEffectChains(std::vector<std::string> &effectChains)
{
    sptr<IStandardAudioService> gasp = GetAudioServerProxy();
    CHECK_AND_RETURN_RET(gasp != nullptr, ReturnClientFault(AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE,
        ERR_OPERATION_FAILED, __FUNCTION__, "GetOfflineAudioEffectChains: service unavailable"));
    int32_t ret = gasp->GetOfflineAudioEffectChains(effectChains);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ReturnClientFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL,
        ret, __FUNCTION__, "GetOfflineAudioEffectChains failed"));
    return ret;
}

OfflineStreamInClient::OfflineStreamInClient(const sptr<IIpcOfflineStream> &ipcProxy) : streamProxy_(ipcProxy) {}

#ifdef FEATURE_OFFLINE_EFFECT
int32_t OfflineStreamInClient::CreateOfflineEffectChain(const std::string &effectName)
{
    CHECK_AND_RETURN_RET(streamProxy_ != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CREATE_DEPENDENCY_NULL,
        ERR_OPERATION_FAILED, __FUNCTION__, "Create failed with null ipcProxy."));
    return streamProxy_->CreateOfflineEffectChain(effectName);
}

int32_t OfflineStreamInClient::ConfigureOfflineEffectChain(const AudioStreamInfo &inInfo,
    const AudioStreamInfo &outInfo)
{
    CHECK_AND_RETURN_RET(streamProxy_ != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_OPERATION_FAILED, __FUNCTION__, "Configure failed with null ipcProxy."));
    return streamProxy_->ConfigureOfflineEffectChain(inInfo, outInfo);
}

int32_t OfflineStreamInClient::SetParamOfflineEffectChain(const std::vector<uint8_t> &param)
{
    CHECK_AND_RETURN_RET(streamProxy_ != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_OPERATION_FAILED, __FUNCTION__, "Set parameter failed with null ipcProxy."));
    return streamProxy_->SetParamOfflineEffectChain(param);
}

int32_t OfflineStreamInClient::PrepareOfflineEffectChain(std::shared_ptr<AudioSharedMemory> &clientInBuffer,
    std::shared_ptr<AudioSharedMemory> &clientOutBuffer)
{
    CHECK_AND_RETURN_RET(streamProxy_ != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CREATE_DEPENDENCY_NULL,
        ERR_OPERATION_FAILED, __FUNCTION__, "Prepare failed with null ipcProxy."));
    return streamProxy_->PrepareOfflineEffectChain(clientInBuffer, clientOutBuffer);
}

int32_t OfflineStreamInClient::ProcessOfflineEffectChain(uint32_t inputSize, uint32_t outputSize)
{
    CHECK_AND_RETURN_RET(streamProxy_ != nullptr, ReturnClientFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL,
        ERR_OPERATION_FAILED, __FUNCTION__, "Process failed with null ipcProxy."));
    return streamProxy_->ProcessOfflineEffectChain(inputSize, outputSize);
}

void OfflineStreamInClient::ReleaseOfflineEffectChain()
{
    CHECK_AND_RETURN_LOG(streamProxy_ != nullptr, "Release failed with null ipcProxy.");
    streamProxy_->ReleaseOfflineEffectChain();
}
#endif
} // namespace AudioStandard
} // namespace OHOS
