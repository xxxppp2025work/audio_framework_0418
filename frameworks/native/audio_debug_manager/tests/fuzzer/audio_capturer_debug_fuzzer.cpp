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

#include <cstddef>
#include <cstdint>
#include <cinttypes>

#include "audio_debug_manager.h"
#include "audio_debug_info.h"
#include "audio_debug_callback.h"

namespace OHOS {
namespace AudioStandard {
namespace {

class FuzzCapturerDebugCallback : public AudioCapturerDebugCallback {
public:
    int32_t GetCapturerDebugInfo(AudioCapturerDebugInfo &debugInfo) override
    {
        debugInfo.sessionId = 1;
        debugInfo.samplingRate = 48000;
        debugInfo.channels = AudioChannel::STEREO;
        debugInfo.format = AudioSampleFormat::SAMPLE_S16LE;
        debugInfo.encoding = AudioEncodingType::ENCODING_PCM;
        debugInfo.sourceType = SOURCE_TYPE_MIC;
        debugInfo.bufferSize = 4096;
        return SUCCESS;
    }
};

void FuzzAudioCapturerDebugManager(const uint8_t *data, size_t size)
{
    if (data == nullptr || size < sizeof(uint32_t)) {
        return;
    }

    auto &manager = AudioDebugManager::GetInstance();
    uint32_t fuzzKey = static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) |
                       (static_cast<uint32_t>(data[2]) << 16) | (static_cast<uint32_t>(data[3 % size]) << 24);
    uintptr_t key = static_cast<uintptr_t>(fuzzKey);

    const uint8_t mode = (size > 1) ? data[1] % 8 : 0;
    switch (mode) {
        case 0:
            (void)manager.RegisterAudioCapturer(key, nullptr);
            break;
        case 1: {
            auto callback = std::make_shared<FuzzCapturerDebugCallback>();
            (void)manager.RegisterAudioCapturer(key, callback);
            break;
        }
        case 2:
            (void)manager.UnregisterAudioCapturer(key);
            break;
        case 3: {
            auto callback = std::make_shared<FuzzCapturerDebugCallback>();
            (void)manager.RegisterAudioCapturer(key, callback);
            (void)manager.PrintAudioCapturerDebugInfo(key, -1);
            (void)manager.UnregisterAudioCapturer(key);
            break;
        }
        case 4:
            (void)manager.PrintAllAudioCapturersDebugInfo(-1);
            break;
        case 5:
            (void)manager.PrintAllAudioCapturersDebugInfo(static_cast<int32_t>(fuzzKey));
            break;
        case 6: {
            auto callback = std::make_shared<FuzzCapturerDebugCallback>();
            (void)manager.RegisterAudioCapturer(key, callback);
            (void)manager.PrintAllAudioCapturersDebugInfo(-1);
            (void)manager.UnregisterAudioCapturer(key);
            break;
        }
        case 7: {
            auto callback = std::make_shared<FuzzCapturerDebugCallback>();
            (void)manager.RegisterAudioCapturer(key, callback);
            (void)manager.PrintAudioCapturerDebugInfo(key, static_cast<int32_t>(fuzzKey));
            (void)manager.PrintAudioCapturerDebugInfo(key + 1, -1);
            (void)manager.UnregisterAudioCapturer(key);
            break;
        }
        default:
            break;
    }

    (void)manager.PrintAllAudioCapturersDebugInfo(-1);
}

} // namespace
} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    OHOS::AudioStandard::FuzzAudioCapturerDebugManager(data, size);
    return 0;
}
