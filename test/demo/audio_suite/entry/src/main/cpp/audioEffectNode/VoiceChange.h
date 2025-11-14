/*
 * Copyright (c) 2025 Huawei Device Co., Ltd. 2025-2025. ALL rights reserved.
 */

#ifndef AUDIOEDITTESTAPP_VoiceChange_H
#define AUDIOEDITTESTAPP_VoiceChange_H
#include "./utils/Utils.h"
#include "../NodeManager.h"

class VoiceChange {

};
napi_value startGeneralVoiceChange(napi_env env, napi_callback_info info);

napi_value resetGeneralVoiceChange(napi_env env, napi_callback_info info);

napi_value startPureVoiceChange(napi_env env, napi_callback_info info);

napi_value resetPureVoiceChange(napi_env env, napi_callback_info info);

#endif //AUDIOEDITTESTAPP_VoiceChange_H