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

#include "audio_op.h"

namespace OHOS::AudioStandard::AudioTool {
const std::string AudioOp::GetName() const
{
    std::string name;
    for (size_t i = 0; i < desc_.opName.size(); ++i) {
        if (i > 0) {
            name += " ";
        }
        name += desc_.opName[i];
    }
    return name;
}

bool AudioOp::Register(AudioOp &&op)
{
    opsAvailable_.emplace_back(std::move(op));
    return true;
}

bool AudioOp::TryMatch(CRefVStrView op) const
{
    if (op.size() != desc_.opName.size()) {
        return false;
    }
    for (size_t i = 0; i < op.size(); ++i) {
        if (op[i] != desc_.opName[i]) {
            return false;
        }
    }
    return true;
}

int AudioOp::Execute(std::map<std::string, std::vector<std::string>> mapArg) const
{
    return desc_.funcExec(mapArg);
}
}
