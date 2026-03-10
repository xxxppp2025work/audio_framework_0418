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

namespace OHOS::AudioStandard::AudioTool
{
    using namespace std;

    static string GenGetVolumeHelpMsg()
    {
        stringstream ss;
        ss << "\t\tGet the volume of specified stream type." << endl;
        ss << "\t\tParameters:" << endl;
        ss << "\t\t  --volume-type: Volume type (RINGTONE/MEDIA/VOICE_CALL/VOICE_ASSISTANT/ALARM/ACCESSIBILITY/ULTRASONIC)" << endl;
        ss << "\t\tExamples:" << endl;
        ss << "\t\t  audio_tool get-volume --volume-type MEDIA" << endl;
        return ss.str();
    }

    static int ExecGetVolume(map<string, vector<string>> &mapArgToVal)
    {
        auto it = mapArgToVal.find("volume-type");
        if (it == mapArgToVal.end() || it->second.empty())
        {
            cerr << "Error: --volume-type parameter is required" << endl;
            return 1;
        }

        string volumeTypeStr = it->second[0];
        AudioVolumeType volumeType = STREAM_TYPE_MAX;

        if (volumeTypeStr == "RINGTONE")
        {
            volumeType = STREAM_RING;
        }
        else if (volumeTypeStr == "MEDIA")
        {
            volumeType = STREAM_MUSIC;
        }
        else if (volumeTypeStr == "VOICE_CALL")
        {
            volumeType = STREAM_VOICE_CALL;
        }
        else if (volumeTypeStr == "VOICE_ASSISTANT")
        {
            volumeType = STREAM_VOICE_ASSISTANT;
        }
        else if (volumeTypeStr == "ALARM")
        {
            volumeType = STREAM_ALARM;
        }
        else if (volumeTypeStr == "ACCESSIBILITY")
        {
            volumeType = STREAM_ACCESSIBILITY;
        }
        else if (volumeTypeStr == "ULTRASONIC")
        {
            volumeType = STREAM_ULTRASONIC;
        }
        else
        {
            cerr << "Error: Invalid volume type: " << volumeTypeStr << endl;
            return 1;
        }

        AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();
        int32_t volume = audioMgr->GetVolume(volumeType);

        if (volume < 0)
        {
            cerr << "Error: Failed to get volume" << endl;
            return 1;
        }

        cout << "Volume: " << volume << endl;
        return 0;
    }

    static string GenSetVolumeHelpMsg()
    {
        stringstream ss;
        ss << "\t\tSet the volume of specified stream type." << endl;
        ss << "\t\tParameters:" << endl;
        ss << "\t\t  --volume-type: Volume type (RINGTONE/MEDIA/VOICE_CALL/VOICE_ASSISTANT/ALARM/ACCESSIBILITY/ULTRASONIC)" << endl;
        ss << "\t\t  --volume: Volume level (0-15)" << endl;
        ss << "\t\tExamples:" << endl;
        ss << "\t\t  audio_tool set-volume --volume-type MEDIA --volume 10" << endl;
        return ss.str();
    }

    static int ExecSetVolume(map<string, vector<string>> &mapArgToVal)
    {
        auto typeIt = mapArgToVal.find("volume-type");
        if (typeIt == mapArgToVal.end() || typeIt->second.empty())
        {
            cerr << "Error: --volume-type parameter is required" << endl;
            return 1;
        }

        auto volIt = mapArgToVal.find("volume");
        if (volIt == mapArgToVal.end() || volIt->second.empty())
        {
            cerr << "Error: --volume parameter is required" << endl;
            return 1;
        }

        string volumeTypeStr = typeIt->second[0];
        AudioVolumeType volumeType = STREAM_TYPE_MAX;

        if (volumeTypeStr == "RINGTONE")
        {
            volumeType = STREAM_RING;
        }
        else if (volumeTypeStr == "MEDIA")
        {
            volumeType = STREAM_MUSIC;
        }
        else if (volumeTypeStr == "VOICE_CALL")
        {
            volumeType = STREAM_VOICE_CALL;
        }
        else if (volumeTypeStr == "VOICE_ASSISTANT")
        {
            volumeType = STREAM_VOICE_ASSISTANT;
        }
        else if (volumeTypeStr == "ALARM")
        {
            volumeType = STREAM_ALARM;
        }
        else if (volumeTypeStr == "ACCESSIBILITY")
        {
            volumeType = STREAM_ACCESSIBILITY;
        }
        else if (volumeTypeStr == "ULTRASONIC")
        {
            volumeType = STREAM_ULTRASONIC;
        }
        else
        {
            cerr << "Error: Invalid volume type: " << volumeTypeStr << endl;
            return 1;
        }

        int32_t volume = atoi(volIt->second[0].c_str());
        AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();
        int32_t result = audioMgr->SetVolume(volumeType, volume);

        if (result != SUCCESS)
        {
            cerr << "Error: Failed to set volume, error code: " << result << endl;
            return 1;
        }

        cout << "Volume set successfully" << endl;
        return 0;
    }

    static string GenGetMaxVolumeHelpMsg()
    {
        stringstream ss;
        ss << "\t\tGet the max volume of specified stream type." << endl;
        ss << "\t\tParameters:" << endl;
        ss << "\t\t  --volume-type: Volume type (RINGTONE/MEDIA/VOICE_CALL/VOICE_ASSISTANT/ALARM/ACCESSIBILITY/ULTRASONIC)" << endl;
        ss << "\t\tExamples:" << endl;
        ss << "\t\t  audio_tool get-max-volume --volume-type MEDIA" << endl;
        return ss.str();
    }

    static int ExecGetMaxVolume(map<string, vector<string>> &mapArgToVal)
    {
        auto it = mapArgToVal.find("volume-type");
        if (it == mapArgToVal.end() || it->second.empty())
        {
            cerr << "Error: --volume-type parameter is required" << endl;
            return 1;
        }

        string volumeTypeStr = it->second[0];
        AudioVolumeType volumeType = STREAM_TYPE_MAX;

        if (volumeTypeStr == "RINGTONE")
        {
            volumeType = STREAM_RING;
        }
        else if (volumeTypeStr == "MEDIA")
        {
            volumeType = STREAM_MUSIC;
        }
        else if (volumeTypeStr == "VOICE_CALL")
        {
            volumeType = STREAM_VOICE_CALL;
        }
        else if (volumeTypeStr == "VOICE_ASSISTANT")
        {
            volumeType = STREAM_VOICE_ASSISTANT;
        }
        else if (volumeTypeStr == "ALARM")
        {
            volumeType = STREAM_ALARM;
        }
        else if (volumeTypeStr == "ACCESSIBILITY")
        {
            volumeType = STREAM_ACCESSIBILITY;
        }
        else if (volumeTypeStr == "ULTRASONIC")
        {
            volumeType = STREAM_ULTRASONIC;
        }
        else
        {
            cerr << "Error: Invalid volume type: " << volumeTypeStr << endl;
            return 1;
        }

        AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();
        int32_t maxVolume = audioMgr->GetMaxVolume(volumeType);

        cout << "Max Volume: " << maxVolume << endl;
        return 0;
    }

    static string GenGetMuteHelpMsg()
    {
        stringstream ss;
        ss << "\t\tGet the mute status of specified stream type." << endl;
        ss << "\t\tParameters:" << endl;
        ss << "\t\t  --volume-type: Volume type (RINGTONE/MEDIA/VOICE_CALL/VOICE_ASSISTANT/ALARM/ACCESSIBILITY/ULTRASONIC)" << endl;
        ss << "\t\tExamples:" << endl;
        ss << "\t\t  audio_tool get-mute --volume-type MEDIA" << endl;
        return ss.str();
    }

    static int ExecGetMute(map<string, vector<string>> &mapArgToVal)
    {
        auto it = mapArgToVal.find("volume-type");
        if (it == mapArgToVal.end() || it->second.empty())
        {
            cerr << "Error: --volume-type parameter is required" << endl;
            return 1;
        }

        string volumeTypeStr = it->second[0];
        AudioVolumeType volumeType = STREAM_TYPE_MAX;

        if (volumeTypeStr == "RINGTONE")
        {
            volumeType = STREAM_RING;
        }
        else if (volumeTypeStr == "MEDIA")
        {
            volumeType = STREAM_MUSIC;
        }
        else if (volumeTypeStr == "VOICE_CALL")
        {
            volumeType = STREAM_VOICE_CALL;
        }
        else if (volumeTypeStr == "VOICE_ASSISTANT")
        {
            volumeType = STREAM_VOICE_ASSISTANT;
        }
        else if (volumeTypeStr == "ALARM")
        {
            volumeType = STREAM_ALARM;
        }
        else if (volumeTypeStr == "ACCESSIBILITY")
        {
            volumeType = STREAM_ACCESSIBILITY;
        }
        else if (volumeTypeStr == "ULTRASONIC")
        {
            volumeType = STREAM_ULTRASONIC;
        }
        else
        {
            cerr << "Error: Invalid volume type: " << volumeTypeStr << endl;
            return 1;
        }

        AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();
        bool isMute = audioMgr->IsStreamMute(volumeType);

        cout << "Mute status: " << (isMute ? "Muted" : "Unmuted") << endl;
        return 0;
    }

    static string GenSetMuteHelpMsg()
    {
        stringstream ss;
        ss << "\t\tSet the mute status of specified stream type." << endl;
        ss << "\t\tParameters:" << endl;
        ss << "\t\t  --volume-type: Volume type (RINGTONE/MEDIA/VOICE_CALL/VOICE_ASSISTANT/ALARM/ACCESSIBILITY/ULTRASONIC)" << endl;
        ss << "\t\t  --mute: Mute status (true/false)" << endl;
        ss << "\t\tExamples:" << endl;
        ss << "\t\t  audio_tool set-mute --volume-type MEDIA --mute true" << endl;
        return ss.str();
    }

    static int ExecSetMute(map<string, vector<string>> &mapArgToVal)
    {
        auto typeIt = mapArgToVal.find("volume-type");
        if (typeIt == mapArgToVal.end() || typeIt->second.empty())
        {
            cerr << "Error: --volume-type parameter is required" << endl;
            return 1;
        }

        auto muteIt = mapArgToVal.find("mute");
        if (muteIt == mapArgToVal.end() || muteIt->second.empty())
        {
            cerr << "Error: --mute parameter is required" << endl;
            return 1;
        }

        string volumeTypeStr = typeIt->second[0];
        AudioVolumeType volumeType = STREAM_TYPE_MAX;

        if (volumeTypeStr == "RINGTONE")
        {
            volumeType = STREAM_RING;
        }
        else if (volumeTypeStr == "MEDIA")
        {
            volumeType = STREAM_MUSIC;
        }
        else if (volumeTypeStr == "VOICE_CALL")
        {
            volumeType = STREAM_VOICE_CALL;
        }
        else if (volumeTypeStr == "VOICE_ASSISTANT")
        {
            volumeType = STREAM_VOICE_ASSISTANT;
        }
        else if (volumeTypeStr == "ALARM")
        {
            volumeType = STREAM_ALARM;
        }
        else if (volumeTypeStr == "ACCESSIBILITY")
        {
            volumeType = STREAM_ACCESSIBILITY;
        }
        else if (volumeTypeStr == "ULTRASONIC")
        {
            volumeType = STREAM_ULTRASONIC;
        }
        else
        {
            cerr << "Error: Invalid volume type: " << volumeTypeStr << endl;
            return 1;
        }

        string muteStr = muteIt->second[0];
        bool mute = (muteStr == "true" || muteStr == "1");

        AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();
        int32_t result = audioMgr->SetMute(volumeType, mute);

        if (result != SUCCESS)
        {
            cerr << "Error: Failed to set mute status, error code: " << result << endl;
            return 1;
        }

        cout << "Mute status set successfully" << endl;
        return 0;
    }

    bool VolumeRegister()
    {
        bool ret = true;
        ret &= AudioOp::Register(AudioOp{AudioOp::Descriptor{
            .opName = {"get-volume"},
            .argList = {{"volume-type", false}},
            .funcGenHelpMsg = GenGetVolumeHelpMsg,
            .funcExec = ExecGetVolume,
        }});

        ret &= AudioOp::Register(AudioOp{AudioOp::Descriptor{
            .opName = {"set-volume"},
            .argList = {{"volume-type", false}, {"volume", false}},
            .funcGenHelpMsg = GenSetVolumeHelpMsg,
            .funcExec = ExecSetVolume,
        }});

        ret &= AudioOp::Register(AudioOp{AudioOp::Descriptor{
            .opName = {"get-max-volume"},
            .argList = {{"volume-type", false}},
            .funcGenHelpMsg = GenGetMaxVolumeHelpMsg,
            .funcExec = ExecGetMaxVolume,
        }});

        ret &= AudioOp::Register(AudioOp{AudioOp::Descriptor{
            .opName = {"get-mute"},
            .argList = {{"volume-type", false}},
            .funcGenHelpMsg = GenGetMuteHelpMsg,
            .funcExec = ExecGetMute,
        }});

        ret &= AudioOp::Register(AudioOp{AudioOp::Descriptor{
            .opName = {"set-mute"},
            .argList = {{"volume-type", false}, {"mute", false}},
            .funcGenHelpMsg = GenSetMuteHelpMsg,
            .funcExec = ExecSetMute,
        }});

        return ret;
    }
}
