# audio_tool 使用说明

## 概述

audio_tool 是 OpenHarmony 音频框架的命令行工具，提供音频管理、设备管理和麦克风管理等功能。该工具封装了 audio_framework 的 inner_kits 接口，方便开发调试和脚本自动化。

## 编译与安装

### 编译

在 OpenHarmony 源码根目录执行：

```bash
./build.sh --product-name <product> --build-target audio_tool
```

编译完成后，可执行文件位于：
```
out/<product>/audio_framework/audio_tool
```

### 安装

将编译好的可执行文件推送到设备：
```bash
hdc file send audio_tool /system/bin/audio_tool
hdc shell chmod 755 /system/bin/audio_tool
```

## 命令列表

audio_tool 提供以下子命令：

| 命令 | 功能 | 分类 |
|------|------|------|
| help | 显示帮助信息 | 帮助 |
| get-volume | 获取音量 | 音量管理 |
| set-volume | 设置音量 | 音量管理 |
| get-max-volume | 获取最大音量 | 音量管理 |
| get-mute | 获取静音状态 | 音量管理 |
| set-mute | 设置静音状态 | 音量管理 |
| get-devices | 获取设备列表 | 设备管理 |
| get-mic-mute | 获取麦克风静音状态 | 麦克风管理 |
| set-mic-mute | 设置麦克风静音状态 | 麦克风管理 |

## 命令详细说明

### 1. 帮助命令

#### help - 显示帮助信息

**语法**
```bash
audio_tool help
```

**示例**
```bash
# 显示所有可用命令
audio_tool help
```

---

### 2. 音量管理命令

#### get-volume - 获取音量

**语法**
```bash
audio_tool get-volume --volume-type <VOLUME_TYPE>
```

**参数说明**
- `--volume-type`: 音量类型，必选参数
  - RINGTONE: 铃声音量
  - MEDIA: 媒体音量
  - VOICE_CALL: 通话音量
  - VOICE_ASSISTANT: 语音助手音量
  - ALARM: 闹钟音量
  - ACCESSIBILITY: 无障碍音量
  - ULTRASONIC: 超声波音量

**示例**
```bash
# 获取媒体音量
audio_tool get-volume --volume-type MEDIA

# 获取铃声音量
audio_tool get-volume --volume-type RINGTONE
```

**输出示例**
```
Volume: 10
```

---

#### set-volume - 设置音量

**语法**
```bash
audio_tool set-volume --volume-type <VOLUME_TYPE> --volume <VOLUME_LEVEL>
```

**参数说明**
- `--volume-type`: 音量类型（同 get-volume）
- `--volume`: 音量级别，取值范围 0-15

**示例**
```bash
# 设置媒体音量为 10
audio_tool set-volume --volume-type MEDIA --volume 10

# 设置铃声音量为 8
audio_tool set-volume --volume-type RINGTONE --volume 8
```

**输出示例**
```
Volume set successfully
```

---

#### get-max-volume - 获取最大音量

**语法**
```bash
audio_tool get-max-volume --volume-type <VOLUME_TYPE>
```

**参数说明**
- `--volume-type`: 音量类型（同 get-volume）

**示例**
```bash
# 获取媒体最大音量
audio_tool get-max-volume --volume-type MEDIA
```

**输出示例**
```
Max Volume: 15
```

---

#### get-mute - 获取静音状态

**语法**
```bash
audio_tool get-mute --volume-type <VOLUME_TYPE>
```

**参数说明**
- `--volume-type`: 音量类型（同 get-volume）

**示例**
```bash
# 获取媒体静音状态
audio_tool get-mute --volume-type MEDIA
```

**输出示例**
```
Mute status: Unmuted
```

---

#### set-mute - 设置静音状态

**语法**
```bash
audio_tool set-mute --volume-type <VOLUME_TYPE> --mute <true|false>
```

**参数说明**
- `--volume-type`: 音量类型（同 get-volume）
- `--mute`: 静音状态，true 表示静音，false 表示取消静音

**示例**
```bash
# 静音媒体
audio_tool set-mute --volume-type MEDIA --mute true

# 取消媒体静音
audio_tool set-mute --volume-type MEDIA --mute false
```

**输出示例**
```
Mute status set successfully
```

---

### 3. 设备管理命令

#### get-devices - 获取设备列表

**语法**
```bash
audio_tool get-devices [--device-type <DEVICE_TYPE>]
```

**参数说明**
- `--device-type`: 设备类型，可选参数
  - input: 输入设备
  - output: 输出设备
  - all: 所有设备（默认）

**示例**
```bash
# 获取所有设备
audio_tool get-devices

# 仅获取输入设备
audio_tool get-devices --device-type input

# 仅获取输出设备
audio_tool get-devices --device-type output
```

**输出示例**
```
Input Devices (2):
  [0] Type: MIC, Name: Built-in Microphone
  [1] Type: USB_HEADSET, Name: USB Headset
Output Devices (2):
  [0] Type: SPEAKER, Name: Built-in Speaker
  [1] Type: BLUETOOTH_A2DP, Name: Bluetooth Headset
```

---

### 4. 麦克风管理命令

#### get-mic-mute - 获取麦克风静音状态

**语法**
```bash
audio_tool get-mic-mute
```

**示例**
```bash
audio_tool get-mic-mute
```

**输出示例**
```
Microphone mute status: Unmuted
```

---

#### set-mic-mute - 设置麦克风静音状态

**语法**
```bash
audio_tool set-mic-mute --mute <true|false>
```

**参数说明**
- `--mute`: 静音状态，true 表示静音，false 表示取消静音

**示例**
```bash
# 静音麦克风
audio_tool set-mic-mute --mute true

# 取消麦克风静音
audio_tool set-mic-mute --mute false
```

**输出示例**
```
Microphone mute status set successfully
```

---

## 使用场景示例

### 场景1: 调试音频问题

当应用音频播放出现问题时，可以通过以下命令排查：

```bash
# 1. 检查当前音量设置
audio_tool get-volume --volume-type MEDIA

# 2. 检查是否静音
audio_tool get-mute --volume-type MEDIA

# 3. 检查输出设备
audio_tool get-devices --device-type output

# 4. 如果静音，取消静音
audio_tool set-mute --volume-type MEDIA --mute false

# 5. 设置合适的音量
audio_tool set-volume --volume-type MEDIA --volume 10
```

### 场景2: 测试音频设备切换

```bash
# 1. 查看所有音频设备
audio_tool get-devices

# 2. 记录设备列表，然后插入/移除设备

# 3. 再次查看设备列表
audio_tool get-devices

# 4. 对比设备列表变化
```

### 场景3: 自动化测试脚本

```bash
#!/bin/bash

# 测试音量设置功能
echo "Testing volume control..."

# 设置音量
audio_tool set-volume --volume-type MEDIA --volume 10
if [ $? -eq 0 ]; then
    echo "✓ Set volume succeeded"
else
    echo "✗ Set volume failed"
fi

# 读取音量
VOLUME=$(audio_tool get-volume --volume-type MEDIA | grep "Volume:" | awk '{print $2}')
if [ "$VOLUME" == "10" ]; then
    echo "✓ Get volume succeeded"
else
    echo "✗ Get volume failed"
fi

# 测试静音功能
audio_tool set-mute --volume-type MEDIA --mute true
IS_MUTE=$(audio_tool get-mute --volume-type MEDIA | grep "Mute status:" | awk '{print $3}')
if [ "$IS_MUTE" == "Muted" ]; then
    echo "✓ Set mute succeeded"
else
    echo "✗ Set mute failed"
fi
```

---

## 返回值说明

- 0: 命令执行成功
- 1: 命令执行失败（参数错误、权限不足等）

---

## 注意事项

1. **权限要求**
   - 部分命令需要系统权限或 root 权限
   - 普通应用无法修改系统音量设置

2. **音量范围**
   - 音量范围：0-15
   - 设置超出范围的音量会被自动调整到有效范围

3. **设备热插拔**
   - 设备列表会实时更新
   - 插拔设备后建议重新查询设备列表

4. **错误处理**
   - 参数错误会返回错误提示
   - 权限不足会返回权限错误
   - 建议先检查返回值再处理输出

---

## 错误处理

### 常见错误码及解决方法

| 错误信息 | 原因 | 解决方法 |
|---------|------|---------|
| Error: --volume-type parameter is required | 缺少必需参数 | 添加 --volume-type 参数 |
| Error: Invalid volume type: XXX | 音量类型无效 | 使用有效的音量类型 |
| Error: Failed to get volume | 获取音量失败 | 检查系统服务状态 |
| Error: Failed to set volume, error code: XXX | 设置音量失败 | 检查权限和参数 |
| Error: --mute parameter is required | 缺少静音参数 | 添加 --mute 参数 |

### 调试建议

1. 使用 `audio_tool help` 查看命令格式
2. 检查参数拼写和格式
3. 确认当前用户权限
4. 检查音频服务是否正常运行

---

## 技术实现

### 架构设计

audio_tool 采用模块化设计：
- `audio_op.h/cpp`: 操作基类和注册机制
- `audio_op_help.cpp`: 帮助命令实现
- `audio_op_volume.cpp`: 音量管理命令实现
- `audio_op_device.cpp`: 设备管理命令实现
- `audio_op_mic.cpp`: 麦克风管理命令实现

### 扩展新命令

参考现有命令实现，添加新命令需要：
1. 在对应的 `audio_op_*.cpp` 中实现命令处理函数
2. 在 `VolumeRegister()` / `DeviceRegister()` / `MicRegister()` 中注册命令
3. 在 `audio_tool.h` 中声明注册函数
4. 更新 README 文档

---

## 版本历史

- v1.0 (2026-03-10)
  - 初始版本
  - 支持音量管理（5个命令）
  - 支持设备管理（1个命令）
  - 支持麦克风管理（2个命令）

---

## 许可证

Copyright (c) 2026 Huawei Device Co., Ltd.  
Licensed under the Apache License, Version 2.0
