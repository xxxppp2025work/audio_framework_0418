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

#ifndef LOG_TAG
#define LOG_TAG "AudioSuiteOutputNode"
#endif

#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_suite_input_node.h"
#include "audio_suite_output_node.h"
#include "audio_suite_info.h"
#include "audio_suite_node.h"
#include "audio_suite_pcm_buffer.h"
#include "audio_errors.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

AudiOutputNode::AudiOutputNode(AudioFormat format) : AudioNode(AudioNodeType::NODE_TYPE_OUTPUT, format)
{
    AUDIO_INFO_LOG("AudiOutputNode nodeId is %{public}u, nodeType is %{public}d",
        GetAudioNodeInfo().nodeId, GetAudioNodeInfo().nodeType);
}

AudiOutputNode::~AudiOutputNode()
{
    AUDIO_INFO_LOG("AudiOutputNode NodeId: %{public}u.", GetAudioNodeId());
}

int32_t AudiOutputNode::Connect(const std::shared_ptr<AudioNode> &preNode,
    AudioNodePortType type)
{
    if (preNode == nullptr) {
        AUDIO_ERR_LOG("AudioNode is nullptr.");
        return ERROR;
    }
    inputStream_.Connect(preNode->GetSharedInstance(), preNode->GetOutputPort(type).get());
    return SUCCESS;
}

int32_t AudiOutputNode::DisConnect(const std::shared_ptr<AudioNode> &preNode)
{
    inputStream_.DisConnect(preNode);
    return SUCCESS;
}

int32_t AudiOutputNode::InstallTap(AudioNodePortType portType, std::shared_ptr<SuiteNodeReadTapDataCallback> callback)
{
    AUDIO_INFO_LOG("AudiOutputNode NodeId: %{public}u not support InstallTap opt.", GetAudioNodeId());
    return ERROR;
}

int32_t AudiOutputNode::RemoveTap(AudioNodePortType portType)
{
    AUDIO_INFO_LOG("AudiOutputNode NodeId: %{public}u not support RemoveTap opt.", GetAudioNodeId());
    return ERROR;
}


int32_t AudiOutputNode::DeInit()
{
    inputStream_.deInit();
    return SUCCESS;
}

int32_t AudiOutputNode::flush()
{
    /* Not implemented yet */
    cacheBuffer_.clear();
    SetAudioNodeDataFinishedFlag(false);
    return SUCCESS;
}

int32_t AudiOutputNode::DoProcess()
{
    AUDIO_INFO_LOG("AudiOutputNode Get data from pre");
    std::vector<AudioSuitePcmBuffer *> &outputVec = inputStream_.ReadPreOutputData();
    if (!outputVec.empty() && outputVec[0] != nullptr) {
        AUDIO_INFO_LOG("AudiOutputNode Get data from pre frameLen:%{public}u,finished:%{public}d", outputVec[0]->GetFrameLen(),
            outputVec[0]->GetIsFinished());
        return SUCCESS;
    };
    AUDIO_INFO_LOG("AudiOutputNode Get data from pre error empty");
    return ERROR;
}

int32_t AudiOutputNode::SetCacheBuffer(std::vector<uint8_t> cacheBuffer)
{
    cacheBuffer_ = cacheBuffer;
    return 0;
}

std::vector<uint8_t> AudiOutputNode::GetCacheBuffer()
{
    return cacheBuffer_;
}

uint8_t* AudiOutputNode::GetProcessedAudioData(size_t &bytes)
{
    const std::vector<AudioSuitePcmBuffer*>& vec = inputStream_.getInputData();

    // 检查输入是否为空
    if (vec.empty()) {
        SetAudioNodeDataFinishedFlag(false);
        AUDIO_ERR_LOG("inputStream is empty");
        // 使用nullptr
        return nullptr;
    }

    AudioSuitePcmBuffer *buffer = vec[0];
    if (buffer == nullptr) {
        AUDIO_ERR_LOG("buffer is nullptr.");
        return nullptr;
    }
    float *floatData = buffer->GetPcmDataBuffer();
    size_t frameLen = buffer->GetFrameLen();
    bytes = frameLen * sizeof(float);
    SetAudioNodeDataFinishedFlag(buffer->GetIsFinished());
    AUDIO_INFO_LOG("PCM data: floatData=%{public}p, frameLen=%{public}zu, bytes=%{public}zu, FinishedFlag: %{public}d",
        floatData, frameLen, bytes, GetAudioNodeDataFinishedFlag());

    // 检查 PCM 数据指针和字节长度有效性
    if (floatData == nullptr || frameLen == 0 || bytes == 0) {
        SetAudioNodeDataFinishedFlag(false);
        return nullptr;
    }

    return reinterpret_cast<uint8_t*>(floatData);
}

/**
 * @brief 从缓存中复制音频数据到输出缓冲区
 *
 * @param audioData 目标音频缓冲区指针
 * @param frameSize 需要填充的字节数
 * @param audioDataOffset [out] 实际复制的字节数
 * @param finished 返回是否还能获取数据的标志位
 * @return int32_t 操作结果（SUCCESS/ERROR）
 */
int32_t AudiOutputNode::CopyDataFromCache(uint8_t *audioData,
    int32_t frameSize, int32_t &audioDataOffset, bool *finished)
{
    // 缓存数据量大于请求量
    if (cacheBuffer_.size() > static_cast<size_t>(frameSize)) {
        memcpy_s(audioData, frameSize,cacheBuffer_.data(), frameSize);
        cacheBuffer_.erase(cacheBuffer_.begin(), cacheBuffer_.begin() + frameSize);
        audioDataOffset = frameSize;
        *finished = false;
        AUDIO_INFO_LOG("Copying %{public}d bytes from cache, remaining: %{public}zu", frameSize, cacheBuffer_.size());
        return SUCCESS;
    }
    // 缓存数据量等于请求量
    else if (cacheBuffer_.size() == static_cast<size_t>(frameSize)) {
        memcpy_s(audioData, frameSize,cacheBuffer_.data(), frameSize);
        cacheBuffer_.clear();
        audioDataOffset = frameSize;
        *finished = GetAudioNodeDataFinishedFlag();
        AUDIO_INFO_LOG("Copied exact %{public}d bytes from cache,finished is %{public}d, cache cleared",
            frameSize, *finished);
        return SUCCESS;
    }
    // 缓存数据量不足
    else {
        size_t cachedSize = cacheBuffer_.size();
        memcpy_s(audioData, frameSize, cacheBuffer_.data(), cachedSize);
        AUDIO_INFO_LOG("Partially copied %{public}zu bytes from cache.", cacheBuffer_.size());
        audioDataOffset = static_cast<int32_t>(cachedSize);
        cacheBuffer_.clear();
        return SUCCESS;
    }
    AUDIO_ERR_LOG("cache data error.");
    return ERROR;
}

/**
 * @brief 处理音频数据填充逻辑
 *
 * @param audioData 目标音频缓冲区指针
 * @param offset 当前已填充的偏移量
 * @param remainingBytes 剩余需要填充的字节数
 * @param writeDataSize [out] 最终写入的总字节数
 * @param finished [out] 音频流是否结束标志
 * @return int32_t 操作结果（SUCCESS/ERROR）
 */
int32_t AudiOutputNode::FillRemainingAudioData(
    uint8_t *audioData, int32_t remainingBytes, int32_t *writeDataSize, bool *finished, int32_t frameSize)
{
    if (GetAudioNodeDataFinishedFlag() == true) {
        *finished = true;
        AUDIO_INFO_LOG("All cacheBuffer copy %{public}d bytes to audioData.", *writeDataSize);
        return SUCCESS;
    }
    size_t totalWritten = 0;
    size_t bytesSize = 0;
    while (totalWritten < static_cast<size_t>(remainingBytes)) {
        // 1. 获取新的音频数据
        if (DoProcess() == ERROR) {
            AUDIO_ERR_LOG("Failed to process audio data");
            return ERROR;
        }
        size_t bytes = 0;
        uint8_t* byteData = GetProcessedAudioData(bytes);
        if (bytes == 0 || byteData == nullptr) {
            AUDIO_ERR_LOG("Null or empty processedData");
            return ERROR;
        }

        // 2. 计算本次可复制的数据量
        size_t copySize = std::min(static_cast<size_t>(remainingBytes - totalWritten), bytes);

        // 3. 复制数据到目标缓冲区
        memcpy_s(audioData + totalWritten, remainingBytes - totalWritten, byteData, copySize);
        *writeDataSize += copySize;
        totalWritten += copySize;
        bytesSize += bytes;

        // 4. 处理剩余数据
        if (totalWritten == static_cast<size_t>(remainingBytes)) {
            cacheBuffer_.clear();
            if (bytesSize > static_cast<size_t>(remainingBytes)) {
                cacheBuffer_.assign(byteData + copySize, byteData + bytes);
                *finished = false;
                AUDIO_INFO_LOG("Copying %{public}d bytes to audioData success,"
                    " remain cacheBuffer size: %{public}zu DDDDDD", frameSize, cacheBuffer_.size());
                return SUCCESS;
            }
            if (bytesSize <= static_cast<size_t>(remainingBytes)) {
                *finished = GetAudioNodeDataFinishedFlag();
                AUDIO_INFO_LOG("Copying %{public}d remainingBytes to audioData success, cacheBuffer clear,"
                    " finished: %{public}d EEEEEEE", frameSize, *finished);
                return SUCCESS;
            }
        }

        // 5. 检查是否可以拿数据
        if (GetAudioNodeDataFinishedFlag()) {
            break;
        }
    }
    *finished = GetAudioNodeDataFinishedFlag();
    AUDIO_INFO_LOG("Copydata finished is %{public}d with %{public}d bytes written FFFFFFFF", *writeDataSize, *finished);
    return SUCCESS;
}

int32_t AudiOutputNode::DoProcess(uint8_t *audioData, int32_t frameSize, int32_t *writeDataSize, bool *finished)
{
    if (finished == nullptr || audioData == nullptr || writeDataSize == nullptr) {
        AUDIO_ERR_LOG("Parameter is nullptr.");
        return ERROR;
    }
    *writeDataSize = 0;
    *finished = false;
    // 判断是否能取数据
    if (GetAudioNodeDataFinishedFlag() && cacheBuffer_.empty()) {
        AUDIO_INFO_LOG("AudiOutputNode finished completed.");
        *finished = true;
        return ERROR;
    }

    int32_t audioDataOffset = 0;
    // 判断有没有缓存
    if (!cacheBuffer_.empty()) {
        if (CopyDataFromCache(audioData, frameSize, audioDataOffset, finished) != SUCCESS) {
            return ERROR;
        }
        *writeDataSize = audioDataOffset;
        if (audioDataOffset == frameSize) {
            AUDIO_INFO_LOG("Copying finished.");
            return SUCCESS;
        }
    }

    // 向前置节点要数据
    int32_t remainingBytes = frameSize - audioDataOffset;
    audioData = audioData + audioDataOffset;
    if (remainingBytes > 0) {
        AUDIO_INFO_LOG("RemainFrameSize: %{public}d, audioDataOffset: %{public}d", remainingBytes, audioDataOffset);
        return FillRemainingAudioData(
            audioData,
            remainingBytes,
            writeDataSize,
            finished,
            frameSize
        );
    }
    AUDIO_ERR_LOG("write error");
    return ERROR;
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS