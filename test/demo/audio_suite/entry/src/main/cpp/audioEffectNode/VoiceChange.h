/*
 * Copyright (c) 2025 Huawei Device Co., Ltd. 2025-2025. ALL rights reserved.
 */

#ifndef AUDIOEDITTESTAPP_VoiceChange_H
#define AUDIOEDITTESTAPP_VoiceChange_H
#include "./utils/Utils.h"
#include "../NodeManager.h"

class VoiceChange {
};

napi_value StartGeneralVoiceChange(napi_env env, napi_callback_info info);

napi_value ResetGeneralVoiceChange(napi_env env, napi_callback_info info);

napi_value StartPureVoiceChange(napi_env env, napi_callback_info info);

napi_value ResetPureVoiceChange(napi_env env, napi_callback_info info);

napi_status getVoiceChangeModeParameters(napi_env env, napi_value *argv, int &VoiceChangeMode, std::string &VoiceChangeId, std::string &inputId);
Node createVoiceChangeNodeByMode(std::string &VoiceChangeId, std::string &inputId, int VoiceChangeMode);
#endif //AUDIOEDITTESTAPP_VoiceChange_H
