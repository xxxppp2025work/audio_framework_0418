/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
 	  
#ifndef OHOS_AUDIO_HILOG_EVENT_H
#define OHOS_AUDIO_HILOG_EVENT_H

#ifndef LOG_TAG
#define LOG_TAG "AudioFramework"
#endif
#include <stdio.h>
#include "media_monitor_info.h"
#include "media_monitor_manager.h"
#include "audio_log.h"

#define AUDIO_HILOG_EVENTINFO_MAX_LEN 256

#define AUDIO_HILOG_TYPE_POSITION 24
#define AUDIO_HILOG_MODULE_POSITION 16
#define AUDIO_HILOG_SCENE_POSITION 8


enum AUDIO_ISSUE_MODULE : uint8_t {
    AUDIO_SERVER_MODULE      = 0x01,
    AUDIO_POLICY_MODULE      = 0x02,
    AUDIO_ENGINE_MODULE      = 0x04
};
 	 
enum AUDIO_ISSUE_SCENE : uint8_t {
    RENDERER_CREATE          = 0x01,
    RENDERER_START           = 0x02,
};

enum AUDIO_ISSUE_TYPE : uint8_t {
    SILENT_ISSUE             = 0x01,
    SMALL_VOLUME_ISSUE       = 0x02,
    UNDERFLOW_OR_NOISE_ISSUE = 0x04,
    AUDIO_STOP_ISSUE         = 0x08,
    VOLUME_ISSUE             = 0x10,
    WRONG_DEVICE_ISSUE       = 0x20,
    AUTO_START_ISSUE         = 0x40,
    INVALID_ISSUE            = 0xFF
};
	 
static inline std::map<AUDIO_ISSUE_TYPE, OHOS::Media::MediaMonitor::EventId> audioIssueMap = {
    {SILENT_ISSUE,             OHOS::Media::MediaMonitor::EventId::AUDIO_SILENT_EVENT},
};

#define HILOG_AND_RETURN_RET(cond, ret, fmt, ...)                                           \
    do {                                                                                    \
        if (!(cond)) {                                                                      \
            HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                           \
            return ret;                                                                     \
        }                                                                                   \
    } while (0)

#define HILOG_AND_RETURN(cond, fmt, ...)                                                    \
    do {                                                                                    \
        if (!(cond)) {                                                                      \
            HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                           \
            return;                                                                         \
        }                                                                                   \
    } while (0)

#define AUDIO_ISSUE_BEAN(type, bean, code, fmt, ...)                                        \
    do {                                                                                    \
        char buffer[AUDIO_HILOG_EVENTINFO_MAX_LEN] = {0};                                   \
        snprintf_s(buffer, sizeof(buffer), sizeof(buffer) - 1, fmt, ##__VA_ARGS__);         \
        bean->Add("AUDIO_ISSUE_TYPE", type);                                                \
        bean->Add("AUDIO_ISSUE_MODULE", (code & 0x00FF0000) >> AUDIO_HILOG_MODULE_POSITION);\
        bean->Add("AUDIO_ISSUE_SCENE", (code & 0x0000FF00) >> AUDIO_HILOG_SCENE_POSITION);  \
        bean->Add("AUDIO_ISSUE_CODE", code & 0x000000FF);                                   \
        bean->Add("AUDIO_ISSUE_INFO", buffer);                                              \
        Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);          \
        } while (0)

#define AUDIO_ISSUE_EVENT(code, fmt, ...)                                                   \
    do {                                                                                    \
        AUDIO_ISSUE_TYPE type =                                                             \
            static_cast<AUDIO_ISSUE_TYPE>((code & 0xFF000000) >> AUDIO_HILOG_TYPE_POSITION);\
        std::shared_ptr<Media::MediaMonitor::EventBean> bean =                              \
            std::make_shared<Media::MediaMonitor::EventBean>(                               \
            Media::MediaMonitor::ModuleId::AUDIO,                                           \
            audioIssueMap[type],                                                            \
            Media::MediaMonitor::EventType::FAULT_EVENT);                                   \
        AUDIO_ISSUE_BEAN(type, bean, code, fmt, ##__VA_ARGS__);                             \
    } while (0)

#define HILOG_EVENT_AND_RETURN_RET(cond, ret, code, fmt, ...)                               \
    do {                                                                                    \
        if (!(cond)) {                                                                      \
            HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                           \
            AUDIO_ISSUE_EVENT(code, fmt, ##__VA_ARGS__);                                    \
            return ret;                                                                     \
        }                                                                                   \
    } while (0)

#define HILOG_EVENT_AND_RETURN(cond, code, fmt, ...)                                        \
    do {                                                                                    \
        if (!(cond)) {                                                                      \
            HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                           \
            AUDIO_ISSUE_EVENT(code, fmt, ##__VA_ARGS__);                                    \
            return;                                                                         \
        }                                                                                   \
    } while (0)

#endif // OHOS_AUDIO_HILOG_EVENT_H