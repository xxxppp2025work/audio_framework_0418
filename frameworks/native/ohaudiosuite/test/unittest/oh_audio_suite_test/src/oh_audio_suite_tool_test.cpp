/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include "oh_audio_suite_tool_test.h"
#include "OHAudioSuiteEngine.h"
#include "native_audio_suite_engine.h"

namespace OHOS {
namespace AudioStandard {

static const std::unordered_set<OH_AudioNode_Type>
    NODE_TYPE_MAP_OH_TEST = {
        EFFECT_NODE_TYPE_EQUALIZER,
        EFFECT_NODE_TYPE_NOISE_REDUCTION,
        EFFECT_NODE_TYPE_SOUND_FIELD,
        EFFECT_MULTII_OUTPUT_NODE_TYPE_AUDIO_SEPARATION,
        EFFECT_NODE_TYPE_VOICE_BEAUTIFIER,
        EFFECT_NODE_TYPE_ENVIRONMENT_EFFECT,
        EFFECT_NODE_TYPE_SPACE_RENDER,
        EFFECT_NODE_TYPE_PURE_VOICE_CHANGE,
        EFFECT_NODE_TYPE_GENERAL_VOICE_CHANGE,
        EFFECT_NODE_TYPE_TEMPO_PITCH};

bool AllNodeTypesSupported()
{
    for (const auto& nodeType : NODE_TYPE_MAP_OH_TEST) {
        bool isCurrentSupported = false;
        int32_t ret = OH_AudioSuiteEngine_IsNodeTypeSupported(nodeType, &isCurrentSupported);
        if (ret != AUDIOSUITE_SUCCESS || !isCurrentSupported) {
            return false;
        }
    }
    return true;
}

} // namespace AudioStandard
} // namespace OHOS