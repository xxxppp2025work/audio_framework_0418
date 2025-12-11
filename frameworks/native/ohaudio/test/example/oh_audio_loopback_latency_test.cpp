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

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <climits>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "common/native_audiostreambuilder.h"
#include "native_audiorenderer.h"
#include "native_audiocapturer.h"

namespace LoopbackLatencyTest {
constexpr int32_t FIRST_ARG_IDX = 1;   // samplingRate
constexpr int32_t SECOND_ARG_IDX = 2;  // channelCount
constexpr int32_t THIRD_ARG_IDX = 3;   // sampleFormat
constexpr int32_t FOUR_ARG_IDX = 4;    // frameSize
constexpr int32_t FIFTH_ARG_IDX = 5;   // speed
constexpr int32_t SIXTH_ARG_IDX = 6;   // runSeconds
constexpr int32_t REQUIRED_ARGC = 7;
constexpr int32_t TONE_INTERVAL_MS = 600;
constexpr int32_t BUFFER_BEFORE_TONE_MS = 500;

struct AudioHandles {
    OH_AudioStreamBuilder* builder {nullptr};
    void* stream {nullptr}; // renderer or capturer
};

std::mutex g_mutex;
std::condition_variable g_cv;
std::deque<std::vector<uint8_t>> g_bufferQueue;
constexpr size_t MAX_BUFFER_QUEUE = 8;
std::atomic<bool> g_stop {false};
std::atomic<bool> g_captureEnabled {false};
std::atomic<bool> g_toneAllowed {false};
std::atomic<bool> g_tonePlayed {false};

int32_t g_samplingRate = 48000;
int32_t g_channelCount = 2;
int32_t g_sampleFormat = AUDIOSTREAM_SAMPLE_S16LE;
int32_t g_frameSize = 240;
float g_speed = 1.0f;
int32_t g_runSeconds = 10;

int32_t GetBytesPerSample()
{
    switch (g_sampleFormat) {
        case AUDIOSTREAM_SAMPLE_U8:
            return sizeof(uint8_t);
        case AUDIOSTREAM_SAMPLE_S16LE:
            return sizeof(int16_t);
        case AUDIOSTREAM_SAMPLE_S24LE:
            return 3; // packed
        case AUDIOSTREAM_SAMPLE_S32LE:
            return sizeof(int32_t);
        case AUDIOSTREAM_SAMPLE_F32LE:
            return sizeof(float);
        default:
            return 0;
    }
}

static int32_t OnRenderWriteAdvanced(OH_AudioRenderer* renderer, void* userData, void* buffer, int32_t bufferLen)
{
    (void)renderer;
    (void)userData;
    if (buffer == nullptr || bufferLen <= 0) {
        return 0;
    }

    std::unique_lock<std::mutex> lock(g_mutex);
    g_cv.wait_for(lock, std::chrono::milliseconds(50), []() {
        return !g_bufferQueue.empty() || g_stop.load(std::memory_order_acquire);
    });

    if (g_bufferQueue.empty()) {
        (void)memset(buffer, 0, bufferLen);
        return 0;
    }

    int32_t totalCopied = 0;
    uint8_t* out = static_cast<uint8_t*>(buffer);
    while (!g_bufferQueue.empty() && totalCopied < bufferLen) {
        std::vector<uint8_t> latest = std::move(g_bufferQueue.front());
        g_bufferQueue.pop_front();
        const int32_t copyLen = std::min<int32_t>(bufferLen - totalCopied,
            static_cast<int32_t>(latest.size()));
        (void)memcpy(out + totalCopied, latest.data(), copyLen);
        totalCopied += copyLen;
        if (copyLen < static_cast<int32_t>(latest.size())) {
            std::vector<uint8_t> remain(latest.begin() + copyLen, latest.end());
            g_bufferQueue.push_front(std::move(remain));
        }
    }
    if (totalCopied < bufferLen) {
        (void)memset(out + totalCopied, 0, bufferLen - totalCopied);
    }
    return totalCopied;
}

static int32_t OnCaptureRead(OH_AudioCapturer* capturer, void* userData, void* buffer, int32_t bufferLen)
{
    (void)capturer;
    (void)userData;
    if (buffer == nullptr || bufferLen <= 0) {
        return 0;
    }

    if (!g_captureEnabled.load(std::memory_order_acquire)) {
        return 0;
    }

    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_bufferQueue.size() >= MAX_BUFFER_QUEUE) {
        g_bufferQueue.pop_front(); // drop oldest to avoid blocking capture
    }
    std::vector<uint8_t> copy(bufferLen);
    (void)memcpy(copy.data(), buffer, bufferLen);
    g_bufferQueue.push_back(std::move(copy));
    g_cv.notify_all();
    return 0;
}

static int32_t OnToneRenderWrite(OH_AudioRenderer* renderer, void* userData, void* buffer, int32_t bufferLen)
{
    (void)renderer;
    (void)userData;
    if (buffer == nullptr || bufferLen <= 0) {
        return 0;
    }
    if (g_stop.load(std::memory_order_acquire)) {
        (void)memset(buffer, 0, bufferLen);
        return 0;
    }
    if (!g_toneAllowed.load(std::memory_order_acquire)) {
        (void)memset(buffer, 0, bufferLen);
        return 0;
    }
    if (g_tonePlayed.load(std::memory_order_acquire)) {
        (void)memset(buffer, 0, bufferLen);
        return 0;
    }

    const int32_t bytesPerSample = GetBytesPerSample();
    if (bytesPerSample == 0) {
        (void)memset(buffer, 0, bufferLen);
        return 0;
    }
    const int32_t frameSamples = bufferLen / bytesPerSample;
    const int32_t channels = std::max(1, g_channelCount);
    const int32_t samplesPerPeriod = std::max(1, g_samplingRate / 1000); // 1 ms tone period
    const int32_t samplesToWrite = std::min(frameSamples, samplesPerPeriod * channels);

    const double amplitudeInt16 = static_cast<double>(INT16_MAX);
    const double amplitudeInt32 = static_cast<double>(INT32_MAX);
    const double amplitudeFloat = 1.0;
    const double phaseStep = 6.283185307179586 / static_cast<double>(samplesPerPeriod);
    double phase = 0.0;

    (void)memset(buffer, 0, bufferLen);
    if (g_sampleFormat == AUDIOSTREAM_SAMPLE_S16LE) {
        auto* out = static_cast<int16_t*>(buffer);
        for (int32_t i = 0; i < samplesToWrite; i += channels) {
            double sample = sin(phase) * amplitudeInt16;
            sample = std::clamp(sample, -amplitudeInt16, amplitudeInt16);
            int16_t val = static_cast<int16_t>(sample);
            for (int32_t ch = 0; ch < channels && (i + ch) < samplesToWrite; ch++) {
                out[i + ch] = val;
            }
            phase += phaseStep;
        }
    } else if (g_sampleFormat == AUDIOSTREAM_SAMPLE_S32LE) {
        auto* out = static_cast<int32_t*>(buffer);
        for (int32_t i = 0; i < samplesToWrite; i += channels) {
            double sample = sin(phase) * amplitudeInt32;
            sample = std::clamp(sample, -amplitudeInt32, amplitudeInt32);
            int32_t val = static_cast<int32_t>(sample);
            for (int32_t ch = 0; ch < channels && (i + ch) < samplesToWrite; ch++) {
                out[i + ch] = val;
            }
            phase += phaseStep;
        }
    } else if (g_sampleFormat == AUDIOSTREAM_SAMPLE_F32LE) {
        auto* out = static_cast<float*>(buffer);
        for (int32_t i = 0; i < samplesToWrite; i += channels) {
            float val = static_cast<float>(std::clamp(sin(phase), -amplitudeFloat, amplitudeFloat));
            for (int32_t ch = 0; ch < channels && (i + ch) < samplesToWrite; ch++) {
                out[i + ch] = val;
            }
            phase += phaseStep;
        }
    }

    g_tonePlayed.store(true, std::memory_order_release);
    return 0;
}

static bool PrepareRenderer(AudioHandles& handles)
{
    OH_AudioStreamBuilder* builder = nullptr;
    OH_AudioStream_Result ret = OH_AudioStreamBuilder_Create(&builder, AUDIOSTREAM_TYPE_RENDERER);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Create renderer builder failed: %d\n", ret);
        return false;
    }

    OH_AudioStreamBuilder_SetSamplingRate(builder, g_samplingRate);
    OH_AudioStreamBuilder_SetChannelCount(builder, g_channelCount);
    OH_AudioStreamBuilder_SetLatencyMode(builder, AUDIOSTREAM_LATENCY_MODE_NORMAL);
    OH_AudioStreamBuilder_SetSampleFormat(builder, static_cast<OH_AudioStream_SampleFormat>(g_sampleFormat));
    OH_AudioStreamBuilder_SetFrameSizeInCallback(builder, g_frameSize);
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MOVIE);

    ret = OH_AudioStreamBuilder_SetRendererWriteDataCallbackAdvanced(builder, OnRenderWriteAdvanced, nullptr);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Set renderer write data advanced failed: %d\n", ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    OH_AudioRenderer* renderer = nullptr;
    ret = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Generate renderer failed: %d\n", ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    ret = OH_AudioRenderer_SetSpeed(renderer, g_speed);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Set renderer speed failed: %d\n", ret);
    }

    handles.builder = builder;
    handles.stream = renderer;
    return true;
}

static bool PrepareToneRenderer(AudioHandles& handles)
{
    OH_AudioStreamBuilder* builder = nullptr;
    OH_AudioStream_Result ret = OH_AudioStreamBuilder_Create(&builder, AUDIOSTREAM_TYPE_RENDERER);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Create tone renderer builder failed: %d\n", ret);
        return false;
    }

    OH_AudioStreamBuilder_SetSamplingRate(builder, g_samplingRate);
    OH_AudioStreamBuilder_SetChannelCount(builder, g_channelCount);
    OH_AudioStreamBuilder_SetLatencyMode(builder, AUDIOSTREAM_LATENCY_MODE_NORMAL);
    OH_AudioStreamBuilder_SetSampleFormat(builder, static_cast<OH_AudioStream_SampleFormat>(g_sampleFormat));
    OH_AudioStreamBuilder_SetFrameSizeInCallback(builder, g_frameSize);
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MOVIE);

    OH_AudioRenderer_Callbacks cbs {};
    cbs.OH_AudioRenderer_OnWriteData = OnToneRenderWrite;
    ret = OH_AudioStreamBuilder_SetRendererCallback(builder, cbs, nullptr);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Set tone renderer callbacks failed: %d\n", ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    OH_AudioRenderer* renderer = nullptr;
    ret = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Generate tone renderer failed: %d\n", ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    ret = OH_AudioRenderer_SetSpeed(renderer, g_speed);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Set tone renderer speed failed: %d\n", ret);
    }

    handles.builder = builder;
    handles.stream = renderer;
    return true;
}

static bool PrepareCapturer(AudioHandles& handles)
{
    OH_AudioStreamBuilder* builder = nullptr;
    OH_AudioStream_Result ret = OH_AudioStreamBuilder_Create(&builder, AUDIOSTREAM_TYPE_CAPTURER);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Create capturer builder failed: %d\n", ret);
        return false;
    }

    OH_AudioStreamBuilder_SetSamplingRate(builder, g_samplingRate);
    OH_AudioStreamBuilder_SetChannelCount(builder, g_channelCount);
    OH_AudioStreamBuilder_SetLatencyMode(builder, AUDIOSTREAM_LATENCY_MODE_FAST);
    OH_AudioStreamBuilder_SetSampleFormat(builder, static_cast<OH_AudioStream_SampleFormat>(g_sampleFormat));
    OH_AudioStreamBuilder_SetFrameSizeInCallback(builder, g_frameSize);
    OH_AudioStreamBuilder_SetCapturerInfo(builder, AUDIOSTREAM_SOURCE_TYPE_MIC);

    OH_AudioCapturer_Callbacks cbs {};
    cbs.OH_AudioCapturer_OnReadData = OnCaptureRead;
    ret = OH_AudioStreamBuilder_SetCapturerCallback(builder, cbs, nullptr);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Set capturer callbacks failed: %d\n", ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    OH_AudioCapturer* capturer = nullptr;
    ret = OH_AudioStreamBuilder_GenerateCapturer(builder, &capturer);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("Generate capturer failed: %d\n", ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    handles.builder = builder;
    handles.stream = capturer;
    return true;
}

static void Cleanup(AudioHandles& renderer, AudioHandles& capturer, AudioHandles& tone)
{
    if (renderer.stream != nullptr) {
        (void)OH_AudioRenderer_Stop(static_cast<OH_AudioRenderer*>(renderer.stream));
        (void)OH_AudioRenderer_Release(static_cast<OH_AudioRenderer*>(renderer.stream));
        renderer.stream = nullptr;
    }
    if (renderer.builder != nullptr) {
        (void)OH_AudioStreamBuilder_Destroy(renderer.builder);
        renderer.builder = nullptr;
    }
    if (capturer.stream != nullptr) {
        (void)OH_AudioCapturer_Stop(static_cast<OH_AudioCapturer*>(capturer.stream));
        (void)OH_AudioCapturer_Release(static_cast<OH_AudioCapturer*>(capturer.stream));
        capturer.stream = nullptr;
    }
    if (capturer.builder != nullptr) {
        (void)OH_AudioStreamBuilder_Destroy(capturer.builder);
        capturer.builder = nullptr;
    }
    if (tone.stream != nullptr) {
        (void)OH_AudioRenderer_Stop(static_cast<OH_AudioRenderer*>(tone.stream));
        (void)OH_AudioRenderer_Release(static_cast<OH_AudioRenderer*>(tone.stream));
        tone.stream = nullptr;
    }
    if (tone.builder != nullptr) {
        (void)OH_AudioStreamBuilder_Destroy(tone.builder);
        tone.builder = nullptr;
    }
}

static void PrintUsage()
{
    printf("Usage: ./oh_audio_loopback_latency_test "
        "<samplingRate> <channelCount> <sampleFormat> <frameSize> <speed> <runSeconds>\n");
    printf("Example: ./oh_audio_loopback_latency_test 48000 2 1 240 1 10\n");
    printf("Renderer: NORMAL latency loopback, usage MOVIE. Capturer: FAST latency, source MIC.\n");
    printf("Extra renderer: plays a single 1ms sine burst after buffering capture for 500ms.\n");
}
} // namespace LoopbackLatencyTest

int main(int argc, char* argv[])
{
    using namespace LoopbackLatencyTest;
    if (argv == nullptr || argc < REQUIRED_ARGC) {
        PrintUsage();
        return 0;
    }

    g_samplingRate = atoi(argv[FIRST_ARG_IDX]);
    g_channelCount = atoi(argv[SECOND_ARG_IDX]);
    g_sampleFormat = atoi(argv[THIRD_ARG_IDX]);
    g_frameSize = atoi(argv[FOUR_ARG_IDX]);
    g_speed = static_cast<float>(atof(argv[FIFTH_ARG_IDX]));
    g_runSeconds = atoi(argv[SIXTH_ARG_IDX]);
    if (g_runSeconds <= 0) {
        g_runSeconds = 5;
    }

    printf("Loopback config -> rate: %d, channels: %d, format: %d, frameSize: %d, speed: %.2f, run: %d s\n",
        g_samplingRate, g_channelCount, g_sampleFormat, g_frameSize, g_speed, g_runSeconds);

    AudioHandles renderer {};
    AudioHandles capturer {};
    AudioHandles toneRenderer {};
    if (!PrepareRenderer(renderer) || !PrepareCapturer(capturer) || !PrepareToneRenderer(toneRenderer)) {
        Cleanup(renderer, capturer, toneRenderer);
        return 0;
    }

    auto* renderHandle = static_cast<OH_AudioRenderer*>(renderer.stream);
    auto* captureHandle = static_cast<OH_AudioCapturer*>(capturer.stream);
    auto* toneHandle = static_cast<OH_AudioRenderer*>(toneRenderer.stream);

    OH_AudioStream_Result ret = OH_AudioCapturer_Start(captureHandle);
    printf("Start capturer ret: %d\n", ret);
    ret = OH_AudioRenderer_Start(renderHandle);
    printf("Start renderer ret: %d\n", ret);
    ret = OH_AudioRenderer_Start(toneHandle);
    printf("Start tone renderer ret: %d\n", ret);

    g_captureEnabled.store(true, std::memory_order_release);
    g_toneAllowed.store(true, std::memory_order_release);
    std::thread toneGate([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(BUFFER_BEFORE_TONE_MS));
        g_captureEnabled.store(false, std::memory_order_release);
    });

    const int32_t bytesPerSample = GetBytesPerSample();
    printf("Bytes per sample: %d\n", bytesPerSample);

    for (int32_t t = 0; t < g_runSeconds && !g_stop.load(); ++t) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        int64_t framesCaptured = 0;
        int64_t framesRendered = 0;
        (void)OH_AudioCapturer_GetFramesRead(captureHandle, &framesCaptured);
        (void)OH_AudioRenderer_GetFramesWritten(renderHandle, &framesRendered);
        printf("t=%d s, captured: %" PRId64 " frames, rendered: %" PRId64 "\n", t + 1, framesCaptured, framesRendered);
    }

    g_stop.store(true, std::memory_order_release);
    g_cv.notify_all();
    if (toneGate.joinable()) {
        toneGate.join();
    }
    Cleanup(renderer, capturer, toneRenderer);
    return 0;
}
