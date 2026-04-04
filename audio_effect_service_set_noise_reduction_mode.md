# AudioEffectService::SetNoiseReductionMode 调用逻辑解读

本文档解读的目标函数位于：

- [audio_effect_service.cpp](/C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/src/audio_effect_service.cpp)

对应函数：

- `AudioEffectService::SetNoiseReductionMode`

## 1. 函数定义

函数签名如下：

```cpp
int32_t AudioEffectService::SetNoiseReductionMode(
    int32_t clientUid,
    const std::shared_ptr<AudioDeviceDescriptor> &device,
    NoiseReductionMode mode)
```

入参含义：

- `clientUid`
  当前设置降噪模式的应用 uid
- `device`
  当前录音使用的输入设备
- `mode`
  要设置的降噪档位

## 2. 整体职责

这个函数的职责可以概括成一句话：

**校验“谁、在哪个设备上、设置什么模式”是否合法，然后把配置记录保存下来，并在满足条件时下发给音频引擎。**

相比 `GetNoiseReductionMode`，它是一个“写配置 + 条件下发”的接口。

## 3. 调用流程

### 3.1 校验 `clientUid`

代码：

```cpp
CHECK_AND_RETURN_RET_LOG(clientUid >= 0, ERR_INVALID_PARAM, "Invalid clientUid");
```

含义：

- `clientUid` 必须是非负数
- 非法则直接返回 `ERR_INVALID_PARAM`

### 3.2 校验设备是否合法

代码：

```cpp
CHECK_AND_RETURN_RET_LOG(IsSupportedNoiseReductionInputDevice(device),
    ERR_INVALID_PARAM, "Invalid input device");
```

当前支持的设备条件：

- `device != nullptr`
- `deviceRole_ == INPUT_DEVICE`
- `deviceType_ == DEVICE_TYPE_MIC`
- `networkId_` 必须属于本机

也就是说当前只允许：

- 本机 MIC

### 3.3 校验模式是否合法

代码：

```cpp
CHECK_AND_RETURN_RET_LOG(IsValidNoiseReductionMode(mode), ERR_INVALID_PARAM, "Invalid mode");
```

当前仓库里，合法模式只有两档：

- `NOISE_REDUCTION_MODE_FIDELITY`
- `NOISE_REDUCTION_MODE_PURE_VOCALS`

非法模式直接返回 `ERR_INVALID_PARAM`

### 3.4 加锁保护共享状态

代码：

```cpp
std::lock_guard<std::mutex> lock(noiseReductionMutex_);
```

说明：

- 后续涉及内存中的记录 map、winner 状态、capability 等共享状态
- 必须在锁保护下读写

### 3.5 确保降噪数据已加载

代码：

```cpp
EnsureNoiseReductionDataLoadedLocked();
```

含义：

- 首次调用前，内存里可能还没有加载降噪记录
- 这里先把持久化数据加载到内存缓存

### 3.6 计算当前设备 key

代码：

```cpp
std::string deviceKey = BuildNoiseReductionDeviceKey(*device);
```

设备 key 的组成方式是：

```cpp
deviceType + "." + macAddress + "." + networkId
```

它代表“一个具体设备”。

### 3.7 查询该设备支持的降噪模式

代码：

```cpp
std::vector<NoiseReductionMode> supportedModes = GetSupportedNoiseReductionModesLocked(deviceKey);
CHECK_AND_RETURN_RET_LOG(ContainsNoiseReductionMode(supportedModes, mode), ERR_INVALID_PARAM,
    "Mode is not supported by input device");
```

含义：

- 不是所有设备都一定支持所有模式
- 当前设备 capability 决定最终可设置的模式集合
- 如果设置模式不在 capability 内，则返回 `ERR_INVALID_PARAM`

注意：

- capability 可能来自默认模式列表
- 也可能来自外设或系统同步过来的实际支持列表

### 3.8 按 `uid + device` 写入模式记录

代码：

```cpp
noiseReductionModeRecordMap_[BuildNoiseReductionRecordKey(clientUid, *device)] = mode;
PersistNoiseReductionModesLocked();
```

这里的 key 构造方式是：

```cpp
uid + "," + deviceKey
```

所以记录维度仍然是：

- 应用 uid
- 具体设备

这意味着：

- 同一设备上，不同应用设置互不覆盖
- 同一应用在不同设备上的设置也彼此独立

写入后还会立即持久化。

### 3.9 如果当前设置对象正好是 LIVE winner，则同步更新 winner 状态

代码：

```cpp
if (isLiveWinnerValid_ && liveWinnerUid_ == clientUid && liveWinnerDeviceKey_ == deviceKey) {
    liveWinnerMode_ = mode;
}
```

含义：

- 如果当前系统已经有一个 LIVE winner
- 并且这次设置的 uid 和 device 正好就是当前 winner
- 那就先把 `liveWinnerMode_` 内存状态同步改掉

这一步只是更新 winner 的内存状态，还没有决定要不要下发给引擎。

### 3.10 判断这次设置是否应该立刻下发给引擎

代码：

```cpp
if (!ShouldApplyRequestedNoiseReductionModeLocked(clientUid, *device)) {
    return SUCCESS;
}
```

这里依赖的函数：

```cpp
bool AudioEffectService::ShouldApplyRequestedNoiseReductionModeLocked(
    int32_t clientUid, const AudioDeviceDescriptor &device) const
{
    if (!isLiveWinnerValid_) {
        return true;
    }
    return liveWinnerUid_ == clientUid && liveWinnerDeviceKey_ == BuildNoiseReductionDeviceKey(device);
}
```

含义：

- 如果当前没有 LIVE winner，任何合法设置都允许直接下发
- 如果当前有 LIVE winner，则只有：
  - 设置者 uid 等于 winner uid
  - 设置设备等于 winner device

才允许下发

否则：

- 只保存记录
- 不触发引擎切换
- 返回 `SUCCESS`

这一点非常重要，它实现了：

**“非 winner 的设置可以记住，但不能抢占当前 LIVE winner 的实际生效模式。”**

### 3.11 真正下发到引擎

代码：

```cpp
isLiveNoiseReductionApplied_ = true;
TryApplyNoiseReductionModeToEngineLocked(mode, device->deviceType_);
return SUCCESS;
```

这里做了两件事：

1. 标记当前已经有 LIVE 降噪模式生效
2. 调用 `TryApplyNoiseReductionModeToEngineLocked()` 真实下发

当前两档模式在引擎侧的映射：

```cpp
if (mode == NOISE_REDUCTION_MODE_PURE_VOCALS) {
    property.enhanceProp = "PURE_VOCALS";
} else {
    property.enhanceProp = "FIDELITY";
}
```

所以最终引擎只会收到：

- `PURE_VOCALS`
- `FIDELITY`

## 4. 这个函数做完后，最终可能出现的结果

### 结果一：返回错误

可能原因：

- uid 非法
- 设备非法
- 模式非法
- 模式不在设备支持列表中

这时返回：

- `ERR_INVALID_PARAM`

### 结果二：返回成功，但只保存记录，不下发引擎

发生条件：

- 当前存在 LIVE winner
- 本次设置的 uid 或 device 不属于 winner

这时：

- 配置会写入 `noiseReductionModeRecordMap_`
- 但不会立即影响引擎当前生效状态

### 结果三：返回成功，并立即下发引擎

发生条件：

- 当前没有 LIVE winner
- 或本次设置对象正好是 LIVE winner

这时：

- 配置写入记录
- 状态持久化
- 引擎立即切换到对应模式

## 5. 与 GetNoiseReductionMode 的关系

### SetNoiseReductionMode

- 负责写配置
- 负责持久化
- 负责在满足条件时下发引擎

### GetNoiseReductionMode

- 负责读配置
- 如果没记录，返回默认档位 `FIDELITY`

所以这两个接口合起来就是：

- `SetNoiseReductionMode`：写
- `GetNoiseReductionMode`：读

## 6. 与 EvaluateLiveNoiseReductionMode 的关系

`SetNoiseReductionMode` 并不负责重新选 winner。

winner 的重评估逻辑在：

- `EvaluateLiveNoiseReductionMode`

所以调用关系是：

- `SetNoiseReductionMode` 负责设置和条件生效
- `EvaluateLiveNoiseReductionMode` 负责在录音状态变化时重新确定“谁应该生效”

这两者共同组成：

- 用户设置维度
- 运行时仲裁维度

## 7. 典型场景举例

### 场景一：只有一个 LIVE 流

调用：

```cpp
SetNoiseReductionMode(uidA, mic, PURE_VOCALS)
```

结果：

- 写入记录
- 持久化
- 立即下发 `PURE_VOCALS`

### 场景二：A、B 同时 LIVE，B 是 winner

调用：

```cpp
SetNoiseReductionMode(uidA, mic, PURE_VOCALS)
```

结果：

- A 的记录会被保存
- 但不会立即覆盖 B 当前生效模式

后续如果 B 停流，`EvaluateLiveNoiseReductionMode` 重评估后，A 才可能成为新 winner 并生效。

### 场景三：设置模式不被设备支持

如果 capability 只允许：

- `FIDELITY`
- `PURE_VOCALS`

而调用方传了一个设备不支持的模式，则直接失败，不会写记录，也不会下发。

## 8. 关键结论

`AudioEffectService::SetNoiseReductionMode` 的核心逻辑可以总结为：

**先校验“uid、设备、模式、设备 capability”是否有效，再按“uid + device”写入降噪配置；最后只有在当前没有 LIVE winner，或者设置对象正好就是 LIVE winner 时，才会把模式立即下发给音频引擎。**

