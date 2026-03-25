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

#ifndef PRIVACY_MANAGER_SERVICE_H
#define PRIVACY_MANAGER_SERVICE_H

#include <cstdint>
#include <string>

namespace OHOS {
namespace AudioStandard {
class PrivacyManagerService {
public:
    static PrivacyManagerService &GetInstance();
    int32_t StartUsingPermission(uint32_t targetTokenId, const std::string &permission) const;
    int32_t StopUsingPermission(uint32_t targetTokenId, const std::string &permission) const;
    int32_t AddPermissionUsedRecord(uint32_t targetTokenId, const std::string &permission,
        int32_t successCount, int32_t failCount) const;

private:
    PrivacyManagerService() = default;
    ~PrivacyManagerService() = default;
    PrivacyManagerService(const PrivacyManagerService &) = delete;
    PrivacyManagerService &operator=(const PrivacyManagerService &) = delete;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // PRIVACY_MANAGER_SERVICE_H
