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

#ifndef AUDIO_TOOL_H
#define AUDIO_TOOL_H

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace OHOS {
namespace AudioStandard {
class AudioSystemManager;
}
}

namespace OHOS {
namespace Multimedia {
namespace AudioTool {

using CRefVStrView = const std::vector<std::string_view> &;

struct CmdInfo {
    std::string paramName;
    bool repeatable = false;
};

struct OpDesc {
    std::vector<std::string> opName;
    std::vector<CmdInfo> params;
    std::function<int(const std::map<std::string, std::vector<std::string>> &)> funcExec;
    
    OpDesc() = default;
    OpDesc(std::vector<std::string> names, std::vector<CmdInfo> p, 
            std::function<int(const std::map<std::string, std::vector<std::string>> &)> func)
        : opName(std::move(names)), params(std::move(p)), funcExec(std::move(func)) {}
};

class ToolsOp {
public:
    ToolsOp(const OpDesc &desc) : desc_(desc) {}
    ToolsOp(OpDesc &&desc) : desc_(std::move(desc)) {}

    std::string GetName() const;
    bool TryMatch(CRefVStrView op) const;
    int Execute(std::map<std::string, std::vector<std::string>> mapArg) const;
    std::vector<CmdInfo> GetParams() const { return desc_.params; }

    static bool Register(ToolsOp &&op);
    static const std::vector<ToolsOp> &GetAllOperations() { return opsAvailable_; }

private:
    OpDesc desc_;
    static std::vector<ToolsOp> opsAvailable_;
};

void HelpRegister();
void VolumeRegister();
void MuteRegister();
void DeviceRegister();
void MicRegister();
void RingerRegister();
void ParamRegister();

std::string VolumeTypeToString(int32_t volumeType);
std::string DeviceTypeToString(int32_t deviceType);
std::string DeviceRoleToString(int32_t deviceRole);

} // namespace AudioTool
} // namespace Multimedia
} // namespace OHOS

#endif // AUDIO_TOOL_H
