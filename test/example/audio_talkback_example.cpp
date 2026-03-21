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
#include <thread>
#include <chrono>
#include "audio_talkback_stream_manager.h"

using namespace OHOS::AudioStandard;

class TalkbackCallback : public TalkbackStreamCallback {
public:
    void OnTalkbackStreamStateChange(TalkbackStreamType type, TalkbackStreamState state) override
    {
        std::string typeStr = (type == TALKBACK_STREAM_TYPE_UPLINK) ? "Uplink" : "Downlink";
        std::string stateStr;
        
        switch (state) {
            case TALKBACK_STREAM_STATE_IDLE:
                stateStr = "Idle";
                break;
            case TALKBACK_STREAM_STATE_CREATED:
                stateStr = "Created";
                break;
            case TALKBACK_STREAM_STATE_STARTED:
                stateStr = "Started";
                break;
            case TALKBACK_STREAM_STATE_STOPPED:
                stateStr = "Stopped";
                break;
            case TALKBACK_STREAM_STATE_RELEASED:
                stateStr = "Released";
                break;
        }
        
        std::cout << "[TalkbackCallback] " << typeStr << " state changed to: " << stateStr << std::endl;
    }
    
    void OnTalkbackStreamError(TalkbackStreamType type, int32_t errorCode) override
    {
        std::string typeStr = (type == TALKBACK_STREAM_TYPE_UPLINK) ? "Uplink" : "Downlink";
        std::cout << "[TalkbackCallback] " << typeStr << " error: " << errorCode << std::endl;
    }
};

void UplinkThread(AudioTalkbackStreamManager *manager)
{
    std::cout << "[UplinkThread] Starting uplink recording..." << std::endl;
    
    uint8_t buffer[3200];
    int32_t totalBytes = 0;
    
    while (true) {
        int32_t bytesRead = manager->ReadTalkbackData(buffer, sizeof(buffer), true);
        if (bytesRead <= 0) {
            std::cout << "[UplinkThread] Read failed or stopped" << std::endl;
            break;
        }
        
        totalBytes += bytesRead;
        
        if (totalBytes % (16000 * 2) == 0) {
            std::cout << "[UplinkThread] Recorded " << (totalBytes / (16000 * 2)) << " seconds" << std::endl;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    
    std::cout << "[UplinkThread] Uplink recording stopped. Total bytes: " << totalBytes << std::endl;
}

void DownlinkThread(AudioTalkbackStreamManager *manager)
{
    std::cout << "[DownlinkThread] Starting downlink playback..." << std::endl;
    
    uint8_t buffer[3200];
    memset(buffer, 0, sizeof(buffer));
    
    int32_t totalBytes = 0;
    int32_t iterations = 0;
    
    while (iterations < 100) {
        int32_t bytesWritten = manager->WriteTalkbackData(buffer, sizeof(buffer));
        if (bytesWritten <= 0) {
            std::cout << "[DownlinkThread] Write failed or stopped" << std::endl;
            break;
        }
        
        totalBytes += bytesWritten;
        iterations++;
        
        if (iterations % 50 == 0) {
            std::cout << "[DownlinkThread] Played " << (totalBytes / (16000 * 2)) << " seconds" << std::endl;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    
    std::cout << "[DownlinkThread] Downlink playback stopped. Total bytes: " << totalBytes << std::endl;
}

int main()
{
    std::cout << "=== Audio Interphone Example ===" << std::endl;
    
    auto talkbackManager = AudioTalkbackStreamManager::GetInstance();
    auto callback = std::make_shared<TalkbackCallback>();
    talkbackManager->SetTalkbackStreamCallback(callback);
    
    std::cout << "\n1. Creating uplink stream..." << std::endl;
    int32_t ret = talkbackManager->CreateTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK, 16000, 1);
    if (ret != 0) {
        std::cerr << "Failed to create uplink stream: " << ret << std::endl;
        return -1;
    }
    
    uint32_t uplinkRouteFlag = talkbackManager->GetRouteFlag(TALKBACK_STREAM_TYPE_UPLINK);
    std::cout << "   Uplink route flag: 0x" << std::hex << uplinkRouteFlag << std::dec << std::endl;
    
    std::cout << "2. Creating downlink stream..." << std::endl;
    ret = talkbackManager->CreateTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK, 16000, 1);
    if (ret != 0) {
        std::cerr << "Failed to create downlink stream: " << ret << std::endl;
        return -1;
    }
    
    uint32_t downlinkRouteFlag = talkbackManager->GetRouteFlag(TALKBACK_STREAM_TYPE_DOWNLINK);
    std::cout << "   Downlink route flag: 0x" << std::hex << downlinkRouteFlag << std::dec << std::endl;
    
    std::cout << "3. Starting uplink stream..." << std::endl;
    ret = talkbackManager->StartTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    if (ret != 0) {
        std::cerr << "Failed to start uplink stream: " << ret << std::endl;
        return -1;
    }
    
    std::cout << "4. Starting downlink stream..." << std::endl;
    ret = talkbackManager->StartTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK);
    if (ret != 0) {
        std::cerr << "Failed to start downlink stream: " << ret << std::endl;
        return -1;
    }
    
    talkbackManager->SetTalkbackVolume(0.8f);
    std::cout << "5. Set volume to 0.8" << std::endl;
    
    std::cout << "\n6. Starting data transfer threads..." << std::endl;
    std::thread uplinkThread(UplinkThread, talkbackManager);
    std::thread downlinkThread(DownlinkThread, talkbackManager);
    
    std::cout << "7. Running for 5 seconds..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(5));
    
    std::cout << "\n8. Stopping streams..." << std::endl;
    talkbackManager->StopTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    talkbackManager->StopTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK);
    
    uplinkThread.join();
    downlinkThread.join();
    
    std::cout << "9. Releasing streams..." << std::endl;
    talkbackManager->ReleaseTalkbackStream(TALKBACK_STREAM_TYPE_UPLINK);
    talkbackManager->ReleaseTalkbackStream(TALKBACK_STREAM_TYPE_DOWNLINK);
    
    std::cout << "\n=== Interphone example completed ===" << std::endl;
    
    return 0;
}