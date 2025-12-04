/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioEngineClientManagerTest"
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <securec.h>
#include <unistd.h>

#include "audio_common_log.h"
#include "audio_errors.h"
#include "audio_engine_client_manager.h"

using namespace std;
using namespace OHOS;
using namespace OHOS::AudioStandard;

static void PrintHelp(void)
{
    cout << " - Help" << endl;
    cout << " - Help content" << endl;
}

static std::shared_ptr<AudioOutputPipeCallback> gTestOutCallback = nullptr;
static std::shared_ptr<AudioInputPipeCallback> gTestInCallback = nullptr;

static void PrintOutputPipeInfo(const std::shared_ptr<AudioOutputPipeInfo> &changedPipeInfo)
{
    cout << "Output Pipe id: " << changedPipeInfo->GetId() << endl;
    cout << "  - adapter: " << changedPipeInfo->GetAdapter() << endl;
    cout << "  - route: " << changedPipeInfo->GetRouteFlag() << endl;
    cout << "  - status: " << changedPipeInfo->GetStatus() << endl;
    cout << "  - devices: " << endl;
    auto devices = changedPipeInfo->GetDevices();
    for (auto &device : devices) {
        cout << "    - type: " << device << endl;
    }
    cout << "  - streams: " << endl;
    auto streams = changedPipeInfo->GetStreams();
    for (auto &streamIter : streams) {
        cout << "    - id: " << streamIter.second.streamId_ <<
            " usage: " << streamIter.second.usage_ <<
            " state: " << streamIter.second.state_ << endl;
    }
}

class TestAudioOutputPipeCallback : public AudioOutputPipeCallback {
public:
    void OnOutputPipeChange(AudioPipeChangeType changeType,
        const std::shared_ptr<AudioOutputPipeInfo> &changedPipeInfo)
    {
        cout << "Receive pipe change type: "<< changeType << endl;
        PrintOutputPipeInfo(changedPipeInfo);
    }
};

static void TestGetCurrentOutputPipeChangeInfos()
{
    std::vector<std::shared_ptr<AudioOutputPipeInfo>> outputPipeInfos;
    int32_t ret = DelayedSingleton<AudioEngineClientManager>::GetInstance()->GetCurrentOutputPipeChangeInfos(
        outputPipeInfos);
    cout << "Get pipe infos " << (ret == SUCCESS ? "success" : "fail") << endl;
    cout << "pipe size:" << outputPipeInfos.size() << endl;
    for (auto &pipeInfo : outputPipeInfos) {
        PrintOutputPipeInfo(pipeInfo);
    }
}

static void TestRegisterOutputPipeChangeCallback()
{
    gTestOutCallback = std::make_shared<TestAudioOutputPipeCallback>();
    int32_t ret =
        DelayedSingleton<AudioEngineClientManager>::GetInstance()->RegisterOutputPipeChangeCallback(gTestOutCallback);
    cout << "Register callback " << (ret == SUCCESS ? "success" : "fail") << endl;
}

static void TestUnregisterOutputPipeChangeCallback()
{
    int32_t ret =
        DelayedSingleton<AudioEngineClientManager>::GetInstance()->UnregisterOutputPipeChangeCallback(gTestOutCallback);
    cout << "Unregister callback " << (ret == SUCCESS ? "success" : "fail") << endl;
}

static void PrintInputPipeInfo(const std::shared_ptr<AudioOutputPipeInfo> &changedPipeInfo)
{
    cout << "Input Pipe id: " << changedPipeInfo->GetId() << endl;
    cout << "  - adapter: " << changedPipeInfo->GetAdapter() << endl;
    cout << "  - route: " << changedPipeInfo->GetRouteFlag() << endl;
    cout << "  - status: " << changedPipeInfo->GetStatus() << endl;
    cout << "  - devices: " << endl;
    auto devices = changedPipeInfo->GetDevices();
    for (auto &device : devices) {
        cout << "    - type: " << device << endl;
    }
    cout << "  - streams: " << endl;
    auto streams = changedPipeInfo->GetStreams();
    for (auto &streamIter : streams) {
        cout << "    - id: " << streamIter.second.streamId_ <<
            " source: " << streamIter.second.source_ <<
            " state: " << streamIter.second.state_ << endl;
    }
}

class TestAudioInputPipeCallback : public AudioInputPipeCallback {
public:
    void OnInputPipeChange(AudioPipeChangeType changeType,
        const std::shared_ptr<AudioInputPipeInfo> &changedPipeInfo)
    {
        cout << "Receive pipe change type: "<< changeType << endl;
        PrintInputPipeInfo(changedPipeInfo);
    }
};

static void TestGetCurrentInputPipeChangeInfos()
{
    std::vector<std::shared_ptr<AudioOutputPipeInfo>> inputPipeInfos;
    int32_t ret = DelayedSingleton<AudioEngineClientManager>::GetInstance()->GetCurrentInputPipeChangeInfos(
        inputPipeInfos);
    cout << "Get pipe infos " << (ret == SUCCESS ? "success" : "fail") << endl;
    cout << "pipe size:" << inputPipeInfos.size() << endl;
    for (auto &pipeInfo : inputPipeInfos) {
        PrintInputPipeInfo(pipeInfo);
    }
}

static void TestRegisterInputPipeChangeCallback()
{
    gTestInCallback = std::make_shared<TestAudioInputPipeCallback>();
    int32_t ret =
        DelayedSingleton<AudioEngineClientManager>::GetInstance()->RegisterInputPipeChangeCallback(gTestInCallback);
    cout << "Register callback " << (ret == SUCCESS ? "success" : "fail") << endl;
}

static void TestUnregisterInputPipeChangeCallback()
{
    int32_t ret =
        DelayedSingleton<AudioEngineClientManager>::GetInstance()->UnregisterInputPipeChangeCallback(gTestInCallback);
    cout << "Unregister callback " << (ret == SUCCESS ? "success" : "fail") << endl;
}

int main(int argc, char* argv[])
{
    int opt = 0;
    while ((opt = getopt(argc, argv, "hgrux")) != -1) {
        switch (opt) {
            case 'h':
                PrintHelp();
                break;
            case 'g':
                TestGetCurrentOutputPipeChangeInfos();
                break;
            case 'r':
                TestRegisterOutputPipeChangeCallback();
                break;
            case 'u':
                TestUnregisterOutputPipeChangeCallback();
                break;
            case 'G':
                TestGetCurrentInputPipeChangeInfos();
                break;
            case 'R':
                TestRegisterInputPipeChangeCallback();
                break;
            case 'U':
                TestUnregisterInputPipeChangeCallback();
                break;
            case 'x':
                return 0;
            default:
                break;
        }
    }

    return 0;
}
