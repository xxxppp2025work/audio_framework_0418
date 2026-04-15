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
#define LOG_TAG "OfflineStreamInServer"
#endif

#include "offline_stream_in_server.h"
#include "audio_fault_code.h"
#include "audio_service_log.h"
#include "audio_errors.h"
#include "audio_utils.h"
#include "server_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
namespace {
static const std::string OFFLINE_SERVER_BUFFER_IN = "offline_server_buffer_in";
static const std::string OFFLINE_SERVER_BUFFER_OUT = "offline_server_buffer_out";
static constexpr int32_t MAXIMUM_BUFFER_SIZE = 1000000; // 1,000,000

inline int32_t ReturnOfflineStreamFault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "OfflineStreamInServer");
}

template<typename T>
inline T ReturnOfflineStreamFaultDefault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const T &defaultValue, const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnDefault<T>(faultCode, errCode, funcName, defaultValue, extraInfo,
        "OfflineStreamInServer");
}
}
// static method
sptr<OfflineStreamInServer> OfflineStreamInServer::GetOfflineStream(int32_t &errCode)
{
    sptr<OfflineStreamInServer> streamInServer = sptr<OfflineStreamInServer>::MakeSptr();
    if (!streamInServer) {
        return ReturnOfflineStreamFaultDefault<sptr<OfflineStreamInServer>>(AudioFaultCode::CTRL_CREATE_DEPENDENCY_NULL,
            errCode, __FUNCTION__, nullptr, "Create OfflineStream failed");
    }
    return streamInServer;
}

// static method
#ifdef FEATURE_OFFLINE_EFFECT
int32_t OfflineStreamInServer::GetOfflineAudioEffectChains(std::vector<std::string> &effectChains)
{
    return OfflineAudioEffectServerChain::GetOfflineAudioEffectChains(effectChains);
}

int32_t OfflineStreamInServer::CreateOfflineEffectChain(const std::string &chainName)
{
    std::lock_guard<std::mutex> lock(offlineChainMutex_);
    effectChain_ = std::make_shared<OfflineAudioEffectServerChain>(chainName);
    return effectChain_->Create();
}

int32_t OfflineStreamInServer::ConfigureOfflineEffectChain(const AudioStreamInfo &inInfo,
    const AudioStreamInfo &outInfo)
{
    if (CheckSupportedParams(inInfo) != SUCCESS) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "inInfo do not support");
    }
    if (CheckSupportedParams(outInfo) != SUCCESS) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "outInfo do not support");
    }
    std::lock_guard<std::mutex> lock(offlineChainMutex_);
    if (!effectChain_) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL, ERR_ILLEGAL_STATE, __FUNCTION__,
            "effectChain not init");
    }
    return effectChain_->SetConfig(inInfo, outInfo);
}

int32_t OfflineStreamInServer::SetParamOfflineEffectChain(const std::vector<uint8_t> &param)
{
    std::lock_guard<std::mutex> lock(offlineChainMutex_);
    if (!effectChain_) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL, ERR_ILLEGAL_STATE, __FUNCTION__,
            "effectChain not init");
    }
    return effectChain_->SetParam(param);
}

int32_t OfflineStreamInServer::PrepareOfflineEffectChain(std::shared_ptr<AudioSharedMemory> &inBuffer,
    std::shared_ptr<AudioSharedMemory> &outBuffer)
{
    std::lock_guard<std::mutex> lock(offlineChainMutex_);
    if (!effectChain_) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL, ERR_ILLEGAL_STATE, __FUNCTION__,
            "effectChain not init");
    }
    if (serverBufferIn_ == nullptr || serverBufferOut_ == nullptr) {
        uint32_t inSize = 0;
        uint32_t outSize = 0;
        effectChain_->GetEffectBufferSize(inSize, outSize);
        if (AllocSharedMemory(inSize, outSize) != SUCCESS) {
            return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ERR_OPERATION_FAILED,
                __FUNCTION__, "AllocSharedMemory failed");
        }
    }
    inBuffer = serverBufferIn_;
    outBuffer = serverBufferOut_;
    return effectChain_->Prepare(serverBufferIn_, serverBufferOut_);
}

int32_t OfflineStreamInServer::ProcessOfflineEffectChain(uint32_t inSize, uint32_t outSize)
{
    std::lock_guard<std::mutex> lock(offlineChainMutex_);
    if (!effectChain_) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL, ERR_ILLEGAL_STATE, __FUNCTION__,
            "effectChain not init");
    }
    return effectChain_->Process(inSize, outSize);
}

int32_t OfflineStreamInServer::ReleaseOfflineEffectChain()
{
    std::lock_guard<std::mutex> lock(offlineChainMutex_);
    if (!effectChain_) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL, ERR_ILLEGAL_STATE, __FUNCTION__,
            "effectChain not init");
    }
    effectChain_->Release();
    return SUCCESS;
}
#endif

int32_t OfflineStreamInServer::AllocSharedMemory(uint32_t inSize, uint32_t outSize)
{
    if (inSize >= MAXIMUM_BUFFER_SIZE || outSize >= MAXIMUM_BUFFER_SIZE) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "buffer size out of range");
    }
    serverBufferIn_ = AudioSharedMemory::CreateFromLocal(inSize, OFFLINE_SERVER_BUFFER_IN);
    if (serverBufferIn_ == nullptr) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
            "serverBufferIn_ mmap failed");
    }
    serverBufferOut_ = AudioSharedMemory::CreateFromLocal(outSize, OFFLINE_SERVER_BUFFER_OUT);
    if (serverBufferOut_ == nullptr) {
        return ReturnOfflineStreamFault(AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL, ERR_OPERATION_FAILED, __FUNCTION__,
            "serverBufferOut_ mmap failed");
    }
    return SUCCESS;
}
} // namespace AudioStandard
} // namespace OHOS
