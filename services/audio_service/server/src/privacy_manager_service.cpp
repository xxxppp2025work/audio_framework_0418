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
#define LOG_TAG "PrivacyMgrService"
#endif

#include "privacy_manager_service.h"

#include "audio_service_log.h"
#include "privacy_kit.h"

namespace OHOS {
namespace AudioStandard {
PrivacyManagerService &PrivacyManagerService::GetInstance()
{
    static PrivacyManagerService instance;
    return instance;
}

int32_t PrivacyManagerService::StartUsingPermission(uint32_t targetTokenId, const std::string &permission) const
{
    AUDIO_INFO_LOG("StartUsingPermission tokenId:%{public}u permission:%{public}s",
        targetTokenId, permission.c_str());
    return Security::AccessToken::PrivacyKit::StartUsingPermission(targetTokenId, permission.c_str());
}

int32_t PrivacyManagerService::StopUsingPermission(uint32_t targetTokenId, const std::string &permission) const
{
    AUDIO_INFO_LOG("StopUsingPermission tokenId:%{public}u permission:%{public}s",
        targetTokenId, permission.c_str());
    return Security::AccessToken::PrivacyKit::StopUsingPermission(targetTokenId, permission.c_str());
}

int32_t PrivacyManagerService::AddPermissionUsedRecord(uint32_t targetTokenId, const std::string &permission,
    int32_t successCount, int32_t failCount) const
{
    AUDIO_INFO_LOG(
        "AddPermissionUsedRecord tokenId:%{public}u permission:%{public}s success:%{public}d fail:%{public}d",
        targetTokenId, permission.c_str(), successCount, failCount);
    return Security::AccessToken::PrivacyKit::AddPermissionUsedRecord(targetTokenId, permission.c_str(),
        successCount, failCount);
}
} // namespace AudioStandard
} // namespace OHOS
