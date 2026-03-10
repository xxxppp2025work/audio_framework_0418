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

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "audio_op.h"
#include "audio_tool.h"

namespace OHOS::AudioStandard::AudioTool {
using namespace std;

static string GenHelpMsg()
{
    return "\t\tThis operation helps to dump the help messages.";
}

static int Exec(map<string, vector<string>> &mapArgToVal)
{
    stringstream ss;
    auto &&allOps = AudioOp::GetAllOperations();
    ss << "Usage: audio_tool <SubCommand> [OPTION]... [ARG]..." << endl;
    ss << endl;
    ss << "Available subcommands:" << endl;
    for (size_t i = 0; i < allOps.size(); ++i) {
        auto desc = allOps[i].GetDescriptor();

        ss << "  " << allOps[i].GetName();

        if (desc.funcGenHelpMsg) {
            ss << desc.funcGenHelpMsg() << endl;
        }
        if (i != allOps.size() - 1) {
            ss << endl;
        }
    }
    printf("%s", ss.str().c_str());
    return 0;
}

bool HelpRegister()
{
    return AudioOp::Register(AudioOp{ AudioOp::Descriptor {
        .opName = {"help"},
        .funcGenHelpMsg = GenHelpMsg,
        .funcExec = Exec,
    } });
}
}
