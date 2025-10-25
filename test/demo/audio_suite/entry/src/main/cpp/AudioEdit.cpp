static napi_value SaveFileBuffer(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest SaveFileBuffer start");
    resetAllIsResetTotalWriteAudioDataSize();
    RenDerFrame();
    clear();

    napi_value napiValue = nullptr;
    void *arrayBufferData = nullptr;
    napi_status status = napi_create_arraybuffer(env, totalSize_, &arrayBufferData, &napiValue);
    if (status != napi_ok || arrayBufferData == nullptr) {
        OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
            "audioEditTest OH_AudioSuiteEngine_RenderFrame status: %{public}d", static_cast<int>(status));
        if (totalBuff_ != NULL) {
            free(totalBuff_);
            totalBuff_ = NULL;
        }
        // 创建 ArrayBuffer 失败， 返回一个大小为 0 的ArrayBuffer
        napi_create_arraybuffer(env, 0, &arrayBufferData, &napiValue);
        return napiValue;
    } else {
        memcpy(arrayBufferData, totalBuff_, totalSize_);
        if (totalBuff_ != NULL) {
            free(totalBuff_);
            totalBuff_ = NULL;
        }
        return napiValue;
    }
}

static Node createNodeByType(std::string uuid, OH_AudioNode_Type nodeType) {
    OH_AudioSuite_Result result = nodeManager->createNode(uuid, nodeType);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---create AudioSeparation Node Failed");
    }
    Node node = nodeManager->getNodeById(uuid);
    return node;
}
static napi_value addNoiseReduction(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---addNoiseReduction IN");
    size_t argc = 3;
    napi_value *argv = new napi_value[argc];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    // 获取uuid
    std::string uuidStr;
    napi_status status = parseNapiString(env, argv[0], uuidStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", uuidStr.c_str());

    // 获取二参inputId
    std::string inputIdStr;
    status = parseNapiString(env, argv[1], inputIdStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---inputId==%{public}s", inputIdStr.c_str());

    // 获取当前选中的节点id
    std::string selectNodeId;
    status = parseNapiString(env, argv[2], selectNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---addNoiseReduction---selectNodeId==%{public}s",
        selectNodeId.c_str());

    napi_value ret = nullptr;
    napi_create_int32(env, 1, &ret);
    Node node = createNodeByType(uuidStr, OH_AudioNode_Type::EFFECT_NODE_TYPE_NOISE_REDUCTION);
    if (node.physicalNode == nullptr) {
        return ret;
    }

    int insertRes = -1;
    if (selectNodeId.empty()) {
        insertRes = addEffectNodeToNodeManager(inputIdStr, uuidStr);
    } else {
        insertRes = nodeManager->insertNode(uuidStr, selectNodeId, Direction::LATER);
    }

    if (insertRes != 0) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---addEffectNodeToNodeManager ERROR!");
        return ret;
    }
    napi_create_int32(env, 0, &ret);
    return ret;
}
static napi_value stopNoiseReduction(napi_env env, napi_callback_info info) {
    size_t argc = 1;
    napi_value argv[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    unsigned int fd = -1;
    // Convert the incoming file descriptor into a C-side variable.
    napi_get_value_uint32(env, argv[0], &fd);
    napi_value sum;
    napi_create_int64(env, 0, &sum);
    return sum;
}

static napi_value deleteNoiseReduction(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---deleteNoiseReduction IN");
    size_t argc = 1;
    napi_value argv[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    // 获取uuidStr
    std::string uuidStr;
    napi_status status = parseNapiString(env, argv[0], uuidStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", uuidStr.c_str());

    OH_AudioSuite_Result result;
    napi_value napiValue = nullptr;
    result = nodeManager->removeNode(uuidStr);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---removeNode ERROR---%{public}zd", result);
    }
    napi_create_int64(env, result, &napiValue);
    return napiValue;
}

OH_AudioSuite_Result OH_AudioEditEngine_SetSoundFiledType(OH_AudioNode *audioNode, OH_SoundFieldType soundFieldType) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---OH_AudioEditEngine_SetSoundFiledType---IN");
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---soundFieldType==%{public}zd", soundFieldType);
    return AUDIOSUITE_SUCCESS;
}

static napi_value startVBEffect(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startVBEffect---IN");
    size_t argc = 4;
    napi_value argv[4] = {nullptr, nullptr, nullptr, nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    // inputId
    std::string inputId;
    napi_status status = parseNapiString(env, argv[0], inputId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startVBEffect---inputId==%{public}s",
        inputId.c_str());

    // 获取二参、美化类型
    unsigned int mode = -1;
    napi_get_value_uint32(env, argv[1], &mode);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startVBEffect--mode==%{public}zd", mode);

    // 获取三参、效果节点id
    std::string voiceBeautifierId;
    status = parseNapiString(env, argv[2], voiceBeautifierId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", voiceBeautifierId.c_str());

    // 获取当前选中的节点id
    std::string selectNodeId;
    status = parseNapiString(env, argv[3], selectNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startVBEffect---selectNodeId==%{public}s",
        selectNodeId.c_str());

    OH_VoiceBeautifierType type;
    switch (mode) {
    case 1:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_CLEAR;
        break;
    case 2:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_THEATRE;
        break;
    case 3:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_CD;
        break;
    case 4:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_RECORDING_STUDIO;
        break;
    }

    napi_value ret;
    Node node = createNodeByType(voiceBeautifierId, OH_AudioNode_Type::EFFECT_NODE_TYPE_VOICE_BEAUTIFIER);
    OH_AudioSuite_Result result = OH_AudioSuiteEngine_SetVoiceBeautifierType(node.physicalNode, type);

    if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---startVBEffect OH_AudioSuiteEngine_SetVoiceBeautifierType ERROR");
        napi_create_int64(env, result, &ret);
        return ret;
    }
    int res = -1;
    if (selectNodeId.empty()) {
        res = addEffectNodeToNodeManager(inputId, voiceBeautifierId);
    } else {
        res = nodeManager->insertNode(voiceBeautifierId, selectNodeId, Direction::LATER);
    }
    if (res != 0) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---startVBEffect addEffectNodeToNodeManager ERROR!");
        napi_create_int64(env, res, &ret);
        return ret;
    }

    napi_create_int64(env, result, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startVBEffect: operation success");
    return ret;
}
static napi_value resetVBEffect(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetVBEffect---IN");
    size_t argc = 3;
    napi_value argv[3] = {nullptr, nullptr, nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    // 获取inputId
    std::string inputId;
    napi_status status = parseNapiString(env, argv[0], inputId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetVBEffect---inputId==%{public}s",
        inputId.c_str());

    // 获取二参
    unsigned int mode = -1;
    napi_get_value_uint32(env, argv[1], &mode);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetVBEffect--mode==%{public}zd", mode);

    // 获取三参
    std::string voiceBeautifierId;
    status = parseNapiString(env, argv[2], voiceBeautifierId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", voiceBeautifierId.c_str());

    OH_VoiceBeautifierType type;
    switch (mode) {
    case 1:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_CLEAR;
        break;
    case 2:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_THEATRE;
        break;
    case 3:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_CD;
        break;
    case 4:
        type = OH_VoiceBeautifierType::VOICE_BEAUTIFIER_TYPE_RECORDING_STUDIO;
        break;
    }

    napi_value ret;
    Node node = nodeManager->getNodeById(voiceBeautifierId);
    OH_AudioSuite_Result result;
    result = OH_AudioSuiteEngine_SetVoiceBeautifierType(node.physicalNode, type);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---OH_AudioSuiteEngine_SetVoiceBeautifierType ERROR---%{public}zd", result);
        napi_create_int64(env, result, &ret);
        return ret;
    }

    napi_create_int64(env, result, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetVBEffect: operation success");
    return ret;
}
OH_SoundFieldType getSoundFieldTypeByNum(int mode) {
    OH_SoundFieldType type;
    switch (mode) {
    case 1:
        type = OH_SoundFieldType::SOUND_FIELD_FRONT_FACING;
        break;
    case 2:
        type = OH_SoundFieldType::SOUND_FIELD_GRAND;
        break;
    case 3:
        type = OH_SoundFieldType::SOUND_FIELD_NEAR;
        break;
    case 4:
        type = OH_SoundFieldType::SOUND_FIELD_WIDE;
        break;
    }
    return type;
}
static napi_value startFieldEffect(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startFieldEffect start");
    size_t argc = 4;
    napi_value argv[4] = {nullptr, nullptr, nullptr, nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    std::string inputId;
    napi_status status = parseNapiString(env, argv[0], inputId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest startFieldEffect inputId is %{public}s",
        inputId.c_str());
    
    // 获取二参
    unsigned int mode = -1;
    napi_get_value_uint32(env, argv[1], &mode);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest startFieldEffect mode is %{public}zd", mode);

    // 获取三参
    std::string fieldEffectId;
    status = parseNapiString(env, argv[2], fieldEffectId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest startFieldEffect fieldEffectId is %{public}s",
        fieldEffectId.c_str());

    // 获取四参
    std::string selectedNodeId;
    status = parseNapiString(env, argv[3], selectedNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest startFieldEffect selectedNodeId is %{public}s",
        selectedNodeId.c_str());

    OH_SoundFieldType type = getSoundFieldTypeByNum(mode);

    napi_value ret;
    Node node = createNodeByType(fieldEffectId, OH_AudioNode_Type::EFFECT_NODE_TYPE_SOUND_FIELD);
    OH_AudioSuite_Result result = OH_AudioSuiteEngine_SetSoundFiledType(node.physicalNode, type);

    if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest startFieldEffect OH_AudioEditEngine_SetSoundFiledType ERROR!");
        napi_create_int64(env, result, &ret);
        return ret;
    } 

    if (selectedNodeId.empty()) {
        int res = addEffectNodeToNodeManager(inputId, fieldEffectId);
        if (res != 0) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
                "audioEditTest startFieldEffect addEffectNodeToNodeManager ERROR!");
            napi_create_int64(env, res, &ret);
            return ret;
        }
    } else {
        result = nodeManager->insertNode(fieldEffectId, selectedNodeId, Direction::LATER);
        if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest startFieldEffect insertNode ERROR!");
            napi_create_int64(env, result, &ret);
            return ret;
        }
    }

    napi_create_int64(env, result, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest startFieldEffect: operation success");
    return ret;
}

static napi_value resetFieldEffect(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest resetFieldEffect start");
    size_t argc = 3;
    napi_value argv[3] = {nullptr, nullptr, nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    std::string inputId;
    napi_status status = parseNapiString(env, argv[0], inputId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest resetFieldEffect inputId is %{public}s",
        inputId.c_str());

    // 获取二参
    unsigned int mode = -1;
    napi_get_value_uint32(env, argv[1], &mode);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest resetFieldEffect mode is %{public}zd", mode);

    // 获取三参
    std::string fieldEffectId;
    status = parseNapiString(env, argv[2], fieldEffectId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest fieldEffectId is %{public}s",
        fieldEffectId.c_str());

    OH_SoundFieldType type = getSoundFieldTypeByNum(mode);

    napi_value ret;
    Node node = nodeManager->getNodeById(fieldEffectId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest get node is %{public}s", node.id.c_str());
    OH_AudioSuite_Result result;
    result = OH_AudioSuiteEngine_SetSoundFiledType(node.physicalNode, type);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest OH_AudioSuiteEngine_SetSoundFiledType ERROR %{public}zd", result);
        napi_create_int64(env, result, &ret);
        return ret;
    }

    napi_create_int64(env, result, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest resetFieldEffect: operation success");
    return ret;
}
void OnReadTapDataCallback(OH_AudioNode *audioNode, void *userData, void *audioData, int32_t audioDataSize) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---OnReadTapDataCallback---IN");
    // 检查audioNode参数，底层接口问题
    if (audioNode == nullptr) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest OnReadTapDataCallback audioNode is nullptr");
        return;
    }
    // audioData，底层接口问题
    if (audioData == nullptr) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest OnReadTapDataCallback audioData is nullptr");
        return;
    }
    // 处理音频数据  此处如果是nullptr，是demo获取音频数据的问题，非底层接口问题
    if (audioDataSize == 0) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest OnReadTapDataCallback audioDataSize is 0");
        return;
    }

    memcpy(static_cast<char *>(aissTapAudioData) + tapDataTotalSize, audioData, audioDataSize);
    tapDataTotalSize += audioDataSize;
}

static napi_value addAudioSeparation(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---addAudioSeparation---IN");
    size_t argc = 4;
    napi_value *argv = new napi_value[argc];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    // 获取一参
    unsigned int arg1 = 0;
    napi_get_value_uint32(env, argv[0], &arg1);
    // 获取二参uuid
    std::string uuidStr;
    napi_status status = parseNapiString(env, argv[1], uuidStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", uuidStr.c_str());

    // 获取三参inputId
    std::string inputIdStr;
    status = parseNapiString(env, argv[2], inputIdStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---inputId==%{public}s", inputIdStr.c_str());

    // 获取四参
    std::string selectedNodeId;
    status = parseNapiString(env, argv[3], selectedNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest addAudioSeparation selectedNodeId is %{public}s",
        selectedNodeId.c_str());

    napi_value ret;
    napi_create_int64(env, 3, &ret);
    Node node = createNodeByType(uuidStr, OH_AudioNode_Type::EFFECT_MULTII_OUTPUT_NODE_TYPE_AUDIO_SEPARATION);
    if (node.physicalNode == nullptr) {
        return ret;
    }


    if (selectedNodeId.empty()) {
        int insertRes = addEffectNodeToNodeManager(inputIdStr, uuidStr);
        if (insertRes == -1) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---addEffectNodeToNodeManager ERROR!");
            return ret;
        }
    } else {
        OH_AudioSuite_Result result = 
            nodeManager->insertNode(uuidStr, selectedNodeId, Direction::LATER);
        if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
                "audioEditTest addAudioSeparation insertNode ERROR %{public}u", result);
        }
    }

    multiRenderFrameFlag = true;
    napi_create_int64(env, 0, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---addAudioSeparation: operation success");
    return ret;
}
void getEnvEnumByNumber(int num, OH_EnvironmentType &type) {
    switch (num) {
    case 1:
        type = ENVIRONMENT_TYPE_BROADCAST;
        break;
    case 2:
        type = ENVIRONMENT_TYPE_EARPIECE;
        break;
    case 3:
        type = ENVIRONMENT_TYPE_UNDERWATER;
        break;
    case 4:
        type = ENVIRONMENT_TYPE_GRAMOPHONE;
        break;
    }
}
static napi_value startEnvEffect(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startEnvEffect---IN");
    size_t argc = 4;
    napi_value *argv = new napi_value[argc];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_status status;
    // 获取一参
    std::string inputIdStr;
    status = parseNapiString(env, argv[0], inputIdStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---inputId==%{public}s", inputIdStr.c_str());

    // 获取二参uuid
    std::string uuidStr;
    status = parseNapiString(env, argv[1], uuidStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", uuidStr.c_str());

    // 获取三参
    unsigned int mode = 0;
    napi_get_value_uint32(env, argv[2], &mode);

    // 获取四参混音台selectedNodeId
    std::string selectedNodeId;
    status = parseNapiString(env, argv[3], selectedNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest selectedNodeId is %{public}s",
        selectedNodeId.c_str());

    OH_EnvironmentType type;
    getEnvEnumByNumber(mode, type);
    napi_value ret;
    Node node = createNodeByType(uuidStr, OH_AudioNode_Type::EFFECT_NODE_TYPE_ENVIRONMENT_EFFECT);
    if (node.physicalNode == nullptr) {
        napi_create_int64(env, 3, &ret);
        return ret;
    }
    OH_AudioSuite_Result result;
    result = OH_AudioSuiteEngine_SetEnvironmentType(node.physicalNode, type);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---OH_AudioSuiteEngine_SetEnvironmentType ERROR---%{public}zd", result);
        napi_create_int64(env, result, &ret);
        return ret;
    }

    if (selectedNodeId.empty()) {
        int insertRes = addEffectNodeToNodeManager(inputIdStr, uuidStr);
        if (insertRes == -1) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---addEffectNodeToNodeManager ERROR!");
            napi_create_int64(env, insertRes, &ret);
            return ret;
        }
    } else {
        result = nodeManager->insertNode(uuidStr, selectedNodeId, Direction::LATER);
        if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
            OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest startEnvEffect insertNode ERROR!");
            napi_create_int64(env, result, &ret);
            return ret;
        }
    }

    napi_create_int64(env, 0, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---startEnvEffect: operation success");
    return ret;
}

static napi_value resetEnvEffect(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetEnvEffect---IN");
    size_t argc = 3;
    napi_value *argv = new napi_value[argc];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    // 获取一参
    std::string inputIdStr;
    parseNapiString(env, argv[0], inputIdStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---inputId==%{public}s", inputIdStr.c_str());

    // 获取二参uuid
    std::string effectNodeId;
    parseNapiString(env, argv[1], effectNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", effectNodeId.c_str());

    // 获取三参
    unsigned int mode = 0;
    napi_get_value_uint32(env, argv[2], &mode);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---mode==%{public}d", mode);

    OH_EnvironmentType type;
    getEnvEnumByNumber(mode, type);
    napi_value ret;
    Node node = nodeManager->getNodeById(effectNodeId);
    OH_AudioSuite_Result result;
    result = OH_AudioSuiteEngine_SetEnvironmentType(node.physicalNode, type);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---OH_AudioSuiteEngine_SetEnvironmentType ERROR==%{public}zd", result);
        napi_create_int64(env, result, &ret);
        return ret;
    }


    napi_create_int64(env, 0, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetEnvEffect: operation success");
    return ret;
}

int32_t checkFilePath(std::string &filePath) {
    if (filePath.size() >= PATH_MAX) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---File path size is too large---%{public}zd", filePath.size());
        return 1;
    }
    char buffer[PATH_MAX] = {0};
    char *path = realpath(filePath.c_str(), buffer);
    if (path == nullptr) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---Invalid file path---%{public}s",
            filePath.c_str());
        return 1;
    }
    filePath = buffer;
    return 0;
}

static napi_value compareTwoFilesBinary(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---compareTwoFilesBinary---IN");
    napi_value ret;
    napi_create_int32(env, 1, &ret);
    size_t argc = 2;
    napi_value argv[2] = {nullptr, nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    // 获取inputFilePath1
    std::string inputFilePath1;
    parseNapiString(env, argv[0], inputFilePath1);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---inputFilePath1==%{public}s",
        inputFilePath1.c_str());
    // 获取inputFilePath2;
    std::string inputFilePath2;
    parseNapiString(env, argv[1], inputFilePath2);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---inputFilePath2==%{public}s",
        inputFilePath2.c_str());
    
    char *downloadPath = NULL;
    FileManagement_ErrCode status =
        OH_FileUri_GetUriFromPath(inputFilePath2.c_str(), sizeof(inputFilePath2), &downloadPath);
    if (status ==0) {
        printf("Download Path=%s", downloadPath);
    } else {
        printf("GetDownloadPath failed, error code is %d", status);
    }

    std::ifstream file1(inputFilePath1, std::ios::binary);
    std::ifstream file2("/data/storage/el2/100/base/haps/entry/files/test.txt", std::ios::binary);

    if (!file1.is_open() || !file2.is_open()) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---open file failed");
        return ret;
    }

    file1.seekg(0, std::ios::end);
    file2.seekg(0, std::ios::end);

    if (file1.tellg() != file2.tellg()) {
        OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---file length is not equal");
        return ret;
    }

    file1.seekg(0, std::ios::beg);
    file2.seekg(0, std::ios::beg);

    const size_t bufferSize = 4096; // 4KB 缓冲区
    char buffer1[bufferSize], buffer2[bufferSize];

    while (file1.good() && file2.good()) {
        file1.read(buffer1, bufferSize);
        file2.read(buffer2, bufferSize);

        if (file1.gcount() != file2.gcount() ||
            std::memcmp(buffer1, buffer2, static_cast<size_t>(file1.gcount())) != 0) {
                OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---files binary is not equal");
                return ret;
        }
    }

    if (file1.bad() || file2.bad()) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---file read error");
        return ret;
    }

    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---files binary is equal");
    napi_create_int32(env, 0, &ret);
    return ret;
}

static napi_value resetAudioSeparation(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetAudioSeparation---IN");
    size_t argc = 2; 
    napi_value argv[2] = {nullptr, nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    // 获取一参分离mode
    unsigned int arg1 = 0;
    napi_get_value_uint32(env, argv[0], &arg1);
    // 获取二参aissNodeId
    std::string aissNodeId;
    napi_status status = parseNapiString(env, argv[1], aissNodeId);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s, size==%{public}zd",
        aissNodeId.c_str(), aissNodeId.size());

    napi_value ret;
    Node node = nodeManager->getNodeById(aissNodeId);

    OH_AudioSuite_Result result;

    result = nodeManager->disconnect(aissNodeId, node.nextNodeId);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---resetAudioSeparation: disconnect ERROR---%{public}u", result);
        napi_create_int32(env, result, &ret);
        return ret;
    }
    result = nodeManager->connectByPort(aissNodeId, node.nextNodeId);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest---resetAudioSeparation: connectByPort ERROR---%{public}u", result);
        napi_create_int32(env, result, &ret);
        return ret;
    }

    napi_create_int32(env, 0, &ret);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---resetAudioSeparation: operation success");
    return ret;
}

static napi_value deleteAudioSeparation(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---deleteAudioSeparation IN");
    size_t argc = 1;
    napi_value argv[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    // 获取uuid
    std::string uuidStr;
    napi_status status = parseNapiString(env, argv[0], uuidStr);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---uuid==%{public}s", uuidStr.c_str());

    OH_AudioSuite_Result result;
    napi_value napiValue = nullptr;
    result = nodeManager->removeNode(uuidStr);
    if (result != AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "audioEditTest---removeNode ERROR---%{public}zd", result);
    }
    napi_create_int64(env, result, &napiValue);
    return napiValue;
}
static napi_value getAudioOfTap(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest---getAudioOfTap---IN");

    napi_value napiValue = nullptr;
    void *data;
    napi_create_arraybuffer(env, tapDataTotalSize, &data, &napiValue);
    memcpy(data, aissTapAudioData, tapDataTotalSize);
    memset(aissTapAudioData, 0, tapDataTotalSize);
    tapDataTotalSize = 0;
    return napiValue;
}

// 音频播放 -------------------------------------
static OH_AudioRenderer *audioRenderer;
static OH_AudioStreamBuilder *rendererBuilder;
// 实时播放， 用于保存音频数据，具体大小根据需要保存的文件大小而变化
char *mixTotalAudioData_ = (char *)malloc(1024 * 1024 * 100);
// 实时播放需要保存的音频总大小
int32_t mixResultTotalSize_ = 0;
// 待播放的数据大小
int32_t mixDataSize_ = 0;
bool oneFinishedFlag = false;
char *audioData_ = (char *)malloc(mixDataSize_ * 5);
auto lastCallbackTime = std::chrono::steady_clock::now();
// 是否录制
bool isRecord = false;
static napi_ref callbackAudioRendererRef = nullptr;
static napi_threadsafe_function tsfnBoolean = nullptr;
// 线程安全函数的调用
static void CallBoolThread(napi_env env, napi_value js_callback, void *context, void *data) {
    int result = *(bool *)data;
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest CallBoolThread result: %{public}d", result);
    napi_value resultValue;
    napi_get_boolean(env, result, &resultValue);
    napi_call_function(env, NULL, js_callback, 1, &resultValue, NULL);
    free(data);
}
// 注册回调，获取音频播放的finished的值
static napi_value RegisterFinishedCallback(napi_env env, napi_callback_info info) {
    size_t argc = 1;
    napi_value args[1];
    napi_value callback;
    napi_get_cb_info(env, info, &argc, args, nullptr, nullptr);
    // 创建全局引用
    napi_create_reference(env, args[0], 1, &callbackAudioRendererRef);

    // 创建线程安全函数
    napi_value global;
    napi_get_global(env, &global);
    napi_get_reference_value(env, callbackAudioRendererRef, &callback);
    napi_value name;
    napi_status status = napi_create_string_utf8(env, "CallBooleanCallback", NAPI_AUTO_LENGTH, &name);
    napi_create_threadsafe_function(env, callback, NULL, name, 1, 1, NULL, NULL, NULL, CallBoolThread, &tsfnBoolean);

    napi_value result;
    napi_get_undefined(env, &result);
    return result;
}

// 调用回调函数的方法
void CallBooleanCallback(int result) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest CallBooleanCallback result: %{public}d", result);
    if (tsfnBoolean == nullptr) {
        return;
    }

    int *data = (int *)malloc(sizeof(int));
    *data = result;

    napi_call_threadsafe_function(tsfnBoolean, data, napi_tsfn_blocking);
}

static napi_value Record(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest Record start");
    isRecord = true;
    return nullptr;
}

static OH_AudioSuite_Result ProcessPipeline() {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest ProcessPipeline start");
    // 获取管线状态
    OH_AudioSuite_PipelineState pipeLineState;
    OH_AudioSuite_Result result = OH_AudioSuiteEngine_GetPipelineState(audioSuitePipeline, &pipeLineState);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
        "audioEditTest OH_AudioSuiteEngine_GetPipelineState result: %{public}d --- pipeLineState: %{public}d",
        static_cast<int>(result), static_cast<int>(pipeLineState));
    if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
        return result;
    }

    // 启动管线
    if (pipeLineState != OH_AudioSuite_PipelineState::AUDIOSUITE_PIPELINE_RUNNING) {
        result = OH_AudioSuiteEngine_StartPipeline(audioSuitePipeline);
        OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
            "audioEditTest OH_AudioSuiteEngine_StartPipeline result: %{public}d", static_cast<int>(result));
        if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
            return result;
        }
    }
    return result;
}

static OH_AudioSuite_Result OneRenDerFrame(int32_t audioDataSize) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest OneRenDerFrame start");
    ProcessPipeline();
    char *audioData = (char *)malloc(audioDataSize);
    int32_t writeSize = 0;
    OH_AudioSuite_Result result =
        OH_AudioSuiteEngine_RenderFrame(audioSuitePipeline, audioData, audioDataSize, &writeSize, &oneFinishedFlag);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
        "audioEditTest OH_AudioSuiteEngine_RenderFrame audioDataSize: %{public}d, writeSize:%{public}d "
        "oneFinishedFlag : %{public}s, result: %{public}d",
        audioDataSize, writeSize, (oneFinishedFlag ? "true" : "false"), static_cast<int>(result));
    if (result != OH_AudioSuite_Result::AUDIOSUITE_SUCCESS) {
        OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
            "audioEditTest OH_AudioSuiteEngine_RenderFrame result is %{public}d", static_cast<int>(result));
    }
    // 每次保存一次获取的buffer值
    audioData_ = (char *)malloc(writeSize);
    memcpy(static_cast<char *>(audioData_), audioData, writeSize);
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
        "audioEditTest OH_AudioSuiteEngine_RenderFrame writeSize : %{public}d, oneFinishedFlag: %{public}s",
        writeSize, (oneFinishedFlag ? "true" : "false"));
    return result;
    
}

static napi_value RealTimeSaveFileBuffer(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest RealTimeSaveFileBuffer start");
    resetAllIsResetTotalWriteAudioDataSize();
    clear();
    isRecord = false;
    napi_value napiValue = nullptr;
    void *arrayBufferData = nullptr;
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
        "audioEditTest RealTimeSaveFileBuffer mixResultTotalSize_ is %{public}d", mixResultTotalSize_);
    napi_status status = napi_create_arraybuffer(env, mixResultTotalSize_, &arrayBufferData, &napiValue);
    if (status != napi_ok || arrayBufferData == nullptr) {
        OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "audioEditTest napi_create_arraybuffer status: %{public}d",
            static_cast<int>(status));
        mixResultTotalSize_ = 0;
        if (mixTotalAudioData_ != NULL) {
            free(mixTotalAudioData_);
            mixTotalAudioData_ = NULL;
        }
        // 创建 ArrayBuffer 失败，返回一个大小为 0 的ArrayBuffer
        napi_create_arraybuffer(env, 0, &arrayBufferData, &napiValue);
        return napiValue;
    } else {
        memcpy(arrayBufferData, mixTotalAudioData_, mixResultTotalSize_);
        if (mixTotalAudioData_ != NULL) {
            free(mixTotalAudioData_);
            mixTotalAudioData_ = NULL;
        }
        mixResultTotalSize_ = 0;
        return napiValue;
    }
}

static OH_AudioData_Callback_Result NewAudioRendererOnWriteData(OH_AudioRenderer * renderer, void *userData,
                                                                void *audioData, int32_t audioDataSize) {
    if (renderer == nullptr) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest NewAudioRendererOnWriteData renderer is nullptr");
        return AUDIO_DATA_CALLBACK_RESULT_INVALID;
    }
    if (audioData == nullptr) {
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest NewAudioRendererOnWriteData audioData is nullptr");
        return AUDIO_DATA_CALLBACK_RESULT_INVALID;
    }
    
    if (!oneFinishedFlag) {
        OneRenDerFrame(audioDataSize);
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG, "isRecord: %{public}s", isRecord ? "true" : "false");
        // 每次保存一次获取的buffer值
        if (audioDataSize != 0 && isRecord == true) {
            memcpy(static_cast<char *>(mixTotalAudioData_) + mixResultTotalSize_, audioData_, audioDataSize);
            mixResultTotalSize_ += audioDataSize;
        }
    }
    // 播放音频数据
    if (audioData_ != nullptr) {
        memcpy(static_cast<char *>(audioData), audioData_, audioDataSize);
    }
    if (oneFinishedFlag) {
        OH_AudioRenderer_Stop(audioRenderer);
        resetAllIsResetTotalWriteAudioDataSize();
        OH_LOG_Print(LOG_APP, LOG_ERROR, GLOBAL_RESMGR, TAG,
            "audioEditTest NewAudioRendererOnWriteData mixResultTotalSize_ is %{public}d",
            mixResultTotalSize_);
        CallBooleanCallback(oneFinishedFlag);
        oneFinishedFlag = false;
        if (totalBuff_ != NULL) {
            free(totalBuff_);
            totalBuff_ = NULL;
        }
        writeIndex = 0;
    }
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
        "audioEditTest NewAudioRendererOnWriteData mixResultTotalSize_: %{public}d, audioDataSize: %{public}d",
        mixResultTotalSize_, audioDataSize);
    return AUDIO_DATA_CALLBACK_RESULT_VALID;
}

static napi_value AudioRendererInit(napi_env env, napi_callback_info info) {
    if (audioRenderer) {
        // 释放播放实例
        OH_AudioRenderer_Release(audioRenderer);
        // 释放构造器
        OH_AudioStreamBuilder_Destroy(rendererBuilder);

        audioRenderer = nullptr;
        rendererBuilder = nullptr;
    }
    // create builder
    OH_AudioStream_Type type = OH_AudioStream_Type::AUDIOSTREAM_TYPE_RENDERER;
    OH_AudioStreamBuilder_Create(&rendererBuilder, type);

    // 获取位深
    int32_t bitsPerSample = 0;
    OH_AudioStream_SampleFormat streamSampleFormat;
    if (audioFormatOutPut.sampleFormat == OH_Audio_SampleFormat::AUDIO_SAMPLE_U8) {
        bitsPerSample = 8;
        streamSampleFormat = OH_AudioStream_SampleFormat::AUDIOSTREAM_SAMPLE_U8;
    } else if (audioFormatOutPut.sampleFormat == OH_Audio_SampleFormat::AUDIO_SAMPLE_S16LE) {
        bitsPerSample = 16;
        streamSampleFormat = OH_AudioStream_SampleFormat::AUDIOSTREAM_SAMPLE_S16LE;
    } else if (audioFormatOutPut.sampleFormat == OH_Audio_SampleFormat::AUDIO_SAMPLE_S24LE) {
        bitsPerSample = 24;
        streamSampleFormat = OH_AudioStream_SampleFormat::AUDIOSTREAM_SAMPLE_S24LE;
    }  else {
        bitsPerSample = 32;
        streamSampleFormat = OH_AudioStream_SampleFormat::AUDIOSTREAM_SAMPLE_F32LE;
    }

    // 设置音频采样率。
    OH_AudioStreamBuilder_SetSamplingRate(rendererBuilder, audioFormatOutPut.samplingRate);
    // 设置音频声道。
    OH_AudioStreamBuilder_SetChannelCount(rendererBuilder, audioFormatOutPut.channelCount);
    // 设置音频采样格式。
    OH_AudioStreamBuilder_SetSampleFormat(rendererBuilder, streamSampleFormat);
    // 设置音频流的编码类型。
    OH_AudioStreamBuilder_SetEncodingType(rendererBuilder, AUDIOSTREAM_ENCODING_TYPE_RAW);
    // 设置输出音频流的工作场景。
    OH_AudioStreamBuilder_SetRendererInfo(rendererBuilder, AUDIOSTREAM_USAGE_MUSIC);
    // 设置 audioDataSize 长度 （待播放的数据大小）
    mixDataSize_ = 20 * audioFormatOutPut.samplingRate * audioFormatOutPut.channelCount / 1000 * bitsPerSample / 8;
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG,
        "audioEditTest AudioRendererInit mixDataSize_: %{public}d, samplingRate: %{public}d, "
        "channelCount: %{public}d, bitsPerSample: %{public}d"
        mixDataSize_, audioFormatOutPut.samplingRate, audioFormatOutPut.channelCount, bitsPerSample);
    OH_AudioStreamBuilder_SetFrameSizeInCallback(rendererBuilder, mixDataSize_);

    // 配置写入音频数据回调函数。
    OH_AudioRenderer_OnWriteDataCallback rendererCallbacks = NewAudioRendererOnWriteData;
    OH_AudioStreamBuilder_SetRendererWriteDataCallback(rendererBuilder, rendererCallbacks, nullptr);

    // create OH_AudioRenderer
    OH_AudioStreamBuilder_GenerateRenderer(rendererBuilder, &audioRenderer);
    return nullptr;
}

static napi_value AudioRendererDestory(napi_env env, napi_callback_info info) {
    napi_value napiValue = nullptr;
    if (audioRenderer) {
        // 释放播放实例
        OH_AudioStream_Result result = OH_AudioRenderer_Release(audioRenderer);
        // 释放构造器
        result = OH_AudioStreamBuilder_Destroy(rendererBuilder);
        napi_create_int64(env, static_cast<int>(result), &napiValue);
        audioRenderer = nullptr;
        rendererBuilder = nullptr;
    }
    return napiValue;
}

// 开始播放
static napi_value AudioRendererStart(napi_env env, napi_callback_info info) {
    OH_LOG_Print(LOG_APP, LOG_INFO, GLOBAL_RESMGR, TAG, "writeDataBufferMap_ size %{public}d",
        writeDataBufferMap_.size());
    ProcessPipeline();
    // start
    OH_AudioRenderer_Start(audioRenderer);
    return nullptr;
}

// 暂停播放
static napi_value AudioRendererPause(napi_env env, napi_callback_info info) {
    // pause
    OH_AudioRenderer_Pause(audioRenderer);
    return nullptr;
}

// 停止播放
static napi_value AudioRendererStop(napi_env env, napi_callback_info info) {
    // stop
    isRecord = false;
    OH_AudioRenderer_Stop(audioRenderer);
    return nullptr;
}

// 获取播放状态
static napi_value GetRendererState(napi_env env, napi_callback_info info) {
    OH_AudioStream_State state;
    OH_AudioRenderer_GetCurrentState(audioRenderer, &state);
    napi_value sum;
    napi_create_int32(env, state, &sum);

    return sum;
}

// 是否重置totalWriteAudioDataSize
static napi_value ResetTotalWriteAudioDataSize(napi_env env, napi_callback_info info) {
    // 写入音频的buffer，重头开始
    resetAllIsResetTotalWriteAudioDataSize();
    // 报错音频的也重头开始保存
    mixResultTotalSize_ = 0;
    return nullptr;
}

EXTERN_C_START static napi_value Init(napi_env env, napi_value exports) {
    napi_property_descriptor desc[] = {
        {"record", nullptr, Record, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioRendererInit", nullptr, AudioRendererInit, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioRendererDestory", nullptr, AudioRendererDestory, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioRendererStart", nullptr, AudioRendererStart, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioRendererPause", nullptr, AudioRendererPause, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioRendererStop", nullptr, AudioRendererStop, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"getRendererState", nullptr, GetRendererState, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"registerFinishedCallback", nullptr, RegisterFinishedCallback, nullptr, nullptr, nullptr, napi_default,
        nullptr},
        {"resetTotalWriteAudioDataSize", nullptr, ResetTotalWriteAudioDataSize, nullptr, nullptr, nullptr, napi_default,
        nullptr},
        {"realTimeSaveFileBuffer", nullptr, RealTimeSaveFileBuffer, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioEditNodeInit", nullptr, AudioEditNodeInit, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioInAndOutInit", nullptr, AudioInAndOutInit, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"audioEditDestory", nullptr, AudioEditDestory, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"setFormat", nullptr, SetFormat, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"setEquailizerMode", nullptr, SetEquailizerMode, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"setEqualizerFrequencyBandGains", nullptr, SetEqualizerFrequencyBandGains, nullptr, nullptr, nullptr,
        napi_default, nullptr},
        {"saveFileBuffer", nullptr, SaveFileBuffer, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"startFieldEffect", nullptr, startFieldEffect, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"startVBEffect", nullptr, startVBEffect, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"addAudioSeparation", nullptr, addAudioSeparation, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"addNoiseReduction", nullptr, addNoiseReduction, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"stopNoiseReduction", nullptr, stopNoiseReduction, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"resetFieldEffect", nullptr, resetFieldEffect, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"resetVBEffect", nullptr, resetVBEffect, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"resetAudioSeparation", nullptr, resetAudioSeparation, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"deleteNoiseReduction", nullptr, deleteNoiseReduction, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"deleteSong", nullptr, DeleteSong, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"deleteAudioSeparation", nullptr, deleteAudioSeparation, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"getAudioOfTap", nullptr, getAudioOfTap, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"startEnvEffect", nullptr, startEnvEffect, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"resetEnvEffect", nullptr, resetEnvEffect, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"compareTwoFilesBinary", nullptr, compareTwoFilesBinary, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"deleteNode", nullptr, DeleteNode, nullptr, nullptr, nullptr, napi_default, nullptr}};
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    return exports;
}
EXTERN_C_END

static napi_module demoModule = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "entry",
    .nm_priv = ((void *)0),
    .reserved = {0},
};

extern "C" __attribute__((constructor)) void RegisterEntryModule(void) { napi_module_register(&demoModule); }
