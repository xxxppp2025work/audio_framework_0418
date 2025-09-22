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
#include "renderer_in_server.h"
#include "audio_info.h"
#include "i_stream_listener.h"
#include "ring_buffer_wrapper.h"
#include "../fuzz_utils.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;
FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();
const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
constexpr size_t MAX_RINGBUF_BYTES   = 4096;
constexpr size_t MIN_RINGBUF_BYTES   = 0;
constexpr uint32_t MAX_CHANNELS      = 8;
constexpr uint32_t MIN_CHANNELS      = 1;

typedef void (*TestFuncs)();

void CombinedNoArgOpsFuzzTest()
{
    AudioProcessConfig config;
    std::weak_ptr<IStreamListener> weakListener = std::weak_ptr<IStreamListener>();
    auto sharedListener = weakListener.lock();
    CHECK_AND_RETURN(sharedListener != nullptr);
    auto RendererInServerPtr = std::make_shared<RendererInServer>(config, weakListener);
    CHECK_AND_RETURN(RendererInServerPtr != nullptr);

    RendererInServerPtr->standByEnable_ = g_fuzzUtils.GetData<bool>();
    RendererInServerPtr->HandleOperationStarted();

    RendererInServerPtr->dupTotalSizeInFrame_ = g_fuzzUtils.GetData<size_t>();
    RendererInServerPtr->ReConfigDupStreamCallback();

    size_t length = g_fuzzUtils.GetData<size_t>();
    RendererInServerPtr->DequeueBuffer(length);
}

void WriteMuteDataSysEventFuzzTest()
{
    AudioProcessConfig config;
    std::weak_ptr<IStreamListener> weakListener = std::weak_ptr<IStreamListener>();
    auto sharedListener = weakListener.lock();
    CHECK_AND_RETURN(sharedListener != nullptr);
    auto RendererInServerPtr = std::make_shared<RendererInServer>(config, weakListener);
    CHECK_AND_RETURN(RendererInServerPtr != nullptr);

    BufferDesc bufferDesc;
    bufferDesc.bufLength = g_fuzzUtils.GetData<size_t>();
    RendererInServerPtr->isInSilentState_ = g_fuzzUtils.GetData<bool>();
    RendererInServerPtr->WriteMuteDataSysEvent(bufferDesc);
}

void DoFadingOutFuzzTest()
{
    AudioProcessConfig config;
    config.streamInfo.channels =
        static_cast<AudioChannel>(MIN_CHANNELS + (g_fuzzUtils.GetData<uint32_t>() % (MAX_CHANNELS - MIN_CHANNELS + 1)));
    config.streamInfo.format = (g_fuzzUtils.GetData<bool>() ? SAMPLE_U8 : SAMPLE_S16LE);

    std::weak_ptr<IStreamListener> weakListener;
    auto RendererInServerPtr = std::make_shared<RendererInServer>(config, weakListener);
    CHECK_AND_RETURN(RendererInServerPtr != nullptr);

    RingBufferWrapper bufferDesc{};
    bufferDesc.dataLength = MIN_RINGBUF_BYTES + (g_fuzzUtils.GetData<size_t>() % (MAX_RINGBUF_BYTES + 1));
    std::vector<uint8_t> backing(std::max<size_t>(bufferDesc.dataLength, 1));
    for (size_t i = 0; i < backing.size(); ++i) {
        backing[i] = g_fuzzUtils.GetData<uint8_t>();
    }
    bool bufEnough = g_fuzzUtils.GetData<bool>();
    size_t bufLen0 = std::max(bufferDesc.dataLength, size_t{1}) - static_cast<size_t>(!bufEnough);
    bufferDesc.basicBufferDescs[0].buffer = backing.data();
    bufferDesc.basicBufferDescs[0].bufLength = bufLen0;
    RendererInServerPtr->DoFadingOut(bufferDesc);
}

void PrepareOutputBufferFuzzTest()
{
    AudioProcessConfig config;
    std::weak_ptr<IStreamListener> weakListener = std::weak_ptr<IStreamListener>();
    auto sharedListener = weakListener.lock();
    CHECK_AND_RETURN(sharedListener != nullptr);
    auto RendererInServerPtr = std::make_shared<RendererInServer>(config, weakListener);
    CHECK_AND_RETURN(RendererInServerPtr != nullptr);

    RingBufferWrapper bufferDesc{};
    bufferDesc.dataLength = MIN_RINGBUF_BYTES + (g_fuzzUtils.GetData<size_t>() % (MAX_RINGBUF_BYTES + 1));

    std::vector<uint8_t> backing(std::max<size_t>(bufferDesc.dataLength, 1));
    for (size_t i = 0; i < backing.size(); ++i) {
        backing[i] = g_fuzzUtils.GetData<uint8_t>();
    }

    bool bufEnough = g_fuzzUtils.GetData<bool>();
    size_t bufLen0 = std::max(bufferDesc.dataLength, size_t{1}) - static_cast<size_t>(!bufEnough);
    bufferDesc.basicBufferDescs[0].buffer = backing.data();
    bufferDesc.basicBufferDescs[0].bufLength = bufLen0;
    (void)RendererInServerPtr->PrepareOutputBuffer(bufferDesc);
}

void GetAvailableSizeFuzzTest()
{
    AudioProcessConfig config;
    std::weak_ptr<IStreamListener> weakListener = std::weak_ptr<IStreamListener>();
    auto sharedListener = weakListener.lock();
    CHECK_AND_RETURN(sharedListener != nullptr);
    auto RendererInServerPtr = std::make_shared<RendererInServer>(config, weakListener);
    CHECK_AND_RETURN(RendererInServerPtr != nullptr);

    size_t length = g_fuzzUtils.GetData<size_t>();
    RendererInServerPtr->GetAvailableSize(length);
}

vector<TestFuncs> g_testFuncs = {
    WriteMuteDataSysEventFuzzTest,
    DoFadingOutFuzzTest,
    PrepareOutputBufferFuzzTest,
    GetAvailableSizeFuzzTest,
};
} // namespace AudioStandard
} // namesapce OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::CombinedNoArgOpsFuzzTest();
    return 0;
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::g_fuzzUtils.fuzzTest(data, size, OHOS::AudioStandard::g_testFuncs);
    return 0;
}