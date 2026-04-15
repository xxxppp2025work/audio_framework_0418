#ifndef SERVER_FAULT_REPORTER_H
#define SERVER_FAULT_REPORTER_H

#include <cstdio>
#include <ctime>
#include <functional>
#include <mutex>
#include <string>
#include <sys/time.h>
#include <unistd.h>

#include "audio_fault_code.h"
#include "media_monitor_manager.h"

namespace OHOS {
namespace AudioStandard {

constexpr size_t MAX_SERVER_FAULT_RECORD_COUNT = 10;

struct ServerFaultRecord {
    uint32_t faultCode = 0;
    int32_t errorCode = 0;
    std::string funcName;
    std::string extraInfo;
    std::string serverScope;
    std::string logInfo;
    std::string reportTime;
};

using ServerFaultRecordCallback = std::function<void(const ServerFaultRecord &record)>;

inline std::mutex &GetServerFaultRecordCallbackMutex()
{
    static std::mutex callbackMutex;
    return callbackMutex;
}

inline ServerFaultRecordCallback &GetServerFaultRecordCallback()
{
    static ServerFaultRecordCallback callback;
    return callback;
}

inline void RegisterServerFaultRecordCallback(const ServerFaultRecordCallback &callback)
{
    std::lock_guard<std::mutex> lock(GetServerFaultRecordCallbackMutex());
    GetServerFaultRecordCallback() = callback;
}

inline std::string GetServerFaultReportTime()
{
    struct timeval tv = {};
    if (gettimeofday(&tv, nullptr) != 0) {
        return "";
    }

    struct tm tmInfo = {};
    if (localtime_r(&tv.tv_sec, &tmInfo) == nullptr) {
        return "";
    }

    char timeBuf[32] = {0};
    int32_t milliSec = static_cast<int32_t>(tv.tv_usec / 1000);
    int ret = snprintf(timeBuf, sizeof(timeBuf), "%04d-%02d-%02d-%02d:%02d:%02d:%03d",
        tmInfo.tm_year + 1900, tmInfo.tm_mon + 1, tmInfo.tm_mday, tmInfo.tm_hour, tmInfo.tm_min, tmInfo.tm_sec,
        milliSec);
    return ret > 0 ? std::string(timeBuf) : "";
}

inline std::string BuildServerFaultLog(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "", const std::string &serverScope = "")
{
    std::string logInfo = GetFaultDescription(faultCode);
    logInfo += ", errCode:" + std::to_string(errCode);
    if (!serverScope.empty()) {
        logInfo += ", scope:" + serverScope;
    }
    if (!funcName.empty()) {
        logInfo += ", func:" + funcName;
    }
    if (!extraInfo.empty()) {
        logInfo += ", extra:" + extraInfo;
    }
    return logInfo;
}

inline ServerFaultRecord BuildServerFaultRecord(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "", const std::string &serverScope = "")
{
    ServerFaultRecord record;
    record.faultCode = faultCode;
    record.errorCode = errCode;
    record.funcName = funcName;
    record.extraInfo = extraInfo;
    record.serverScope = serverScope;
    record.logInfo = BuildServerFaultLog(faultCode, errCode, funcName, extraInfo, serverScope);
    record.reportTime = GetServerFaultReportTime();
    return record;
}

inline void NotifyServerFaultRecord(const ServerFaultRecord &record)
{
    ServerFaultRecordCallback callback;
    {
        std::lock_guard<std::mutex> lock(GetServerFaultRecordCallbackMutex());
        callback = GetServerFaultRecordCallback();
    }
    if (callback) {
        callback(record);
    }
}

inline int32_t GetServerFaultPlaybackFlag(uint32_t faultCode)
{
    switch (GetModuleType(faultCode)) {
        case ModuleType::MODULE_PLAYBACK:
            return 1;
        case ModuleType::MODULE_CAPTURE:
            return 0;
        default:
            return -1;
    }
}

inline void ReportServerFault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "", const std::string &serverScope = "", int32_t clientUid = -1)
{
    errCode = ResolveReportedAudioError(faultCode, errCode);
    NotifyServerFaultRecord(BuildServerFaultRecord(faultCode, errCode, funcName, extraInfo, serverScope));
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::AUDIO_STREAM_CREATE_ERROR_STATS,
        Media::MediaMonitor::EventType::FAULT_EVENT);
    bean->Add("FAULT_CODE", static_cast<int32_t>(faultCode));
    bean->Add("ERROR_CODE", errCode);
    bean->Add("FUNC_NAME", funcName);
    bean->Add("IS_PLAYBACK", GetServerFaultPlaybackFlag(faultCode));
    bean->Add("CLIENT_UID", clientUid);
    bean->Add("SERVER_UID", static_cast<int32_t>(getuid()));
    bean->Add("SERVER_PID", static_cast<int32_t>(getpid()));
    if (!serverScope.empty()) {
        bean->Add("SERVER_SCOPE", serverScope);
    }
    if (!extraInfo.empty()) {
        bean->Add("EXTRA_INFO", extraInfo);
    }
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

inline int32_t ReportServerFaultAndReturnLegacy(uint32_t faultCode, int32_t legacyCode, const std::string &funcName,
    const std::string &extraInfo = "", const std::string &serverScope = "", int32_t clientUid = -1)
{
    int32_t returnCode = ResolveReportedAudioError(faultCode, legacyCode);
    ReportServerFault(faultCode, returnCode, funcName, extraInfo, serverScope, clientUid);
    return returnCode;
}

inline bool ReportServerFaultAndReturnBool(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "", const std::string &serverScope = "", int32_t clientUid = -1)
{
    ReportServerFault(faultCode, errCode, funcName, extraInfo, serverScope, clientUid);
    return false;
}

template<typename T>
inline T ReportServerFaultAndReturnDefault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const T &defaultValue, const std::string &extraInfo = "", const std::string &serverScope = "",
    int32_t clientUid = -1)
{
    ReportServerFault(faultCode, errCode, funcName, extraInfo, serverScope, clientUid);
    return defaultValue;
}

} // namespace AudioStandard
} // namespace OHOS

#endif // SERVER_FAULT_REPORTER_H
