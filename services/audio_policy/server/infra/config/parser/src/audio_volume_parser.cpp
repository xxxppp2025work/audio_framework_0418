/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioVolumeParser"
#endif

#include "audio_volume_parser.h"
#ifdef USE_CONFIG_POLICY
#include "config_policy_utils.h"
#endif
#include "audio_fault_code.h"
#include "audio_utils.h"
#include "media_monitor_manager.h"
#include "server_fault_reporter.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int32_t VOLUME_PARSER_SKIP_ITEM = ERR_NOT_SUPPORTED;

inline int32_t ReturnVolumeParserFault(uint32_t faultCode, int32_t errCode, const char *funcName,
    const std::string &extraInfo = "")
{
    AUDIO_ERR_LOG("%{public}s, errCode:%{public}d, func:%{public}s, %{public}s",
        GetFaultDescription(faultCode).c_str(), errCode, funcName, extraInfo.c_str());
    return ReportServerFaultAndReturnLegacy(faultCode, errCode, funcName, extraInfo, "AudioVolumeParser");
}
}

AudioVolumeParser::AudioVolumeParser()
{
    AUDIO_INFO_LOG("AudioVolumeParser ctor");
    audioStreamMap_ = {
        {"VOICE_CALL", STREAM_VOICE_CALL},
        {"MUSIC", STREAM_MUSIC},
        {"RING", STREAM_RING},
        {"VOICE_ASSISTANT", STREAM_VOICE_ASSISTANT},
        {"ALARM", STREAM_ALARM},
        {"ACCESSIBILITY", STREAM_ACCESSIBILITY},
        {"ULTRASONIC", STREAM_ULTRASONIC},
        {"SYSTEM", STREAM_SYSTEM},
        {"APP", STREAM_APP},
        {"SPEECH", STREAM_SPEECH},
        {"VOICE_MESSAGE", STREAM_VOICE_MESSAGE},
        {"VOICE_RING", STREAM_VOICE_RING},
        {"NOTIFICATION", STREAM_NOTIFICATION},
        {"GAME", STREAM_GAME},
        {"MOVIE", STREAM_MOVIE},
        {"NAVIGATION", STREAM_NAVIGATION},
#ifdef MULTI_ALARM_LEVEL
        {"ANNOUNCEMENT", STREAM_ANNOUNCEMENT},
        {"EMERGENCY", STREAM_EMERGENCY},
#endif
    };

    audioDeviceMap_ = {
        {"earpiece", EARPIECE_VOLUME_TYPE},
        {"speaker", SPEAKER_VOLUME_TYPE},
        {"headset", HEADSET_VOLUME_TYPE},
    };
}

AudioVolumeParser::~AudioVolumeParser()
{
    AUDIO_INFO_LOG("AudioVolumeParser dtor");
}

int32_t AudioVolumeParser::ParseVolumeConfig(const char *path, StreamVolumeInfoMap &streamVolumeInfoMap)
{
    std::shared_ptr<AudioXmlNode> curNode = AudioXmlNode::Create();
    int32_t ret = curNode->Config(path, nullptr, 0);
    if (ret != SUCCESS) {
        WriteVolumeConfigErrorEvent();
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL, ERROR, __FUNCTION__,
            "parse volume config file failed");
    }

    if (!curNode->CompareName("audio_volume_config")) {
        AUDIO_ERR_LOG("Missing tag - audio_volume_config in : %s", path);
        WriteVolumeConfigErrorEvent();
        curNode = nullptr;
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_RESULT_INVALID, ERROR, __FUNCTION__,
            "missing audio_volume_config tag");
    }
    curNode->MoveToChildren();
    if (!curNode->IsNodeValid()) {
        AUDIO_ERR_LOG("empty volume config in : %s", path);
        WriteVolumeConfigErrorEvent();
        curNode = nullptr;
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_RESULT_INVALID, ERROR, __FUNCTION__,
            "empty volume config");
    }

    while (curNode->IsNodeValid()) {
        if (curNode->CompareName("volume_type") || curNode->CompareName("volume_fix")) {
            ParseStreamInfos(curNode->GetCopyNode(), streamVolumeInfoMap);
            break;
        } else {
            curNode->MoveToNext();
        }
    }
    curNode = nullptr;
    int32_t result = UseVoiceAssistantFixedVolumeConfig(streamVolumeInfoMap);
    AUDIO_INFO_LOG("The voice assistant uses a fixed volume configuration. Result: %{public}d", result);
    return SUCCESS;
}

int32_t AudioVolumeParser::UseVoiceAssistantFixedVolumeConfig(StreamVolumeInfoMap &streamVolumeInfoMap)
{
    if (streamVolumeInfoMap.find(STREAM_VOICE_ASSISTANT) == streamVolumeInfoMap.end() ||
        streamVolumeInfoMap[STREAM_VOICE_ASSISTANT] == nullptr) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_RESULT_INVALID, ERROR, __FUNCTION__,
            "missing STREAM_VOICE_ASSISTANT volume config");
    }

    // Allow to set voice assistant volume to 0.
    streamVolumeInfoMap[STREAM_VOICE_ASSISTANT]->minLevel = 0;

    // Modify the volume point index for volume level 0.
    const std::vector<DeviceVolumeType> DEVICE_VOLUME_TYPE_LIST = {
        EARPIECE_VOLUME_TYPE,
        SPEAKER_VOLUME_TYPE,
        HEADSET_VOLUME_TYPE,
    };
    DeviceVolumeInfoMap &deviceVolumeInfos = streamVolumeInfoMap[STREAM_VOICE_ASSISTANT]->deviceVolumeInfos;
    for (auto device : DEVICE_VOLUME_TYPE_LIST) {
        if (deviceVolumeInfos.find(device) == deviceVolumeInfos.end() ||
            deviceVolumeInfos[device] == nullptr) {
            AUDIO_ERR_LOG("Failed to find the device %{public}d in deviceVolumeInfos!", device);
            continue;
        }
        deviceVolumeInfos[device]->minLevel = -1; // Ensure that the minLevel of this device is an invalid value.
        std::vector<VolumePoint> &volumePoints = deviceVolumeInfos[device]->volumePoints;
        if (volumePoints.empty()) {
            AUDIO_ERR_LOG("The vector fo volumePoints is empty!");
            continue;
        }
        if (volumePoints[0].index == 0) {
            volumePoints[0].index = 1;
        }
    }
    return SUCCESS;
}

void AudioVolumeParser::WriteVolumeConfigErrorEvent()
{
    Trace trace("SYSEVENT FAULT EVENT LOAD_CONFIG_ERROR, CATEGORY: "
        + std::to_string(Media::MediaMonitor::AUDIO_VOLUME_CONFIG));
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::LOAD_CONFIG_ERROR,
        Media::MediaMonitor::FAULT_EVENT);
    bean->Add("CATEGORY", Media::MediaMonitor::AUDIO_VOLUME_CONFIG);
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

int32_t AudioVolumeParser::LoadConfig(StreamVolumeInfoMap &streamVolumeInfoMap)
{
    AUDIO_INFO_LOG("Load Volume Config xml");
    int ret = ERROR;
#ifdef USE_CONFIG_POLICY
    CfgFiles *cfgFiles = GetCfgFiles(AUDIO_VOLUME_CONFIG_FILE);
    if (cfgFiles == nullptr) {
        Trace trace("SYSEVENT FAULT EVENT LOAD_CONFIG_ERROR, CATEGORY: "
            + std::to_string(Media::MediaMonitor::AUDIO_VOLUME_CONFIG));
        AUDIO_ERR_LOG("Not found audio_volume_config.xml!");
        std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
            Media::MediaMonitor::AUDIO, Media::MediaMonitor::LOAD_CONFIG_ERROR,
            Media::MediaMonitor::FAULT_EVENT);
        bean->Add("CATEGORY", Media::MediaMonitor::AUDIO_VOLUME_CONFIG);
        Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_RESULT_INVALID, ERROR, __FUNCTION__,
            "audio_volume_config.xml not found");
    }

    for (int32_t i = MAX_CFG_POLICY_DIRS_CNT - 1; i >= 0; i--) {
        if (cfgFiles->paths[i] && *(cfgFiles->paths[i]) != '\0') {
            AUDIO_INFO_LOG("volume config file path:%{public}s", cfgFiles->paths[i]);
            ret = ParseVolumeConfig(cfgFiles->paths[i], streamVolumeInfoMap);
            break;
        }
    }
    FreeCfgFiles(cfgFiles);
#else
    ret = ParseVolumeConfig(AUDIO_VOLUME_CONFIG_FILE, streamVolumeInfoMap);
    AUDIO_INFO_LOG("use default volume config file path:%{public}s", AUDIO_VOLUME_CONFIG_FILE);
#endif
    return ret;
}

void AudioVolumeParser::ParseStreamInfos(std::shared_ptr<AudioXmlNode> curNode,
    StreamVolumeInfoMap &streamVolumeInfoMap)
{
    AUDIO_DEBUG_LOG("AudioVolumeParser::ParseStreamInfos");
    while (curNode->IsNodeValid()) {
        if (curNode->CompareName("volume_type")) {
            std::shared_ptr<StreamVolumeInfo> streamVolInfo = std::make_shared<StreamVolumeInfo>();
            if (ParseStreamVolumeInfoAttr(curNode->GetCopyNode(), streamVolInfo) == AUDIO_OK) {
                ParseDeviceVolumeInfos(curNode->GetChildrenNode(), streamVolInfo);
                AUDIO_DEBUG_LOG("Parse streamType:%{public}d ", streamVolInfo->streamType);
                streamVolumeInfoMap[streamVolInfo->streamType] = streamVolInfo;
            }
        }
        if (curNode->CompareName("volume_fix")) {
            if (ParseVolumeFixInfo(curNode->GetCopyNode()) == AUDIO_OK) {
                AUDIO_DEBUG_LOG("Parse VolumeFix:%{public}d ", VolumeUtils::IsVolumeFixEnable());
            }
        }
        curNode->MoveToNext();
    }
}

int32_t AudioVolumeParser::ParseStreamVolumeInfoAttr(std::shared_ptr<AudioXmlNode> curNode,
    std::shared_ptr<StreamVolumeInfo> &streamVolInfo)
{
    AUDIO_DEBUG_LOG("AudioVolumeParser::ParseStreamVolumeInfoAttr");
    std::string pValueStr;
    if (curNode->GetProp("type", pValueStr) != SUCCESS) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid type parameter");
    }

    if (pValueStr == "VOICE_PC") {
        VolumeUtils::SetPCVolumeEnable(true);
        AUDIO_INFO_LOG("PC Volume is Enable");
        // only read PC volume flag
        return VOLUME_PARSER_SKIP_ITEM;
    }
    streamVolInfo->streamType = audioStreamMap_[pValueStr];

    if (curNode->GetProp("minidx", pValueStr) != SUCCESS) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid minidx parameter");
    }
    if (!StringConverter<int32_t>(pValueStr, streamVolInfo->minLevel)) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL, ERROR, __FUNCTION__,
            "convert streamVolInfo->minLevel fail");
    }
    AUDIO_DEBUG_LOG("minidx: %{public}d", streamVolInfo->minLevel);

    if (curNode->GetProp("maxidx", pValueStr) != SUCCESS) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid maxidx parameter");
    }
    if (!StringConverter<int32_t>(pValueStr, streamVolInfo->maxLevel)) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL, ERROR, __FUNCTION__,
            "convert streamVolInfo->maxLevel fail");
    }
    AUDIO_DEBUG_LOG("maxidx: %{public}d", streamVolInfo->maxLevel);

    if (curNode->GetProp("defaultidx", pValueStr) != SUCCESS) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid defaultidx parameter");
    }
    if (!StringConverter<int32_t>(pValueStr, streamVolInfo->defaultLevel)) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL, ERROR, __FUNCTION__,
            "convert streamVolInfo->defaultLevel fail");
    }
    AUDIO_DEBUG_LOG("defaultidx: %{public}d", streamVolInfo->defaultLevel);

    return AUDIO_OK;
}

int32_t AudioVolumeParser::ParseVolumeFixInfo(std::shared_ptr<AudioXmlNode> curNode)
{
    AUDIO_DEBUG_LOG("AudioVolumeParse::ParseVolumeFixInfo");
    std::string pValueStr;
    if (curNode->GetProp("type", pValueStr) != SUCCESS) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid type parameter");
    }
    std::string volumeFix;
    if (curNode->GetProp("enable", volumeFix) != SUCCESS) {
        return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_INVALID_PARAM, ERR_INVALID_PARAM, __FUNCTION__,
            "invalid enable parameter");
    }
    if (pValueStr == "VOLUME_FIX_ENABLE" && volumeFix == "1") {
        VolumeUtils::SetVolumeFixEnable(true);
        AUDIO_INFO_LOG("VolumeFix is enable");
        // volumeFixEnable for volume 0 return 1, not mute
        return VOLUME_PARSER_SKIP_ITEM;
    }
    if (pValueStr == "LEGACY_HIGH_VOLUME_LEVEL_TO_NOTIFY") {
        int32_t volumeLevel = -1;
        if (!StringConverter<int32_t>(volumeFix, volumeLevel)) {
            return ReturnVolumeParserFault(AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL, ERR_INVALID_PARAM,
                __FUNCTION__, "convert volumeLevel failed");
        }
        VolumeUtils::SetLegacyVolumeNotificationLevel(volumeLevel);
        return AUDIO_OK;
    }
    if (pValueStr == "LOWER_VOLUME_IN_CALL" && volumeFix == "1") {
        ParseLowerVolumeInfo(curNode);
    }
    return AUDIO_OK;
}

void AudioVolumeParser::ParseLowerVolumeInfo(const std::shared_ptr<AudioXmlNode> &curNode)
{
    CHECK_AND_RETURN_LOG(curNode != nullptr, "curNode is nullptr");
    auto child = curNode->GetChildrenNode();
    while (child && child->IsNodeValid()) {
        auto volumeInfo = std::make_shared<LowerVolumeInfo>();
        if (child->CompareName("volume_type") && volumeInfo) {
            std::string value;
            child->GetProp("type", value);
            if (audioStreamMap_.count(value) == 0) {
                AUDIO_ERR_LOG("invalid type:%{public}s", value.c_str());
                child->MoveToNext();
                continue;
            }
            volumeInfo->streamType = audioStreamMap_[value];
            child->GetProp("decibel", value);
            StringConverterFloat(value, volumeInfo->duckedDb);
            AUDIO_INFO_LOG("streamType: %{public}d, duckedDb: %{public}f",
                volumeInfo->streamType, volumeInfo->duckedDb);
            lowerVolumeInfos_[volumeInfo->streamType] = volumeInfo;
        }
        child->MoveToNext();
    }
}

LowerVolumeInfoMap AudioVolumeParser::GetLowerVolumeInfoCfg()
{
    return lowerVolumeInfos_;
}

void AudioVolumeParser::ParseDeviceVolumeInfos(std::shared_ptr<AudioXmlNode> curNode,
    std::shared_ptr<StreamVolumeInfo> &streamVolInfo)
{
    AUDIO_DEBUG_LOG("AudioVolumeParser::ParseDeviceVolumeInfos");
    while (curNode->IsNodeValid()) {
        if (curNode->CompareName("volumecurve")) {
            std::string pValueStr;
            curNode->GetProp("deviceClass", pValueStr);
            std::shared_ptr<DeviceVolumeInfo> deviceVolInfo = std::make_shared<DeviceVolumeInfo>();
            deviceVolInfo->deviceType = audioDeviceMap_[pValueStr];
            AUDIO_DEBUG_LOG("deviceVolInfo->deviceType %{public}d;", deviceVolInfo->deviceType);
            int32_t result = curNode->GetProp("minidx", pValueStr);
            if (result == SUCCESS) {
                StringConverter<int32_t>(pValueStr, deviceVolInfo->minLevel);
                AUDIO_DEBUG_LOG("minidx: %{public}d", deviceVolInfo->minLevel);
            } else {
                AUDIO_DEBUG_LOG("The minidx attribute is not configured or minidx parameter is invalid");
            }
            result = curNode->GetProp("maxidx", pValueStr);
            if (result == SUCCESS) {
                StringConverter<int32_t>(pValueStr, deviceVolInfo->maxLevel);
                AUDIO_DEBUG_LOG("maxidx: %{public}d", deviceVolInfo->maxLevel);
            } else {
                AUDIO_DEBUG_LOG("The maxidx attribute is not configured or maxidx parameter is invalid");
            }
            result = curNode->GetProp("defaultidx", pValueStr);
            if (result == SUCCESS) {
                StringConverter<int32_t>(pValueStr, deviceVolInfo->defaultLevel);
                AUDIO_DEBUG_LOG("defaultidx: %{public}d", deviceVolInfo->defaultLevel);
            } else {
                AUDIO_DEBUG_LOG("The defaultidx attribute is not configured or defaultidx parameter is invalid");
            }
            ParseVolumePoints(curNode->GetChildrenNode(), deviceVolInfo);
            streamVolInfo->deviceVolumeInfos[deviceVolInfo->deviceType] = deviceVolInfo;
        }
        curNode->MoveToNext();
    }
}

void AudioVolumeParser::ParseVolumePoints(std::shared_ptr<AudioXmlNode> curNode,
    std::shared_ptr<DeviceVolumeInfo> &deviceVolInfo)
{
    AUDIO_DEBUG_LOG("AudioVolumeParser::ParseVolumePoints");
    while (curNode->IsNodeValid()) {
        if (curNode->CompareName("point")) {
            struct VolumePoint volumePoint;
            std::string pValueStr;
            curNode->GetProp("idx", pValueStr);
            CHECK_AND_RETURN_LOG(StringConverter(pValueStr, volumePoint.index),
                "convert volumePoint.index fail!");
            AUDIO_DEBUG_LOG("idx: %{public}d", volumePoint.index);

            curNode->GetProp("decibel", pValueStr);
            CHECK_AND_RETURN_LOG(StringConverter(pValueStr, volumePoint.dbValue),
                "convert volumePoint.dbValue fail!");
            AUDIO_DEBUG_LOG("decibel: %{public}d", volumePoint.dbValue);

            deviceVolInfo->volumePoints.push_back(volumePoint);
        }
        curNode->MoveToNext();
    }
}
} // namespace AudioStandard
} // namespace OHOS
