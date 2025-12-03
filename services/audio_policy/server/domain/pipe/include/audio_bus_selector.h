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

#ifndef AUDIO_BUS_SELECTOR_H
#define AUDIO_BUS_SELECTOR_H

#include <vector>
#include <map>
#include <mutex>
#include "audio_stream_info.h"

namespace OHOS {
namespace AudioStandard {

struct AudioMix : public Parcelable {
    std::vector<StreamUsage> streamUsages{};
    AudioEncodingType encodingType = ENCODING_INVALID;
    DeviceType deviceType = DEVICE_TYPE_NONE;
    DeviceRole deviceRole = DEVICE_ROLE_NONE;
    std::string busAddress;
    
    AudioMix() = default;
    ~AudioMix() = default;

    bool Marshalling(Parcel &parcel) const override
    {
        parcel.WriteInt32(static_cast<int32_t>(encodingType));
        parcel.WriteInt32(static_cast<int32_t>(deviceType));
        parcel.WriteInt32(static_cast<int32_t>(deviceRole));
        parcel.WriteString(busAddress);
        parcel.WriteInt32Vector(streamUsages);
        return true;
    }

    static AudioMix *Unmarshalling(Parcel &parcel)
    {
        auto info = new (std::nothrow) AudioMix();
        if (info == nullptr) {
            return nullptr;
        }

        info->encodingType = static_cast<AudioEncodingType>(parcel.ReadInt32());
        info->deviceType = static_cast<DeviceType>(parcel.ReadInt32());
        info->deviceRole = static_cast<DeviceRole>(parcel.ReadInt32());
        info->busAddress = parcel.ReadString();
        info->streamUsages = parcel.ReadInt32Vector();
        return info;
    }
};

class AudioBusSelector {
public:
    AudioBusSelector(const AudioBusSelector &) = delete;
    AudioBusSelector &operator=(const AudioBusSelector &) = delete;

    static std::shared_ptr<AudioBusSelector> GetBusSelector();
    int32_t SetCustomAudioMix(const std::string &zoneName, const std::vector<AudioMix> &audioMixes);
    std::vector<std::string> GetBusAddressesByStreamDesc(const std::shared_ptr<AudioStreamDescriptor> &streamDesc);
    std::string GetSinkNameByStreamId(int32_t streamId);

private:
    AudioBusSelector() = default;
    ~AudioBusSelector() = default;

    std::map<std::string, std::vector<AudioMix>> audioMixMap_;
    std::mutex audioMixMutex_;
}; 

} // namespace AudioStandard
} // namespace OHOS

#endif  // AUDIO_BUS_SELECTOR_H