#ifndef CLIENT_FAULT_REPORTER_H
#define CLIENT_FAULT_REPORTER_H

#include <string>
#include <unistd.h>

#include "audio_fault_code.h"
#include "audio_log.h"
#include "media_monitor_manager.h"

namespace OHOS {
namespace AudioStandard {

inline int32_t GetClientFaultPlaybackFlag(uint32_t faultCode)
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

inline void ReportClientFault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "")
{
    errCode = ResolveReportedAudioError(faultCode, errCode);
    AUDIO_ERR_LOG("%{public}s, %{public}s", GetFaultDescription(faultCode).c_str(), extraInfo.c_str());
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::AUDIO_STREAM_CREATE_ERROR_STATS,
        Media::MediaMonitor::EventType::FAULT_EVENT);
    bean->Add("FAULT_CODE", static_cast<int32_t>(faultCode));
    bean->Add("ERROR_CODE", errCode);
    bean->Add("FUNC_NAME", funcName);
    bean->Add("IS_PLAYBACK", GetClientFaultPlaybackFlag(faultCode));
    bean->Add("CLIENT_UID", static_cast<int32_t>(getuid()));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

inline int32_t ReturnClientFault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "")
{
    int32_t returnCode = ResolveReturnedAudioError(faultCode, errCode);
    ReportClientFault(faultCode, returnCode, funcName, extraInfo);
    return HasMappedPublicAudioError(faultCode) ? returnCode : static_cast<int32_t>(faultCode);
}

inline int32_t ReportClientFaultAndReturnLegacy(uint32_t faultCode, int32_t legacyCode, const std::string &funcName,
    const std::string &extraInfo = "")
{
    int32_t returnCode = ResolveReportedAudioError(faultCode, legacyCode);
    ReportClientFault(faultCode, returnCode, funcName, extraInfo);
    return returnCode;
}

inline bool ReturnClientFaultBool(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const std::string &extraInfo = "")
{
    ReportClientFault(faultCode, errCode, funcName, extraInfo);
    return false;
}

template<typename T>
inline T ReportClientFaultAndReturnDefault(uint32_t faultCode, int32_t errCode, const std::string &funcName,
    const T &defaultValue, const std::string &extraInfo = "")
{
    ReportClientFault(faultCode, errCode, funcName, extraInfo);
    return defaultValue;
}

} // namespace AudioStandard
} // namespace OHOS

#endif // CLIENT_FAULT_REPORTER_H
