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

#ifndef AUDIO_FAULT_CODE_H
#define AUDIO_FAULT_CODE_H

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>

namespace OHOS {
namespace AudioStandard {

/**
 * @brief 32位音频故障码定义
 *
 * 故障码格式: [故障类型:8bit][模块类型:8bit][操作类型:8bit][业务自定义:8bit]
 *
 * 24-31bit (故障类型):
 *   0x00 - general           通用错误
 *   0x01 - 无声问题           播放/录音无声
 *   0x02 - 声音小问题         音量异常小
 *   0x03 - 卡顿杂音问题       播放卡顿或存在杂音
 *   0x04 - 自动停止           音频流异常停止
 *   0x05 - 音量异常           音量控制异常
 *   0x06 - 出声设备不对问题   输出设备不匹配
 *   0x07 - 自动播放           异常自动播放
 *   0x09 - 输出设备切换失败   设备切换操作失败
 *   0x0A - 播控显示的信息和实际不一致 状态显示异常
 *
 * 16-23bit (模块类型):
 *   0x00 - general           通用模块
 *   0x01 - 播放              播放模块
 *   0x02 - 录音              录音模块
 *   0x03 - 播控              播控模块
 *   0x04 - 编创              编创模块
 *   0x05 - HIPlay            HIPlay模块
 *
 * 8-15bit (操作类型):
 *   0x00 - general           通用操作
 *   0x01 - 创建              创建
 *   0x02 - 启动              启动
 *   0x03 - 送数据            送数据/读写音频数据
 *   0x04 - 设备切换          设备切换
 *   0x05 - 焦点事件          焦点事件
 *   0x06 - 暂停              暂停
 *   0x07 - 停止              停止
 *   0x08 - 刷新              刷新/清空缓存
 *   0x09 - 释放              释放/销毁
 *   0x0A - 查询              查询/获取状态
 *   0x0B - 回调              注册/注销/触发回调
 *   0x0C - 配置              设置参数/模式/策略
 */

enum class FaultType : uint8_t {
    FAULT_GENERAL = 0x00,
    FAULT_NO_SOUND = 0x01,
    FAULT_LOW_VOLUME = 0x02,
    FAULT_STUTTER_NOISE = 0x03,
    FAULT_AUTO_STOP = 0x04,
    FAULT_VOLUME_ABNORMAL = 0x05,
    FAULT_WRONG_DEVICE = 0x06,
    FAULT_AUTO_PLAY = 0x07,
    FAULT_DEVICE_SWITCH_FAIL = 0x09,
    FAULT_STATE_INCONSISTENT = 0x0A,
};

enum class ModuleType : uint8_t {
    MODULE_GENERAL = 0x00,
    MODULE_PLAYBACK = 0x01,
    MODULE_CAPTURE = 0x02,
    MODULE_CONTROL = 0x03,
    MODULE_CREATE = 0x04,
    MODULE_HIPLAY = 0x05,
};

enum class OperationType : uint8_t {
    OP_GENERAL = 0x00,
    OP_CREATE = 0x01,
    OP_START = 0x02,
    OP_SEND_DATA = 0x03,
    OP_DEVICE_SWITCH = 0x04,
    OP_FOCUS_EVENT = 0x05,
    OP_PAUSE = 0x06,
    OP_STOP = 0x07,
    OP_FLUSH = 0x08,
    OP_RELEASE = 0x09,
    OP_QUERY = 0x0A,
    OP_CALLBACK = 0x0B,
    OP_CONFIG = 0x0C,
};

constexpr uint32_t MakeFaultCode(FaultType faultType, ModuleType moduleType,
    OperationType operationType, uint8_t businessCode = 0)
{
    return (static_cast<uint8_t>(faultType) << 24) |
        (static_cast<uint8_t>(moduleType) << 16) |
        (static_cast<uint8_t>(operationType) << 8) |
        businessCode;
}

constexpr FaultType GetFaultType(uint32_t faultCode)
{
    return static_cast<FaultType>((faultCode >> 24) & 0xFF);
}

constexpr ModuleType GetModuleType(uint32_t faultCode)
{
    return static_cast<ModuleType>((faultCode >> 16) & 0xFF);
}

constexpr OperationType GetOperationType(uint32_t faultCode)
{
    return static_cast<OperationType>((faultCode >> 8) & 0xFF);
}

constexpr uint8_t GetBusinessCode(uint32_t faultCode)
{
    return faultCode & 0xFF;
}

namespace AudioFaultCode {

constexpr uint32_t SUCCESS = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x00);
constexpr uint32_t ERR_GENERAL = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t ERR_NULL_POINTER = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x02);
constexpr uint32_t ERR_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x03);
constexpr uint32_t ERR_ILLEGAL_STATE = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x04);
constexpr uint32_t ERR_OPERATION_FAILED = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x05);
constexpr uint32_t ERR_IPC = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x06);
constexpr uint32_t ERR_TIMEOUT = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x07);
constexpr uint32_t ERR_INCORRECT_MODE = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_GENERAL, OperationType::OP_GENERAL, 0x08);

constexpr uint32_t PLAY_CREATE_NO_SOUND = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x01);
constexpr uint32_t PLAY_CREATE_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x02);
constexpr uint32_t PLAY_CREATE_POLICY_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x03);
constexpr uint32_t PLAY_CREATE_SERVER_PROXY_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x04);
constexpr uint32_t PLAY_CREATE_IPC_PROXY_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x05);
constexpr uint32_t PLAY_CREATE_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x06);
constexpr uint32_t PLAY_CREATE_REGISTER_LISTENER_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x07);
constexpr uint32_t PLAY_CREATE_BUFFER_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x08);
constexpr uint32_t PLAY_CREATE_SESSION_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x09);
constexpr uint32_t PLAY_CREATE_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x0A);
constexpr uint32_t PLAY_CREATE_SHARED_MEMORY_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x0B);
constexpr uint32_t PLAY_CREATE_CALLBACK_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x0C);
constexpr uint32_t PLAY_CREATE_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x0D);
constexpr uint32_t PLAY_CREATE_CALLBACK_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x0E);
constexpr uint32_t PLAY_CREATE_NAPI_CLASS_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x0F);
constexpr uint32_t PLAY_CREATE_NAPI_REF_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x10);
constexpr uint32_t PLAY_CREATE_NAPI_EXPORT_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x11);
constexpr uint32_t PLAY_CREATE_NAPI_PROPERTY_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x12);
constexpr uint32_t PLAY_CREATE_CB_INFO_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x13);
constexpr uint32_t PLAY_CREATE_WRAP_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x14);
constexpr uint32_t PLAY_CREATE_JS_INSTANCE_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x15);
constexpr uint32_t PLAY_CREATE_FORMAT_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x16);
constexpr uint32_t PLAY_CREATE_ENCODING_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x17);
constexpr uint32_t PLAY_CREATE_SAMPLE_RATE_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x18);
constexpr uint32_t PLAY_CREATE_CHANNEL_INFO_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x19);
constexpr uint32_t PLAY_CREATE_RENDERER_FLAGS_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x1A);
constexpr uint32_t PLAY_CREATE_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x1B);
constexpr uint32_t PLAY_CREATE_INTERRUPT_MODE_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CREATE, 0x1C);

constexpr uint32_t PLAY_START_NO_SOUND = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x01);
constexpr uint32_t PLAY_START_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x02);
constexpr uint32_t PLAY_START_RENDER_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x03);
constexpr uint32_t PLAY_START_OUTPUT_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x04);
constexpr uint32_t PLAY_START_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x05);
constexpr uint32_t PLAY_START_INTERRUPT_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x06);
constexpr uint32_t PLAY_START_TIMEOUT = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x07);
constexpr uint32_t PLAY_START_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x08);
constexpr uint32_t PLAY_START_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x09);

constexpr uint32_t PLAY_SEND_NO_SOUND = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x01);
constexpr uint32_t PLAY_SEND_UNDERFLOW = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x02);
constexpr uint32_t PLAY_SEND_SILENCE = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x03);
constexpr uint32_t PLAY_SEND_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x04);
constexpr uint32_t PLAY_SEND_DATA_BASE_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x05);
constexpr uint32_t PLAY_SEND_PCM_OUT_OF_BOUNDS = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x06);
constexpr uint32_t PLAY_SEND_META_OUT_OF_BOUNDS = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x07);
constexpr uint32_t PLAY_SEND_STREAM_STATUS_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x08);
constexpr uint32_t PLAY_SEND_INVALID_FRAME_SIZE = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x09);
constexpr uint32_t PLAY_SEND_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x0A);
constexpr uint32_t PLAY_SEND_BUFFER_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x0B);
constexpr uint32_t PLAY_SEND_FORMAT_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x0C);
constexpr uint32_t PLAY_SEND_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x0D);
constexpr uint32_t PLAY_SEND_CONTEXT_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x0E);
constexpr uint32_t PLAY_SEND_BUFFER_ALLOC_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x0F);
constexpr uint32_t PLAY_SEND_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x10);

constexpr uint32_t CAP_CREATE_NO_SOUND = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x01);
constexpr uint32_t CAP_CREATE_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x02);
constexpr uint32_t CAP_CREATE_POLICY_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x03);
constexpr uint32_t CAP_CREATE_SERVER_PROXY_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x04);
constexpr uint32_t CAP_CREATE_IPC_PROXY_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x05);
constexpr uint32_t CAP_CREATE_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x06);
constexpr uint32_t CAP_CREATE_REGISTER_LISTENER_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x07);
constexpr uint32_t CAP_CREATE_BUFFER_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x08);
constexpr uint32_t CAP_CREATE_CACHE_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x09);
constexpr uint32_t CAP_CREATE_SESSION_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x0A);
constexpr uint32_t CAP_CREATE_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x0B);
constexpr uint32_t CAP_CREATE_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x0C);
constexpr uint32_t CAP_CREATE_PARAM_MISSING = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x0D);
constexpr uint32_t CAP_CREATE_OPTIONS_TYPE_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x0E);
constexpr uint32_t CAP_CREATE_NAPI_CLASS_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x0F);
constexpr uint32_t CAP_CREATE_NAPI_REF_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x10);
constexpr uint32_t CAP_CREATE_NAPI_EXPORT_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x11);
constexpr uint32_t CAP_CREATE_NAPI_PROPERTY_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x12);
constexpr uint32_t CAP_CREATE_CB_INFO_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x13);
constexpr uint32_t CAP_CREATE_WRAP_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x14);
constexpr uint32_t CAP_CREATE_JS_INSTANCE_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x15);
constexpr uint32_t CAP_CREATE_CALLBACK_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x16);
constexpr uint32_t CAP_CREATE_CALLBACK_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x17);
constexpr uint32_t CAP_CREATE_FORMAT_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x18);
constexpr uint32_t CAP_CREATE_ENCODING_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x19);
constexpr uint32_t CAP_CREATE_SAMPLE_RATE_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x1A);
constexpr uint32_t CAP_CREATE_CHANNEL_INFO_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CREATE, 0x1B);

constexpr uint32_t CAP_START_NO_SOUND = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x01);
constexpr uint32_t CAP_START_INPUT_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x02);
constexpr uint32_t CAP_START_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x03);
constexpr uint32_t CAP_START_INTERRUPT_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x04);
constexpr uint32_t CAP_START_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x05);
constexpr uint32_t CAP_START_TIMEOUT = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x06);
constexpr uint32_t CAP_START_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x07);
constexpr uint32_t CAP_START_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x08);
constexpr uint32_t CAP_START_CALLBACK_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x09);
constexpr uint32_t CAP_START_SERVER_PROXY_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x0A);
constexpr uint32_t CAP_START_PRIVACY_AUTH_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x0B);

constexpr uint32_t CAP_SEND_NO_SOUND = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x01);
constexpr uint32_t CAP_SEND_READ_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x02);
constexpr uint32_t CAP_SEND_OVERFLOW = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x03);
constexpr uint32_t CAP_SEND_BUFFER_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x04);
constexpr uint32_t CAP_SEND_IPC_ERROR = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x05);
constexpr uint32_t CAP_SEND_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x06);
constexpr uint32_t CAP_SEND_READABLE_SIZE_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x07);
constexpr uint32_t CAP_SEND_DEQUEUE_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x08);
constexpr uint32_t CAP_SEND_WAIT_TIMEOUT = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x09);
constexpr uint32_t CAP_SEND_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x0A);
constexpr uint32_t CAP_SEND_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x0B);
constexpr uint32_t CAP_SEND_COPY_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x0C);
constexpr uint32_t CAP_SEND_STREAM_NULL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x0D);
constexpr uint32_t CAP_SEND_CONTEXT_INVALID = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x0E);
constexpr uint32_t CAP_SEND_BUFFER_ALLOC_FAIL = MakeFaultCode(FaultType::FAULT_NO_SOUND,
    ModuleType::MODULE_CAPTURE, OperationType::OP_SEND_DATA, 0x0F);

constexpr uint32_t PLAY_SEND_LOW_VOLUME = MakeFaultCode(FaultType::FAULT_LOW_VOLUME,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x01);
constexpr uint32_t PLAY_SEND_VOLUME_ZERO = MakeFaultCode(FaultType::FAULT_LOW_VOLUME,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x02);
constexpr uint32_t PLAY_SEND_GAIN_MIN = MakeFaultCode(FaultType::FAULT_LOW_VOLUME,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x03);
constexpr uint32_t CTRL_LOW_VOLUME = MakeFaultCode(FaultType::FAULT_LOW_VOLUME,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x01);

constexpr uint32_t PLAY_SEND_STUTTER = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x01);
constexpr uint32_t PLAY_SEND_BUFFER_EMPTY = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x02);
constexpr uint32_t PLAY_SEND_LATENCY_HIGH = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x03);
constexpr uint32_t PLAY_SEND_NOISE_DETECTED = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x04);
constexpr uint32_t PLAY_SEND_WRITE_TIMEOUT = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x05);
constexpr uint32_t PLAY_SEND_POS_INVALID = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x06);
constexpr uint32_t PLAY_SEND_WRITABLE_BUFFER_FAIL = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x07);
constexpr uint32_t PLAY_SEND_COPY_FAIL = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x08);
constexpr uint32_t PLAY_SWITCH_STUTTER = MakeFaultCode(FaultType::FAULT_STUTTER_NOISE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x01);

constexpr uint32_t PLAY_START_AUTO_STOP = MakeFaultCode(FaultType::FAULT_AUTO_STOP,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x01);
constexpr uint32_t PLAY_START_INTERRUPTED = MakeFaultCode(FaultType::FAULT_AUTO_STOP,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_START, 0x02);
constexpr uint32_t PLAY_SEND_AUTO_STOP = MakeFaultCode(FaultType::FAULT_AUTO_STOP,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x01);
constexpr uint32_t PLAY_SEND_EOS_EARLY = MakeFaultCode(FaultType::FAULT_AUTO_STOP,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x02);
constexpr uint32_t PLAY_SEND_SERVER_DIED = MakeFaultCode(FaultType::FAULT_AUTO_STOP,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_SEND_DATA, 0x03);
constexpr uint32_t CAP_START_AUTO_STOP = MakeFaultCode(FaultType::FAULT_AUTO_STOP,
    ModuleType::MODULE_CAPTURE, OperationType::OP_START, 0x01);

constexpr uint32_t PLAY_VOLUME_ABNORMAL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t PLAY_VOLUME_NOT_MATCH = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x02);
constexpr uint32_t PLAY_VOLUME_LIMITED = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x03);
constexpr uint32_t PLAY_VOLUME_BUFFER_NULL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x04);
constexpr uint32_t PLAY_VOLUME_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x05);
constexpr uint32_t PLAY_VOLUME_SET_FAIL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x06);
constexpr uint32_t PLAY_VOLUME_PROCESS_FAIL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x07);
constexpr uint32_t PLAY_VOLUME_STREAM_NULL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x08);
constexpr uint32_t PLAY_VOLUME_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x09);
constexpr uint32_t PLAY_VOLUME_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x0A);
constexpr uint32_t PLAY_VOLUME_OUTPUT_PARAM_NULL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x0B);
constexpr uint32_t PLAY_VOLUME_USAGE_UNSUPPORTED = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x0C);
constexpr uint32_t PLAY_VOLUME_VALUE_INVALID = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x0D);
constexpr uint32_t PLAY_VOLUME_LOUDNESS_GAIN_INVALID = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x0E);
constexpr uint32_t CTRL_VOLUME_SET_FAIL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t CTRL_VOLUME_GET_FAIL = MakeFaultCode(FaultType::FAULT_VOLUME_ABNORMAL,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x02);

constexpr uint32_t PLAY_DEVICE_WRONG = MakeFaultCode(FaultType::FAULT_WRONG_DEVICE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x01);
constexpr uint32_t PLAY_DEVICE_NOT_FOUND = MakeFaultCode(FaultType::FAULT_WRONG_DEVICE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x02);
constexpr uint32_t PLAY_DEVICE_NO_OUTPUT = MakeFaultCode(FaultType::FAULT_WRONG_DEVICE,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x03);
constexpr uint32_t CAP_DEVICE_WRONG = MakeFaultCode(FaultType::FAULT_WRONG_DEVICE,
    ModuleType::MODULE_CAPTURE, OperationType::OP_DEVICE_SWITCH, 0x01);
constexpr uint32_t CAP_DEVICE_NOT_FOUND = MakeFaultCode(FaultType::FAULT_WRONG_DEVICE,
    ModuleType::MODULE_CAPTURE, OperationType::OP_DEVICE_SWITCH, 0x02);
constexpr uint32_t CAP_DEVICE_NO_INPUT = MakeFaultCode(FaultType::FAULT_WRONG_DEVICE,
    ModuleType::MODULE_CAPTURE, OperationType::OP_DEVICE_SWITCH, 0x03);

constexpr uint32_t PLAY_AUTO_PLAY_UNEXPECTED = MakeFaultCode(FaultType::FAULT_AUTO_PLAY,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t PLAY_AUTO_PLAY_AFTER_STOP = MakeFaultCode(FaultType::FAULT_AUTO_PLAY,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x02);

constexpr uint32_t PLAY_SWITCH_FAIL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x01);
constexpr uint32_t PLAY_SWITCH_TIMEOUT = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x02);
constexpr uint32_t PLAY_SWITCH_ROUTE_FAIL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x03);
constexpr uint32_t PLAY_SWITCH_STREAM_NULL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x04);
constexpr uint32_t PLAY_SWITCH_FILTER_NULL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x05);
constexpr uint32_t PLAY_SWITCH_USAGE_UNSUPPORTED = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x06);
constexpr uint32_t PLAY_SWITCH_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x07);
constexpr uint32_t PLAY_SWITCH_DEVICE_PARAM_INVALID = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x08);
constexpr uint32_t PLAY_SWITCH_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x09);
constexpr uint32_t PLAY_SWITCH_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_DEVICE_SWITCH, 0x0A);
constexpr uint32_t CAP_SWITCH_FAIL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_CAPTURE, OperationType::OP_DEVICE_SWITCH, 0x01);
constexpr uint32_t CAP_SWITCH_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_CAPTURE, OperationType::OP_DEVICE_SWITCH, 0x02);
constexpr uint32_t CAP_SWITCH_DEVICE_PARAM_INVALID = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_CAPTURE, OperationType::OP_DEVICE_SWITCH, 0x03);
constexpr uint32_t CAP_SWITCH_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_DEVICE_SWITCH_FAIL,
    ModuleType::MODULE_CAPTURE, OperationType::OP_DEVICE_SWITCH, 0x04);

constexpr uint32_t PLAY_STATE_INCONSISTENT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t PLAY_POSITION_INCONSISTENT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x02);
constexpr uint32_t PLAY_DURATION_INCONSISTENT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x03);
constexpr uint32_t PLAY_STATE_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x04);
constexpr uint32_t PLAY_GENERAL_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x05);
constexpr uint32_t PLAY_GENERAL_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x06);
constexpr uint32_t PLAY_GENERAL_SYSTEM_ERROR = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t PLAY_GENERAL_UNSUPPORTED_FORMAT = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_GENERAL, 0x02);
constexpr uint32_t CAP_STATE_INCONSISTENT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t CAP_STATE_PARAMS_UNSET = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x02);
constexpr uint32_t CAP_STATE_RELEASED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x03);
constexpr uint32_t CAP_STATE_FRAME_SIZE_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x04);
constexpr uint32_t CAP_STATE_SAMPLE_RATE_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x05);
constexpr uint32_t CAP_STATE_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x06);
constexpr uint32_t CAP_STATE_IPC_PROXY_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x07);
constexpr uint32_t CAP_STATE_DEATH_RECIPIENT_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x08);
constexpr uint32_t CAP_STATE_SESSION_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x09);
constexpr uint32_t CAP_STATE_PLAYBACK_CFG_UPDATE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x0A);
constexpr uint32_t CAP_STATE_REGISTER_DEATH_CB_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x0B);
constexpr uint32_t CAP_STATE_UNREGISTER_DEATH_CB_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x0C);
constexpr uint32_t CAP_GENERAL_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x0D);
constexpr uint32_t CAP_GENERAL_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x0E);
constexpr uint32_t CAP_GENERAL_SYSTEM_ERROR = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_CAPTURE, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t CTRL_STATE_INCONSISTENT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x01);
constexpr uint32_t CTRL_POSITION_INCONSISTENT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x02);
constexpr uint32_t CTRL_CAPTURER_READ_CB_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x03);
constexpr uint32_t CTRL_CAPTURER_MODE_INCORRECT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x04);
constexpr uint32_t CTRL_CAPTURER_CALLBACK_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x05);
constexpr uint32_t CTRL_CAPTURER_EVENT_LISTENER_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x06);
constexpr uint32_t CTRL_RENDERER_CALLBACK_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x07);
constexpr uint32_t CTRL_RENDERER_EVENT_LISTENER_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x08);
constexpr uint32_t CTRL_RENDERER_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x09);
constexpr uint32_t CTRL_RENDERER_MODE_INCORRECT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_GENERAL, 0x0A);

constexpr uint32_t CTRL_CREATE_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CREATE, 0x01);
constexpr uint32_t CTRL_CREATE_OBJECT_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CREATE, 0x02);
constexpr uint32_t CTRL_CREATE_SERVICE_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CREATE, 0x03);
constexpr uint32_t CTRL_CREATE_EXECUTE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CREATE, 0x04);
constexpr uint32_t CTRL_CREATE_RESULT_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CREATE, 0x05);
constexpr uint32_t CTRL_CREATE_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CREATE, 0x06);
constexpr uint32_t CTRL_CREATE_UNSUPPORTED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CREATE, 0x07);

constexpr uint32_t CTRL_START_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_START, 0x01);
constexpr uint32_t CTRL_START_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_START, 0x02);
constexpr uint32_t CTRL_START_SERVICE_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_START, 0x03);
constexpr uint32_t CTRL_START_EXECUTE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_START, 0x04);
constexpr uint32_t CTRL_START_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_START, 0x05);
constexpr uint32_t CTRL_START_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_START, 0x06);

constexpr uint32_t CTRL_STOP_EXECUTE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_STOP, 0x01);
constexpr uint32_t CTRL_STOP_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_STOP, 0x02);
constexpr uint32_t CTRL_STOP_SERVICE_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_STOP, 0x03);
constexpr uint32_t CTRL_STOP_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_STOP, 0x04);

constexpr uint32_t PLAY_QUERY_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x01);
constexpr uint32_t PLAY_QUERY_SESSION_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x02);
constexpr uint32_t PLAY_QUERY_DEVICE_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x03);
constexpr uint32_t PLAY_QUERY_STATE_RELEASED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x04);
constexpr uint32_t PLAY_QUERY_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x05);
constexpr uint32_t PLAY_QUERY_OUTPUT_PARAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x06);
constexpr uint32_t PLAY_QUERY_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x07);
constexpr uint32_t PLAY_QUERY_CLOCK_ID_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x08);
constexpr uint32_t PLAY_QUERY_LATENCY_TYPE_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x09);
constexpr uint32_t PLAY_QUERY_AUDIO_TIME_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x0A);
constexpr uint32_t PLAY_QUERY_TIMESTAMP_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x0B);
constexpr uint32_t PLAY_QUERY_BUFFER_SIZE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x0C);
constexpr uint32_t PLAY_QUERY_STREAM_ID_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x0D);
constexpr uint32_t PLAY_QUERY_RENDERER_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x0E);
constexpr uint32_t PLAY_QUERY_STREAM_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x0F);
constexpr uint32_t PLAY_QUERY_RESULT_ENCODE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x10);
constexpr uint32_t PLAY_QUERY_KEEP_RUNNING_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x11);
constexpr uint32_t PLAY_QUERY_LATENCY_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x12);
constexpr uint32_t PLAY_QUERY_LATENCY_OVERFLOW = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_QUERY, 0x13);

constexpr uint32_t CAP_QUERY_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x01);
constexpr uint32_t CAP_QUERY_OUTPUT_PARAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x02);
constexpr uint32_t CAP_QUERY_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x03);
constexpr uint32_t CAP_QUERY_ARG_COUNT_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x04);
constexpr uint32_t CAP_QUERY_CLOCK_ID_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x05);
constexpr uint32_t CAP_QUERY_AUDIO_TIME_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x06);
constexpr uint32_t CAP_QUERY_TIMESTAMP_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x07);
constexpr uint32_t CAP_QUERY_BUFFER_SIZE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x08);
constexpr uint32_t CAP_QUERY_STREAM_ID_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x09);
constexpr uint32_t CAP_QUERY_CAPTURER_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x0A);
constexpr uint32_t CAP_QUERY_STREAM_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x0B);
constexpr uint32_t CAP_QUERY_DEVICE_INFO_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x0C);
constexpr uint32_t CAP_QUERY_RESULT_ENCODE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x0D);
constexpr uint32_t CAP_QUERY_LATENCY_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_QUERY, 0x0E);

constexpr uint32_t CTRL_QUERY_SERVICE_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x01);
constexpr uint32_t CTRL_QUERY_OUTPUT_PARAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x02);
constexpr uint32_t CTRL_QUERY_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x03);
constexpr uint32_t CTRL_QUERY_VALUE_PARSE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x04);
constexpr uint32_t CTRL_QUERY_UNSUPPORTED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x05);
constexpr uint32_t CTRL_QUERY_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x06);
constexpr uint32_t CTRL_QUERY_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x07);
constexpr uint32_t CTRL_QUERY_EXECUTE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x08);
constexpr uint32_t CTRL_QUERY_OBJECT_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x09);
constexpr uint32_t CTRL_QUERY_RESULT_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_QUERY, 0x0A);

constexpr uint32_t CTRL_RENDERER_CALLBACK_PARAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x01);
constexpr uint32_t CTRL_RENDERER_CALLBACK_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x02);
constexpr uint32_t CTRL_RENDERER_CALLBACK_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x03);
constexpr uint32_t CTRL_RENDERER_CALLBACK_REGISTER_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x04);
constexpr uint32_t CTRL_CALLBACK_PARAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x05);
constexpr uint32_t CTRL_CALLBACK_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x06);
constexpr uint32_t CTRL_CALLBACK_OBJECT_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x07);
constexpr uint32_t CTRL_CALLBACK_REGISTER_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x08);
constexpr uint32_t CTRL_CALLBACK_UNREGISTER_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x09);
constexpr uint32_t CTRL_CALLBACK_SERVICE_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x0A);
constexpr uint32_t CTRL_CALLBACK_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x0B);
constexpr uint32_t CTRL_CALLBACK_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x0C);
constexpr uint32_t CTRL_CALLBACK_ALREADY_REGISTERED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x0D);
constexpr uint32_t CTRL_CALLBACK_NOT_FOUND = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x0E);
constexpr uint32_t CTRL_CALLBACK_EXECUTE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x0F);
constexpr uint32_t CTRL_CALLBACK_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CALLBACK, 0x10);

constexpr uint32_t PLAY_CALLBACK_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CALLBACK, 0x01);
constexpr uint32_t PLAY_CALLBACK_SYSTEM_ERROR = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CALLBACK, 0x02);
constexpr uint32_t PLAY_CALLBACK_UNSUPPORTED_FORMAT = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CALLBACK, 0x03);
constexpr uint32_t CAP_CALLBACK_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CALLBACK, 0x01);
constexpr uint32_t CAP_CALLBACK_SYSTEM_ERROR = MakeFaultCode(FaultType::FAULT_GENERAL,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CALLBACK, 0x02);

constexpr uint32_t PLAY_CONFIG_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x01);
constexpr uint32_t PLAY_CONFIG_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x02);
constexpr uint32_t PLAY_CONFIG_UNSUPPORTED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x03);
constexpr uint32_t PLAY_CONFIG_OFFLOAD_UNSET_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x04);
constexpr uint32_t PLAY_CONFIG_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x05);
constexpr uint32_t PLAY_CONFIG_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x06);
constexpr uint32_t PLAY_CONFIG_CALLBACK_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x07);
constexpr uint32_t PLAY_CONFIG_STRATEGY_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x08);
constexpr uint32_t PLAY_CONFIG_BEHAVIOR_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x09);
constexpr uint32_t PLAY_CONFIG_CONCURRENCY_MODE_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x0A);
constexpr uint32_t PLAY_CONFIG_MARK_POSITION_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x0B);
constexpr uint32_t PLAY_CONFIG_BUFFER_DURATION_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x0C);
constexpr uint32_t PLAY_CONFIG_SPEED_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x0D);
constexpr uint32_t PLAY_CONFIG_PITCH_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_CONFIG, 0x0E);

constexpr uint32_t CAP_CONFIG_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x01);
constexpr uint32_t CAP_CONFIG_STRATEGY_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x02);
constexpr uint32_t CAP_CONFIG_BEHAVIOR_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x03);
constexpr uint32_t CAP_CONFIG_CONCURRENCY_MODE_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x04);
constexpr uint32_t CAP_CONFIG_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x05);
constexpr uint32_t CAP_CONFIG_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x06);
constexpr uint32_t CAP_CONFIG_MUTE_HINT_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x07);
constexpr uint32_t CAP_CONFIG_UNSUPPORTED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_CONFIG, 0x08);

constexpr uint32_t CTRL_CONFIG_INVALID_PARAM = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x01);
constexpr uint32_t CTRL_CONFIG_UNSUPPORTED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x02);
constexpr uint32_t CTRL_CONFIG_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x03);
constexpr uint32_t CTRL_CONFIG_SERVICE_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x04);
constexpr uint32_t CTRL_CONFIG_DEVICE_ROLE_INVALID = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x05);
constexpr uint32_t CTRL_CONFIG_FILTER_CREATE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x06);
constexpr uint32_t CTRL_CONFIG_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x07);
constexpr uint32_t CTRL_CONFIG_EXECUTE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x08);
constexpr uint32_t CTRL_CONFIG_PERMISSION_DENIED = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_CONFIG, 0x09);

constexpr uint32_t CTRL_RELEASE_SERVICE_UNAVAILABLE = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_RELEASE, 0x01);
constexpr uint32_t CTRL_RELEASE_EXECUTE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CONTROL, OperationType::OP_RELEASE, 0x02);

constexpr uint32_t CAP_PAUSE_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_PAUSE, 0x01);
constexpr uint32_t CAP_PAUSE_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_PAUSE, 0x02);
constexpr uint32_t CAP_PAUSE_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_PAUSE, 0x03);
constexpr uint32_t CAP_PAUSE_TIMEOUT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_PAUSE, 0x04);
constexpr uint32_t CAP_PAUSE_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_PAUSE, 0x05);

constexpr uint32_t CAP_STOP_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_STOP, 0x01);
constexpr uint32_t CAP_STOP_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_STOP, 0x02);
constexpr uint32_t CAP_STOP_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_STOP, 0x03);
constexpr uint32_t CAP_STOP_TIMEOUT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_STOP, 0x04);
constexpr uint32_t CAP_STOP_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_STOP, 0x05);

constexpr uint32_t CAP_FLUSH_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_FLUSH, 0x01);
constexpr uint32_t CAP_FLUSH_RING_CACHE_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_FLUSH, 0x02);
constexpr uint32_t CAP_FLUSH_CB_BUFFER_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_FLUSH, 0x03);
constexpr uint32_t CAP_FLUSH_IPC_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_FLUSH, 0x04);
constexpr uint32_t CAP_FLUSH_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_FLUSH, 0x05);
constexpr uint32_t CAP_FLUSH_TIMEOUT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_FLUSH, 0x06);
constexpr uint32_t CAP_FLUSH_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_FLUSH, 0x07);

constexpr uint32_t PLAY_PAUSE_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_PAUSE, 0x01);
constexpr uint32_t PLAY_PAUSE_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_PAUSE, 0x02);
constexpr uint32_t PLAY_PAUSE_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_PAUSE, 0x03);
constexpr uint32_t PLAY_PAUSE_INTERRUPT_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_PAUSE, 0x04);
constexpr uint32_t PLAY_PAUSE_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_PAUSE, 0x05);
constexpr uint32_t PLAY_PAUSE_TIMEOUT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_PAUSE, 0x06);

constexpr uint32_t PLAY_STOP_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_STOP, 0x01);
constexpr uint32_t PLAY_STOP_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_STOP, 0x02);
constexpr uint32_t PLAY_STOP_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_STOP, 0x03);
constexpr uint32_t PLAY_STOP_INTERRUPT_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_STOP, 0x04);
constexpr uint32_t PLAY_STOP_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_STOP, 0x05);
constexpr uint32_t PLAY_STOP_TIMEOUT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_STOP, 0x06);

constexpr uint32_t PLAY_FLUSH_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_FLUSH, 0x01);
constexpr uint32_t PLAY_FLUSH_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_FLUSH, 0x02);
constexpr uint32_t PLAY_FLUSH_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_FLUSH, 0x03);
constexpr uint32_t PLAY_FLUSH_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_FLUSH, 0x04);
constexpr uint32_t PLAY_FLUSH_TIMEOUT = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_FLUSH, 0x05);

constexpr uint32_t PLAY_RELEASE_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_RELEASE, 0x01);
constexpr uint32_t PLAY_RELEASE_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_RELEASE, 0x02);
constexpr uint32_t PLAY_RELEASE_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_RELEASE, 0x03);
constexpr uint32_t PLAY_RELEASE_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_PLAYBACK, OperationType::OP_RELEASE, 0x04);

constexpr uint32_t CAP_RELEASE_STATE_ILLEGAL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_RELEASE, 0x01);
constexpr uint32_t CAP_RELEASE_STREAM_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_RELEASE, 0x02);
constexpr uint32_t CAP_RELEASE_STREAM_FAIL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_RELEASE, 0x03);
constexpr uint32_t CAP_RELEASE_INSTANCE_NULL = MakeFaultCode(FaultType::FAULT_STATE_INCONSISTENT,
    ModuleType::MODULE_CAPTURE, OperationType::OP_RELEASE, 0x04);

} // namespace AudioFaultCode

inline const char *GetFaultTypeName(uint8_t faultType)
{
    switch (faultType) {
        case 0x00: return "通用错误";
        case 0x01: return "无声问题";
        case 0x02: return "声音小问题";
        case 0x03: return "卡顿杂音问题";
        case 0x04: return "自动停止";
        case 0x05: return "音量异常";
        case 0x06: return "出声设备不对问题";
        case 0x07: return "自动播放";
        case 0x09: return "输出设备切换失败";
        case 0x0A: return "播控显示的信息和实际不一致";
        default: return "未知错误";
    }
}

inline const char *GetModuleTypeName(uint8_t moduleType)
{
    switch (moduleType) {
        case 0x00: return "通用模块";
        case 0x01: return "播放模块";
        case 0x02: return "录音模块";
        case 0x03: return "播控模块";
        case 0x04: return "编创模块";
        case 0x05: return "HIPlay模块";
        default: return "未知模块";
    }
}

inline const char *GetOperationTypeName(uint8_t operationType)
{
    switch (operationType) {
        case 0x00: return "通用操作";
        case 0x01: return "创建";
        case 0x02: return "启动";
        case 0x03: return "送数据";
        case 0x04: return "设备切换";
        case 0x05: return "焦点事件";
        case 0x06: return "暂停";
        case 0x07: return "停止";
        case 0x08: return "刷新";
        case 0x09: return "释放";
        case 0x0A: return "查询";
        case 0x0B: return "回调";
        case 0x0C: return "配置";
        default: return "未知操作";
    }
}

inline std::string FormatFaultCodeHex(uint32_t faultCode)
{
    std::ostringstream oss;
    oss << std::uppercase << std::hex << std::setw(8) << std::setfill('0') << faultCode;
    return oss.str();
}

inline const char *GetFaultBusinessDescription(uint32_t faultCode)
{
    switch (faultCode) {
        case AudioFaultCode::SUCCESS: return "操作成功";
        case AudioFaultCode::ERR_GENERAL: return "通用错误";
        case AudioFaultCode::ERR_NULL_POINTER: return "空指针错误";
        case AudioFaultCode::ERR_INVALID_PARAM: return "无效参数";
        case AudioFaultCode::ERR_ILLEGAL_STATE: return "状态非法";
        case AudioFaultCode::ERR_OPERATION_FAILED: return "操作失败";
        case AudioFaultCode::ERR_IPC: return "IPC通信错误";
        case AudioFaultCode::ERR_TIMEOUT: return "超时错误";
        case AudioFaultCode::ERR_INCORRECT_MODE: return "调用模式不匹配";

        case AudioFaultCode::PLAY_CREATE_NO_SOUND: return "播放创建后无声";
        case AudioFaultCode::PLAY_CREATE_STREAM_FAIL: return "播放流创建失败";
        case AudioFaultCode::PLAY_CREATE_POLICY_FAIL: return "播放策略初始化失败";
        case AudioFaultCode::PLAY_CREATE_SERVER_PROXY_NULL: return "播放创建时服务代理为空";
        case AudioFaultCode::PLAY_CREATE_IPC_PROXY_NULL: return "播放创建时IPC代理为空";
        case AudioFaultCode::PLAY_CREATE_IPC_STREAM_NULL: return "播放创建时IPC流为空";
        case AudioFaultCode::PLAY_CREATE_REGISTER_LISTENER_FAIL: return "播放创建时注册监听失败";
        case AudioFaultCode::PLAY_CREATE_BUFFER_FAIL: return "播放创建时共享缓冲区初始化失败";
        case AudioFaultCode::PLAY_CREATE_SESSION_FAIL: return "播放创建时获取会话ID失败";
        case AudioFaultCode::PLAY_CREATE_INSTANCE_NULL: return "播放创建时渲染实例为空";
        case AudioFaultCode::PLAY_CREATE_SHARED_MEMORY_NULL: return "播放静态创建时共享内存为空";
        case AudioFaultCode::PLAY_CREATE_CALLBACK_NULL: return "播放静态创建时回调对象为空";
        case AudioFaultCode::PLAY_CREATE_INVALID_PARAM: return "播放创建参数非法";
        case AudioFaultCode::PLAY_CREATE_CALLBACK_FAIL: return "播放创建时回调初始化失败";
        case AudioFaultCode::PLAY_CREATE_NAPI_CLASS_FAIL: return "播放创建时定义NAPI类失败";
        case AudioFaultCode::PLAY_CREATE_NAPI_REF_FAIL: return "播放创建时创建NAPI引用失败";
        case AudioFaultCode::PLAY_CREATE_NAPI_EXPORT_FAIL: return "播放创建时导出NAPI构造函数失败";
        case AudioFaultCode::PLAY_CREATE_NAPI_PROPERTY_FAIL: return "播放创建时导出NAPI静态属性失败";
        case AudioFaultCode::PLAY_CREATE_CB_INFO_FAIL: return "播放创建时获取NAPI回调信息失败";
        case AudioFaultCode::PLAY_CREATE_WRAP_FAIL: return "播放创建时绑定NAPI对象失败";
        case AudioFaultCode::PLAY_CREATE_JS_INSTANCE_FAIL: return "播放创建时实例化JS对象失败";
        case AudioFaultCode::PLAY_CREATE_FORMAT_INVALID: return "播放创建音频格式非法";
        case AudioFaultCode::PLAY_CREATE_ENCODING_INVALID: return "播放创建编码格式非法";
        case AudioFaultCode::PLAY_CREATE_SAMPLE_RATE_INVALID: return "播放创建采样率非法";
        case AudioFaultCode::PLAY_CREATE_CHANNEL_INFO_INVALID: return "播放创建声道信息非法";
        case AudioFaultCode::PLAY_CREATE_RENDERER_FLAGS_INVALID: return "播放创建rendererFlags非法";
        case AudioFaultCode::PLAY_CREATE_PERMISSION_DENIED: return "播放创建权限不足";
        case AudioFaultCode::PLAY_CREATE_INTERRUPT_MODE_INVALID: return "播放创建中断模式非法";

        case AudioFaultCode::PLAY_START_NO_SOUND: return "播放启动后无声";
        case AudioFaultCode::PLAY_START_STREAM_FAIL: return "播放启动流失败";
        case AudioFaultCode::PLAY_START_RENDER_FAIL: return "播放渲染启动失败";
        case AudioFaultCode::PLAY_START_OUTPUT_NULL: return "播放启动时输出设备为空";
        case AudioFaultCode::PLAY_START_STATE_ILLEGAL: return "播放启动状态非法";
        case AudioFaultCode::PLAY_START_INTERRUPT_FAIL: return "播放启动焦点激活失败";
        case AudioFaultCode::PLAY_START_TIMEOUT: return "播放启动超时";
        case AudioFaultCode::PLAY_START_IPC_STREAM_NULL: return "播放启动时IPC流为空";
        case AudioFaultCode::PLAY_START_INSTANCE_NULL: return "播放启动接口实例为空";

        case AudioFaultCode::PLAY_SEND_NO_SOUND: return "播放送数据后无声";
        case AudioFaultCode::PLAY_SEND_UNDERFLOW: return "播放送数据下溢";
        case AudioFaultCode::PLAY_SEND_SILENCE: return "播放送入静音数据";
        case AudioFaultCode::PLAY_SEND_IPC_STREAM_NULL: return "播放送数据时IPC流为空";
        case AudioFaultCode::PLAY_SEND_DATA_BASE_NULL: return "播放送数据时共享内存基址为空";
        case AudioFaultCode::PLAY_SEND_PCM_OUT_OF_BOUNDS: return "播放送数据时PCM写越界";
        case AudioFaultCode::PLAY_SEND_META_OUT_OF_BOUNDS: return "播放送数据时元数据写越界";
        case AudioFaultCode::PLAY_SEND_STREAM_STATUS_NULL: return "播放送数据时流状态为空";
        case AudioFaultCode::PLAY_SEND_INVALID_FRAME_SIZE: return "播放送数据时帧大小非法";
        case AudioFaultCode::PLAY_SEND_INVALID_PARAM: return "播放送数据时入参非法";
        case AudioFaultCode::PLAY_SEND_BUFFER_INVALID: return "播放送数据时缓冲区参数非法";
        case AudioFaultCode::PLAY_SEND_FORMAT_INVALID: return "播放送数据时音频格式非法";
        case AudioFaultCode::PLAY_SEND_STREAM_NULL: return "播放送数据时流对象为空";
        case AudioFaultCode::PLAY_SEND_CONTEXT_INVALID: return "播放送数据上下文非法";
        case AudioFaultCode::PLAY_SEND_BUFFER_ALLOC_FAIL: return "播放送数据时缓冲区分配失败";
        case AudioFaultCode::PLAY_SEND_STATE_ILLEGAL: return "播放送数据状态非法";

        case AudioFaultCode::CAP_CREATE_NO_SOUND: return "录音创建后无声";
        case AudioFaultCode::CAP_CREATE_STREAM_FAIL: return "录音流创建失败";
        case AudioFaultCode::CAP_CREATE_POLICY_FAIL: return "录音策略初始化失败";
        case AudioFaultCode::CAP_CREATE_SERVER_PROXY_NULL: return "录音创建时服务代理为空";
        case AudioFaultCode::CAP_CREATE_IPC_PROXY_NULL: return "录音创建时IPC代理为空";
        case AudioFaultCode::CAP_CREATE_IPC_STREAM_NULL: return "录音创建时IPC流为空";
        case AudioFaultCode::CAP_CREATE_REGISTER_LISTENER_FAIL: return "录音创建时注册监听失败";
        case AudioFaultCode::CAP_CREATE_BUFFER_FAIL: return "录音创建时共享缓冲区初始化失败";
        case AudioFaultCode::CAP_CREATE_CACHE_FAIL: return "录音创建时环形缓存初始化失败";
        case AudioFaultCode::CAP_CREATE_SESSION_FAIL: return "录音创建时获取会话ID失败";
        case AudioFaultCode::CAP_CREATE_INVALID_PARAM: return "录音创建参数非法";
        case AudioFaultCode::CAP_CREATE_INSTANCE_NULL: return "录音创建时采集实例为空";
        case AudioFaultCode::CAP_CREATE_PARAM_MISSING: return "录音创建缺少必选参数";
        case AudioFaultCode::CAP_CREATE_OPTIONS_TYPE_INVALID: return "录音创建参数类型非法";
        case AudioFaultCode::CAP_CREATE_NAPI_CLASS_FAIL: return "录音创建时定义NAPI类失败";
        case AudioFaultCode::CAP_CREATE_NAPI_REF_FAIL: return "录音创建时创建NAPI引用失败";
        case AudioFaultCode::CAP_CREATE_NAPI_EXPORT_FAIL: return "录音创建时导出NAPI构造函数失败";
        case AudioFaultCode::CAP_CREATE_NAPI_PROPERTY_FAIL: return "录音创建时导出NAPI静态属性失败";
        case AudioFaultCode::CAP_CREATE_CB_INFO_FAIL: return "录音创建时获取NAPI回调信息失败";
        case AudioFaultCode::CAP_CREATE_WRAP_FAIL: return "录音创建时绑定NAPI对象失败";
        case AudioFaultCode::CAP_CREATE_JS_INSTANCE_FAIL: return "录音创建时实例化JS对象失败";
        case AudioFaultCode::CAP_CREATE_CALLBACK_NULL: return "录音创建时回调对象为空";
        case AudioFaultCode::CAP_CREATE_CALLBACK_FAIL: return "录音创建时回调初始化失败";
        case AudioFaultCode::CAP_CREATE_FORMAT_INVALID: return "录音创建音频格式非法";
        case AudioFaultCode::CAP_CREATE_ENCODING_INVALID: return "录音创建编码格式非法";
        case AudioFaultCode::CAP_CREATE_SAMPLE_RATE_INVALID: return "录音创建采样率非法";
        case AudioFaultCode::CAP_CREATE_CHANNEL_INFO_INVALID: return "录音创建声道信息非法";

        case AudioFaultCode::CAP_START_NO_SOUND: return "录音启动后无声";
        case AudioFaultCode::CAP_START_INPUT_NULL: return "录音启动时输入设备为空";
        case AudioFaultCode::CAP_START_STREAM_FAIL: return "录音启动流失败";
        case AudioFaultCode::CAP_START_INTERRUPT_FAIL: return "录音启动焦点激活失败";
        case AudioFaultCode::CAP_START_STATE_ILLEGAL: return "录音启动状态非法";
        case AudioFaultCode::CAP_START_TIMEOUT: return "录音启动超时";
        case AudioFaultCode::CAP_START_IPC_STREAM_NULL: return "录音启动时IPC流为空";
        case AudioFaultCode::CAP_START_INSTANCE_NULL: return "录音启动接口实例为空";
        case AudioFaultCode::CAP_START_CALLBACK_NULL: return "录音启动回调为空";
        case AudioFaultCode::CAP_START_SERVER_PROXY_NULL: return "录音启动时服务代理为空";
        case AudioFaultCode::CAP_START_PRIVACY_AUTH_FAIL: return "录音启动隐私授权失败";

        case AudioFaultCode::CAP_SEND_NO_SOUND: return "录音送数据后无声";
        case AudioFaultCode::CAP_SEND_READ_FAIL: return "录音读取数据失败";
        case AudioFaultCode::CAP_SEND_OVERFLOW: return "录音数据溢出";
        case AudioFaultCode::CAP_SEND_BUFFER_NULL: return "录音送数据时缓冲区为空";
        case AudioFaultCode::CAP_SEND_IPC_ERROR: return "录音送数据时IPC异常";
        case AudioFaultCode::CAP_SEND_IPC_STREAM_NULL: return "录音送数据时IPC流为空";
        case AudioFaultCode::CAP_SEND_READABLE_SIZE_FAIL: return "录音读取可读长度失败";
        case AudioFaultCode::CAP_SEND_DEQUEUE_FAIL: return "录音缓存出队失败";
        case AudioFaultCode::CAP_SEND_WAIT_TIMEOUT: return "录音等数超时";
        case AudioFaultCode::CAP_SEND_STATE_ILLEGAL: return "录音送数据状态非法";
        case AudioFaultCode::CAP_SEND_INVALID_PARAM: return "录音读数据入参非法";
        case AudioFaultCode::CAP_SEND_COPY_FAIL: return "录音读数据拷贝失败";
        case AudioFaultCode::CAP_SEND_STREAM_NULL: return "录音送数据时流对象为空";
        case AudioFaultCode::CAP_SEND_CONTEXT_INVALID: return "录音送数据上下文非法";
        case AudioFaultCode::CAP_SEND_BUFFER_ALLOC_FAIL: return "录音送数据时缓冲区分配失败";

        case AudioFaultCode::PLAY_SEND_LOW_VOLUME: return "播放音量过小";
        case AudioFaultCode::PLAY_SEND_VOLUME_ZERO: return "播放音量为零";
        case AudioFaultCode::PLAY_SEND_GAIN_MIN: return "播放增益过低";
        case AudioFaultCode::CTRL_LOW_VOLUME: return "播控检测到音量过低";

        case AudioFaultCode::PLAY_SEND_STUTTER: return "播放卡顿";
        case AudioFaultCode::PLAY_SEND_BUFFER_EMPTY: return "播放缓冲区空导致卡顿";
        case AudioFaultCode::PLAY_SEND_LATENCY_HIGH: return "播放时延过高";
        case AudioFaultCode::PLAY_SEND_NOISE_DETECTED: return "播放检测到杂音";
        case AudioFaultCode::PLAY_SEND_WRITE_TIMEOUT: return "播放写缓存等待超时";
        case AudioFaultCode::PLAY_SEND_POS_INVALID: return "播放写读位置异常";
        case AudioFaultCode::PLAY_SEND_WRITABLE_BUFFER_FAIL: return "播放获取可写缓冲区失败";
        case AudioFaultCode::PLAY_SEND_COPY_FAIL: return "播放写缓存拷贝失败";
        case AudioFaultCode::PLAY_SWITCH_STUTTER: return "播放切换设备时卡顿";

        case AudioFaultCode::PLAY_START_AUTO_STOP: return "播放启动后自动停止";
        case AudioFaultCode::PLAY_START_INTERRUPTED: return "播放启动时被中断";
        case AudioFaultCode::PLAY_SEND_AUTO_STOP: return "播放送数据时自动停止";
        case AudioFaultCode::PLAY_SEND_EOS_EARLY: return "播放过早结束";
        case AudioFaultCode::PLAY_SEND_SERVER_DIED: return "播放过程中服务端异常死亡";
        case AudioFaultCode::CAP_START_AUTO_STOP: return "录音启动后自动停止";

        case AudioFaultCode::PLAY_VOLUME_ABNORMAL: return "播放音量异常";
        case AudioFaultCode::PLAY_VOLUME_NOT_MATCH: return "播放音量设置与实际不一致";
        case AudioFaultCode::PLAY_VOLUME_LIMITED: return "播放音量被限制";
        case AudioFaultCode::PLAY_VOLUME_BUFFER_NULL: return "播放音量处理时缓冲区为空";
        case AudioFaultCode::PLAY_VOLUME_IPC_STREAM_NULL: return "播放音量处理时IPC流为空";
        case AudioFaultCode::PLAY_VOLUME_SET_FAIL: return "设置播放音量失败";
        case AudioFaultCode::PLAY_VOLUME_PROCESS_FAIL: return "播放数据音量处理失败";
        case AudioFaultCode::PLAY_VOLUME_STREAM_NULL: return "播放音量控制时流对象为空";
        case AudioFaultCode::PLAY_VOLUME_INVALID_PARAM: return "播放音量控制参数非法";
        case AudioFaultCode::PLAY_VOLUME_INSTANCE_NULL: return "播放音量接口实例为空";
        case AudioFaultCode::PLAY_VOLUME_OUTPUT_PARAM_NULL: return "播放音量查询输出参数为空";
        case AudioFaultCode::PLAY_VOLUME_USAGE_UNSUPPORTED: return "播放音量能力在当前流类型下不支持";
        case AudioFaultCode::PLAY_VOLUME_VALUE_INVALID: return "播放音量值非法";
        case AudioFaultCode::PLAY_VOLUME_LOUDNESS_GAIN_INVALID: return "播放响度增益值非法";
        case AudioFaultCode::CTRL_VOLUME_SET_FAIL: return "播控设置音量失败";
        case AudioFaultCode::CTRL_VOLUME_GET_FAIL: return "播控获取音量失败";

        case AudioFaultCode::PLAY_DEVICE_WRONG: return "播放出声设备错误";
        case AudioFaultCode::PLAY_DEVICE_NOT_FOUND: return "播放输出设备未找到";
        case AudioFaultCode::PLAY_DEVICE_NO_OUTPUT: return "播放无可用输出设备";
        case AudioFaultCode::CAP_DEVICE_WRONG: return "录音输入设备错误";
        case AudioFaultCode::CAP_DEVICE_NOT_FOUND: return "录音输入设备未找到";
        case AudioFaultCode::CAP_DEVICE_NO_INPUT: return "录音无可用输入设备";

        case AudioFaultCode::PLAY_AUTO_PLAY_UNEXPECTED: return "播放发生异常自动播放";
        case AudioFaultCode::PLAY_AUTO_PLAY_AFTER_STOP: return "播放停止后异常自动播放";

        case AudioFaultCode::PLAY_SWITCH_FAIL: return "播放切换设备失败";
        case AudioFaultCode::PLAY_SWITCH_TIMEOUT: return "播放切换设备超时";
        case AudioFaultCode::PLAY_SWITCH_ROUTE_FAIL: return "播放切换路由失败";
        case AudioFaultCode::PLAY_SWITCH_STREAM_NULL: return "播放切换设备时流对象为空";
        case AudioFaultCode::PLAY_SWITCH_FILTER_NULL: return "播放切换设备时渲染过滤器创建失败";
        case AudioFaultCode::PLAY_SWITCH_USAGE_UNSUPPORTED: return "播放切换默认输出设备时流类型不支持";
        case AudioFaultCode::PLAY_SWITCH_INSTANCE_NULL: return "播放切换设备接口实例为空";
        case AudioFaultCode::PLAY_SWITCH_DEVICE_PARAM_INVALID: return "播放切换设备参数非法";
        case AudioFaultCode::PLAY_SWITCH_PERMISSION_DENIED: return "播放切换设备权限不足";
        case AudioFaultCode::PLAY_SWITCH_STATE_ILLEGAL: return "播放切换设备状态非法";
        case AudioFaultCode::CAP_SWITCH_FAIL: return "录音切换设备失败";
        case AudioFaultCode::CAP_SWITCH_INSTANCE_NULL: return "录音切换设备接口实例为空";
        case AudioFaultCode::CAP_SWITCH_DEVICE_PARAM_INVALID: return "录音切换设备参数非法";
        case AudioFaultCode::CAP_SWITCH_PERMISSION_DENIED: return "录音切换设备权限不足";

        case AudioFaultCode::PLAY_STATE_INCONSISTENT: return "播放状态与实际不一致";
        case AudioFaultCode::PLAY_POSITION_INCONSISTENT: return "播放位置与实际不一致";
        case AudioFaultCode::PLAY_DURATION_INCONSISTENT: return "播放时长与实际不一致";
        case AudioFaultCode::PLAY_STATE_IPC_STREAM_NULL: return "播放状态异常导致IPC流为空";
        case AudioFaultCode::PLAY_GENERAL_INVALID_PARAM: return "播放通用参数非法";
        case AudioFaultCode::PLAY_GENERAL_INSTANCE_NULL: return "播放通用实例为空";
        case AudioFaultCode::PLAY_GENERAL_SYSTEM_ERROR: return "播放通用系统错误";
        case AudioFaultCode::PLAY_GENERAL_UNSUPPORTED_FORMAT: return "播放通用格式不支持";
        case AudioFaultCode::CAP_STATE_INCONSISTENT: return "录音状态与实际不一致";
        case AudioFaultCode::CAP_STATE_PARAMS_UNSET: return "录音参数未设置";
        case AudioFaultCode::CAP_STATE_RELEASED: return "录音流已释放";
        case AudioFaultCode::CAP_STATE_FRAME_SIZE_INVALID: return "录音帧大小非法";
        case AudioFaultCode::CAP_STATE_SAMPLE_RATE_INVALID: return "录音采样率非法";
        case AudioFaultCode::CAP_STATE_IPC_STREAM_NULL: return "录音状态异常导致IPC流为空";
        case AudioFaultCode::CAP_STATE_IPC_PROXY_NULL: return "录音状态异常导致IPC代理为空";
        case AudioFaultCode::CAP_STATE_DEATH_RECIPIENT_NULL: return "录音死亡回调对象为空";
        case AudioFaultCode::CAP_STATE_SESSION_UNAVAILABLE: return "录音会话ID不可用";
        case AudioFaultCode::CAP_STATE_PLAYBACK_CFG_UPDATE_FAIL: return "录音回采配置更新失败";
        case AudioFaultCode::CAP_STATE_REGISTER_DEATH_CB_FAIL: return "录音注册死亡回调失败";
        case AudioFaultCode::CAP_STATE_UNREGISTER_DEATH_CB_FAIL: return "录音注销死亡回调失败";
        case AudioFaultCode::CAP_GENERAL_INVALID_PARAM: return "录音通用参数非法";
        case AudioFaultCode::CAP_GENERAL_INSTANCE_NULL: return "录音通用实例为空";
        case AudioFaultCode::CAP_GENERAL_SYSTEM_ERROR: return "录音通用系统错误";
        case AudioFaultCode::CTRL_STATE_INCONSISTENT: return "播控状态与实际不一致";
        case AudioFaultCode::CTRL_POSITION_INCONSISTENT: return "播控位置与实际不一致";
        case AudioFaultCode::CTRL_CAPTURER_READ_CB_NULL: return "播控注册录音读回调时回调对象为空";
        case AudioFaultCode::CTRL_CAPTURER_MODE_INCORRECT: return "播控操作录音模式不匹配";
        case AudioFaultCode::CTRL_CAPTURER_CALLBACK_NULL: return "播控注册录音回调时回调对象为空";
        case AudioFaultCode::CTRL_CAPTURER_EVENT_LISTENER_FAIL: return "播控注册或注销录音事件监听失败";
        case AudioFaultCode::CTRL_RENDERER_CALLBACK_NULL: return "播控注册播放回调时回调对象为空";
        case AudioFaultCode::CTRL_RENDERER_EVENT_LISTENER_FAIL: return "播控注册或注销播放事件监听失败";
        case AudioFaultCode::CTRL_RENDERER_STATE_ILLEGAL: return "播控操作播放状态非法";
        case AudioFaultCode::CTRL_RENDERER_MODE_INCORRECT: return "播控操作播放模式不匹配";
        case AudioFaultCode::CTRL_CREATE_INSTANCE_NULL: return "播控创建时实例为空";
        case AudioFaultCode::CTRL_CREATE_OBJECT_NULL: return "播控创建时远端对象为空";
        case AudioFaultCode::CTRL_CREATE_SERVICE_UNAVAILABLE: return "播控创建时服务不可用";
        case AudioFaultCode::CTRL_CREATE_EXECUTE_FAIL: return "播控创建执行失败";
        case AudioFaultCode::CTRL_CREATE_RESULT_INVALID: return "播控创建结果非法";
        case AudioFaultCode::CTRL_CREATE_PERMISSION_DENIED: return "播控创建权限不足";
        case AudioFaultCode::CTRL_CREATE_UNSUPPORTED: return "播控创建场景不支持";
        case AudioFaultCode::CTRL_START_INVALID_PARAM: return "播控启动参数非法";
        case AudioFaultCode::CTRL_START_PERMISSION_DENIED: return "播控启动权限不足";
        case AudioFaultCode::CTRL_START_SERVICE_UNAVAILABLE: return "播控启动时服务不可用";
        case AudioFaultCode::CTRL_START_EXECUTE_FAIL: return "播控启动执行失败";
        case AudioFaultCode::CTRL_START_STATE_ILLEGAL: return "播控启动状态非法";
        case AudioFaultCode::CTRL_START_INSTANCE_NULL: return "播控启动实例为空";
        case AudioFaultCode::CTRL_STOP_EXECUTE_FAIL: return "播控停止执行失败";
        case AudioFaultCode::CTRL_STOP_INVALID_PARAM: return "播控停止参数非法";
        case AudioFaultCode::CTRL_STOP_SERVICE_UNAVAILABLE: return "播控停止时服务不可用";
        case AudioFaultCode::CTRL_STOP_PERMISSION_DENIED: return "播控停止权限不足";
        case AudioFaultCode::PLAY_QUERY_STREAM_NULL: return "播放查询时流对象为空";
        case AudioFaultCode::PLAY_QUERY_SESSION_FAIL: return "播放查询时获取会话ID失败";
        case AudioFaultCode::PLAY_QUERY_DEVICE_INFO_FAIL: return "播放查询设备或状态信息失败";
        case AudioFaultCode::PLAY_QUERY_STATE_RELEASED: return "播放查询时对象已释放";
        case AudioFaultCode::PLAY_QUERY_INSTANCE_NULL: return "播放查询接口实例为空";
        case AudioFaultCode::PLAY_QUERY_OUTPUT_PARAM_NULL: return "播放查询输出参数为空";
        case AudioFaultCode::PLAY_QUERY_INVALID_PARAM: return "播放查询参数非法";
        case AudioFaultCode::PLAY_QUERY_CLOCK_ID_INVALID: return "播放查询时间戳时clockId非法";
        case AudioFaultCode::PLAY_QUERY_LATENCY_TYPE_INVALID: return "播放查询时延类型非法";
        case AudioFaultCode::PLAY_QUERY_AUDIO_TIME_FAIL: return "播放查询音频时间失败";
        case AudioFaultCode::PLAY_QUERY_TIMESTAMP_INFO_FAIL: return "播放查询时间戳信息失败";
        case AudioFaultCode::PLAY_QUERY_BUFFER_SIZE_FAIL: return "播放查询缓冲区大小失败";
        case AudioFaultCode::PLAY_QUERY_STREAM_ID_FAIL: return "播放查询流ID失败";
        case AudioFaultCode::PLAY_QUERY_RENDERER_INFO_FAIL: return "播放查询渲染信息失败";
        case AudioFaultCode::PLAY_QUERY_STREAM_INFO_FAIL: return "播放查询流信息失败";
        case AudioFaultCode::PLAY_QUERY_RESULT_ENCODE_FAIL: return "播放查询结果封装失败";
        case AudioFaultCode::PLAY_QUERY_KEEP_RUNNING_FAIL: return "播放查询保活状态失败";
        case AudioFaultCode::PLAY_QUERY_LATENCY_FAIL: return "播放查询时延失败";
        case AudioFaultCode::PLAY_QUERY_LATENCY_OVERFLOW: return "播放查询时延结果越界";
        case AudioFaultCode::CAP_QUERY_INSTANCE_NULL: return "录音查询接口实例为空";
        case AudioFaultCode::CAP_QUERY_OUTPUT_PARAM_NULL: return "录音查询输出参数为空";
        case AudioFaultCode::CAP_QUERY_INVALID_PARAM: return "录音查询参数非法";
        case AudioFaultCode::CAP_QUERY_ARG_COUNT_INVALID: return "录音查询参数个数非法";
        case AudioFaultCode::CAP_QUERY_CLOCK_ID_INVALID: return "录音查询时间戳时clockId非法";
        case AudioFaultCode::CAP_QUERY_AUDIO_TIME_FAIL: return "录音查询音频时间失败";
        case AudioFaultCode::CAP_QUERY_TIMESTAMP_INFO_FAIL: return "录音查询时间戳信息失败";
        case AudioFaultCode::CAP_QUERY_BUFFER_SIZE_FAIL: return "录音查询缓冲区大小失败";
        case AudioFaultCode::CAP_QUERY_STREAM_ID_FAIL: return "录音查询流ID失败";
        case AudioFaultCode::CAP_QUERY_CAPTURER_INFO_FAIL: return "录音查询采集信息失败";
        case AudioFaultCode::CAP_QUERY_STREAM_INFO_FAIL: return "录音查询流信息失败";
        case AudioFaultCode::CAP_QUERY_DEVICE_INFO_FAIL: return "录音查询设备信息失败";
        case AudioFaultCode::CAP_QUERY_RESULT_ENCODE_FAIL: return "录音查询结果封装失败";
        case AudioFaultCode::CAP_QUERY_LATENCY_FAIL: return "录音查询时延失败";
        case AudioFaultCode::CTRL_QUERY_SERVICE_UNAVAILABLE: return "播控查询时服务不可用";
        case AudioFaultCode::CTRL_QUERY_OUTPUT_PARAM_NULL: return "播控查询输出参数为空";
        case AudioFaultCode::CTRL_QUERY_INVALID_PARAM: return "播控查询参数非法";
        case AudioFaultCode::CTRL_QUERY_VALUE_PARSE_FAIL: return "播控查询结果解析失败";
        case AudioFaultCode::CTRL_QUERY_UNSUPPORTED: return "播控查询场景不支持";
        case AudioFaultCode::CTRL_QUERY_INSTANCE_NULL: return "播控查询实例为空";
        case AudioFaultCode::CTRL_QUERY_PERMISSION_DENIED: return "播控查询权限不足";
        case AudioFaultCode::CTRL_QUERY_EXECUTE_FAIL: return "播控查询执行失败";
        case AudioFaultCode::CTRL_QUERY_OBJECT_NULL: return "播控查询远端对象为空";
        case AudioFaultCode::CTRL_QUERY_RESULT_INVALID: return "播控查询结果非法";
        case AudioFaultCode::CTRL_RENDERER_CALLBACK_PARAM_NULL: return "播控注册播放回调时回调参数为空";
        case AudioFaultCode::CTRL_RENDERER_CALLBACK_STREAM_NULL: return "播控注册播放回调时流对象为空";
        case AudioFaultCode::CTRL_RENDERER_CALLBACK_STATE_ILLEGAL: return "播控注册播放回调时状态非法";
        case AudioFaultCode::CTRL_RENDERER_CALLBACK_REGISTER_FAIL: return "播控注册播放回调失败";
        case AudioFaultCode::CTRL_CALLBACK_PARAM_NULL: return "播控回调参数为空";
        case AudioFaultCode::CTRL_CALLBACK_INSTANCE_NULL: return "播控回调实例为空";
        case AudioFaultCode::CTRL_CALLBACK_OBJECT_NULL: return "播控回调远端对象为空";
        case AudioFaultCode::CTRL_CALLBACK_REGISTER_FAIL: return "播控回调注册失败";
        case AudioFaultCode::CTRL_CALLBACK_UNREGISTER_FAIL: return "播控回调注销失败";
        case AudioFaultCode::CTRL_CALLBACK_SERVICE_UNAVAILABLE: return "播控回调处理时服务不可用";
        case AudioFaultCode::CTRL_CALLBACK_STATE_ILLEGAL: return "播控回调状态非法";
        case AudioFaultCode::CTRL_CALLBACK_PERMISSION_DENIED: return "播控回调权限不足";
        case AudioFaultCode::CTRL_CALLBACK_ALREADY_REGISTERED: return "播控回调重复注册";
        case AudioFaultCode::CTRL_CALLBACK_NOT_FOUND: return "播控回调未找到";
        case AudioFaultCode::CTRL_CALLBACK_EXECUTE_FAIL: return "播控回调执行失败";
        case AudioFaultCode::CTRL_CALLBACK_INVALID_PARAM: return "播控回调参数非法";
        case AudioFaultCode::PLAY_CALLBACK_INVALID_PARAM: return "播放错误回调上报参数非法";
        case AudioFaultCode::PLAY_CALLBACK_SYSTEM_ERROR: return "播放错误回调上报系统错误";
        case AudioFaultCode::PLAY_CALLBACK_UNSUPPORTED_FORMAT: return "播放错误回调上报格式不支持";
        case AudioFaultCode::CAP_CALLBACK_INVALID_PARAM: return "录音错误回调上报参数非法";
        case AudioFaultCode::CAP_CALLBACK_SYSTEM_ERROR: return "录音错误回调上报系统错误";
        case AudioFaultCode::PLAY_CONFIG_STREAM_NULL: return "播放配置时流对象为空";
        case AudioFaultCode::PLAY_CONFIG_INVALID_PARAM: return "播放配置参数非法";
        case AudioFaultCode::PLAY_CONFIG_UNSUPPORTED: return "播放配置项当前场景不支持";
        case AudioFaultCode::PLAY_CONFIG_OFFLOAD_UNSET_FAIL: return "播放取消offload配置失败";
        case AudioFaultCode::PLAY_CONFIG_STATE_ILLEGAL: return "播放配置时状态非法";
        case AudioFaultCode::PLAY_CONFIG_INSTANCE_NULL: return "播放配置接口实例为空";
        case AudioFaultCode::PLAY_CONFIG_CALLBACK_NULL: return "播放配置回调参数为空";
        case AudioFaultCode::PLAY_CONFIG_STRATEGY_NULL: return "播放配置音频会话策略为空";
        case AudioFaultCode::PLAY_CONFIG_BEHAVIOR_INVALID: return "播放配置行为参数非法";
        case AudioFaultCode::PLAY_CONFIG_CONCURRENCY_MODE_INVALID: return "播放配置并发模式非法";
        case AudioFaultCode::PLAY_CONFIG_MARK_POSITION_INVALID: return "播放配置标记位置非法";
        case AudioFaultCode::PLAY_CONFIG_BUFFER_DURATION_INVALID: return "播放配置缓冲时长非法";
        case AudioFaultCode::PLAY_CONFIG_SPEED_INVALID: return "播放配置倍速值非法";
        case AudioFaultCode::PLAY_CONFIG_PITCH_INVALID: return "播放配置音高值非法";
        case AudioFaultCode::CAP_CONFIG_INSTANCE_NULL: return "录音配置接口实例为空";
        case AudioFaultCode::CAP_CONFIG_STRATEGY_NULL: return "录音配置音频会话策略为空";
        case AudioFaultCode::CAP_CONFIG_BEHAVIOR_INVALID: return "录音配置行为参数非法";
        case AudioFaultCode::CAP_CONFIG_CONCURRENCY_MODE_INVALID: return "录音配置并发模式非法";
        case AudioFaultCode::CAP_CONFIG_INVALID_PARAM: return "录音配置参数非法";
        case AudioFaultCode::CAP_CONFIG_STATE_ILLEGAL: return "录音配置状态非法";
        case AudioFaultCode::CAP_CONFIG_MUTE_HINT_INVALID: return "录音配置静音提示参数非法";
        case AudioFaultCode::CAP_CONFIG_UNSUPPORTED: return "录音配置项当前场景不支持";
        case AudioFaultCode::CTRL_CONFIG_INVALID_PARAM: return "播控配置参数非法";
        case AudioFaultCode::CTRL_CONFIG_UNSUPPORTED: return "播控配置项当前场景不支持";
        case AudioFaultCode::CTRL_CONFIG_INSTANCE_NULL: return "播控配置实例为空";
        case AudioFaultCode::CTRL_CONFIG_SERVICE_UNAVAILABLE: return "播控配置时服务不可用";
        case AudioFaultCode::CTRL_CONFIG_DEVICE_ROLE_INVALID: return "播控配置设备角色非法";
        case AudioFaultCode::CTRL_CONFIG_FILTER_CREATE_FAIL: return "播控配置过滤器创建失败";
        case AudioFaultCode::CTRL_CONFIG_STATE_ILLEGAL: return "播控配置状态非法";
        case AudioFaultCode::CTRL_CONFIG_EXECUTE_FAIL: return "播控配置执行失败";
        case AudioFaultCode::CTRL_CONFIG_PERMISSION_DENIED: return "播控配置权限不足";
        case AudioFaultCode::CTRL_RELEASE_SERVICE_UNAVAILABLE: return "播控释放时服务不可用";
        case AudioFaultCode::CTRL_RELEASE_EXECUTE_FAIL: return "播控释放执行失败";

        case AudioFaultCode::CAP_PAUSE_STATE_ILLEGAL: return "录音暂停状态非法";
        case AudioFaultCode::CAP_PAUSE_IPC_STREAM_NULL: return "录音暂停时IPC流为空";
        case AudioFaultCode::CAP_PAUSE_STREAM_FAIL: return "录音暂停流失败";
        case AudioFaultCode::CAP_PAUSE_TIMEOUT: return "录音暂停超时";
        case AudioFaultCode::CAP_PAUSE_INSTANCE_NULL: return "录音暂停接口实例为空";

        case AudioFaultCode::CAP_STOP_STATE_ILLEGAL: return "录音停止状态非法";
        case AudioFaultCode::CAP_STOP_IPC_STREAM_NULL: return "录音停止时IPC流为空";
        case AudioFaultCode::CAP_STOP_STREAM_FAIL: return "录音停止流失败";
        case AudioFaultCode::CAP_STOP_TIMEOUT: return "录音停止超时";
        case AudioFaultCode::CAP_STOP_INSTANCE_NULL: return "录音停止接口实例为空";

        case AudioFaultCode::CAP_FLUSH_STATE_ILLEGAL: return "录音刷新状态非法";
        case AudioFaultCode::CAP_FLUSH_RING_CACHE_FAIL: return "录音刷新环形缓存失败";
        case AudioFaultCode::CAP_FLUSH_CB_BUFFER_FAIL: return "录音刷新回调缓存失败";
        case AudioFaultCode::CAP_FLUSH_IPC_STREAM_NULL: return "录音刷新时IPC流为空";
        case AudioFaultCode::CAP_FLUSH_STREAM_FAIL: return "录音刷新流失败";
        case AudioFaultCode::CAP_FLUSH_TIMEOUT: return "录音刷新超时";
        case AudioFaultCode::CAP_FLUSH_INSTANCE_NULL: return "录音刷新接口实例为空";

        case AudioFaultCode::PLAY_PAUSE_STATE_ILLEGAL: return "播放暂停状态非法";
        case AudioFaultCode::PLAY_PAUSE_STREAM_NULL: return "播放暂停时流对象为空";
        case AudioFaultCode::PLAY_PAUSE_STREAM_FAIL: return "播放暂停流失败";
        case AudioFaultCode::PLAY_PAUSE_INTERRUPT_FAIL: return "播放暂停时中断回收失败";
        case AudioFaultCode::PLAY_PAUSE_INSTANCE_NULL: return "播放暂停接口实例为空";
        case AudioFaultCode::PLAY_PAUSE_TIMEOUT: return "播放暂停超时";

        case AudioFaultCode::PLAY_STOP_STATE_ILLEGAL: return "播放停止状态非法";
        case AudioFaultCode::PLAY_STOP_STREAM_NULL: return "播放停止时流对象为空";
        case AudioFaultCode::PLAY_STOP_STREAM_FAIL: return "播放停止流失败";
        case AudioFaultCode::PLAY_STOP_INTERRUPT_FAIL: return "播放停止时中断回收失败";
        case AudioFaultCode::PLAY_STOP_INSTANCE_NULL: return "播放停止接口实例为空";
        case AudioFaultCode::PLAY_STOP_TIMEOUT: return "播放停止超时";

        case AudioFaultCode::PLAY_FLUSH_STREAM_NULL: return "播放刷新时流对象为空";
        case AudioFaultCode::PLAY_FLUSH_STREAM_FAIL: return "播放刷新流失败";
        case AudioFaultCode::PLAY_FLUSH_INSTANCE_NULL: return "播放刷新接口实例为空";
        case AudioFaultCode::PLAY_FLUSH_STATE_ILLEGAL: return "播放刷新状态非法";
        case AudioFaultCode::PLAY_FLUSH_TIMEOUT: return "播放刷新超时";

        case AudioFaultCode::PLAY_RELEASE_STATE_ILLEGAL: return "播放释放状态非法";
        case AudioFaultCode::PLAY_RELEASE_STREAM_NULL: return "播放释放时流对象为空";
        case AudioFaultCode::PLAY_RELEASE_STREAM_FAIL: return "播放释放流失败";
        case AudioFaultCode::PLAY_RELEASE_INSTANCE_NULL: return "播放释放接口实例为空";

        case AudioFaultCode::CAP_RELEASE_STATE_ILLEGAL: return "录音释放状态非法";
        case AudioFaultCode::CAP_RELEASE_STREAM_NULL: return "录音释放时流对象为空";
        case AudioFaultCode::CAP_RELEASE_STREAM_FAIL: return "录音释放流失败";
        case AudioFaultCode::CAP_RELEASE_INSTANCE_NULL: return "录音释放接口实例为空";
        default: return "未定义业务故障";
    }
}

inline std::string GetFaultDescription(uint32_t faultCode)
{
    const uint8_t faultType = (faultCode >> 24) & 0xFF;
    const uint8_t moduleType = (faultCode >> 16) & 0xFF;
    const uint8_t operationType = (faultCode >> 8) & 0xFF;
    const uint8_t businessCode = faultCode & 0xFF;

    std::ostringstream oss;
    oss << "[AUDIO_FAULT] faultCode=0x" << FormatFaultCodeHex(faultCode)
        << ", faultType=" << static_cast<uint32_t>(faultType) << "(" << GetFaultTypeName(faultType) << ")"
        << ", moduleType=" << static_cast<uint32_t>(moduleType) << "(" << GetModuleTypeName(moduleType) << ")"
        << ", opType=" << static_cast<uint32_t>(operationType) << "(" << GetOperationTypeName(operationType) << ")"
        << ", businessCode=" << static_cast<uint32_t>(businessCode)
        << ", description=\"" << GetFaultBusinessDescription(faultCode) << "\"";
    return oss.str();
}

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_FAULT_CODE_H
