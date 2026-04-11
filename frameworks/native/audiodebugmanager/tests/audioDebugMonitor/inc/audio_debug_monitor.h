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

#ifndef AUDIO_DEBUG_MONITOR_H
#define AUDIO_DEBUG_MONITOR_H

#include <string>
#include <vector>

namespace OHOS {
namespace AudioStandard {

std::vector<std::string> SplitCommandLine(const std::string &line);
void PrintHelp(const std::string &topic = "");
bool HandleCommand(const std::string &line, bool &exitRequested);

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_DEBUG_MONITOR_H
