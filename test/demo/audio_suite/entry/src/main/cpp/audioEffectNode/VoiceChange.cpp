/*
 * Copyright (c) 2025 Huawei Device Co., Ltd. 2025-2025. ALL rights reserved.
 */

#include "napi/native_api.h"
#include "VoiceChange.h"
#include "hilog/log.h"
#include "./utils/Utils.h"
#include "./EffectNode.h"

const int GLOBAL_RESMGR = 0xFF00;
const char *CHANGE_TAG = "[AudioEditTestApp_VoiceChange_cpp]";
OH_AudioSuite_GeneralVoiceChangeType getVoiceChangeTypeByMode(int mode) {
    OH_AudioSuite_GeneralVoiceChangeType type;
    switch (mode) {
    case 1:
        type = GENERAL_VOICE_CHANGE_TYPE_CUTE;
        break;
    case 2:
        type = GENERAL_VOICE_CHANGE_TYPE_CYBERPUNK;
        break;
    case 3:
        type = GENERAL_VOICE_CHANGE_TYPE_FEMALE;
        break;
    case 4:
        type = GENERAL_VOICE_CHANGE_TYPE_MALE;
        break;
    case 5:
        type = GENERAL_VOICE_CHANGE_TYPE_MIX;
        break;
    case 6:
        type = GENERAL_VOICE_CHANGE_TYPE_MONSTER;
        break;
    case 7:
        type = GENERAL_VOICE_CHANGE_TYPE_SEASONED;
        break;
    case 8:
        type = GENERAL_VOICE_CHANGE_TYPE_SYNTH;
        break;
    case 9:
        type = GENERAL_VOICE_CHANGE_TYPE_TRILL;
        break;
    case 10:
        type = GENERAL_VOICE_CHANGE_TYPE_WAR;
        break;
    }
    return type;
}

OH_AudioSuite_PureVoiceChangeOption getPureVoiceChangeOptionByMode(int gender, int vocalPart, int optionType) {
    OH_AudioSuite_PureVoiceChangeOption option;
    switch (optionType) {
    case 1:
        option.optionType = PURE_VOICE_CHANGE_TYPE_CARTOON;
        break;
    case 2:
        option.optionType = PURE_VOICE_CHANGE_TYPE_CUTE;
        break;
    case 3:
        option.optionType = PURE_VOICE_CHANGE_TYPE_FEMALE;
        break;
    case 4:
        option.optionType = PURE_VOICE_CHANGE_TYPE_MALE;
        break;
    case 5:
        option.optionType = PURE_VOICE_CHANGE_TYPE_MONSTER;
        break;
    case 6:
        option.optionType = PURE_VOICE_CHANGE_TYPE_ROBOTS;
        break;
    case 7:
        option.optionType = PURE_VOICE_CHANGE_TYPE_SEASONED;
        break;
    }
    switch (vocalPart) {
    case 1:
        option.optionVocalPart = PURE_VOICE_CHANGE_VOCAL_PART_MIDDLE;
        break;
    }
    switch (gender) {
    case 1:
        option.optionGender = PURE_VOICE_CHANGE_FEMALE;
        break;
    case 2:
        option.optionGender = PURE_VOICE_CHANGE_MALE;
        break;
    }
    return option;
}

napi_status getVoiceChangeModeParameters(napi_env env, napi_value *argv, int &VoiceChangeMode, std::string &VoiceChangeId, std::string &inputId) {
    napi_status status = napi_get_value_int32(env, argv[0], &VoiceChangeMode);
    status = parseNapiString(env, argv[1], VoiceChangeId);
    status = parseNapiString(env, argv[2], inputId);
    OH_LOG_Print(
        LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG,
        "audioEditTest SetEquailizerMode equailizerMode: %{public}d, equailizerId: %{public}s, inputId: %{public}s",
        VoiceChangeMode, VoiceChangeId.c_str(), inputId.c_str());
    return status;
}

OH_AudioSuite_Result createGeneralVCNodeAndSetType(std::string uuidStr, unsigned int mode, Node &node) {
    OH_AudioSuite_GeneralVoiceChangeType type = getVoiceChangeTypeByMode(mode);
    node = createNodeByType(uuidStr, OH_AudioNode_Type::EFFECT_NODE_TYPE_GENERAL_VOICE_CHANGE);
    if (node.physicalNode == nullptr) {
        return AUDIOSUITE_ERROR_SYSTEM;
    }
    OH_AudioSuite_Result result = AUDIOSUITE_SUCCESS;
    result = OH_AudioSuiteEngine_SetGeneralVoiceChangeType(node.physicalNode, type);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG,
                     "OH_AudioSuiteEngine_SetGeneralVoiceChangeType ERROR:%{public}d", result);
    }
    return result;
}

OH_AudioSuite_Result createPureVCNodeAndSetType(std::string uuidStr, OH_AudioSuite_PureVoiceChangeOption option, 
                                                Node &node) {
    node = createNodeByType(uuidStr, OH_AudioNode_Type::EFFECT_NODE_TYPE_PURE_VOICE_CHANGE);
    if (node.physicalNode == nullptr) {
        return AUDIOSUITE_ERROR_SYSTEM;
    }
    OH_AudioSuite_Result result = AUDIOSUITE_SUCCESS;
    result = OH_AudioSuiteEngine_SetPureVoiceChangeOption(node.physicalNode, option);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG,
                     "OH_AudioSuiteEngine_SetGeneralVoiceChangeType ERROR:%{public}d", result);
    }
    return result;
}

napi_value startGeneralVoiceChange(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "audioEditTest---startGeneralVoiceChangeEffect---IN");
    size_t argc = 4;
    napi_value *argv = new napi_value[argc];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_status status;
    std::string inputId;
    status = parseNapiString(env, argv[g_argvIndex_0], inputId);
    std::string effectNodeId;
    status = parseNapiString(env, argv[g_argvIndex_1], effectNodeId);
    unsigned int mode = 0;
    napi_get_value_uint32(env, argv[g_argvIndex_2], &mode);
    std::string selectedNodeId;
    status = parseNapiString(env, argv[g_argvIndex_3], selectedNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "inputId:%{public}s, uuid:%{public}s, mode:%{public}d, "
                  "selectedNodeId:%{public}s", inputId.c_str(), effectNodeId.c_str(), mode, selectedNodeId.c_str());

    Node node;
    napi_value ret;
    OH_AudioSuite_Result result = createGeneralVCNodeAndSetType(effectNodeId, mode, node);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG, "createEnvNodeAndSetType ERROR!");
        napi_create_int64(env, result, &ret);
        return ret;
    }

    if (selectedNodeId.empty()) {
        int insertRes = addEffectNodeToNodeManager(inputId, effectNodeId);
        if (insertRes == -1) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG, "addEffectNodeToNodeManager ERROR!");
            napi_create_int64(env, insertRes, &ret);
            return ret;
        }
    } else {
        result = g_nodeManager->insertNode(effectNodeId, selectedNodeId, Direction::LATER);
        if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG, "startEnvEffect insertNode ERROR!");
            napi_create_int64(env, result, &ret);
            return ret;
        }
    }

    napi_create_int64(env, AUDIOSUITE_SUCCESS, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "startEnvEffect: operation success");
    return ret;
}

napi_value resetGeneralVoiceChange(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "audioEditTest---resetGeneralVoiceChangeEffect---IN");
    size_t argc = 3;
    napi_value *argv = new napi_value[argc];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    std::string inputId;
    parseNapiString(env, argv[g_argvIndex_0], inputId);
    std::string effectNodeId;
    parseNapiString(env, argv[g_argvIndex_1], effectNodeId);
    unsigned int mode = 0;
    napi_get_value_uint32(env, argv[g_argvIndex_2], &mode);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "inputId:%{public}s, uuid:%{public}s, mode:%{public}d",
                 inputId.c_str(), effectNodeId.c_str(), mode);

    OH_AudioSuite_GeneralVoiceChangeType type = getVoiceChangeTypeByMode(mode);
    napi_value ret;
    Node node = g_nodeManager->getNodeById(effectNodeId);
    OH_AudioSuite_Result result;
    result = OH_AudioSuiteEngine_SetGeneralVoiceChangeType(node.physicalNode, type);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG,
                     "OH_AudioSuiteEngine_SetEnvironmentType ERROR---%{public}d", result);
        napi_create_int64(env, result, &ret);
        return ret;
    }

    napi_create_int64(env, AUDIOSUITE_SUCCESS, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "resetEnvEffect: operation success");
    return ret;
}

void parsePureVoiceChangeArguments(napi_callback_info info, std::string &inputId, std::string &effectNodeId,
                                   std::string selectedNodeId, int gender, int vocalPart, int optionType, napi_env env){
    size_t argc = 6;
    napi_value *argv = new napi_value[argc];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    parseNapiString(env, argv[g_argvIndex_0], inputId);
    parseNapiString(env, argv[g_argvIndex_1], effectNodeId);
    napi_get_value_int32(env, argv[g_argvIndex_2], &gender);
    napi_get_value_int32(env, argv[g_argvIndex_3], &vocalPart);
    napi_get_value_int32(env, argv[g_argvIndex_4], &optionType);
    parseNapiString(env, argv[g_argvIndex_5], selectedNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "inputId:%{public}s, uuid:%{public}s, gender:%{public}d,"
                 "vocalPart:%{public}d, optionType:%{public}d, selectedNodeId:%{public}s",
                 inputId.c_str(), effectNodeId.c_str(), gender, vocalPart, optionType, selectedNodeId.c_str());
}

napi_value startPureVoiceChange(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "audioEditTest---startPureVoiceChangeEffect---IN");
    std::string inputId;
    std::string effectNodeId;
    std::string selectedNodeId;
    int gender;
    int vocalPart;
    int optionType;
    parsePureVoiceChangeArguments(info, inputId, effectNodeId, selectedNodeId, gender, vocalPart, optionType, env);

    Node node;
    napi_value ret;
    OH_AudioSuite_PureVoiceChangeOption option = getPureVoiceChangeOptionByMode(gender, vocalPart, optionType);
    OH_AudioSuite_Result result = createPureVCNodeAndSetType(effectNodeId, option, node);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG, "createEnvNodeAndSetType ERROR!");
        napi_create_int64(env, result, &ret);
        return ret;
    }

    if (selectedNodeId.empty()) {
        int insertRes = addEffectNodeToNodeManager(inputId, effectNodeId);
        if (insertRes == -1) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG, "addEffectNodeToNodeManager ERROR!");
            napi_create_int64(env, insertRes, &ret);
            return ret;
        }
    } else {
        result = g_nodeManager->insertNode(effectNodeId, selectedNodeId, Direction::LATER);
        if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG, "startEnvEffect insertNode ERROR!");
            napi_create_int64(env, result, &ret);
            return ret;
        }
    }

    napi_create_int64(env, AUDIOSUITE_SUCCESS, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "startEnvEffect: operation success");
    return ret;
}

napi_value resetPureVoiceChange(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "audioEditTest---resetPureVoiceChangeEffect---IN");
    std::string inputId;
    std::string effectNodeId;
    std::string selectedNodeId;
    int gender;
    int vocalPart;
    int optionType;
    parsePureVoiceChangeArguments(info, inputId, effectNodeId, selectedNodeId, gender, vocalPart, optionType, env);


    OH_AudioSuite_PureVoiceChangeOption option = getPureVoiceChangeOptionByMode(gender, vocalPart,  optionType);
    napi_value ret;
    Node node = g_nodeManager->getNodeById(effectNodeId);
    OH_AudioSuite_Result result;
    result = OH_AudioSuiteEngine_SetPureVoiceChangeOption(node.physicalNode, option);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, CHANGE_TAG,
                     "OH_AudioSuiteEngine_SetEnvironmentType ERROR---%{public}d", result);
        napi_create_int64(env, result, &ret);
        return ret;
    }

    napi_create_int64(env, AUDIOSUITE_SUCCESS, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, CHANGE_TAG, "resetEnvEffect: operation success");
    return ret;
}