#ifndef SERVER_FAULT_REPORTER_H
#define SERVER_FAULT_REPORTER_H

#include <string>
#include <unistd.h>

#include "audio_fault_code.h"
#include "media_monitor_manager.h"

namespace OHOS {
namespace AudioStandard {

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
    ReportServerFault(faultCode, legacyCode, funcName, extraInfo, serverScope, clientUid);
    return legacyCode;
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
