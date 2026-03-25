/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioPerformanceMonitor"
#endif

#include "audio_performance_monitor.h"
#include "audio_performance_monitor_c.h"
#include "xperf_adapter.h"
#include <memory>
#include <string>
#include "audio_errors.h"
#include "media_monitor_manager.h"
#include "audio_common_log.h"
#include "audio_utils.h"
#include "audio_utils_c.h"
#include "audio_bundle_manager.h"
#include "app_mgr_client.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B83
namespace OHOS {
namespace AudioStandard {
namespace {
const int32_t FAST_DURATION_MS = 5; // 5ms
const int32_t NORMAL_DURAION_MS = 20; // 20ms
}

AudioPerformanceMonitor &AudioPerformanceMonitor::GetInstance()
{
    static AudioPerformanceMonitor mgr;
    return mgr;
}

void AudioPerformanceMonitor::RecordSilenceState(uint32_t sessionId, bool isSilence, AudioPipeType pipeType,
    uint32_t uid)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    if (silenceDetectMap_.find(sessionId) == silenceDetectMap_.end()) {
        CHECK_AND_RETURN_LOG(silenceDetectMap_.size() < MAX_MAP_SIZE, "silenceDetectMap_ overSize!");
        AUDIO_INFO_LOG("start record silence state of sessionId : %{public}d", sessionId);
        silenceDetectMap_[sessionId].silenceStateCount = MAX_SILENCE_FRAME_COUNT + 1;
        silenceDetectMap_[sessionId].historyStateDeque.clear();
    }
    silenceDetectMap_[sessionId].pipeType = pipeType; // update pipeType info
    silenceDetectMap_[sessionId].historyStateDeque.push_back(isSilence);
    if (silenceDetectMap_[sessionId].historyStateDeque.size() > MAX_RECORD_QUEUE_SIZE) {
        silenceDetectMap_[sessionId].historyStateDeque.pop_front();
    }
    JudgeNoise(sessionId, isSilence, uid);
}

void AudioPerformanceMonitor::StartSilenceMonitor(uint32_t sessionId, uint32_t tokenId, int32_t appPid,
    uint32_t rendererFlag, bool hasDdl)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    if (silenceDetectMap_.find(sessionId) == silenceDetectMap_.end()) {
        CHECK_AND_RETURN_LOG(silenceDetectMap_.size() < MAX_MAP_SIZE, "silenceDetectMap_ overSize!");
        AUDIO_INFO_LOG("start record silence state of sessionId : %{public}d", sessionId);
    }
    silenceDetectMap_[sessionId].silenceStateCount = MAX_SILENCE_FRAME_COUNT + 1;
    silenceDetectMap_[sessionId].historyStateDeque.clear();
    silenceDetectMap_[sessionId].tokenId = tokenId; // record tokenId to get bundle name
    silenceDetectMap_[sessionId].appPid = appPid;
    silenceDetectMap_[sessionId].rendererFlag = rendererFlag;
    silenceDetectMap_[sessionId].hasDdl = hasDdl;
    silenceDetectMap_[sessionId].isRunning = true;
}

void AudioPerformanceMonitor::PauseSilenceMonitor(uint32_t sessionId)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    if (silenceDetectMap_.find(sessionId) == silenceDetectMap_.end()) {
        return;
    }
    silenceDetectMap_[sessionId].isRunning = false;
}

void AudioPerformanceMonitor::DeleteSilenceMonitor(uint32_t sessionId)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    CHECK_AND_RETURN(silenceDetectMap_.find(sessionId) != silenceDetectMap_.end());
    AUDIO_INFO_LOG("delete sessionId %{public}d silence Monitor!", sessionId);
    silenceDetectMap_.erase(sessionId);
}

void AudioPerformanceMonitor::ReportWriteSlow(AdapterType adapterType, int32_t overtimeMs)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    HILOG_COMM_WARN("[ReportWriteSlow]AdapterType %{public}d, PipeType %{public}d, write time "
        "interval %{public}d ms! overTime!", adapterType, PIPE_TYPE_MAP[adapterType], overtimeMs);
    AUTO_CTRACE("Fast pipe OVERTIME_EVENT, overtimeMs: %d, pipeType %d, adapterType: %d", overtimeMs,
        PIPE_TYPE_MAP[adapterType], adapterType);
    ReportEvent(OVERTIME_EVENT, overtimeMs, PIPE_TYPE_MAP[adapterType], adapterType);
}

void AudioPerformanceMonitor::RecordTimeStamp(AdapterType adapterType, int64_t curTimeStamp)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    CHECK_AND_RETURN_LOG(adapterType > AdapterType::ADAPTER_TYPE_UNKNOWN &&
        adapterType < AdapterType::ADAPTER_TYPE_MAX, "invalid adapterType: %{public}d", adapterType);
    if (overTimeDetectMap_.find(adapterType) == overTimeDetectMap_.end()) {
        CHECK_AND_RETURN_LOG(overTimeDetectMap_.size() < MAX_MAP_SIZE, "overTimeDetectMap_ overSize!");
        AUDIO_INFO_LOG("start record adapterType: %{public}d", adapterType);
        overTimeDetectMap_[adapterType] = curTimeStamp;
        return;
    }

    // init lastwritten time when start or resume to avoid overtime
    if (curTimeStamp == INIT_LASTWRITTEN_TIME || overTimeDetectMap_[adapterType] == INIT_LASTWRITTEN_TIME) {
        overTimeDetectMap_[adapterType] = curTimeStamp;
        return;
    }

    if (curTimeStamp - overTimeDetectMap_[adapterType] > MAX_WRITTEN_INTERVAL[adapterType]) {
        int64_t rawOvertimeMs = (curTimeStamp - overTimeDetectMap_[adapterType]) / AUDIO_NS_PER_MS;
        int32_t overtimeMs = static_cast<int32_t>(rawOvertimeMs < 0 ? 0 :
            (rawOvertimeMs >= INT32_MAX ? INT32_MAX : rawOvertimeMs));
        AUDIO_WARNING_LOG("AdapterType %{public}d, PipeType %{public}d, write time interval %{public}d ms! overTime!",
            adapterType, PIPE_TYPE_MAP[adapterType], overtimeMs);
        AUTO_CTRACE("Audio HAL detect OVERTIME_EVENT, overtimeMs: %d, pipeType %d, adapterType: %d",
            overtimeMs, PIPE_TYPE_MAP[adapterType], adapterType);
        ReportEvent(OVERTIME_EVENT, overtimeMs, PIPE_TYPE_MAP[adapterType], adapterType);
    }
    overTimeDetectMap_[adapterType] = curTimeStamp;
}

void AudioPerformanceMonitor::DeleteOvertimeMonitor(AdapterType adapterType)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    CHECK_AND_RETURN(overTimeDetectMap_.find(adapterType) != overTimeDetectMap_.end());
    AUDIO_INFO_LOG("delete adapterType %{public}d overTime Monitor!", adapterType);
    overTimeDetectMap_.erase(adapterType);
}

void AudioPerformanceMonitor::DumpMonitorInfo(std::string &dumpString)
{
    std::lock_guard<std::mutex> lock(monitorMutex_);
    dumpString += "\n----------silenceMonitor----------\n";
    dumpString += "streamId\tcountNum\tcurState\n";
    for (auto it = silenceDetectMap_.begin(); it != silenceDetectMap_.end(); ++it) {
        dumpString += std::to_string(it->first) + "\t\t" + std::to_string(it->second.silenceStateCount) + "\t\t";
        for (auto cit = it->second.historyStateDeque.begin(); cit != it->second.historyStateDeque.end(); ++cit) {
            dumpString += (*cit) ? "_" : "-";
        }
        dumpString += "\n";
    }
    dumpString += "\nLastSilenceReportTime: " +
        (silenceLastReportTime_ == INIT_LASTWRITTEN_TIME ?
            "not report yet" : ClockTime::NanoTimeToString(silenceLastReportTime_));

    dumpString += "\n\n----------overTimeMonitor----------\n";
    dumpString += "adapterType\tlastWrittenTime\n";
    for (auto it = overTimeDetectMap_.begin(); it != overTimeDetectMap_.end(); ++it) {
        dumpString += std::to_string(it->first) + "\t\t" + std::to_string(it->second) + "\n";
    }
    dumpString += "\nLastOverTimeReportTime: " +
        (overTimeLastReportTime_ == INIT_LASTWRITTEN_TIME ?
            "not report yet" : ClockTime::NanoTimeToString(overTimeLastReportTime_));
}

// we use silenceStateCount to record the silence frames bewteen two not silence frame
// need to check if sessionId exists before use
void AudioPerformanceMonitor::JudgeNoise(uint32_t sessionId, bool isSilence, uint32_t uid)
{
    if (isSilence) {
        silenceDetectMap_[sessionId].silenceStateCount++;
    } else {
        // we init the count value as the maxValue+1 to make it as normal state
        if (MIN_SILENCE_FRAME_COUNT <= silenceDetectMap_[sessionId].silenceStateCount &&
            silenceDetectMap_[sessionId].silenceStateCount <= MAX_SILENCE_FRAME_COUNT) {
            std::string printStr{};
            // for example: not Silent-> not Silent -> silent -> not Silent -> silent, will print "--_-_"
            while (silenceDetectMap_[sessionId].historyStateDeque.size() != 0) {
                printStr += silenceDetectMap_[sessionId].historyStateDeque.front() ? "_" : "-";
                silenceDetectMap_[sessionId].historyStateDeque.pop_front();
            }
            HILOG_COMM_WARN("[JudgeNoise]record %{public}d state, pipeType %{public}d for"
                "last %{public}zu times: %{public}s", sessionId, silenceDetectMap_[sessionId].pipeType,
                MAX_RECORD_QUEUE_SIZE, printStr.c_str());
            AUTO_CTRACE("Audio FWK detect SILENCE_EVENT, pipeType %d, PreState: %s",
                silenceDetectMap_[sessionId].pipeType, printStr.c_str());
            AudioPipeType pipeType = silenceDetectMap_[sessionId].pipeType;
            int32_t periodMs = static_cast<int32_t>(silenceDetectMap_[sessionId].silenceStateCount *
                (pipeType == PIPE_TYPE_OUT_LOWLATENCY ? FAST_DURATION_MS : NORMAL_DURAION_MS));
            ReportEvent(SILENCE_EVENT, periodMs, pipeType, ADAPTER_TYPE_UNKNOWN, uid);
            silenceDetectMap_[sessionId].silenceStateCount = MAX_SILENCE_FRAME_COUNT + 1;
            silenceDetectMap_[sessionId].historyStateDeque.clear();
            return;
        }
        silenceDetectMap_[sessionId].silenceStateCount = 0;
    }
}

std::string AudioPerformanceMonitor::GetRunningHapNames(AdapterType adapterType)
{
    // eg. com.test.hap1;com.test.hap2;
    WatchTimeout guard("GetRunningHapNames");
    std::stringstream hapNames;
    AudioPipeType pipeType = PIPE_TYPE_MAP[adapterType];
    for (auto item : silenceDetectMap_) {
        if (item.second.isRunning && item.second.pipeType == pipeType) {
            std::string name = AudioBundleManager::GetBundleNameByToken(item.second.tokenId);
            hapNames << name << ";";
        }
    }
    return hapNames.str();
}

bool AudioPerformanceMonitor::IsAppBackgroundByPid(int32_t appPid)
{
    if (appPid <= 0) {
        return false;
    }
    AppExecFwk::AppMgrClient appManager;
    AppExecFwk::RunningProcessInfo infos;
    appManager.GetRunningProcessInfoByPid(appPid, infos);
    uint8_t state = static_cast<uint8_t>(infos.state_);
    return state == static_cast<uint8_t>(AppExecFwk::AppProcessState::APP_STATE_BACKGROUND);
}

uint8_t AudioPerformanceMonitor::GetJankReason(DetectEvent reasonCode, uint32_t sessionId, AdapterType adapterType)
{
    uint8_t reason = REASON_PLAYBACK_JANK_DEFAULT;
    if (reasonCode == SILENCE_EVENT) {
        reason |= REASON_PLAYBACK_JANK_SILENCE;
    } else if (reasonCode == OVERTIME_EVENT) {
        reason |= REASON_PLAYBACK_JANK_OVERTIME;
        reason |= REASON_PLAYBACK_JANK_WRITE_CALLBACK_LONG;
    }

    auto appendReasonBySession = [&reason](const FrameRecordInfo &info, bool isBackground) {
        reason |= isBackground ? REASON_PLAYBACK_JANK_BACKGROUND : 0;
        if (!info.hasDdl) {
            reason |= REASON_PLAYBACK_JANK_NO_DDL;
            // ArkTS write callback is usually bound to app main-thread when no ddl scheduling is integrated.
            reason |= REASON_PLAYBACK_JANK_ARKTS_MAINTHREAD;
        }
        reason |= (info.rendererFlag != 0) ? REASON_PLAYBACK_JANK_RENDERER_FLAG : 0;
    };

    if (reasonCode == SILENCE_EVENT) {
        auto it = silenceDetectMap_.find(sessionId);
        if (it == silenceDetectMap_.end()) {
            return reason;
        }
        bool isBackground = IsAppBackgroundByPid(it->second.appPid);
        appendReasonBySession(it->second, isBackground);
        return reason;
    }

    AudioPipeType pipeType = PIPE_TYPE_MAP[adapterType];
    for (const auto &item : silenceDetectMap_) {
        if (!item.second.isRunning || item.second.pipeType != pipeType) {
            continue;
        }
        bool isBackground = IsAppBackgroundByPid(item.second.appPid);
        appendReasonBySession(item.second, isBackground);
    }
    return reason;
}

void AudioPerformanceMonitor::NotifyXperf(int32_t faultcode, uint32_t uid, uint32_t sessionId)
{
    XperfAdapter::GetInstance().ReportFaultEvent(faultcode, uid, sessionId);
}

void AudioPerformanceMonitor::ReportEvent(DetectEvent reasonCode, int32_t periodMs, AudioPipeType pipeType,
    AdapterType adapterType, uint32_t uid, uint32_t sessionId)
{
    int64_t curRealTime = ClockTime::GetRealNano();
    std::string hapNames = "";
    NotifyXperf(reasonCode, uid, sessionId);
    switch (reasonCode) {
        case SILENCE_EVENT:
            CHECK_AND_RETURN_LOG(curRealTime - silenceLastReportTime_ >= MIN_REPORT_INTERVAL_MS * AUDIO_NS_PER_MS,
                "report silence event too frequent!");
            silenceLastReportTime_ = ClockTime::GetRealNano();
            break;
        case OVERTIME_EVENT:
            CHECK_AND_RETURN_LOG(curRealTime - overTimeLastReportTime_ >= MIN_REPORT_INTERVAL_MS * AUDIO_NS_PER_MS,
                "report overtime event too frequent!");
            overTimeLastReportTime_ = ClockTime::GetRealNano();
            hapNames = GetRunningHapNames(adapterType);
            break;
        default:
            AUDIO_ERR_LOG("invalid DetectEvent %{public}d", reasonCode);
            return;
    }
#ifndef AUDIO_BUILD_VARIANT_ROOT
    AUDIO_WARNING_LOG("report reasonCode %{public}d for uid:%{public}d", reasonCode, uid);
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::EventId::JANK_PLAYBACK,
        Media::MediaMonitor::EventType::FAULT_EVENT);
    bean->Add("REASON", GetJankReason(reasonCode, sessionId, adapterType));
    bean->Add("PERIOD_MS", periodMs);
    bean->Add("PIPE_TYPE", pipeType);
    bean->Add("HDI_ADAPTER", adapterType);
    bean->Add("POSITION", JANK_POSITON_CODE);
    bean->Add("UID", static_cast<int32_t>(uid));
    if (reasonCode == OVERTIME_EVENT) {
        bean->Add("APP_NAMES", hapNames);
    }
    int64_t jankStartTime = curRealTime / AUDIO_NS_PER_MILLISECOND - static_cast<int64_t>(periodMs);
    bean->Add("JANK_START_TIME", static_cast<uint64_t>(jankStartTime));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
#endif
}

} // namespace AudioStandard
} // namespace OHOS

#ifdef __cplusplus
extern "C" {
#endif

using namespace OHOS::AudioStandard;

void RecordPaSilenceState(uint32_t sessionId, bool isSilence, enum PA_PIPE_TYPE paPipeType, uint32_t uid)
{
    switch (paPipeType) {
        case PA_PIPE_TYPE_NORMAL:
            AudioPerformanceMonitor::GetInstance().RecordSilenceState(sessionId, isSilence, PIPE_TYPE_OUT_NORMAL, uid);
            break;
        case PA_PIPE_TYPE_MULTICHANNEL:
            AudioPerformanceMonitor::GetInstance().RecordSilenceState(sessionId, isSilence, PIPE_TYPE_OUT_MULTICHANNEL,
                uid);
            break;
        default:
            break;
    }
}

#ifdef __cplusplus
}
#endif
