# audio_cli 使用说明

## 概述

`audio_cli` 是 OpenHarmony 音频框架的命令行工具，提供音频流状态查询、音量管理、设备管理等功能。

## 编译与安装

### 编译
```bash
./build.sh --product-name <product_name> --build-target audio_cli
```

### 安装位置
编译后，可执行文件将安装到系统镜像的 `/bin/audio_cli`。

## 命令列表

### 流状态查询

#### is-stream-active
检查指定音频流是否处于活跃状态。

**语法：**
```bash
audio_cli is-stream-active <volumeType>
```

**参数：**
- `volumeType` - 音量类型
  - `0` - VOICE_CALL（通话）
  - `1` - MUSIC（音乐）
  - `2` - RING（铃声）

**示例：**
```bash
# 检查音乐流是否活跃
audio_cli is-stream-active 1
# 输出：active 或 inactive
```

---

### 音量管理

#### set-volume
设置指定音量类型的音量值。

**语法：**
```bash
audio_cli set-volume <volumeType> <volume> [uid]
```

**参数：**
- `volumeType` - 音量类型
  - `0` - VOICE_CALL
  - `1` - MUSIC
  - `2` - RING
  - `3` - ALARM
  - `4` - ACCESSIBILITY
  - `5` - NOTIFICATION
  - `6` - BLUETOOTH_SCO
  - `7` - ENFORCED_AUDIBLE
  - `8` - DTMF
  - `9` - WAKEUP
  - `10` - VOICE_COMMUNICATION
  - `11` - VOICE_ASSISTANT
  - `12` - ULTRASONIC
- `volume` - 音量值（0-15）
- `uid` - 用户ID（可选，默认为0）

**示例：**
```bash
# 设置音乐音量为10
audio_cli set-volume 1 10

# 为特定用户设置音量
audio_cli set-volume 1 10 1001
```

---

#### get-volume
获取指定音量类型的当前音量值。

**语法：**
```bash
audio_cli get-volume <volumeType>
```

**参数：**
- `volumeType` - 音量类型（同 set-volume）

**示例：**
```bash
# 获取音乐音量
audio_cli get-volume 1
# 输出：volume=10
```

---

#### set-mute
设置指定音量类型的静音状态。

**语法：**
```bash
audio_cli set-mute <volumeType> <mute>
```

**参数：**
- `volumeType` - 音量类型（同 set-volume）
- `mute` - 静音状态
  - `0` - 取消静音
  - `1` - 静音

**示例：**
```bash
# 静音音乐流
audio_cli set-mute 1 1

# 取消静音
audio_cli set-mute 1 0
```

---

#### get-mute
获取指定音量类型的静音状态。

**语法：**
```bash
audio_cli get-mute <volumeType>
```

**参数：**
- `volumeType` - 音量类型（同 set-volume）

**示例：**
```bash
# 获取音乐流静音状态
audio_cli get-mute 1
# 输出：mute=1 或 mute=0
```

---

#### set-max-volume
设置指定音量类型的最大音量值。

**语法：**
```bash
audio_cli set-max-volume <volumeType> <maxVolume>
```

**参数：**
- `volumeType` - 音量类型（同 set-volume）
- `maxVolume` - 最大音量值

**示例：**
```bash
# 设置音乐流最大音量为15
audio_cli set-max-volume 1 15
```

---

#### get-max-volume
获取指定音量类型的最大音量值。

**语法：**
```bash
audio_cli get-max-volume <volumeType>
```

**参数：**
- `volumeType` - 音量类型（同 set-volume）

**示例：**
```bash
# 获取音乐流最大音量
audio_cli get-max-volume 1
# 输出：max_volume=15
```

---

#### set-min-volume
设置指定音量类型的最小音量值。

**语法：**
```bash
audio_cli set-min-volume <volumeType> <minVolume>
```

**参数：**
- `volumeType` - 音量类型（同 set-volume）
- `minVolume` - 最小音量值

**示例：**
```bash
# 设置音乐流最小音量为0
audio_cli set-min-volume 1 0
```

---

#### get-min-volume
获取指定音量类型的最小音量值。

**语法：**
```bash
audio_cli get-min-volume <volumeType>
```

**参数：**
- `volumeType` - 音量类型（同 set-volume）

**示例：**
```bash
# 获取音乐流最小音量
audio_cli get-min-volume 1
# 输出：min_volume=0
```

---

### 设备管理

#### get-devices
获取指定类型的音频设备列表。

**语法：**
```bash
audio_cli get-devices <deviceFlag>
```

**参数：**
- `deviceFlag` - 设备类型标志
  - `0` - NONE（无）
  - `1` - OUTPUT（输出设备）
  - `2` - INPUT（输入设备）
  - `3` - ALL（所有设备）
  - `4` - DISTRIBUTED_OUTPUT（分布式输出设备）
  - `8` - DISTRIBUTED_INPUT（分布式输入设备）
  - `12` - ALL_DISTRIBUTED（所有分布式设备）
  - `15` - ALL_L_D（所有本地和分布式设备）

**示例：**
```bash
# 获取所有输出设备
audio_cli get-devices 1

# 获取所有输入设备
audio_cli get-devices 2

# 获取所有设备
audio_cli get-devices 3
```

**输出示例：**
```
device_count=2
[0]
  device_id=1
  device_type=SPEAKER
  device_role=OUTPUT
  device_name=built-in speaker
  mac_address=
[1]
  device_id=3
  device_type=WIRED_HEADSET
  device_role=OUTPUT
  device_name=wired headset
  mac_address=00:11:22:33:44:55
```

---

#### get-selected-device-info
获取指定进程的选中设备信息。

**语法：**
```bash
audio_cli get-selected-device-info <uid> <pid> <streamType>
```

**参数：**
- `uid` - 用户ID
- `pid` - 进程ID
- `streamType` - 流类型

**示例：**
```bash
# 获取指定进程的选中设备信息
audio_cli get-selected-device-info 1001 12345 1
# 输出：device_info=...
```

---

## 使用场景示例

### 场景1：调整系统音量
```bash
# 查看当前音乐音量
audio_cli get-volume 1

# 设置音乐音量为8
audio_cli set-volume 1 8

# 静音铃声
audio_cli set-mute 2 1
```

### 场景2：查看音频设备
```bash
# 列出所有输出设备
audio_cli get-devices 1

# 列出所有输入设备
audio_cli get-devices 2

# 列出所有设备（包括分布式设备）
audio_cli get-devices 15
```

### 场景3：监控音频流状态
```bash
# 检查通话流是否活跃
audio_cli is-stream-active 0

# 检查音乐流是否活跃
audio_cli is-stream-active 1
```

### 场景4：设置音量范围
```bash
# 设置音乐流音量范围
audio_cli set-min-volume 1 0
audio_cli set-max-volume 1 15

# 查看音量范围
audio_cli get-min-volume 1
audio_cli get-max-volume 1
```

---

## 返回值

- `0` - 命令执行成功
- `1` - 命令执行失败或参数错误

---

## 注意事项

1. 执行音量设置和设备管理操作可能需要相应的权限。
2. 音量值范围通常为 0-15，具体范围可能因设备而异。
3. 设备类型和音量类型的枚举值可能随系统版本更新而变化。
4. 分布式设备功能需要系统支持分布式音频。
5. 某些操作可能需要音频服务正在运行。

---

## 错误处理

当命令执行失败时，工具会输出错误信息到标准错误流（stderr），例如：

```
Failed to set volume, error: 6800101
```

错误码定义在 `audio_errors.h` 中：
- `6800101` - ERROR_INVALID_PARAM（无效参数）
- `6800102` - ERROR_NO_MEMORY（内存不足）
- `6800103` - ERROR_ILLEGAL_STATE（非法状态）
- `6800104` - ERROR_UNSUPPORTED（不支持的操作）
- `6800105` - ERROR_TIMEOUT（超时）
- `6800201` - ERROR_STREAM_LIMIT（流数量限制）
- `6800301` - ERROR_SYSTEM（系统错误）

---

## 技术支持

如有问题或建议，请联系 OpenHarmony 多媒体团队。
