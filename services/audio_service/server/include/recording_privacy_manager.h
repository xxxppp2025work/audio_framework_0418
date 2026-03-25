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

#ifndef RECORDING_PRIVACY_MANAGER_H
#define RECORDING_PRIVACY_MANAGER_H

#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

#include "audio_info.h"
#include "audio_process_config.h"

namespace OHOS {
namespace AudioStandard {
class RecordingPrivacyManager {
public:
    static RecordingPrivacyManager &GetInstance();
    bool StartRecord(const AudioProcessConfig &config, uint32_t sessionId);
    void StopRecord(const AudioProcessConfig &config, uint32_t sessionId);

private:
    uint32_t GetTargetTokenId(const AudioProcessConfig &config) const;
    bool AddSessionLocked(uint32_t tokenId, uint32_t sessionId, bool &isFirstSession);
    void RemoveSessionLocked(uint32_t tokenId, uint32_t sessionId, bool &isLastSession);
    void RollbackSession(uint32_t tokenId, uint32_t sessionId, bool isFirstSession);
    bool StartUsingMicPermission(uint32_t tokenId, bool isFirstSession);
    bool AddMicUsedRecord(uint32_t tokenId);
    void LogSaVerifyIfNeeded(const AudioProcessConfig &config, uint32_t tokenId, uint32_t sessionId) const;

private:
    std::mutex lock_;
    std::unordered_map<uint32_t, std::unordered_set<uint32_t>> tokenToSessionMap_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // RECORDING_PRIVACY_MANAGER_H
