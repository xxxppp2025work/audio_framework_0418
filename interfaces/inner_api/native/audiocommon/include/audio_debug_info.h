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

#ifndef AUDIO_DEBUG_INFO_H
#define AUDIO_DEBUG_INFO_H

#include <cstdint>
#include <string>

#include <audio_device_info.h>
#include <audio_source_type.h>
#include <audio_stream_info.h>
#include <audio_pipe_info.h>

namespace OHOS {
namespace AudioStandard {
struct AudioRendererDebugInfo {
    uint32_t sessionId = UINT32_MAX;
    int32_t samplingRate = -1;
    AudioChannel channels = CHANNEL_UNKNOW;
    int32_t bitWidth = -1;
    AudioEncodingType encoding = ENCODING_INVALID;
    StreamUsage streamUsage = STREAM_USAGE_INVALID;
    int32_t rendererFlags = -1;
    float speed = 1.0f;

    int32_t systemAudioEffectState = -1;

    uint32_t pipeId = HDI_INVALID_ID;
    uint32_t paIndex = 0;
    AudioPipeRole pipeRole = PIPE_ROLE_OUTPUT;
    std::string pipeName = "undefine";
    uint32_t routeFlag = 0;
    std::string adapterName = "";
    std::string moduleName = "";
    std::string pipeFormat = "";
    std::string pipeRate = "";
    std::string pipeChannels = "";
    std::string pipeChannelLayout = "";
    std::string pipeDeviceType = "";
    DeviceType mainDeviceType = DEVICE_TYPE_NONE;
    std::string networkId = "";
    std::string macAddress = "";

    AudioStreamType volumeType = STREAM_DEFAULT;
    float streamVolumeDb = 0.0f;
    float combinedVolumeDb = 0.0f;

    int32_t currentFocusState = -1;
    std::string historyFocusAction = "";
};

struct AudioCapturerDebugInfo {
    uint32_t sessionId = UINT32_MAX;
    int32_t sampleRate = -1;
    AudioChannel channels = CHANNEL_UNKNOW;
    int32_t bitWidth = -1;
    AudioEncodingType encoding = ENCODING_INVALID;
    SourceType sourceType = SOURCE_TYPE_INVALID;
    int32_t customFlag = -1;
};

struct AudioLoopbackDebugInfo {
    uint32_t sessionId = UINT32_MAX;
    int32_t status = -1;
    int32_t mode = -1;
    DeviceType outputDeviceType = DEVICE_TYPE_NONE;
    DeviceType inputDeviceType = DEVICE_TYPE_NONE;
};

struct AudioDebugInfo {
    AudioRendererDebugInfo rendererDebugInfo;
    AudioCapturerDebugInfo capturerDebugInfo;
    AudioLoopbackDebugInfo loopbackDebugInfo;
};
} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_DEBUG_INFO_H
