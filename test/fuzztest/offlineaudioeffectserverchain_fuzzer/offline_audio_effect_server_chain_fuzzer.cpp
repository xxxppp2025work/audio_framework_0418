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

#include <securec.h>
#include <fuzzer/FuzzedDataProvider.h>
#include "offline_audio_effect_server_chain.h"
#include "../fuzz_utils.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

FuzzUtils &g_fuzzUtils = FuzzUtils::GetInstance();
const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
const int MAX_LENGTH = 10;

void OfflineAudioEffectServerChainInitDumpFuzzTest()
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    serverChain->InitDump();
}

void OfflineAudioEffectServerChainCreateFuzzTest()
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    serverChain->Create();
}

void OfflineAudioEffectServerChainSetConfigFuzzTest(FuzzedDataProvider &fdp)
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    AudioStreamInfo inInfo;
    inInfo.samplingRate = static_cast<AudioSamplingRate>(fdp.ConsumeIntegral<uint32_t>());
    AudioStreamInfo outInfo;
    serverChain->SetConfig(inInfo, outInfo);
}

void OfflineAudioEffectServerChainSetParamFuzzTest(FuzzedDataProvider &fdp)
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    std::vector<uint8_t> param;
    param.push_back(fdp.ConsumeIntegral<uint8_t>());
    serverChain->SetParam(param);
}

void OfflineAudioEffectServerChainGetEffectBufferSizeFuzzTest(FuzzedDataProvider &fdp)
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    uint32_t inBufferSize;
    uint32_t outBufferSize;
    serverChain->inBufferSize_ = fdp.ConsumeIntegral<uint32_t>();
    serverChain->outBufferSize_ = fdp.ConsumeIntegral<uint32_t>();
    serverChain->GetEffectBufferSize(inBufferSize, outBufferSize);
}

void OfflineAudioEffectServerChainPrepareFuzzTest(FuzzedDataProvider &fdp)
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    size_t inSize = fdp.ConsumeIntegral<size_t>();
    std::string inName = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    std::shared_ptr<AudioSharedMemory> bufferIn = AudioSharedMemory::CreateFormLocal(inSize, inName);
    size_t outSize = fdp.ConsumeIntegral<size_t>();
    std::string outName = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    std::shared_ptr<AudioSharedMemory> bufferOut = AudioSharedMemory::CreateFormLocal(outSize, outName);
    serverChain->Prepare(bufferIn, bufferOut);
}

void OfflineAudioEffectServerChainProcessFuzzTest(FuzzedDataProvider &fdp)
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    size_t inBufferSize = fdp.ConsumeIntegral<size_t>();
    std::string inName = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    std::shared_ptr<AudioSharedMemory> bufferIn = AudioSharedMemory::CreateFormLocal(inBufferSize, inName);
    size_t outBufferSize = fdp.ConsumeIntegral<size_t>();
    std::string outName = fdp.ConsumeRandomLengthString(MAX_LENGTH);
    std::shared_ptr<AudioSharedMemory> bufferOut = AudioSharedMemory::CreateFormLocal(outBufferSize, outName);
    serverChain->inBufferSize_ = inBufferSize;
    serverChain->outBufferSize_ = outBufferSize;
    uint32_t inSize = fdp.ConsumeIntegral<uint32_t>();
    uint32_t outSize = fdp.ConsumeIntegral<uint32_t>();
    serverChain->Process(inSize, outSize);
}

void OfflineAudioEffectServerChainGetOfflineAudioEffectChainsFuzzTest(FuzzedDataProvider &fdp)
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    std::vector<std::string> chainNamesVector = {
        fdp.ConsumeRandomLengthString(MAX_LENGTH),
        fdp.ConsumeRandomLengthString(MAX_LENGTH),
        fdp.ConsumeRandomLengthString(MAX_LENGTH)
    };
    serverChain->GetOfflineAudioEffectChains(chainNamesVector);
}

void OfflineAudioEffectServerChainReleaseFuzzTest()
{
    shared_ptr<OfflineAudioEffectServerChain> serverChain = make_shared<OfflineAudioEffectServerChain>("serverChain");
    CHECK_AND_RETURN(serverChain != nullptr);
    serverChain->Create();
    serverChain->Release();
}

void NoParamFuzzTest()
{
    OfflineAudioEffectServerChainInitDumpFuzzTest();
    OfflineAudioEffectServerChainCreateFuzzTest();
    OfflineAudioEffectServerChainReleaseFuzzTest();
}

typedef void (*TestFuncPtrs)(FuzzedDataProvider &fdp);

vector<TestFuncPtrs> g_testFuncs = {
    OfflineAudioEffectServerChainSetConfigFuzzTest,
    OfflineAudioEffectServerChainSetParamFuzzTest,
    OfflineAudioEffectServerChainGetEffectBufferSizeFuzzTest,
    OfflineAudioEffectServerChainPrepareFuzzTest,
    OfflineAudioEffectServerChainProcessFuzzTest,
    OfflineAudioEffectServerChainGetOfflineAudioEffectChainsFuzzTest,
};

bool FuzzTest(const uint8_t* rawData, size_t size)
{
    if (rawData == nullptr) {
        return false;
    }

    FuzzedDataProvider fdp(rawData, size);

    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    uint32_t len = g_testFuncs.size();
    if (len > 0) {
        g_testFuncs[code % len](fdp);
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return true;
}
} // namespace AudioStandard
} // namesapce OHOS

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    OHOS::AudioStandard::NoParamFuzzTest();
    return 0;
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
