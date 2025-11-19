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

#include "audio_sink_latency_fetcher.h"

#include "manager/hdi_adapter_manager.h"
#include "audio_log.h"

namespace OHOS {
namespace AudioStandard {
SinkLatencyFetcherManager &SinkLatencyFetcherManager::GetInstance()
{
    static SinkLatencyFetcherManager instance;
    return instance;
}

std::string SinkLatencyFetcherManager::MakeKey(const std::string &deviceClass,
    const std::string &deviceNetId) const
{
    return deviceClass + "#" + deviceNetId;
}

std::shared_ptr<std::function<int32_t (uint32_t &)>> SinkLatencyFetcherManager::CreateFetcher(
    const std::string &deviceClass, const std::string &deviceNetId)
{
    auto cacheEntry = std::make_shared<SinkLatencyCacheEntry>();
    return std::make_shared<std::function<int32_t (uint32_t &)>>( [deviceClass, deviceNetId,
        cacheEntry](uint32_t &latency) -> int32_t {
        if (cacheEntry->cached.load(std::memory_order_acquire)) {
            latency = cacheEntry->value.load(std::memory_order_relaxed);
            return SUCCESS;
        }
        uint32_t renderId = HdiAdapterManager::GetInstance().GetRenderIdByDeviceClass(deviceClass,
            deviceNetId, false);
        std::shared_ptr<IAudioRenderSink> audioRendererSink =
            HdiAdapterManager::GetInstance().GetRenderSink(renderId, false);
        CHECK_AND_RETURN_RET_LOG(audioRendererSink != nullptr, ERR_INVALID_OPERATION,
            "audioRendererSink is null, deviceClass %{public}s", deviceClass.c_str());
        uint32_t sinkLatency = 0;
        int32_t ret = audioRendererSink->GetLatency(sinkLatency);
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "audioRendererSink GetLatency failed %{public}d", ret);
        cacheEntry->value.store(sinkLatency, std::memory_order_release);
        cacheEntry->cached.store(true, std::memory_order_release);
        latency = sinkLatency;
        return SUCCESS;
    });
}

std::shared_ptr<std::function<int32_t (uint32_t &)>> SinkLatencyFetcherManager::EnsureFetcher(
    const std::string &deviceClass, const std::string &deviceNetId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::string key = MakeKey(deviceClass, deviceNetId);
    auto it = fetcherMap_.find(key);
    if (it != fetcherMap_.end()) {
        return it->second;
    }
    auto fetcher = CreateFetcher(deviceClass, deviceNetId);
    fetcherMap_[key] = fetcher;
    return fetcher;
}

void SinkLatencyFetcherManager::ResetFetcher(const std::string &deviceClass, const std::string &deviceNetId)
{
    auto fetcher = CreateFetcher(deviceClass, deviceNetId);
    std::lock_guard<std::mutex> lock(mutex_);
    std::string key = MakeKey(deviceClass, deviceNetId);
    fetcherMap_[key] = fetcher;
}
} // namespace AudioStandard
} // namespace OHOS
