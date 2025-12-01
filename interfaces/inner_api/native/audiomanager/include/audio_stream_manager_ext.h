/*
 * Copyright (c) 2022-2025 Huawei Device Co., Ltd.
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
 
#ifndef ST_AUDIO_STREAM_MANAGER_EXT_H
#define ST_AUDIO_STREAM_MANAGER_EXT_H
 
#include "audio_policy_interface.h"
 
namespace OHOS {
namespace AudioStandard {
class AudioStreamManagerExt {
public:
    static AudioStreamManagerExt *GetInstance();
 
    /**
     * @brief Registers the renderer event callback listener.
     *
     * @param clientPid client PID
     * @return Returns {@link SUCCESS} if callback registration is successful; returns an error code
     * defined in {@link audio_errors.h} otherwise.
     * @since 9
     * @deprecated since 12
     */
    int32_t RegisterAudioRendererEventListener(
        const std::shared_ptr<AudioRendererStateChangeCallback> &callback);
 
    /**
     * @brief Unregisters the renderer event callback listener.
     *
     * @param clientPid client PID
     * @return Returns {@link SUCCESS} if callback registration is successful; returns an error code
     * defined in {@link audio_errors.h} otherwise.
     * @since 9
     * @deprecated since 12
     */
    int32_t UnregisterAudioRendererEventListener(
        const std::shared_ptr<AudioRendererStateChangeCallback> &callback);
 
    /**
     * @brief Get current renderer change Infos.
     *
     * @param audioRendererChangeInfos  audioRendererChangeInfos
     * @return Returns {@link SUCCESS} if callback registration is successful; returns an error code
     * defined in {@link audio_errors.h} otherwise.
     * @since 9
     */
    int32_t GetCurrentRendererChangeInfos(
        std::vector<std::shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos);
private:
    AudioStreamManagerExt() = default;
    virtual ~AudioStreamManagerExt() = default;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // ST_AUDIO_STREAM_MANAGER_EXT_H