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

#ifndef OHOS_AUDIO_TOOL_AUDIO_OP_H
#define OHOS_AUDIO_TOOL_AUDIO_OP_H

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace OHOS::AudioStandard::AudioTool {
class AudioOp {
public:
    using CRefVStrView = const std::vector<std::string_view> &;
    struct CmdInfo {
        std::string paramName;
        bool repeatable = false;
    };

    struct Descriptor {
        std::vector<std::string_view> opName;
        std::vector<CmdInfo> argList;
        std::function<std::string()> funcGenHelpMsg;
        std::function<int(std::map<std::string, std::vector<std::string>> &args)> funcExec;
    };

    explicit AudioOp(Descriptor &&desc) : desc_(std::move(desc)) {}

    const std::string GetName() const;

    const std::vector<CmdInfo> GetParams() const
    {
        return desc_.argList;
    }

    const Descriptor &GetDescriptor() const
    {
        return desc_;
    }

    static const std::vector<AudioOp> &GetAllOperations()
    {
        return AudioOp::opsAvailable_;
    }

    static bool Register(AudioOp &&op);

    bool TryMatch(CRefVStrView op) const;

    int Execute(std::map<std::string, std::vector<std::string>> mapArg) const;

private:
    Descriptor desc_;
    static inline std::vector<AudioOp> opsAvailable_;
};
}

#endif
