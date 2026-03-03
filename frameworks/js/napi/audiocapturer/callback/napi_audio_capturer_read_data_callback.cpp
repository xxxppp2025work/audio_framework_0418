/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "NapiCapturerReadDataCallback"
#endif

#include "js_native_api.h"
#include "napi_audio_capturer_read_data_callback.h"
#include "audio_capturer_log.h"
#include <new>

namespace OHOS {
namespace AudioStandard {
static const int32_t READ_CALLBACK_TIMEOUT_IN_MS = 1000; // 1s

NapiCapturerReadDataCallback::NapiCapturerReadDataCallback(napi_env env, NapiAudioCapturer *napiCapturer)
    : env_(env), napiCapturer_(napiCapturer)
{
    AUDIO_DEBUG_LOG("instance create");
}

NapiCapturerReadDataCallback::~NapiCapturerReadDataCallback()
{
    if (regAcReadDataTsfn_) {
        napi_release_threadsafe_function(acReadDataTsfn_, napi_tsfn_abort);
    }
    AUDIO_DEBUG_LOG("instance destroy");
}

void NapiCapturerReadDataCallback::AddCallbackReference(const std::string &callbackName, napi_value args)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::string taskName = "NapiCapturerReadDataCallback::destroy";
    napi_ref callback = nullptr;
    const int32_t refCount = 1;
    napi_status status = napi_create_reference(env_, args, refCount, &callback);
    CHECK_AND_RETURN_LOG(status == napi_ok && callback != nullptr, "creating reference for callback failed");

    std::shared_ptr<AutoRef> cb = std::make_shared<AutoRef>(env_, callback, taskName);
    if (callbackName == READ_DATA_CALLBACK_NAME) {
        if (capturerReadDataCallback_ != nullptr && capturerReadDataCallback_->cb_ != nullptr) {
            napi_delete_reference(env_, capturerReadDataCallback_->cb_);
            capturerReadDataCallback_->cb_ = nullptr;
        }
        capturerReadDataCallback_ = cb;
    } else if (callbackName == READ_MIC_IN_DATA_CALLBACK_NAME) {
        if (capturerReadMicInDataCallback_ != nullptr && capturerReadMicInDataCallback_->cb_ != nullptr) {
            napi_delete_reference(env_, capturerReadMicInDataCallback_->cb_);
            capturerReadMicInDataCallback_->cb_ = nullptr;
        }
        capturerReadMicInDataCallback_ = cb;
    } else {
        AUDIO_ERR_LOG("Unknown callback type: %{public}s", callbackName.c_str());
    }
    isCallbackInited_ = (capturerReadDataCallback_ != nullptr && capturerReadDataCallback_->cb_ != nullptr) ||
        (capturerReadMicInDataCallback_ != nullptr && capturerReadMicInDataCallback_->cb_ != nullptr);
}

void NapiCapturerReadDataCallback::CreateReadDataTsfn(napi_env env)
{
    if (regAcReadDataTsfn_) {
        return;
    }
    regAcReadDataTsfn_ = true;
    napi_value cbName;
    std::string callbackName = "CapturerReadData";
    napi_create_string_utf8(env, callbackName.c_str(), callbackName.length(), &cbName);
    napi_create_threadsafe_function(env, nullptr, nullptr, cbName, 0, 1, nullptr,
        CaptureReadDataTsfnFinalize, nullptr, SafeJsCallbackCapturerReadDataWork, &acReadDataTsfn_);
}

void NapiCapturerReadDataCallback::RemoveCallbackReference(napi_env env, const std::string &callbackName,
    napi_value callback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::shared_ptr<AutoRef> targetCallback = nullptr;
    if (callbackName == READ_DATA_CALLBACK_NAME) {
        targetCallback = capturerReadDataCallback_;
    } else if (callbackName == READ_MIC_IN_DATA_CALLBACK_NAME) {
        targetCallback = capturerReadMicInDataCallback_;
    } else {
        AUDIO_ERR_LOG("Unknown callback type: %{public}s", callbackName.c_str());
        return;
    }
    CHECK_AND_RETURN_LOG(targetCallback != nullptr && targetCallback->cb_ != nullptr,
        "No callback found for %{public}s", callbackName.c_str());

    bool needRemove = (callback == nullptr);
    if (!needRemove) {
        napi_value copyValue = nullptr;
        bool isEquals = false;
        napi_get_reference_value(env, targetCallback->cb_, &copyValue);
        CHECK_AND_RETURN_LOG(copyValue != nullptr, "copyValue is nullptr");
        CHECK_AND_RETURN_LOG(napi_strict_equals(env, callback, copyValue, &isEquals) == napi_ok,
            "get napi_strict_equals failed");
        needRemove = isEquals;
    }

    if (needRemove) {
        napi_status status = napi_delete_reference(env, targetCallback->cb_);
        CHECK_AND_RETURN_LOG(status == napi_ok, "deleting reference for callback failed");
        targetCallback->cb_ = nullptr;
        if (callbackName == READ_DATA_CALLBACK_NAME) {
            capturerReadDataCallback_ = nullptr;
        } else {
            capturerReadMicInDataCallback_ = nullptr;
        }
    }
    isCallbackInited_ = (capturerReadDataCallback_ != nullptr && capturerReadDataCallback_->cb_ != nullptr) ||
        (capturerReadMicInDataCallback_ != nullptr && capturerReadMicInDataCallback_->cb_ != nullptr);
}

void NapiCapturerReadDataCallback::OnReadData(size_t length)
{
    std::shared_ptr<AutoRef> callback = nullptr;
    std::string callbackName = "";
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (capturerReadMicInDataCallback_ != nullptr && capturerReadMicInDataCallback_->cb_ != nullptr) {
            callback = capturerReadMicInDataCallback_;
            callbackName = READ_MIC_IN_DATA_CALLBACK_NAME;
        } else if (capturerReadDataCallback_ != nullptr && capturerReadDataCallback_->cb_ != nullptr) {
            callback = capturerReadDataCallback_;
            callbackName = READ_DATA_CALLBACK_NAME;
        }
    }
    if (callback == nullptr) {
        if (napiCapturer_ != nullptr && napiCapturer_->audioCapturer_ != nullptr) {
            BufferDesc dropBufDesc = {};
            if (napiCapturer_->audioCapturer_->GetBufferDesc(dropBufDesc) == SUCCESS && dropBufDesc.buffer != nullptr) {
                dropBufDesc.dataLength = length > dropBufDesc.bufLength ? dropBufDesc.bufLength : length;
                napiCapturer_->audioCapturer_->Enqueue(dropBufDesc);
            }
        }
        return;
    }

    std::unique_ptr<CapturerReadDataJsCallback> cb = std::make_unique<CapturerReadDataJsCallback>();
    cb->callback = callback;
    cb->callbackName = callbackName;
    cb->bufDesc.buffer = nullptr;
    cb->capturerNapiObj = napiCapturer_;
    cb->readDataCallbackPtr = this;

    CHECK_AND_RETURN_LOG(napiCapturer_ != nullptr, "Cannot find the reference to audio capturer napi");
    CHECK_AND_RETURN_LOG(napiCapturer_->audioCapturer_ != nullptr, "audioCapturer is null");
    int32_t ret = napiCapturer_->audioCapturer_->GetBufferDesc(cb->bufDesc);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("GetBufferDesc failed, ret:%{public}d", ret);
        return;
    }
    if (cb->bufDesc.buffer == nullptr) {
        return;
    }
    if (length > cb->bufDesc.bufLength) {
        cb->bufDesc.dataLength = cb->bufDesc.bufLength;
    } else {
        cb->bufDesc.dataLength = length;
    }
    if (cb->callbackName == READ_MIC_IN_DATA_CALLBACK_NAME) {
        size_t processBufSize = 0;
        size_t micInBufSize = 0;
        size_t ecBufSize = 0;
        ret = napiCapturer_->audioCapturer_->GetMicInBufferSize(cb->bufDesc, processBufSize, micInBufSize, ecBufSize);
        if (ret != SUCCESS) {
            AUDIO_ERR_LOG("GetMicInBufferSize failed, ret:%{public}d", ret);
            napiCapturer_->audioCapturer_->Enqueue(cb->bufDesc);
            return;
        }

        if (processBufSize > 0) {
            cb->processBufDesc.buffer = new(std::nothrow) uint8_t[processBufSize];
            if (cb->processBufDesc.buffer == nullptr) {
                AUDIO_ERR_LOG("alloc process buffer failed");
                napiCapturer_->audioCapturer_->Enqueue(cb->bufDesc);
                return;
            }
            cb->processBufDesc.bufLength = processBufSize;
            cb->processBufDesc.dataLength = processBufSize;
        }
        if (micInBufSize > 0) {
            cb->micInBufDesc.buffer = new(std::nothrow) uint8_t[micInBufSize];
            if (cb->micInBufDesc.buffer == nullptr) {
                AUDIO_ERR_LOG("alloc micIn buffer failed");
                napiCapturer_->audioCapturer_->Enqueue(cb->bufDesc);
                return;
            }
            cb->micInBufDesc.bufLength = micInBufSize;
            cb->micInBufDesc.dataLength = micInBufSize;
        }
        if (ecBufSize > 0) {
            cb->ecBufDesc.buffer = new(std::nothrow) uint8_t[ecBufSize];
            if (cb->ecBufDesc.buffer == nullptr) {
                AUDIO_ERR_LOG("alloc ec buffer failed");
                napiCapturer_->audioCapturer_->Enqueue(cb->bufDesc);
                return;
            }
            cb->ecBufDesc.bufLength = ecBufSize;
            cb->ecBufDesc.dataLength = ecBufSize;
        }

        ret = napiCapturer_->audioCapturer_->DeinterleaveBuffer(cb->bufDesc, cb->processBufDesc,
            cb->micInBufDesc, cb->ecBufDesc);
        if (ret != SUCCESS) {
            AUDIO_ERR_LOG("DeinterleaveBuffer failed, ret:%{public}d", ret);
            napiCapturer_->audioCapturer_->Enqueue(cb->bufDesc);
            return;
        }
    }

    return OnJsCapturerReadDataCallback(cb);
}

void NapiCapturerReadDataCallback::OnJsCapturerReadDataCallback(std::unique_ptr<CapturerReadDataJsCallback> &jsCb)
{
    if (jsCb.get() == nullptr) {
        AUDIO_ERR_LOG("readData Js Callback is null");
        return;
    }

    auto obj = static_cast<NapiAudioCapturer *>(napiCapturer_);
    NapiAudioCapturer *napiCapturer = ObjectRefMap<NapiAudioCapturer>::IncreaseRef(obj);
    if (napiCapturer == nullptr) {
        AUDIO_ERR_LOG("napiCapturer is null");
        return;
    }

    CapturerReadDataJsCallback *event = jsCb.release();
    if ((event == nullptr) || (event->callback == nullptr) || (napiCapturer_ == nullptr)) {
        delete event;
        ObjectRefMap<NapiAudioCapturer>::DecreaseRef(napiCapturer);
        return;
    }
    napiCapturer_->isFrameCallbackDone_.store(false);

    napi_acquire_threadsafe_function(acReadDataTsfn_);
    napi_call_threadsafe_function(acReadDataTsfn_, event, napi_tsfn_blocking);

    std::unique_lock<std::mutex> readCallbackLock(napiCapturer_->readCallbackMutex_);
    bool isTimeout = !napiCapturer_->readCallbackCv_.wait_for(readCallbackLock,
        std::chrono::milliseconds(READ_CALLBACK_TIMEOUT_IN_MS), [this] {
            return napiCapturer_->isFrameCallbackDone_.load();
        });
    if (isTimeout) {
        AUDIO_ERR_LOG("Client OnReadData operation timed out");
    }
    readCallbackLock.unlock();
}

void NapiCapturerReadDataCallback::CaptureReadDataTsfnFinalize(napi_env env, void *data, void *hint)
{
    AUDIO_INFO_LOG("CaptureReadDataTsfnFinalize: safe thread resource release.");
}

void NapiCapturerReadDataCallback::SafeJsCallbackCapturerReadDataWork(
    napi_env env, napi_value js_cb, void *context, void *data)
{
    CapturerReadDataJsCallback *event = reinterpret_cast<CapturerReadDataJsCallback *>(data);
    CHECK_AND_RETURN_LOG(event != nullptr, "capturer read data event is nullptr");
    std::shared_ptr<CapturerReadDataJsCallback> safeContext(
        static_cast<CapturerReadDataJsCallback*>(data),
        [](CapturerReadDataJsCallback *ptr) {
            delete ptr;
            ptr = nullptr;
    });
    SafeJsCallbackCapturerReadDataWorkInner(event);

    CHECK_AND_RETURN_LOG(event->capturerNapiObj != nullptr, "NapiAudioCapturer object is nullptr");
    std::unique_lock<std::mutex> readCallbackLock(event->capturerNapiObj->readCallbackMutex_);
    event->capturerNapiObj->isFrameCallbackDone_.store(true);
    event->capturerNapiObj->readCallbackCv_.notify_all();
    readCallbackLock.unlock();
    auto napiObj = static_cast<NapiAudioCapturer *>(event->capturerNapiObj);
    ObjectRefMap<NapiAudioCapturer>::DecreaseRef(napiObj);
}

void NapiCapturerReadDataCallback::SafeJsCallbackCapturerReadDataWorkInner(CapturerReadDataJsCallback *event)
{
    CHECK_AND_RETURN_LOG(event != nullptr, "capture read data event is nullptr");
    std::string request = event->callbackName;
    if (event->callback != nullptr && event->callback->cb_ != nullptr) {
        napi_env env = event->callback->env_;
        napi_ref callback = event->callback->cb_;
        napi_handle_scope scope = nullptr;
        napi_open_handle_scope(env, &scope);
        if (scope == nullptr) {
            AUDIO_WARNING_LOG("%{public}s open handle scope failed", request.c_str());
        } else {
            do {
                napi_value jsCallback = nullptr;
                napi_status nstatus = napi_get_reference_value(env, callback, &jsCallback);
                CHECK_AND_BREAK_LOG(nstatus == napi_ok && jsCallback != nullptr, "%{public}s get reference value failed",
                    request.c_str());
                napi_value args[ARGS_ONE] = { nullptr };
                if (request == READ_MIC_IN_DATA_CALLBACK_NAME) {
                    napi_value micInDataObj = nullptr;
                    nstatus = napi_create_object(env, &micInDataObj);
                    CHECK_AND_BREAK_LOG(nstatus == napi_ok && micInDataObj != nullptr,
                        "%{public}s callback fail to create object", request.c_str());

                    auto createArrayBuffer = [env](BufferDesc &desc, napi_value &arrayBuffer) -> napi_status {
                        if (desc.dataLength == 0 || desc.buffer == nullptr) {
                            void *data = nullptr;
                            return napi_create_arraybuffer(env, 0, &data, &arrayBuffer);
                        }
                        napi_status status = napi_create_external_arraybuffer(env, desc.buffer, desc.dataLength,
                            [](napi_env env, void *data, void *hint) {
                                delete[] static_cast<uint8_t *>(data);
                            }, nullptr, &arrayBuffer);
                        if (status == napi_ok) {
                            desc.buffer = nullptr;
                        }
                        return status;
                    };

                    napi_value processData = nullptr;
                    nstatus = createArrayBuffer(event->processBufDesc, processData);
                    CHECK_AND_BREAK_LOG(nstatus == napi_ok && processData != nullptr,
                        "%{public}s callback fail to create process buffer", request.c_str());
                    nstatus = napi_set_named_property(env, micInDataObj, "data", processData);
                    CHECK_AND_BREAK_LOG(nstatus == napi_ok, "%{public}s callback fail to set data", request.c_str());

                    napi_value micInData = nullptr;
                    nstatus = createArrayBuffer(event->micInBufDesc, micInData);
                    CHECK_AND_BREAK_LOG(nstatus == napi_ok && micInData != nullptr,
                        "%{public}s callback fail to create micIn buffer", request.c_str());
                    nstatus = napi_set_named_property(env, micInDataObj, "micInData", micInData);
                    CHECK_AND_BREAK_LOG(nstatus == napi_ok, "%{public}s callback fail to set micInData", request.c_str());

                    if (event->ecBufDesc.dataLength > 0) {
                        napi_value ecData = nullptr;
                        nstatus = createArrayBuffer(event->ecBufDesc, ecData);
                        CHECK_AND_BREAK_LOG(nstatus == napi_ok && ecData != nullptr,
                            "%{public}s callback fail to create ec buffer", request.c_str());
                        nstatus = napi_set_named_property(env, micInDataObj, "ecData", ecData);
                        CHECK_AND_BREAK_LOG(nstatus == napi_ok, "%{public}s callback fail to set ecData", request.c_str());
                    }
                    args[PARAM0] = micInDataObj;
                } else {
                    nstatus = napi_create_external_arraybuffer(env, event->bufDesc.buffer, event->bufDesc.dataLength,
                        [](napi_env env, void *data, void *hint) {}, nullptr, &args[PARAM0]);
                    CHECK_AND_BREAK_LOG(nstatus == napi_ok && args[PARAM0] != nullptr,
                        "%{public}s callback fail to create buffer", request.c_str());
                }
                const size_t argCount = 1;
                napi_value result = nullptr;
                nstatus = napi_call_function(env, nullptr, jsCallback, argCount, args, &result);
                CHECK_AND_BREAK_LOG(nstatus == napi_ok, "fail to call %{public}s callback", request.c_str());
            } while (0);
            napi_close_handle_scope(env, scope);
        }
    } else {
        AUDIO_WARNING_LOG("%{public}s callback reference is null, skip js callback", request.c_str());
    }

    if (event->capturerNapiObj != nullptr && event->capturerNapiObj->audioCapturer_ != nullptr &&
        event->bufDesc.buffer != nullptr) {
        event->capturerNapiObj->audioCapturer_->Enqueue(event->bufDesc);
    }
}
} // namespace AudioStandard
} // namespace OHOS
