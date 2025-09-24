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

#undef LOG_TAG
#define LOG_TAG "AudioStreamConcurrencyDetector"

#include "audio_stream_concurrency_detector.h"

#include "hisysevent.h"
#include "audio_common_log.h"
#include "audio_utils.h"
#include "parameter.h"
#include "parameters.h"

namespace OHOS {
namespace AudioStrandard {

void AudioStreamConcurrencyDetector::ReportHisysevent(struct AudioStreamConcurrDetectorReportInfo &info)
{
    for (const auto streamId : info.streamIds) {
        info.startTimes.push_back(streamConcurrencyInfoMap_[info.uid][info.usage][streamId].startTime);
        info.updateTimes.push_back(streamConcurrencyInfoMap_[info.uid][info.usage][streamId].updateTime);
    }

    auto ret = HiSysEventWrite(HiviewDFX::HiSysEvent::Domain::AUDIO, "STREAM_CONCURRENCY_DETECTOR",
        HiviewDFX::HiSysEvent::EventType::STATISTIC,
        "UID", static_cast<uint32_t>(info.uid),
        "APPNAME", info.appName,
        "STREAMUSAGE", static_cast<uint32_t>(info.usage),
        "STREAMIDS", info.streamIds,
        "STARTTIME", info.startTimes,
        "UPDATETIME", info.updateTimes);

    CHECK_AND_RETURN_LOG(!ret, "write event fail: AUDIO_STREAM_CONCURRENCY_DETECTOR, ret = %{public}d", ret);
}

void AudioStreamConcurrencyDetector::CheckIsOtherStreamRunning(const AudioProcessConfig &config,
    const uint32_t streamId)
{
    struct AudioStreamConcurrDetectorReportInfo info {
        .uid = config.appInfo.appUid,
        .usage = config.rendererInfo.streamUsage,
    };

    info.appName = GetBundleNameByToken(config.appInfo.appTokenId);
    info.streamIds.push_back(streamId);

    unsigned int index = 1;
    for (auto p : streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage]) {
        if ((p.second.updateTime - p.second.startTime >= threshold) && (p.first != streamId)) {
            info.streamIds.push_back(p.first);
            index++;
        }

        CHECK_AND_BREAK_LOG(info.streamIds.size() <= maxStreamNums, "over max stream nums, break");
    }

    CHECK_AND_RETURN_LOG(info.streamIds.size() > 1, "no other running stream");

    ReportHisysevent(info);
}

void AudioStreamConcurrencyDetector::UpdateRecord(const AudioProcessConfig &config, const uint32_t streamId)
{
    streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage][streamId].updateTime =
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_lock::now().time_since_epoch()).count();

    if (streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage][streamId].startTime == 0) {
        streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage][streamId].startTime =
            streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage][streamId].updateTime;
    }
}

void AudioStreamConcurrencyDetector::UpdateWriteTime(const AudioProcessConfig &config, const uint32_t streamId)
{
    CHECK_AND_RETURN_LOG((config.audioMode != AUDIO_MODE_RECORD) && isEnabled_,
        "unsupport stream, no need to update");

    std::lock_guard<std::mutex> lock(concurrencyInfoMapLock_);

    if (!IsStreamRecorded(config, streamId)) {
        InsertNewRecord(config, streamId);
        return;
    }

    UpdateRecord(config, streamId);

    CHECK_AND_RETURN_LOG(
        (streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage][streamId].isReported == false) &&
        (streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage][streamId].updateTime -
        streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage][streamId].startTime >= threshold),
        "This stream had been reported, dont need to check");

    CheckIsOtherStreamRunning(config, streamId);
}

void AudioStreamConcurrencyDetector::RemoveStream(const AudioProcessConfig &config, const uint32_t streamId)
{
    CHECK_AND_RETURN_LOG((config.audioMode != AUDIO_MODE_RECORD) && isEnabled_,
        "unsupport stream, no need to remove");

    std::lock_guard<std::mutex> lock(concurrencyInfoMapLock_);

    auto uidIt = streamConcurrencyInfoMap_.find(config.appInfo.appUid);
    CHECK_AND_RETURN_LOG(uidIt != streamConcurrencyInfoMap_.end(), "uid is not exist");

    auto streamUsageIt = uidIt->second.find(config.rendererInfo.streamUsage);
    CHECK_AND_RETURN_LOG(streamUsageIt != uidIt->second.end(), "streamUsage is not exist");

    auto streamIdIt = streamUsageIt->second.find(config.appInfo.appUid);
    CHECK_AND_RETURN_LOG(streamIdIt != streamUsageIt->second.end(), "streamId is not exist");

    streamConcurrencyInfoMap_[config.appInfo.appUid][config.rendererInfo.streamUsage].erase(streamIdIt);
}

AudioStreamConcurrencyDetector& AudioStreamConcurrencyDetector::GetInstance()
{
    static AudioStreamConcurrencyDetector instance;
    return instance;
}

AudioStreamConcurrencyDetector::AudioStreamConcurrencyDetector()
{
    isEnabled_ = !(OHOS::system::GetBoolParameter("const.audio.volume_apply_to_all", false))
}
}
}