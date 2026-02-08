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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <memory>
#include <string>
#undef private
#include "audio_info.h"
#include "audio_stream_info.h"
#include "hpae_renderer_manager.h"
#include "hpae_sink_info.h"
#include "hpae_stream_info.h"
#include "audio_engine_log.h"
#include "hpaerenderermanager_fuzzer.h"

using namespace std;
using namespace OHOS::AudioStandard::HPAE;

namespace OHOS {
namespace AudioStandard {
using namespace std;

static const uint8_t *RAW_DATA = nullptr;
static size_t g_dataSize = 0;
static size_t g_pos;
const size_t THRESHOLD = 10;
const uint32_t DEFAULT_FRAME_LENGTH = 960;

const std::vector<AudioSamplingRate> SUPPORTED_SAMPLE_RATES {
    SAMPLE_RATE_8000,
    SAMPLE_RATE_16000,
    SAMPLE_RATE_32000,
    SAMPLE_RATE_44100,
    SAMPLE_RATE_48000,
};

const std::vector<AudioChannel> SUPPORTED_CHANNELS {
    MONO,
    STEREO,
};

const std::vector<AudioSampleFormat> SUPPORTED_FORMATS {
    SAMPLE_S16LE,
    SAMPLE_F32LE,
};

typedef void (*TestPtr)(const uint8_t *, size_t);

template<class T>
T GetData()
{
    T object {};
    size_t objectSize = sizeof(object);
    if (RAW_DATA == nullptr || objectSize > g_dataSize - g_pos) {
        return object;
    }
    errno_t ret = memcpy_s(&object, objectSize, RAW_DATA + g_pos, objectSize);
    if (ret != EOK) {
        return {};
    }
    g_pos += objectSize;
    return object;
}

template<class T>
uint32_t GetArrLength(T& arr)
{
    if (arr == nullptr) {
        AUDIO_INFO_LOG("%{public}s: The array length is equal to 0", __func__);
        return 0;
    }
    return sizeof(arr) / sizeof(arr[0]);
}

template<class T>
void RoundVal(T &roundVal, const std::vector<T>& list)
{
    if (GetData<bool>()) {
        roundVal = GetData<T>();
    } else {
        roundVal = list[GetData<uint32_t>()%list.size()];
    }
}

void GetFuzzSinkInfo(HpaeSinkInfo &sinkInfo)
{
    sinkInfo.deviceClass = "test_device";
    sinkInfo.deviceNetId = "test_netid";
    sinkInfo.deviceType = GetData<DeviceType>();
    sinkInfo.sinkName = "test_sink";
    RoundVal(sinkInfo.format, SUPPORTED_FORMATS);
    RoundVal(sinkInfo.channel, SUPPORTED_CHANNELS);
    RoundVal(sinkInfo.sampleRate, SUPPORTED_SAMPLE_RATES);
}

void GetFuzzStreamInfo(HpaeStreamInfo &streamInfo)
{
    streamInfo.sessionId = GetData<uint32_t>();
    streamInfo.streamType = GetData<StreamType>();
    RoundVal(streamInfo.channels, SUPPORTED_CHANNELS);
    RoundVal(streamInfo.format, SUPPORTED_FORMATS);
    RoundVal(streamInfo.samplingRate, SUPPORTED_SAMPLE_RATES);
    streamInfo.frameLen = DEFAULT_FRAME_LENGTH;
    streamInfo.streamClassType = HPAE_STREAM_CLASS_TYPE_RENDER;
}

void ConstructorFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    GetFuzzSinkInfo(sinkInfo);
    auto manager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(manager != nullptr);
}

void InitFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    GetFuzzSinkInfo(sinkInfo);
    auto manager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(manager != nullptr);
    bool isReload = GetData<bool>();
    manager->Init(isReload);
}

void DeInitFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    GetFuzzSinkInfo(sinkInfo);
    auto manager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(manager != nullptr);
    bool isMoveDefault = GetData<bool>();
    manager->DeInit(isMoveDefault);
}

void FullLifecycleFuzzTest()
{
    HpaeSinkInfo sinkInfo;
    GetFuzzSinkInfo(sinkInfo);
    auto manager = std::make_shared<HpaeRendererManager>(sinkInfo);
    CHECK_AND_RETURN(manager != nullptr);
    manager->Init();
    HpaeStreamInfo streamInfo;
    GetFuzzStreamInfo(streamInfo);
    manager->CreateStream(streamInfo);
    manager->Start(streamInfo.sessionId);
    manager->Pause(streamInfo.sessionId);
    manager->Stop(streamInfo.sessionId);
    manager->Release(streamInfo.sessionId);
    manager->DeInit();
}

typedef void (*TestFuncs)();

TestFuncs g_testFuncs[] = {
    ConstructorFuzzTest,
    InitFuzzTest,
    DeInitFuzzTest,
    FullLifecycleFuzzTest,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }
    RAW_DATA = rawData;
    g_dataSize = size;
    g_pos = 0;
    uint32_t code = GetData<uint32_t>();
    uint32_t len = GetArrLength(g_testFuncs);
    if (len > 0) {
        g_testFuncs[code % len]();
    }
    return true;
}

} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
