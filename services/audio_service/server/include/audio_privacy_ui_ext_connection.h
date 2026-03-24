/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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

#ifndef AUDIO_PRIVACY_UI_EXT_CONNECTION_H
#define AUDIO_PRIVACY_UI_EXT_CONNECTION_H

#include <cstdint>
#include <codecvt>
#include <locale>
#include <string>
#include <nlohmann/json.hpp>

#include "ability_connect_callback_interface.h"
#include "ability_connect_callback_stub.h"
#include "audio_capturer_log.h"
#include "iremote_object.h"
#include "message_option.h"
#include "message_parcel.h"

namespace OHOS {
namespace AudioStandard {
class AudioPrivacyUIExtConnection : public OHOS::AAFwk::AbilityConnectionStub {
public:
    explicit AudioPrivacyUIExtConnection(int32_t sessionId)
        : sessionId_(sessionId)
    {
        AUDIO_INFO_LOG("AudioPrivacyUIExtConnection created");
    }

    ~AudioPrivacyUIExtConnection() override
    {
        AUDIO_INFO_LOG("AudioPrivacyUIExtConnection destroyed");
    }

    void OnAbilityConnectDone(const OHOS::AppExecFwk::ElementName &element,
        const OHOS::sptr<OHOS::IRemoteObject> &remoteObject, int32_t resultCode) override
    {
        AUDIO_INFO_LOG("========== OnAbilityConnectDone called ==========");
        AUDIO_INFO_LOG("resultCode=%{public}d", resultCode);

        CHECK_AND_RETURN_LOG(remoteObject != nullptr, "remoteObject is nullptr");
        outRemote_ = remoteObject;

        MessageParcel data;
        MessageParcel reply;
        MessageOption option;

        AUDIO_INFO_LOG("Preparing parameters for UIExtension");
        data.WriteInt32(4);

        data.WriteString16(u"bundleName");
        data.WriteString16(u"com.huawei.hmos.mediacontroller");

        data.WriteString16(u"abilityName");
        data.WriteString16(u"InnerCapturerDialogExtension");

        data.WriteString16(u"parameters");
        nlohmann::json param;
        param["ability.want.params.uiExtensionType"] = "sys/commonUI";
        param["sysDialogZOrder"] = 2;
        param["sessionId"] = sessionId_;

        std::string paramStr = param.dump();
        std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> converter;
        data.WriteString16(converter.from_bytes(paramStr));

        AUDIO_INFO_LOG("Sending request to UIExtension");
        auto ret = remoteObject->SendRequest(IAbilityConnection::ON_ABILITY_CONNECT_DONE, data, reply, option);
        AUDIO_INFO_LOG("SendRequest ret=%{public}d", ret);
        AUDIO_INFO_LOG("========== OnAbilityConnectDone END ==========");
    }

    void OnAbilityDisconnectDone(const AppExecFwk::ElementName &element, int32_t resultCode) override
    {
        AUDIO_INFO_LOG("========== OnAbilityDisconnectDone called, resultCode=%{public}d ==========", resultCode);
        outRemote_ = nullptr;
    }

private:
    int32_t sessionId_;
    OHOS::sptr<OHOS::IRemoteObject> outRemote_ = nullptr;
};
} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_PRIVACY_UI_EXT_CONNECTION_H
