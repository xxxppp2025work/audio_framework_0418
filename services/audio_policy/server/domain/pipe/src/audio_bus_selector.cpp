/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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
 #define LOG_TAG "AudioBusSelector"
 #endif

 #include "audio_bus_selector.h"
 #include "audio_errors.h"
 #include "audio_zone_service.h"
 #include "audio_pipe_manager.h"
 #include "audio_module_info.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B84

namespace OHOS {
namespace AudioStandard {
std::shared_ptr<AudioBusSelector> AudioBusSelector::GetBusSelector()    
{
    static std::shared_ptr<AudioBusSelector> instance = std::make_shared<AudioBusSelector>();
    return instance;    
}

int32_t AudioBusSelector::SetCustomAudioMix(const std::string &zoneName, const std::vector<AudioMix> &audioMixes)
{
    std::lock_guard<std::mutex> lock(audioMixMutex_);
    AUDIO_INFO_LOG("Entered %{public}s, zoneName: %{public}s, audioMix size: %{public}zu", __func__, zoneName,
                   audioMixes.size());
    CHECK_AND_RETURN_RET_LOG(zoneName != "" && audioMixes.size() > 0, ERR_INVALID_PARAM,
                             "zoneName is empty or audioMix is empty.");
    audioMixMap_[zoneName] = audioMixes;
    return SUCCESS;
}

std::vector<std::string> AudioBusSelector::GetBusAddressesByStreamDesc(
    const std::shared_ptr<AudioStreamDescriptor> &streamDesc)
{
    if (!streamDesc) {
        AUDIO_ERR_LOG("streamDesc is null, cannot retrieve bus addresses.");
        return {};
    }

    std::string zoneName = AudioZoneService::GetInstance().FindAudioZoneNameByUid(streamDesc->callerUid_);
    CHECK_AND_RETURN_RET(zoneName != "", {});

    std::lock_guard<std::mutex> lock(audioMixMutex_);
    auto iter = audioMixMap_.find(zoneName);
    CHECK_AND_RETURN_RET(iter != audioMixMap_.end(), {});

    std::vector<std::string> busAddresses;
    for (const auto &audioMix : iter.second) {
        if (audioMix.encodingType == streamDesc->rendererInfo_.encodingType &&
            std::any_of(
                audioMix.streamUsages.begin(), audioMix.streamUsages.end(),
                [&streamDesc](const StreamUsage &usage) { return usage == streamDesc->rendererInfo_.streamUsage; })) {
            busAddressed.push_back(audioMix.busAddress);        
        }  
    }
    return busAddresses;
}

std::string AudioBusSelector::GetSinkNameByStreamId(int32_t streamId)
{
    const auto &pipeInfoList = AudioPipeManager::GetPipeManager()->GetPipeList();
    for (const auto &pipeInfo : pipeInfoList) {
        bool matchStream = std::any_of(pipeInfo->streamDescriptors_.begin(), pipeInfo->streamDescriptors_.end(),
                                       [streamId](const auto &desc) { return desc->sessionId_ == streamId; });
        CHECK_AND_RETURN_RET(!matchStream, pipeInfo->moduleInfo_.name);
    }
    return PORT_NONE;
}

}    
}