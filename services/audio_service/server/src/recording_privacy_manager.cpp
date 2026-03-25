/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
#define LOG_TAG "RecPrivacyMgr"
#endif

#include "recording_privacy_manager.h"

#include "audio_service_log.h"
#include "privacy_error.h"
#include "privacy_manager_service.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int32_t UID_INTELLIGENT_VOICE_SA = 1042;
constexpr int32_t UID_CAAS_SA = 5527;
const std::unordered_set<int32_t> TRACE_VERIFY_UIDS = {
    UID_INTELLIGENT_VOICE_SA,
    UID_CAAS_SA,
};
} // namespace

RecordingPrivacyManager &RecordingPrivacyManager::GetInstance()
{
    static RecordingPrivacyManager instance;
    return instance;
}

bool RecordingPrivacyManager::AddSessionLocked(uint32_t tokenId, uint32_t sessionId, bool &isFirstSession)
{
    auto &sessions = tokenToSessionMap_[tokenId];
    auto [_, inserted] = sessions.insert(sessionId);
    if (!inserted) {
        AUDIO_WARNING_LOG("session already started. tokenId:%{public}u sessionId:%{public}u", tokenId, sessionId);
    }
    isFirstSession = sessions.size() == 1;
    return inserted;
}

void RecordingPrivacyManager::RemoveSessionLocked(uint32_t tokenId, uint32_t sessionId, bool &isLastSession)
{
    auto it = tokenToSessionMap_.find(tokenId);
    if (it == tokenToSessionMap_.end()) {
        isLastSession = false;
        return;
    }
    it->second.erase(sessionId);
    isLastSession = it->second.empty();
    if (isLastSession) {
        tokenToSessionMap_.erase(it);
    }
}

uint32_t RecordingPrivacyManager::GetTargetTokenId(const AudioProcessConfig &config) const
{
    return config.appInfo.appTokenId;
}

bool RecordingPrivacyManager::StartUsingMicPermission(uint32_t tokenId, bool isFirstSession)
{
    if (!isFirstSession) {
        return true;
    }
    int32_t res = PrivacyManagerService::GetInstance().StartUsingPermission(tokenId, MICROPHONE_PERMISSION);
    if (res == 0 || res == Security::AccessToken::ERR_PERMISSION_ALREADY_START_USING) {
        return true;
    }
    AUDIO_ERR_LOG("StartUsingPermission failed tokenId:%{public}u, error:%{public}d", tokenId, res);
    return false;
}

bool RecordingPrivacyManager::AddMicUsedRecord(uint32_t tokenId)
{
    int32_t res = PrivacyManagerService::GetInstance().AddPermissionUsedRecord(tokenId, MICROPHONE_PERMISSION, 1, 0);
    if (res == 0) {
        return true;
    }
    AUDIO_ERR_LOG("AddPermissionUsedRecord failed tokenId:%{public}u, error:%{public}d", tokenId, res);
    return false;
}

void RecordingPrivacyManager::RollbackSession(uint32_t tokenId, uint32_t sessionId, bool isFirstSession)
{
    bool isLastSession = false;
    {
        std::lock_guard<std::mutex> lock(lock_);
        RemoveSessionLocked(tokenId, sessionId, isLastSession);
    }
    if (isFirstSession && isLastSession) {
        (void)PrivacyManagerService::GetInstance().StopUsingPermission(tokenId, MICROPHONE_PERMISSION);
    }
}

void RecordingPrivacyManager::LogSaVerifyIfNeeded(const AudioProcessConfig &config,
    uint32_t tokenId, uint32_t sessionId) const
{
    if (TRACE_VERIFY_UIDS.count(config.callerUid) == 0) {
        return;
    }
    AUDIO_INFO_LOG("SA trigger privacy verify, callerUid:%{public}d tokenId:%{public}u sessionId:%{public}u",
        config.callerUid, tokenId, sessionId);
}

bool RecordingPrivacyManager::StartRecord(const AudioProcessConfig &config, uint32_t sessionId)
{
    uint32_t tokenId = GetTargetTokenId(config);
    if (tokenId == 0) {
        AUDIO_ERR_LOG("invalid appTokenId, callerUid:%{public}d sessionId:%{public}u", config.callerUid, sessionId);
        return false;
    }

    bool inserted = false;
    bool isFirstSession = false;
    {
        std::lock_guard<std::mutex> lock(lock_);
        inserted = AddSessionLocked(tokenId, sessionId, isFirstSession);
    }
    if (!inserted) {
        return true;
    }

    if (!StartUsingMicPermission(tokenId, isFirstSession)) {
        RollbackSession(tokenId, sessionId, isFirstSession);
        return false;
    }
    if (!AddMicUsedRecord(tokenId)) {
        RollbackSession(tokenId, sessionId, isFirstSession);
        return false;
    }
    LogSaVerifyIfNeeded(config, tokenId, sessionId);
    return true;
}

void RecordingPrivacyManager::StopRecord(const AudioProcessConfig &config, uint32_t sessionId)
{
    uint32_t tokenId = GetTargetTokenId(config);
    if (tokenId == 0) {
        return;
    }
    bool isLastSession = false;
    {
        std::lock_guard<std::mutex> lock(lock_);
        RemoveSessionLocked(tokenId, sessionId, isLastSession);
    }
    if (!isLastSession) {
        return;
    }
    int32_t res = PrivacyManagerService::GetInstance().StopUsingPermission(tokenId, MICROPHONE_PERMISSION);
    if (res != 0) {
        AUDIO_ERR_LOG("StopUsingPermission failed tokenId:%{public}u, error:%{public}d", tokenId, res);
    }
}
} // namespace AudioStandard
} // namespace OHOS
