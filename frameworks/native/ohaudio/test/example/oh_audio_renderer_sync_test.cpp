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

#include <atomic>
#include <chrono>
#include <cmath>
#include <cinttypes>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include "common/native_audiostreambuilder.h"
#include "native_audiorenderer.h"

namespace AudioSyncPlayTest {
constexpr int32_t FIRST_ARG_IDX = 1;  // samplingRate
constexpr int32_t SECOND_ARG_IDX = 2; // channelCount
constexpr int32_t THIRD_ARG_IDX = 3;  // latencyMode
constexpr int32_t FOUR_ARG_IDX = 4;   // sampleFormat
constexpr int32_t FIFTH_ARG_IDX = 5;  // frameSize
constexpr int32_t SIXTH_ARG_IDX = 6;  // speed
constexpr int32_t SEVENTH_ARG_IDX = 7; // startDelayMs
constexpr int32_t EIGHTH_ARG_IDX = 8;  // intervalMs
constexpr int32_t NINTH_ARG_IDX = 9;   // burstCount
constexpr int32_t WAIT_INTERVAL_MS = 200;
constexpr int32_t REQUIRED_ARGC = 10;
constexpr double TWO_PI = 6.283185307179586;

struct RenderContext {
    std::atomic<bool> readEnd = false;
    std::atomic<bool> firstFrameSent = false;
    int32_t burstsSent = 0;
    double phase = 0.0;
    std::string name;
};

struct RendererInstance {
    RenderContext ctx;
    OH_AudioStreamBuilder* builder = nullptr;
    OH_AudioRenderer* renderer = nullptr;
};

std::mutex g_startMutex;
std::condition_variable g_startCv;
std::chrono::steady_clock::time_point g_targetStart;
std::atomic<int32_t> g_burstToken = -1;
int32_t g_intervalMs = 600;
int32_t g_totalBursts = 10;
double g_toneFreq = 440.0;
int32_t g_samplingRate = 48000;
int32_t g_channelCount = 2;
int32_t g_latencyMode = 0;
int32_t g_sampleFormat = 1;
int32_t g_frameSize = 240;
float g_speed = 1.0f;
int32_t g_startDelayMs = 2000;

static std::chrono::steady_clock::time_point WaitForBurst(int32_t burstIndex)
{
    auto targetTime = g_targetStart + std::chrono::milliseconds(static_cast<int64_t>(g_intervalMs) * burstIndex);
    std::unique_lock<std::mutex> lock(g_startMutex);
    g_startCv.wait(lock, [burstIndex]() {
        return g_burstToken.load(std::memory_order_acquire) >= burstIndex;
    });
    return targetTime;
}

static void BurstPacer()
{
    for (int32_t i = 0; i < g_totalBursts; ++i) {
        auto releaseTime = g_targetStart + std::chrono::milliseconds(static_cast<int64_t>(g_intervalMs) * i);
        std::this_thread::sleep_until(releaseTime);
        {
            std::lock_guard<std::mutex> lock(g_startMutex);
            g_burstToken.store(i, std::memory_order_release);
        }
        g_startCv.notify_all();
    }
}

static int32_t AudioRendererOnWriteData(OH_AudioRenderer* renderer, void* userData, void* buffer, int32_t bufferLen)
{
    auto* ctx = static_cast<RenderContext*>(userData);
    if (ctx == nullptr || buffer == nullptr || bufferLen <= 0) {
        return 0;
    }

    if (ctx->readEnd.load(std::memory_order_acquire)) {
        (void)memset(buffer, 0, bufferLen);
        return 0;
    }

    auto targetTime = WaitForBurst(ctx->burstsSent);
    auto now = std::chrono::steady_clock::now();
    if (now < targetTime) {
        std::this_thread::sleep_until(targetTime);
    }
    if (!ctx->firstFrameSent.load(std::memory_order_acquire)) {
        ctx->firstFrameSent.store(true, std::memory_order_release);
        auto timeNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        printf("[%s] first frame released at %" PRId64 " ns\n", ctx->name.c_str(), static_cast<int64_t>(timeNs));
    }

    int32_t bytesPerSample = 0;
    switch (g_sampleFormat) {
        case AUDIOSTREAM_SAMPLE_S16LE:
            bytesPerSample = sizeof(int16_t);
            break;
        case AUDIOSTREAM_SAMPLE_S32LE:
            bytesPerSample = sizeof(int32_t);
            break;
        case AUDIOSTREAM_SAMPLE_F32LE:
            bytesPerSample = sizeof(float);
            break;
        default:
            bytesPerSample = 0;
            break;
    }
    if (bytesPerSample == 0) {
        printf("[%s] Unsupported sample format: %d\n", ctx->name.c_str(), g_sampleFormat);
        (void)memset(buffer, 0, bufferLen);
        ctx->readEnd.store(true, std::memory_order_release);
        return 0;
    }

    const int32_t frameSamples = bufferLen / bytesPerSample;
    const int32_t channels = (g_channelCount > 0) ? g_channelCount : 1;
    const double amplitudeInt16 = 0.25 * static_cast<double>(INT16_MAX);
    const double amplitudeInt32 = 0.25 * static_cast<double>(INT32_MAX);
    const double amplitudeFloat = 0.25;
    const double phaseStep = TWO_PI * g_toneFreq / static_cast<double>(g_samplingRate);
    double phase = ctx->phase;

    if (g_sampleFormat == AUDIOSTREAM_SAMPLE_S16LE) {
        auto* out = static_cast<int16_t*>(buffer);
        for (int32_t i = 0; i < frameSamples; i += channels) {
            double sample = sin(phase) * amplitudeInt16;
            int16_t val = static_cast<int16_t>(sample);
            for (int32_t ch = 0; ch < channels && (i + ch) < frameSamples; ch++) {
                out[i + ch] = val;
            }
            phase += phaseStep;
            if (phase > TWO_PI) {
                phase -= TWO_PI;
            }
        }
    } else if (g_sampleFormat == AUDIOSTREAM_SAMPLE_S32LE) {
        auto* out = static_cast<int32_t*>(buffer);
        for (int32_t i = 0; i < frameSamples; i += channels) {
            double sample = sin(phase) * amplitudeInt32;
            int32_t val = static_cast<int32_t>(sample);
            for (int32_t ch = 0; ch < channels && (i + ch) < frameSamples; ch++) {
                out[i + ch] = val;
            }
            phase += phaseStep;
            if (phase > TWO_PI) {
                phase -= TWO_PI;
            }
        }
    } else if (g_sampleFormat == AUDIOSTREAM_SAMPLE_F32LE) {
        auto* out = static_cast<float*>(buffer);
        for (int32_t i = 0; i < frameSamples; i += channels) {
            float val = static_cast<float>(sin(phase) * amplitudeFloat);
            for (int32_t ch = 0; ch < channels && (i + ch) < frameSamples; ch++) {
                out[i + ch] = val;
            }
            phase += phaseStep;
            if (phase > TWO_PI) {
                phase -= TWO_PI;
            }
        }
    }
    ctx->phase = phase;

    ctx->burstsSent++;
    if (ctx->burstsSent >= g_totalBursts) {
        ctx->readEnd.store(true, std::memory_order_release);
    }
    return 0;
}

static int32_t AudioErrCallback(OH_AudioRenderer* renderer, void* userData, OH_AudioStream_Result error)
{
    (void)renderer;
    (void)userData;
    printf("AudioErrCallback error code: %d\n", error);
    return 0;
}

static int32_t AudioInterruptCallback(OH_AudioRenderer* renderer, void* userData,
    OH_AudioInterrupt_ForceType type, OH_AudioInterrupt_Hint hint)
{
    (void)renderer;
    (void)userData;
    printf("AudioInterruptCallback type: %d hint: %d\n", type, hint);
    return 0;
}

static int32_t AudioEventCallback(OH_AudioRenderer* renderer, void* userData, OH_AudioStream_Event event)
{
    (void)renderer;
    (void)userData;
    printf("AudioEventCallback event: %d\n", event);
    return 0;
}

static void AudioRendererDeviceChangeCb(OH_AudioRenderer* renderer, void* userData,
    OH_AudioStream_DeviceChangeReason reason)
{
    (void)renderer;
    (void)userData;
    printf("AudioRendererDeviceChangeCb reason: %d\n", reason);
}

static bool PrepareRenderer(RendererInstance& instance, bool useLowLatency)
{
    OH_AudioStream_Type type = AUDIOSTREAM_TYPE_RENDERER;
    OH_AudioStreamBuilder* builder = nullptr;
    OH_AudioStream_Result ret = OH_AudioStreamBuilder_Create(&builder, type);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("[%s] Failed to create builder, ret=%d\n", instance.ctx.name.c_str(), ret);
        return false;
    }

    OH_AudioStreamBuilder_SetSamplingRate(builder, g_samplingRate);
    OH_AudioStreamBuilder_SetChannelCount(builder, g_channelCount);
    auto latency = useLowLatency ? AUDIOSTREAM_LATENCY_MODE_FAST
        : static_cast<OH_AudioStream_LatencyMode>(g_latencyMode);
    OH_AudioStreamBuilder_SetLatencyMode(builder, latency);
    OH_AudioStreamBuilder_SetSampleFormat(builder, static_cast<OH_AudioStream_SampleFormat>(g_sampleFormat));
    OH_AudioStreamBuilder_SetFrameSizeInCallback(builder, g_frameSize);
    OH_AudioStreamBuilder_SetRendererInfo(builder, AUDIOSTREAM_USAGE_MOVIE);

    OH_AudioRenderer_Callbacks callbacks {};
    callbacks.OH_AudioRenderer_OnWriteData = AudioRendererOnWriteData;
    callbacks.OH_AudioRenderer_OnError = AudioErrCallback;
    callbacks.OH_AudioRenderer_OnInterruptEvent = AudioInterruptCallback;
    callbacks.OH_AudioRenderer_OnStreamEvent = AudioEventCallback;
    ret = OH_AudioStreamBuilder_SetRendererCallback(builder, callbacks, &instance.ctx);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("[%s] Failed to set callbacks, ret=%d\n", instance.ctx.name.c_str(), ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    OH_AudioRenderer_OutputDeviceChangeCallback deviceChangeCb = AudioRendererDeviceChangeCb;
    OH_AudioStreamBuilder_SetRendererOutputDeviceChangeCallback(builder, deviceChangeCb, &instance.ctx);

    OH_AudioRenderer* renderer = nullptr;
    ret = OH_AudioStreamBuilder_GenerateRenderer(builder, &renderer);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("[%s] Failed to generate renderer, ret=%d\n", instance.ctx.name.c_str(), ret);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    ret = OH_AudioRenderer_SetSpeed(renderer, g_speed);
    if (ret != AUDIOSTREAM_SUCCESS) {
        printf("[%s] Failed to set speed, ret=%d\n", instance.ctx.name.c_str(), ret);
        OH_AudioRenderer_Release(renderer);
        OH_AudioStreamBuilder_Destroy(builder);
        return false;
    }

    instance.builder = builder;
    instance.renderer = renderer;
    return true;
}

static void StopAndRelease(RendererInstance& instance)
{
    if (instance.renderer != nullptr) {
        (void)OH_AudioRenderer_Stop(instance.renderer);
        (void)OH_AudioRenderer_Release(instance.renderer);
        instance.renderer = nullptr;
    }
    if (instance.builder != nullptr) {
        (void)OH_AudioStreamBuilder_Destroy(instance.builder);
        instance.builder = nullptr;
    }
}

static void PrintUsage()
{
    printf("Usage: ./oh_audio_renderer_sync_test "
        "<samplingRate> <channelCount> <latencyMode> <sampleFormat> "
        "<frameSize> <speed> <startDelayMs> <intervalMs> <burstCount>\n");
    printf("Example: ./oh_audio_renderer_sync_test 48000 2 1 1 240 1 2000 600 10\n");
}
} // namespace AudioSyncPlayTest

int main(int argc, char* argv[])
{
    using namespace AudioSyncPlayTest;
    if ((argv == nullptr) || (argc < REQUIRED_ARGC)) {
        PrintUsage();
        return 0;
    }

    g_samplingRate = atoi(argv[FIRST_ARG_IDX]);
    g_channelCount = atoi(argv[SECOND_ARG_IDX]);
    g_latencyMode = atoi(argv[THIRD_ARG_IDX]);
    g_sampleFormat = atoi(argv[FOUR_ARG_IDX]);
    g_frameSize = atoi(argv[FIFTH_ARG_IDX]);
    g_speed = static_cast<float>(atof(argv[SIXTH_ARG_IDX]));
    g_startDelayMs = atoi(argv[SEVENTH_ARG_IDX]);
    g_intervalMs = atoi(argv[EIGHTH_ARG_IDX]);
    g_totalBursts = atoi(argv[NINTH_ARG_IDX]);
    if (g_intervalMs <= 0) {
        g_intervalMs = 600;
    }
    if (g_totalBursts <= 0) {
        g_totalBursts = 1;
    }
    printf("Sample rate: %d, Channels: %d, LatencyMode: %d, SampleFormat: %d\n",
        g_samplingRate, g_channelCount, g_latencyMode, g_sampleFormat);
    printf("FrameSize: %d, Speed: %.2f, start delay: %d ms, interval: %d ms, bursts: %d\n",
        g_frameSize, g_speed, g_startDelayMs, g_intervalMs, g_totalBursts);
    printf("Stream1 latency: %d, Stream2 latency: %d (FAST), both usage: MOVIE\n",
        g_latencyMode, AUDIOSTREAM_LATENCY_MODE_FAST);

    RendererInstance stream1;
    RendererInstance stream2;
    stream1.ctx.name = "stream1";
    stream2.ctx.name = "stream2";

    if (!PrepareRenderer(stream1, false) || !PrepareRenderer(stream2, true)) {
        StopAndRelease(stream1);
        StopAndRelease(stream2);
        return 0;
    }

    g_targetStart = std::chrono::steady_clock::now() + std::chrono::milliseconds(g_startDelayMs);
    std::thread pacerThread(BurstPacer);

    OH_AudioStream_Result ret = OH_AudioRenderer_Start(stream1.renderer);
    printf("[stream1] start ret: %d\n", ret);
    ret = OH_AudioRenderer_Start(stream2.renderer);
    printf("[stream2] start ret: %d\n", ret);

    while (!(stream1.ctx.readEnd.load(std::memory_order_acquire) &&
             stream2.ctx.readEnd.load(std::memory_order_acquire))) {
        std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_INTERVAL_MS));
        int64_t frames1 = 0;
        int64_t frames2 = 0;
        (void)OH_AudioRenderer_GetFramesWritten(stream1.renderer, &frames1);
        (void)OH_AudioRenderer_GetFramesWritten(stream2.renderer, &frames2);
        printf("frames written -- stream1: %" PRId64 " stream2: %" PRId64 "\n", frames1, frames2);
    }

    if (pacerThread.joinable()) {
        pacerThread.join();
    }
    StopAndRelease(stream1);
    StopAndRelease(stream2);
    return 0;
}
