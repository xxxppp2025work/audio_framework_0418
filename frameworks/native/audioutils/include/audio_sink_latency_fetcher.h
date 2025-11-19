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

#ifndef AUDIO_SINK_LATENCY_FETCHER_H
#define AUDIO_SINK_LATENCY_FETCHER_H

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>

#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {
class SinkLatencyFetcherManager {
public:
    static SinkLatencyFetcherManager &GetInstance();

    std::shared_ptr<std::function<int32_t (uint32_t &)>> EnsureFetcher(
        const std::string &deviceClass, const std::string &deviceNetId);
    void ResetFetcher(const std::string &deviceClass, const std::string &deviceNetId);

private:
    SinkLatencyFetcherManager() = default;
    ~SinkLatencyFetcherManager() = default;
    SinkLatencyFetcherManager(const SinkLatencyFetcherManager &) = delete;
    SinkLatencyFetcherManager &operator=(const SinkLatencyFetcherManager &) = delete;

    std::shared_ptr<std::function<int32_t (uint32_t &)>> CreateFetcher(
        const std::string &deviceClass, const std::string &deviceNetId);
    std::string MakeKey(const std::string &deviceClass, const std::string &deviceNetId) const;

    struct SinkLatencyCacheEntry {
        std::atomic<bool> cached {false};
        std::atomic<uint32_t> value {0};
    };

    std::mutex mutex_;
    std::unordered_map<std::string, std::shared_ptr<std::function<int32_t (uint32_t &)>>> fetcherMap_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_SINK_LATENCY_FETCHER_H
