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
#ifndef LOG_TAG
#define LOG_TAG "AudioSinkLatencyFetcher"
#endif

#include "audio_sink_latency_fetcher.h"
#include "audio_common_log.h"

namespace OHOS {
namespace AudioStandard {
SinkLatencyFetcherManager &SinkLatencyFetcherManager::GetInstance()
{
    static SinkLatencyFetcherManager instance;
    return instance;
}

SinkLatencyFetcherManager::SinkLatencyFetcher::SinkLatencyFetcher(uint32_t renderId, FetchLatencyFunc provider)
    : renderId_(renderId), provider_(std::move(provider)),
      cacheEntry_(std::make_shared<SinkLatencyCacheEntry>())
{
}

int32_t SinkLatencyFetcherManager::SinkLatencyFetcher::operator()(uint32_t &latency)
{
    if (cacheEntry_->cached.load(std::memory_order_acquire)) {
        latency = cacheEntry_->value.load(std::memory_order_relaxed);
        return SUCCESS;
    }
    uint32_t sinkLatency = 0;
    CHECK_AND_RETURN_RET_LOG(provider_, ERR_INVALID_PARAM, "provider is null for renderId %{public}u", renderId_);
    int32_t ret = provider_(renderId_, sinkLatency);
    if (ret != SUCCESS) {
        if (ret == ERR_LATENCY_DEFAULT_VALUE) {
            AUDIO_ERR_LOG("Latency provider returns default value for renderId %{public}u", renderId_);
            latency = sinkLatency;
            return SUCCESS;
        }
        return ret;
    }
    cacheEntry_->value.store(sinkLatency, std::memory_order_relaxed);
    cacheEntry_->cached.store(true, std::memory_order_release);
    latency = sinkLatency;
    return SUCCESS;
}

std::function<int32_t (uint32_t &)> SinkLatencyFetcherManager::CreateFetcher(
    uint32_t renderId, const FetchLatencyFunc &provider)
{
    return SinkLatencyFetcher(renderId, provider);
}

void SinkLatencyFetcherManager::RegisterProvider(uint32_t renderId, const FetchLatencyFunc &provider)
{
    std::lock_guard<std::mutex> lock(mutex_);
    providerMap_[renderId] = provider;
}

std::function<int32_t (uint32_t &)> SinkLatencyFetcherManager::EnsureFetcher(uint32_t renderId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = fetcherMap_.find(renderId);
    if (it != fetcherMap_.end()) {
        return it->second;
    }
    auto providerIt = providerMap_.find(renderId);
    CHECK_AND_RETURN_RET_LOG(providerIt != providerMap_.end(), nullptr, "provider not found for renderId %{public}u",
        renderId);
    auto fetcher = CreateFetcher(renderId, providerIt->second);
    fetcherMap_[renderId] = fetcher;
    return fetcher;
}

void SinkLatencyFetcherManager::RemoveFetcherById(uint32_t renderId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    fetcherMap_.erase(renderId);
    providerMap_.erase(renderId);
}
} // namespace AudioStandard
} // namespace OHOS
