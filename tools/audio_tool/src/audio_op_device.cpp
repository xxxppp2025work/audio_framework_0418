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
#include "audio_device_descriptor.h"
#include "audio_errors.h"

namespace OHOS::AudioStandard::AudioTool
{
    using namespace std;

    static string GenGetDevicesHelpMsg()
    {
        stringstream ss;
        ss << "\t\tGet the list of audio devices." << endl;
        ss << "\t\tParameters:" << endl;
        ss << "\t\t  --device-type: Device type flag (input/output/all), default: all" << endl;
        ss << "\t\tExamples:" << endl;
        ss << "\t\t  audio_tool get-devices" << endl;
        ss << "\t\t  audio_tool get-devices --device-type input" << endl;
        ss << "\t\t  audio_tool get-devices --device-type output" << endl;
        return ss.str();
    }

    static string DeviceTypeToString(DeviceType type)
    {
        switch (type)
        {
        case DEVICE_TYPE_NONE:
            return "NONE";
        case DEVICE_TYPE_INVALID:
            return "INVALID";
        case DEVICE_TYPE_EARPIECE:
            return "EARPIECE";
        case DEVICE_TYPE_SPEAKER:
            return "SPEAKER";
        case DEVICE_TYPE_WIRED_HEADSET:
            return "WIRED_HEADSET";
        case DEVICE_TYPE_WIRED_HEADPHONES:
            return "WIRED_HEADPHONES";
        case DEVICE_TYPE_BLUETOOTH_SCO:
            return "BLUETOOTH_SCO";
        case DEVICE_TYPE_BLUETOOTH_A2DP:
            return "BLUETOOTH_A2DP";
        case DEVICE_TYPE_MIC:
            return "MIC";
        case DEVICE_TYPE_USB_HEADSET:
            return "USB_HEADSET";
        case DEVICE_TYPE_DP:
            return "DISPLAY_PORT";
        case DEVICE_TYPE_REMOTE_CAST:
            return "REMOTE_CAST";
        case DEVICE_TYPE_DEFAULT:
            return "DEFAULT";
        default:
            return "UNKNOWN";
        }
    }

    static int ExecGetDevices(map<string, vector<string>> &mapArgToVal)
    {
        string deviceTypeFlag = "all";
        auto it = mapArgToVal.find("device-type");
        if (it != mapArgToVal.end() && !it->second.empty())
        {
            deviceTypeFlag = it->second[0];
        }

        AudioSystemManager *audioMgr = AudioSystemManager::GetInstance();

        if (deviceTypeFlag == "input" || deviceTypeFlag == "all")
        {
            vector<shared_ptr<AudioDeviceDescriptor>> inputDevices = audioMgr->GetDevices(INPUT_DEVICES_FLAG);
            cout << "Input Devices (" << inputDevices.size() << "):" << endl;
            for (size_t i = 0; i < inputDevices.size(); i++)
            {
                cout << "  [" << i << "] Type: " << DeviceTypeToString(inputDevices[i]->deviceType_);
                if (!inputDevices[i]->deviceName_.empty())
                {
                    cout << ", Name: " << inputDevices[i]->deviceName_;
                }
                cout << endl;
            }
        }

        if (deviceTypeFlag == "output" || deviceTypeFlag == "all")
        {
            vector<shared_ptr<AudioDeviceDescriptor>> outputDevices = audioMgr->GetDevices(OUTPUT_DEVICES_FLAG);
            cout << "Output Devices (" << outputDevices.size() << "):" << endl;
            for (size_t i = 0; i < outputDevices.size(); i++)
            {
                cout << "  [" << i << "] Type: " << DeviceTypeToString(outputDevices[i]->deviceType_);
                if (!outputDevices[i]->deviceName_.empty())
                {
                    cout << ", Name: " << outputDevices[i]->deviceName_;
                }
                cout << endl;
            }
        }

        return 0;
    }

    bool DeviceRegister()
    {
        return AudioOp::Register(AudioOp{AudioOp::Descriptor{
            .opName = {"get-devices"},
            .argList = {{"device-type", false}},
            .funcGenHelpMsg = GenGetDevicesHelpMsg,
            .funcExec = ExecGetDevices,
        }});
    }
}
