#include <iostream>
#include <thread>
#include <chrono>
#include <memory>
#include "interfaces/inner_api/native/audiocapturer/include/audio_capturer.h"
#include "interfaces/inner_api/native/audiocommon/include/audio_info.h"
#include "interfaces/inner_api/native/audiocommon/include/audio_stream_change_info.h"
using namespace OHOS::AudioStandard;
class WakeupMonitorCallback : public AudioCapturerInfoChangeCallback {
public:
    void OnStateChange(const AudioCapturerChangeInfo &capturerChangeInfo) override {
        if (capturerChangeInfo.capturerInfo.sourceType == SOURCE_TYPE_WAKEUP) {
            std::cout << "[WAKEUP DETECTED] Source type is SOURCE_TYPE_WAKEUP" << std::endl;
            std::cout << "  Session ID: " << capturerChangeInfo.sessionId << std::endl;
            std::cout << "  Client PID: " << capturerChangeInfo.clientPid << std::endl;
            std::cout << "  State: " << static_cast<int>(capturerChangeInfo.capturerState) << std::endl;
        }
    }
};
int main()
{
    std::cout << "Starting wakeup monitor..." << std::endl;
    std::cout << "Monitoring for SOURCE_TYPE_WAKEUP audio capturers..." << std::endl;
    auto callback = std::make_shared<WakeupMonitorCallback>();
    AudioCapturerOptions capturerOptions;
    capturerOptions.capturerInfo.sourceType = SOURCE_TYPE_WAKEUP;
    capturerOptions.streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_16000;
    capturerOptions.streamInfo.encodingFormat = AudioEncodingFormat::ENCODING_PCM;
        std::cout << "Failed to create audio capturer" << std::endl;
        return -1;
    }
    int32_t ret = capturer->SetAudioCapturerInfoChangeCallback(callback);
    if (ret != 0) {
        std::cout << "Failed to set capturer info change callback, error: " << ret << std::endl;
        return -1;
    }
    ret = capturer->RegisterAudioCapturerEventListener();
    if (ret != 0) {
        std::cout << "Failed to register audio capturer event listener, error: " << ret << std::endl;
        return -1;
    }
    AudioCapturerInfo capturerInfo;
    ret = capturer->GetCapturerInfo(capturerInfo);
    if (ret == 0) {
        if (capturerInfo.sourceType == SOURCE_TYPE_WAKEUP) {
            std::cout << "[INITIAL CHECK] Source type is SOURCE_TYPE_WAKEUP" << std::endl;
        }
    }
    std::cout << "Monitoring... Press Ctrl+C to exit" << std::endl;
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    capturer->UnregisterAudioCapturerEventListener();
    capturer->Release();
    return 0;