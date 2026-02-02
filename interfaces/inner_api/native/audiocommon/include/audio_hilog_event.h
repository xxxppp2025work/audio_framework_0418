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
#include "media_monitor_manager.h"
#include "media_monitor_info.h"
#include "audio_log.h"

#define AUDIO_HILOG_EVENTINFO_MAX_LEN 256

enum AUDIO_ISSUE_MODULE : uint8_t {
    AUDIO_SERVER_MODULE      = 0x01,
    AUIDO_POLICY_MODULE      = 0x02,
    AUDIO_ENGINE_MODULE      = 0x04
};
 	 
enum AUDIO_ISSUE_SCENE : uint8_t {
    RENDERER_CREATE          = 0x01,
    RENDERER_START           = 0x02,
};

enum AUDIO_ISSUE_CODE : uint8_t {
    AUDIO_ISSUE_01           = 0x01,
    AUDIO_ISSUE_02           = 0x02,
    AUDIO_ISSUE_03           = 0x03,
    AUDIO_ISSUE_04           = 0x04,
    AUDIO_ISSUE_05           = 0x05,
    AUDIO_ISSUE_06           = 0x06,
    AUDIO_ISSUE_07           = 0x07,
    AUDIO_ISSUE_08           = 0x08,
    AUDIO_ISSUE_09           = 0x09,
    AUDIO_ISSUE_0A           = 0x0A,
    AUDIO_ISSUE_0B           = 0x0B,
    AUDIO_ISSUE_0C           = 0x0C,
    AUDIO_ISSUE_0D           = 0x0D,
    AUDIO_ISSUE_0E           = 0x0E,
    AUDIO_ISSUE_0F           = 0x0F,
    AUDIO_ISSUE_10           = 0x10,
    AUDIO_ISSUE_11           = 0x11,
    AUDIO_ISSUE_12           = 0x12,
    AUDIO_ISSUE_13           = 0x13,
    AUDIO_ISSUE_14           = 0x14,
    AUDIO_ISSUE_15           = 0x15,
    AUDIO_ISSUE_16           = 0x16,
    AUDIO_ISSUE_17           = 0x17,
    AUDIO_ISSUE_18           = 0x18,
    AUDIO_ISSUE_19           = 0x19,
    AUDIO_ISSUE_1A           = 0x1A,
    AUDIO_ISSUE_1B           = 0x1B,
    AUDIO_ISSUE_1C           = 0x1C,
    AUDIO_ISSUE_1D           = 0x1D,
    AUDIO_ISSUE_1E           = 0x1E,
    AUDIO_ISSUE_1F           = 0x1F,
    AUDIO_ISSUE_20           = 0x20,
    AUDIO_ISSUE_21           = 0x21,
    AUDIO_ISSUE_22           = 0x22,
    AUDIO_ISSUE_23           = 0x23,
    AUDIO_ISSUE_24           = 0x24,
    AUDIO_ISSUE_25           = 0x25,
    AUDIO_ISSUE_26           = 0x26,
    AUDIO_ISSUE_27           = 0x27,
    AUDIO_ISSUE_28           = 0x28,
    AUDIO_ISSUE_29           = 0x29,
    AUDIO_ISSUE_2A           = 0x2A,
    AUDIO_ISSUE_2B           = 0x2B,
    AUDIO_ISSUE_2C           = 0x2C,
    AUDIO_ISSUE_2D           = 0x2D,
    AUDIO_ISSUE_2E           = 0x2E,
    AUDIO_ISSUE_2F           = 0x2F,
    AUDIO_ISSUE_30           = 0x30,
    AUDIO_ISSUE_31           = 0x31,
    AUDIO_ISSUE_32           = 0x32,
    AUDIO_ISSUE_33           = 0x33,
    AUDIO_ISSUE_34           = 0x34,
    AUDIO_ISSUE_35           = 0x35,
    AUDIO_ISSUE_36           = 0x36,
    AUDIO_ISSUE_37           = 0x37,
    AUDIO_ISSUE_38           = 0x38,
    AUDIO_ISSUE_39           = 0x39,
    AUDIO_ISSUE_3A           = 0x3A,
    AUDIO_ISSUE_3B           = 0x3B,
    AUDIO_ISSUE_3C           = 0x3C,
    AUDIO_ISSUE_3D           = 0x3D,
    AUDIO_ISSUE_3E           = 0x3E,
    AUDIO_ISSUE_3F           = 0x3F,
    AUDIO_ISSUE_40           = 0x40,
    AUDIO_ISSUE_41           = 0x41,
    AUDIO_ISSUE_42           = 0x42,
    AUDIO_ISSUE_43           = 0x43,
    AUDIO_ISSUE_44           = 0x44,
    AUDIO_ISSUE_45           = 0x45,
    AUDIO_ISSUE_46           = 0x46,
    AUDIO_ISSUE_47           = 0x47,
    AUDIO_ISSUE_48           = 0x48,
    AUDIO_ISSUE_49           = 0x49,
    AUDIO_ISSUE_4A           = 0x4A,
    AUDIO_ISSUE_4B           = 0x4B,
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
	 
static inline std::map<AUDIO_ISSUE_TYPE, Media::MediaMonitor::EventId> audioIssueMap = {
    {SILENT_ISSUE,             Media::MediaMonitor::EventId::AUDIO_SELIENT_EVENT},
};

#define HILOG_AND_RETURN_RET(cond, ret, fmt, ...)                                       \
    do {                                                                                \
        if (!(cond)) {                                                                  \
        HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                           \
        return ret;                                                                     \
    }                                                                                   \
} while (0)

#define HILOG_AND_RETURN(cond, fmt, ...)                                                \
    do {                                                                                \
        if (!(cond)) {                                                                  \
        HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                           \
        return;                                                                         \
    }                                                                                   \
} while (0)

#define AUDIO_ISSUE_EVENT(code, fmt, ...)                                               \
{                                                                                       \
    {                                                                                   \
        AUDIO_ISSUE_TYPE type = static_cast<AUDIO_ISSUE_TYPE>(code & 0xFF000000 >> 24); \
        std::shared_ptr<Media::MediaMonitor::EventBean> bean =                          \
        std::make_shared<Media::MediaMonitor::EventBean>(                               \
            Media::MediaMonitor::ModuleId::AUDIO,                                       \
            audioIssueMap[type],                                                        \
            Media::MediaMonitor::EventType::FAULT_EVENT);                               \
        char buffer[AUDIO_HILOG_EVENTINFO_MAX_LEN] = {0};                               \
        snprintf_s(buffer, sizeof(buffer), sizeof(buffer) - 1, fmt, ##__VA_ARGS__);     \
        bean->Add("AUDIO_ISSUE_TYPE", type);                                            \
        bean->Add("AUDIO_ISSUE_MODULE", code & 0x00FF0000 >> 16);                       \
        bean->Add("AUDIO_ISSUE_SCENE", code & 0x0000FF00 >> 8);                         \
        bean->Add("AUDIO_ISSUE_CODE", code & 0x000000FF);                               \
        bean->Add("AUDIO_ISSUE_INFO", buffer);                                          \
        Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);      \
    }                                                                                   \
}

#define HILOG_EVENT_AND_RETURN_RET(cond, ret, code, fmt, ...)                           \
    do {                                                                                \
        if (!(cond)) {                                                                  \
            HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                       \
            AUDIO_ISSUE_EVENT(code, fmt, ##__VA_ARGS__);                                \
            return ret;                                                                 \
        }                                                                               \
    } while (0)

#define HILOG_EVENT_AND_RETURN(cond, code, fmt, ...)                                    \
    do {                                                                                \
        if (!(cond)) {                                                                  \
            HILOG_COMM_ERROR(fmt, ##__VA_ARGS__);                                       \
            AUDIO_ISSUE_EVENT(code, fmt, ##__VA_ARGS__);                                \
            return;                                                                     \
        }                                                                               \
    } while (0)

#endif // OHOS_AUDIO_HILOG_EVENT_H