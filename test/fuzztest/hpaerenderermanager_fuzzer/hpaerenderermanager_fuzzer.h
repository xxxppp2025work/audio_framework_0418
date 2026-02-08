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
#ifndef HPAE_RENDERER_MANAGER_FUZZER_H
#define HPAE_RENDERER_MANAGER_FUZZER_H

#include "audio_info.h"
#include "hpae_info.h"
#include "hpae_renderer_manager.h"
#include "hpae_sink_info.h"
#include "hpae_stream_info.h"
#include <memory>
#include <vector>

namespace OHOS {
namespace AudioStandard {
namespace HPAE {

using namespace std;

constexpr size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
const uint32_t DEFAULT_FRAME_LENGTH = 960;

extern const std::vector<AudioSamplingRate> SUPPORTED_SAMPLE_RATES;
extern const std::vector<AudioChannel> SUPPORTED_CHANNELS;
extern const std::vector<AudioSampleFormat> SUPPORTED_FORMATS;

template<class T>
T GetData();

template<class T>
uint32_t GetArrLength(T& arr);

template<class T>
void RoundVal(T &roundVal, const std::vector<T>& list);

void GetFuzzSinkInfo(HpaeSinkInfo &sinkInfo);
void GetFuzzStreamInfo(HpaeStreamInfo &streamInfo);

typedef void (*TestFuncs)();
extern TestFuncs g_testFuncs[];

bool FuzzTest(const uint8_t* rawData, size_t size);

} // namespace HPAE
} // namespace AudioStandard
} // namespace OHOS

#endif // HPAE_RENDERER_MANAGER_FUZZER_H
