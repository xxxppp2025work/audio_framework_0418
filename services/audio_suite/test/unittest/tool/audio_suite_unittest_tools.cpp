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

#include "audio_suite_unittest_tools.h"
#include "audio_suite_nr_node.h"
#include "audio_suite_env_node.h"
#include "audio_suite_eq_node.h"
#include "audio_suite_soundfield_node.h"
#include "audio_suite_voice_beautifier_node.h"
#include "audio_suite_log.h"
#include "audio_suite_base.h"
#include <random>

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

PcmTestData GenerateSineWavePcm(uint32_t sampleRate, uint32_t channels, uint32_t format,
                                 uint32_t frames, float frequency)
{
    PcmTestData testData(sampleRate, channels, format, frames);
    
    for (uint32_t frame = 0; frame < frames; ++frame) {
        float t = static_cast<float>(frame) / static_cast<float>(sampleRate);
        float value = std::sin(2.0f * 3.14159265f * frequency * t) * 0.3f;
        
        for (uint32_t ch = 0; ch < channels; ++ch) {
            uint32_t sampleOffset = (frame * channels + ch);
            
            switch (format) {
                case SAMPLE_S16LE: {
                    int16_t sample = static_cast<int16_t>(value * 32767.0f);
                    testData.data[sampleOffset * 2] = sample & 0xFF;
                    testData.data[sampleOffset * 2 + 1] = (sample >> 8) & 0xFF;
                    break;
                }
                case SAMPLE_S32LE: {
                    int32_t sample = static_cast<int32_t>(value * 2147483647.0f);
                    testData.data[sampleOffset * 4] = sample & 0xFF;
                    testData.data[sampleOffset * 4 + 1] = (sample >> 8) & 0xFF;
                    testData.data[sampleOffset * 4 + 2] = (sample >> 16) & 0xFF;
                    testData.data[sampleOffset * 4 + 3] = (sample >> 24) & 0xFF;
                    break;
                }
                case SAMPLE_F32LE: {
                    float sample = value;
                    uint8_t* p = reinterpret_cast<uint8_t*>(&sample);
                    testData.data[sampleOffset * 4] = p[0];
                    testData.data[sampleOffset * 4 + 1] = p[1];
                    testData.data[sampleOffset * 4 + 2] = p[2];
                    testData.data[sampleOffset * 4 + 3] = p[3];
                    break;
                }
                case SAMPLE_U8: {
                    uint8_t sample = static_cast<uint8_t>((value + 1.0f) * 127.5f);
                    testData.data[sampleOffset] = sample;
                    break;
                }
                default:
                    break;
            }
        }
    }
    
    return testData;
}

PcmTestData GenerateSilencePcm(uint32_t sampleRate, uint32_t channels, uint32_t format, uint32_t frames)
{
    PcmTestData testData(sampleRate, channels, format, frames);
    std::memset(testData.data.data(), 0, testData.data.size());
    return testData;
}

PcmTestData GenerateRandomPcm(uint32_t sampleRate, uint32_t channels, uint32_t format, uint32_t frames)
{
    PcmTestData testData(sampleRate, channels, format, frames);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int32_t> dist(-32767, 32767);
    
    for (size_t i = 0; i < testData.data.size(); ++i) {
        testData.data[i] = static_cast<uint8_t>(dist(gen) & 0xFF);
        if (i + 1 < testData.data.size()) {
            testData.data[i + 1] = static_cast<uint8_t>((dist(gen) >> 8) & 0xFF);
        }
    }
    
    return testData;
}

void FillPcmBuffer(AudioSuitePcmBuffer& buffer, const PcmTestData& testData)
{
    if (buffer.GetDataSize() <= testData.data.size()) {
        std::memcpy(buffer.GetPcmData(), testData.data.data(), buffer.GetDataSize());
    } else {
        std::memcpy(buffer.GetPcmData(), testData.data.data(), testData.data.size());
        std::memset(reinterpret_cast<uint8_t*>(buffer.GetPcmData()) + testData.data.size(), 0,
                   buffer.GetDataSize() - testData.data.size());
    }
}

template <typename T>
int32_t TestEffectNodeSignalProcessInMemory(std::shared_ptr<T> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const PcmTestData& inputData)
{
    CHECK_AND_RETURN_RET_LOG(!inputs.empty(), ERROR, "inputs is empty");
    CHECK_AND_RETURN_RET_LOG(inputs[0] != nullptr, ERROR, "inputs[0] is nullptr");
    
    uint32_t frameSize = inputs[0]->GetDataSize();
    CHECK_AND_RETURN_RET_LOG(frameSize != 0, ERROR, "frameSize is zero");
    
    uint32_t totalFrames = static_cast<uint32_t>(inputData.data.size()) / frameSize;
    uint32_t inputChannels = inputs[0]->GetChannelCount();
    uint32_t inputSampleRate = inputs[0]->GetSampleRate();
    
    std::vector<uint8_t> outputData;
    outputData.reserve(totalFrames * frameSize);
    
    const uint8_t* readPtr = inputData.data.data();
    uint32_t outputSize = 0;
    
    for (uint32_t i = 0; i < totalFrames; ++i) {
        CHECK_AND_RETURN_RET_LOG(readPtr + frameSize <= inputData.data.data() + inputData.data.size(),
            ERROR, "read pointer out of bounds");
        
        std::memcpy(inputs[0]->GetPcmData(), readPtr, frameSize);
        
        AudioSuitePcmBuffer* out = node->SignalProcess(inputs);
        CHECK_AND_RETURN_RET_LOG(out != nullptr, ERROR, "SignalProcess returned nullptr");
        
        uint32_t outFrameSize = out->GetDataSize();
        CHECK_AND_RETURN_RET_LOG(outputData.size() + outFrameSize <= outputData.capacity(),
            ERROR, "outputData capacity overflow");
        
        std::memcpy(outputData.data() + outputSize, out->GetPcmData(), outFrameSize);
        outputSize += outFrameSize;
        
        readPtr += frameSize;
    }
    
    return SUCCESS;
}

template <typename T>
int32_t TestEffectNodeSignalProcessWithFile(std::shared_ptr<T> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const std::string& inputFile,
    const std::string& outputFile, const std::string& targetFile)
{
    size_t frameSizeInput = inputs[0]->GetDataSize();
    size_t frameSizeOutput = frameSizeInput;
    uint8_t* inputData = inputs[0]->GetPcmData();

    std::ifstream ifs(inputFile, std::ios::binary);
    CHECK_AND_RETURN_RET_LOG(ifs.is_open(), ERROR, "Failed to open input file");
    ifs.seekg(0, std::ios::end);
    size_t inputFileSize = ifs.tellg();
    ifs.seekg(0, std::ios::beg);

    CHECK_AND_RETURN_RET_LOG(frameSizeInput != 0, ERROR, "frameSizeInput is zero");
    size_t zeroPaddingSize =
        (inputFileSize % frameSizeInput == 0) ? 0 : (frameSizeInput - inputFileSize % frameSizeInput);
    size_t inputFileBufferSize = inputFileSize + zeroPaddingSize;
    std::vector<uint8_t> inputfileBuffer(inputFileBufferSize, 0);
    ifs.read(reinterpret_cast<char*>(inputfileBuffer.data()), inputFileSize);
    ifs.close();

    CHECK_AND_RETURN_RET_LOG(frameSizeInput != 0, ERROR, "frameSizeInput is zero");
    size_t outputFileBufferSize = inputFileBufferSize * frameSizeOutput / frameSizeInput;
    std::vector<uint8_t> outputfileBuffer(outputFileBufferSize);
    uint8_t* readPtr = inputfileBuffer.data();
    uint8_t* writePtr = outputfileBuffer.data();
    CHECK_AND_RETURN_RET(frameSizeInput != 0, ERROR);
    int32_t frames = inputFileBufferSize / frameSizeInput;
    for (int32_t i = 0; i < frames; i++) {
        memcpy_s(inputData, frameSizeInput, readPtr, frameSizeInput);
        AudioSuitePcmBuffer* out = node->SignalProcess(inputs);
        memcpy_s(writePtr, frameSizeOutput, out->GetPcmData(), frameSizeOutput);

        readPtr += frameSizeInput;
        writePtr += frameSizeOutput;
    }

    bool isCreateFileSucc = CreateOutputPcmFile(outputFile);
    CHECK_AND_RETURN_RET_LOG(isCreateFileSucc, ERROR, "Failed to create output file");
    bool isWriteFileSucc = WritePcmFile(outputFile, outputfileBuffer.data(), outputFileBufferSize);
    CHECK_AND_RETURN_RET_LOG(isWriteFileSucc, ERROR, "Failed to write data to file");

    bool isFileEqual = IsFilesEqual(outputFile, targetFile);
    CHECK_AND_RETURN_RET_LOG(isFileEqual, ERROR, "Compare outputFile and targetFile not equal");

    return SUCCESS;
}

bool CreateOutputPcmFile(const std::string& filename)
{
    if (std::filesystem::exists(filename)) {
        std::filesystem::remove(filename);
    }

    std::ofstream ofs;
    ofs.open(filename, std::ios::out | std::ios::trunc);
    CHECK_AND_RETURN_RET_LOG(ofs.is_open(), false, "Failed to open output file");
    ofs.close();
    return true;
}

bool WritePcmFile(const std::string& filename, const uint8_t* data, size_t dataSize)
{
    std::ofstream file(filename, std::ios::binary | std::ios::app);
    if (!file.is_open()) {
        return false;
    }

    if (!file.write(reinterpret_cast<const char*>(data), dataSize)) {
        file.close();
        return false;
    }

    file.close();
    return true;
}

bool IsFilesEqual(const std::string& filename1, const std::string& filename2)
{
    std::ifstream file1(filename1, std::ios::binary);
    std::ifstream file2(filename2, std::ios::binary);

    if (!file1.is_open() || !file2.is_open()) {
        return false;
    }

    file1.seekg(0, std::ios::end);
    file2.seekg(0, std::ios::end);
    if (file1.tellg() != file2.tellg()) {
        return false;
    }

    file1.seekg(0, std::ios::beg);
    file2.seekg(0, std::ios::beg);

    char buffer1[4096];
    char buffer2[4096];
    size_t bytesRead;

    do {
        file1.read(buffer1, sizeof(buffer1));
        file2.read(buffer2, sizeof(buffer2));
        bytesRead = file1.gcount();
        if (bytesRead != file2.gcount()) {
            return false;
        }
        if (std::memcmp(buffer1, buffer2, bytesRead) != 0) {
            return false;
        }
    } while (bytesRead > 0);

    return true;
}

bool AllNodeTypesSupported()
{
    AudioSuiteCapabilities capabilities;
    for (const auto& nodeTypeEntry : NODETYPE_TOSTRING_MAP) {
        if (nodeTypeEntry.first == NODE_TYPE_EMPTY) {
            continue;
        }
        AudioNodeType nodeType = nodeTypeEntry.first;
        bool isCurrentSupported = false;
        int32_t ret = capabilities.IsNodeTypeSupported(nodeType, &isCurrentSupported);
        if (ret != SUCCESS || !isCurrentSupported) {
            return false;
        }
    }
    return true;
}

template int32_t TestEffectNodeSignalProcessInMemory(std::shared_ptr<AudioSuiteNrNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const PcmTestData& inputData);
template int32_t TestEffectNodeSignalProcessInMemory(std::shared_ptr<AudioSuiteEnvNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const PcmTestData& inputData);
template int32_t TestEffectNodeSignalProcessInMemory(std::shared_ptr<AudioSuiteEqNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const PcmTestData& inputData);
template int32_t TestEffectNodeSignalProcessInMemory(std::shared_ptr<AudioSuiteSoundFieldNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const PcmTestData& inputData);
template int32_t TestEffectNodeSignalProcessInMemory(std::shared_ptr<AudioSuiteVoiceBeautifierNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const PcmTestData& inputData);

template int32_t TestEffectNodeSignalProcessWithFile(std::shared_ptr<AudioSuiteNrNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const std::string& inputFile,
    const std::string& outputFile, const std::string& targetFile);
template int32_t TestEffectNodeSignalProcessWithFile(std::shared_ptr<AudioSuiteEnvNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const std::string& inputFile,
    const std::string& outputFile, const std::string& targetFile);
template int32_t TestEffectNodeSignalProcessWithFile(std::shared_ptr<AudioSuiteEqNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const std::string& inputFile,
    const std::string& outputFile, const std::string& targetFile);
template int32_t TestEffectNodeSignalProcessWithFile(std::shared_ptr<AudioSuiteSoundFieldNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const std::string& inputFile,
    const std::string& outputFile, const std::string& targetFile);
template int32_t TestEffectNodeSignalProcessWithFile(std::shared_ptr<AudioSuiteVoiceBeautifierNode> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs, const std::string& inputFile,
    const std::string& outputFile, const std::string& targetFile);

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS
