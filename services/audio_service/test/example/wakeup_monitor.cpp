#include <iostream>
#include <thread>
#include <chrono>
#include <memory>
#include "interfaces/inner_api/native/audiomanager/include/audio_system_manager.h"
#include "interfaces/inner_api/native/audiocommon/include/audio_stream_types.h"

using namespace OHOS::AudioStandard;

class WakeupMonitorCallback : public AudioCapturerSourceCallback {
public:
    void OnCapturerState(bool isActive) override {
        if (isActive) {
            std::cout << "[WAKEUP DETECTED] Audio capturer with SOURCE_TYPE_WAKEUP is active" << std::endl;
        } else {
            std::cout << "[WAKEUP STOPPED] Audio capturer with SOURCE_TYPE_WAKEUP is inactive" << std::endl;
        }
    }
};

int main()
{
    std::cout << "Starting wakeup monitor..." << std::endl;
    std::cout << "Monitoring for SOURCE_TYPE_WAKEUP audio capturers..." << std::endl;

    auto audioSystemManager = AudioSystemManager::GetInstance();
    if (!audioSystemManager) {
        std::cout << "Failed to get AudioSystemManager instance" << std::endl;
        return -1;
    }

    auto callback = std::make_shared<WakeupMonitorCallback>();

    int32_t ret = audioSystemManager->SetAudioCapturerSourceCallback(callback);
    if (ret != 0) {
        std::cout << "Failed to set audio capturer source callback, error: " << ret << std::endl;
        return -1;
    }

    std::cout << "Callback registered successfully" << std::endl;
    std::cout << "Monitoring... Press Ctrl+C to exit" << std::endl;

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0;
}
