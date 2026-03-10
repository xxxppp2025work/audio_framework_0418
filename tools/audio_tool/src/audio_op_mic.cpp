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
#include <map>

#include "audio_op.h"
#include "audio_tool.h"
#include "audio_system_manager.h"
#include "audio_errors.h"

namespace OHOS::AudioStandard::AudioTool {
using namespace std;

static string GenGetMicMuteHelpMsg()
{
    stringstream ss;
    ss << "\t\tGet the mute status of microphone." << endl;
    ss << "\t\tExamples:" << endl;
    ss << "\t\t  audio_tool get-mic-mute" << endl;
    return ss.str();
}

static int ExecGetMicMute(map<string, vector<string>> &mapArgToVal)
{
    AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();
    bool isMute = audioMgr->IsMicrophoneMute();
    
    cout << "Microphone mute status: " << (isMute ? "Muted" : "Unmuted") << endl;
    return 0;
}

static string GenSetMicMuteHelpMsg()
{
    stringstream ss;
    ss << "\t\tSet the mute status of microphone." << endl;
    ss << "\t\tParameters:" << endl;
    ss << "\t\t  --mute: Mute status (true/false)" << endl;
    ss << "\t\tExamples:" << endl;
    ss << "\t\t  audio_tool set-mic-mute --mute true" << endl;
    ss << "\t\t  audio_tool set-mic-mute --mute false" << endl;
    return ss.str();
}

static int ExecSetMicMute(map<string, vector<string>> &mapArgToVal)
{
    auto muteIt = mapArgToVal.find("mute");
    if (muteIt == mapArgToVal.end() || muteIt->second.empty()) {
        cerr << "Error: --mute parameter is required" << endl;
        return 1;
    }

    string muteStr = muteIt->second[0];
    bool mute = (muteStr == "true" || muteStr == "1");
    
    AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();
    int32_t result = audioMgr->SetMicrophoneMute(mute);
    
    if (result != SUCCESS) {
        cerr << "Error: Failed to set microphone mute status, error code: " << result << endl;
        return 1;
    }
    
    cout << "Microphone mute status set successfully" << endl;
    return 0;
}

bool MicRegister()
{
    bool ret = true;
    ret &= AudioOp::Register(AudioOp{ AudioOp::Descriptor {
        .opName = {"get-mic-mute"},
        .funcGenHelpMsg = GenGetMicMuteHelpMsg,
        .funcExec = ExecGetMicMute,
    } });
    
    ret &= AudioOp::Register(AudioOp{ AudioOp::Descriptor {
        .opName = {"set-mic-mute"},
        .argList = {{"mute", false}},
        .funcGenHelpMsg = GenSetMicMuteHelpMsg,
        .funcExec = ExecSetMicMute,
    } });
    
    return ret;
}
}
