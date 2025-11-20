/*
 * Copyright (c) 2025-2025 Huawei Device Co., Ltd.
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

#ifndef AUDIO_LOG_SAVER_H
#define AUDIO_LOG_SAVER_H

#include <cstdio>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <queue>
#include <mutex>
#include <atomic>
#include "audio_utils.h"

#ifndef LOG_DOMAIN
#include "audio_common_log.h"
#else
#include "audio_log.h"
#endif

#ifndef LOG_TAG
#define LOG_TAG "AudioLogSaver"
#endif

namespace OHOS {
namespace AudioStandard {
class LogInfo {
public:
    explicit LogInfo(const std::string& funcName, int64_t timeInterval)
        : funcName_(funcName), timeInterval_(timeInterval) {}
    ~LogInfo() { PrintLog(); }

    template<typename... Args>
    void SaveLog(const char* fmt, Args&&... args)
    {
        std::string curTimestampStr = ClockTime::NanoTimeToString(ClockTime::GetRealNano());
        std::lock_guard<std::mutex> lock(logMtx_);
        char tmp[LOG_SIZE] = {0};
        int32_t ret = snprintf_s(tmp, LOG_SIZE, LOG_SIZE - 1, fmt, args...);
        CHECK_AND_RETURN(ret >= 0);
        std::string log(tmp);
        log_.push(curTimestampStr + " " + log);
    }

    void PrintLog(void)
    {
        auto curTimestamp = ClockTime::GetCurNano();
        CHECK_AND_RETURN(lastLogTimestamp_.load() + timeInterval_ <= curTimestamp);
        lastLogTimestamp_.store(curTimestamp);
        std::string logStr = GetLog();
        DoPrintLog(logStr);
    }

private:
    std::string GetLog(void)
    {
        std::lock_guard<std::mutex> lock(logMtx_);

        std::stringstream ss;
        while (!log_.empty()) {
            ss << "{" << log_.front() << "}";
            log_.pop();
        }
        return ss.str();
    }

    void DoPrintLog(const std::string& logStr)
    {
        CHECK_AND_RETURN(!logStr.empty());
#ifndef OHOS_DEBUG
        HILOG_INFO(LOG_CORE, "[%{public}s]%{public}s", funcName_.c_str(), logStr.c_str());
#endif
    }

private:
    static constexpr size_t LOG_SIZE = 256;

    const std::string funcName_ = "";
    const int64_t timeInterval_ = 0;

    std::mutex logMtx_;
    std::queue<std::string> log_;
    std::atomic<int64_t> lastLogTimestamp_ = 0;
};

class AudioLogSaver {
public:
    explicit AudioLogSaver(int64_t timeInterval = DEFAULT_TIME_INTERVAL_NS) : timeInterval_(timeInterval) {}
    ~AudioLogSaver() = default;

    template<typename... Args>
    void PrintLog(const std::string &funcName, const char* fmt, Args&&... args)
    {
        auto logInfo = GetLogInfo(funcName);
        CHECK_AND_RETURN(logInfo != nullptr);
        logInfo->SaveLog(fmt, args...);
        logInfo->PrintLog();
    }

private:
    std::shared_ptr<LogInfo> GetLogInfo(const std::string &funcName)
    {
        std::lock_guard<std::mutex> lock(logMtx_);
        CHECK_AND_RETURN_RET(logMap_.count(funcName) == 0, logMap_[funcName]);
        return logMap_[funcName] = std::make_shared<LogInfo>(funcName, timeInterval_);
    }

private:
    static constexpr int64_t DEFAULT_TIME_INTERVAL_NS = 1000000000;

    const int64_t timeInterval_ = 0;

    std::mutex logMtx_;
    std::map<std::string, std::shared_ptr<LogInfo>> logMap_;
};

} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_LOG_SAVER_H
