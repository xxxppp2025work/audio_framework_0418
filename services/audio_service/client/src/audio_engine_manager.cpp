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

#include "audio_engine_manager.h"

#include "audio_errors.h"

int32_t AudioEngineManager::GetCurrentOutputPipeChangeInfos(
    std::vector<std::shared_ptr<AudioOutputPipeInfo>> &pipeChangeInfos)
{
    return SUCCESS;
}

int32_t AudioEngineManager::RegisterOutputPipeChangeCallback()
{
    return SUCCESS;
}

int32_t AudioEngineManager::UnregisterOutputPipeChangeCallback()
{
    return SUCCESS;
}
