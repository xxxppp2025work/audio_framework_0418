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

#include <fuzzer/FuzzedDataProvider.h>
#include "audio_log.h"
#include "audio_stream_descriptor.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

static std::shared_ptr<FuzzedDataProvider> dataProvider = nullptr;
constexpr size_t STRING_MAX_LENGTH = 128;
const size_t THRESHOLD = 10;

typedef void (*TestFuncs)();

void MarshallingFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    streamDesc->audioMode_ = static_cast<AudioMode>(
        dataProvider->ConsumeIntegralInRange<int32_t>(AUDIO_MODE_PLAYBACK, AUDIO_MODE_RECORD));
    streamDesc->streamAction_ = static_cast<AudioStreamAction>(
        dataProvider->ConsumeIntegralInRange<int32_t>(AUDIO_STREAM_ACTION_DEFAULT, AUDIO_STREAM_ACTION_RECREATE));
    streamDesc->routeFlag_ = dataProvider->ConsumeIntegral<uint32_t>();
    streamDesc->oldRouteFlag_ = dataProvider->ConsumeIntegral<uint32_t>();
    streamDesc->createTimeStamp_ = dataProvider->ConsumeIntegral<int64_t>();
    streamDesc->startTimeStamp_ = dataProvider->ConsumeIntegral<int64_t>();
    streamDesc->appInfo_.appUid = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->appInfo_.appPid = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->appInfo_.appTokenId = dataProvider->ConsumeIntegral<uint32_t>();
    streamDesc->appInfo_.appFullTokenId = dataProvider->ConsumeIntegral<uint64_t>();
    streamDesc->sessionId_ = dataProvider->ConsumeIntegral<uint32_t>();
    streamDesc->callerUid_ = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->callerPid_ = dataProvider->ConsumeIntegral<int32_t>();
    Parcel parcel;
    streamDesc->Marshalling(parcel);
    streamDesc->Unmarshalling(parcel);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs = {};
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    CHECK_AND_RETURN(deviceDesc != nullptr);
    descs.push_back(deviceDesc);
    streamDesc->WriteDeviceDescVectorToParcel(parcel, descs);
    streamDesc->UnmarshallingDeviceDescVector(parcel, descs);
}

void SetBunduleNameFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    std::string bundleName = dataProvider->ConsumeRandomLengthString(STRING_MAX_LENGTH);
    streamDesc->SetBunduleName(bundleName);
}

void DumpFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    std::string bundleName = "";
    streamDesc->audioMode_ = static_cast<AudioMode>(
        dataProvider->ConsumeIntegralInRange<int32_t>(AUDIO_MODE_PLAYBACK, AUDIO_MODE_RECORD));
    streamDesc->Dump(bundleName);
}

void DumpCommonAttrsFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    std::string bundleName = "";
    streamDesc->streamStatus_ = static_cast<AudioStreamStatus>(
        dataProvider->ConsumeIntegralInRange<int32_t>(STREAM_STATUS_NEW, STREAM_STATUS_RELEASED));
    streamDesc->callerUid_ = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->callerPid_ = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->appInfo_.appUid = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->appInfo_.appPid = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->DumpCommonAttrs(bundleName);
}

void DumpRendererStreamAttrsFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    std::string bundleName = "";
    streamDesc->rendererInfo_.streamUsage = static_cast<StreamUsage>(
        dataProvider->ConsumeIntegralInRange<int32_t>(STREAM_USAGE_INVALID, STREAM_USAGE_MAX));
    streamDesc->rendererInfo_.playerType = static_cast<PlayerType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(PLAYER_TYPE_DEFAULT, PLAYER_TYPE_TONE_PLAYER));
    streamDesc->rendererInfo_.originalFlag = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->rendererInfo_.rendererFlags = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->rendererInfo_.isOffloadAllowed = dataProvider->ConsumeBool();
    streamDesc->DumpRendererStreamAttrs(bundleName);
}

void DumpCapturerStreamAttrsFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    std::string bundleName = "";
    streamDesc->capturerInfo_.sourceType = static_cast<SourceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(SOURCE_TYPE_INVALID, SOURCE_TYPE_MAX));
    streamDesc->capturerInfo_.recorderType = static_cast<RecorderType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(RECORDER_TYPE_DEFAULT, RECORDER_TYPE_AV_RECORDER));
    streamDesc->capturerInfo_.originalFlag = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->capturerInfo_.capturerFlags = dataProvider->ConsumeIntegral<int32_t>();
    streamDesc->DumpCapturerStreamAttrs(bundleName);
}

void DumpDeviceAttrsFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    std::string bundleName = "";
    auto descriptorPtr = std::make_shared<AudioDeviceDescriptor>();
    CHECK_AND_RETURN(descriptorPtr != nullptr);
    descriptorPtr->deviceId_ = dataProvider->ConsumeIntegral<int32_t>();
    descriptorPtr->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    streamDesc->oldDeviceDescs_.push_back(descriptorPtr);
    streamDesc->newDeviceDescs_.push_back(descriptorPtr);
    streamDesc->DumpDeviceAttrs(bundleName);
}

void GetNewDevicesTypeStringFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    auto descriptorPtr = std::make_shared<AudioDeviceDescriptor>();
    CHECK_AND_RETURN(descriptorPtr != nullptr);
    descriptorPtr->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    streamDesc->newDeviceDescs_.push_back(descriptorPtr);
    streamDesc->GetNewDevicesTypeString();
}

void GetDeviceInfoFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    auto descriptorPtr = std::make_shared<AudioDeviceDescriptor>();
    CHECK_AND_RETURN(descriptorPtr != nullptr);
    descriptorPtr->deviceId_ = dataProvider->ConsumeIntegral<int32_t>();
    descriptorPtr->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    streamDesc->GetDeviceInfo(descriptorPtr);
}

void GetNewDevicesInfoFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    auto descriptorPtr = std::make_shared<AudioDeviceDescriptor>();
    CHECK_AND_RETURN(descriptorPtr != nullptr);
    descriptorPtr->deviceId_ = dataProvider->ConsumeIntegral<int32_t>();
    descriptorPtr->deviceType_ = static_cast<DeviceType>(
        dataProvider->ConsumeIntegralInRange<int32_t>(DEVICE_TYPE_NONE, DEVICE_TYPE_MAX));
    streamDesc->newDeviceDescs_.push_back(descriptorPtr);
    streamDesc->GetNewDevicesInfo();
}

void CopyToStructFuzzTest()
{
    AudioStreamInfo streamInfo;
    AudioRendererInfo rendererInfo;
    AudioCapturerInfo capturerInfo;
    AppInfo appInfo {
        dataProvider->ConsumeIntegral<int32_t>(),
        dataProvider->ConsumeIntegral<int32_t>(),
        dataProvider->ConsumeIntegral<uint32_t>(),
        dataProvider->ConsumeIntegral<uint64_t>(),
    };
    AudioStreamDescriptor streamDesc1(streamInfo, rendererInfo, appInfo);
    AudioStreamDescriptor streamDesc2(streamInfo, capturerInfo, appInfo);
    AudioStreamDescriptor streamDesc;
    streamDesc.CopyToStruct(streamDesc1);
    streamDesc.CopyToStruct(streamDesc2);
}

void ResetToNormalRouteFuzzTest()
{
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    CHECK_AND_RETURN(streamDesc != nullptr);
    bool updateRoute = dataProvider->ConsumeBool();
    streamDesc->ResetToNormalRoute(updateRoute);
}

TestFuncs g_testFuncs[] = {
    MarshallingFuzzTest,
    SetBunduleNameFuzzTest,
    DumpFuzzTest,
    DumpCommonAttrsFuzzTest,
    DumpRendererStreamAttrsFuzzTest,
    DumpCapturerStreamAttrsFuzzTest,
    DumpDeviceAttrsFuzzTest,
    GetNewDevicesTypeStringFuzzTest,
    GetDeviceInfoFuzzTest,
    GetNewDevicesInfoFuzzTest,
    CopyToStructFuzzTest,
    ResetToNormalRouteFuzzTest,
};

void FuzzTest(const uint8_t* rawData, size_t size)
{
    CHECK_AND_RETURN(rawData != nullptr);

    dataProvider = std::make_shared<FuzzedDataProvider>(rawData, size);
    CHECK_AND_RETURN(dataProvider != nullptr);

    uint32_t code = dataProvider->ConsumeIntegral<uint32_t>();
    uint32_t len = sizeof(g_testFuncs) / sizeof(g_testFuncs[0]);
    if (len > 0) {
        g_testFuncs[code % len]();
    } else {
        AUDIO_INFO_LOG("%{public}s: The len length is equal to 0", __func__);
    }

    return;
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }

    OHOS::AudioStandard::FuzzTest(data, size);
    return 0;
}
