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

#ifndef AUDIO_SUITE_COMMON_H
#define AUDIO_SUITE_COMMON_H

#include "audio_stream_info.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

class AudioSuiteRingBuffer {
public:
    AudioSuiteRingBuffer(uint32_t capacity)
        : capacity_(capacity), head_(0), tail_(0), size_(0) {
        buffer_ = new uint8_t[capacity_];
    }

    ~AudioSuiteRingBuffer() {
        delete[] buffer_;
    }

    // 禁止拷贝和赋值
    AudioSuiteRingBuffer(const AudioSuiteRingBuffer&) = delete;
    AudioSuiteRingBuffer& operator=(const AudioSuiteRingBuffer&) = delete;
    
    // 存入数据
    int32_t PushData(uint8_t* byteData, uint32_t size);
    int32_t GetData(uint8_t* byteData, uint32_t size);
    int32_t ResizeBuffer(uint32_t size);
    int32_t ClearBuffer();
    bool CheckDataEnough(uint32_t size) {
        return size_ >= size;
    }

    uint32_t GetRestSpace() {
        return (capacity_ - size_);
    }

    uint32_t GetSize() const {
        return size_;
    }

private:
    uint8_t* buffer_;
    uint32_t capacity_;
    uint32_t head_;    // 读取位置
    uint32_t tail_;    // 写入位置
    uint32_t size_;    // 当前数据量
};

class AudioSuiteUtil {
public:
    static uint32_t GetSampleSize(AudioSampleFormat type)
    {
        uint32_t sampleSize = 4;
        switch (type) {
            case AudioSampleFormat::SAMPLE_U8:
                sampleSize = 1;
                break;
            case AudioSampleFormat::SAMPLE_S16LE:
                sampleSize = 2;
                break;
            case AudioSampleFormat::SAMPLE_S24LE:
                sampleSize = 3;
                break;
            case AudioSampleFormat::SAMPLE_S32LE:
            case AudioSampleFormat::SAMPLE_F32LE:
                sampleSize = 4;
                break;
            default:
                break;
        }
        return sampleSize;
    }
};
}
}
}
#endif