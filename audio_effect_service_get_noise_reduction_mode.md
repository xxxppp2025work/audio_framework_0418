# AudioEffectService::GetNoiseReductionMode 调用逻辑解读

本文档解读的目标函数位于：

- [audio_effect_service.cpp](/C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/src/audio_effect_service.cpp)

对应函数：

- `AudioEffectService::GetNoiseReductionMode`

## 1. 函数定义

函数签名如下：

```cpp
int32_t AudioEffectService::GetNoiseReductionMode(
    int32_t clientUid,
    const std::shared_ptr<AudioDeviceDescriptor> &device,
    NoiseReductionMode &mode)
```

入参含义：

- `clientUid`
  当前查询的应用 uid
- `device`
  当前录音使用的输入设备
- `mode`
  输出参数，返回查到的降噪档位

## 2. 整体职责

这个函数的职责非常单一：

- 校验参数是否合法
- 校验设备是否属于支持降噪的输入设备
- 加载并查询内存中的降噪模式记录
- 如果有记录则返回记录值
- 如果没有记录则返回默认档位

它本质上是一个“按 uid + device 查询配置记录”的接口。

## 3. 调用流程

### 3.1 校验 `clientUid`

代码：

```cpp
CHECK_AND_RETURN_RET_LOG(clientUid >= 0, ERR_INVALID_PARAM, "Invalid clientUid");
```

含义：

- 只接受 `clientUid >= 0`
- 如果 uid 非法，直接返回 `ERR_INVALID_PARAM`

### 3.2 校验输入设备是否合法

代码：

```cpp
CHECK_AND_RETURN_RET_LOG(IsSupportedNoiseReductionInputDevice(device),
    ERR_INVALID_PARAM, "Invalid input device");
```

这里依赖的辅助函数位于同文件前部：

```cpp
bool IsSupportedNoiseReductionInputDevice(const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    return device != nullptr && IsSupportedNoiseReductionInputDevice(*device);
}
```

最终规则由另一个重载实现：

```cpp
bool IsSupportedNoiseReductionInputDevice(const AudioDeviceDescriptor &device)
{
    return device.deviceRole_ == INPUT_DEVICE && device.deviceType_ == DEVICE_TYPE_MIC &&
        IsLocalNetworkId(device.networkId_);
}
```

也就是说，当前只有下面这类设备允许查降噪模式：

- 输入设备
- 设备类型为 MIC
- 本机设备

本机判断使用：

```cpp
bool IsLocalNetworkId(const std::string &networkId)
{
    return networkId.empty() || networkId == LOCAL_NETWORK_ID || networkId == LEGACY_LOCAL_NETWORK_ID;
}
```

所以如果传入：

- 非 MIC
- 外设
- 分布式远端设备
- 空指针

都会直接返回 `ERR_INVALID_PARAM`

### 3.3 加锁保护共享状态

代码：

```cpp
std::lock_guard<std::mutex> lock(noiseReductionMutex_);
```

含义：

- 降噪模式记录和 capability 记录都属于共享状态
- 查询前需要先持有 `noiseReductionMutex_`
- 这样能保证并发访问时不会读到不一致状态

### 3.4 确保数据已经从持久化加载到内存

代码：

```cpp
EnsureNoiseReductionDataLoadedLocked();
```

含义：

- 如果当前进程启动后还没有把降噪配置从持久化介质加载到内存
- 这里会先做一次加载
- 之后查询走内存 map，不是每次直接查数据库/设置服务

所以这个函数的工作模式是：

1. 首次查询时先加载
2. 后续查询直接读内存缓存

### 3.5 构造 key 查询模式记录

核心代码：

```cpp
auto it = noiseReductionModeRecordMap_.find(BuildNoiseReductionRecordKey(clientUid, *device));
```

#### 设备 key 的构造

```cpp
std::string BuildNoiseReductionDeviceKey(const AudioDeviceDescriptor &device)
{
    std::ostringstream keyBuilder;
    keyBuilder << static_cast<int32_t>(device.deviceType_) << "." << device.macAddress_ << "." << device.networkId_;
    return keyBuilder.str();
}
```

#### 记录 key 的构造

```cpp
std::string BuildNoiseReductionRecordKey(int32_t uid, const AudioDeviceDescriptor &device)
{
    return std::to_string(uid) + "," + BuildNoiseReductionDeviceKey(device);
}
```

所以实际查表维度是：

- `uid`
- `deviceType`
- `macAddress`
- `networkId`

这表示降噪设置是按“应用 + 具体设备”隔离保存的。

带来的效果是：

- 同一个设备上，不同应用的设置互不影响
- 同一个应用在不同设备上的设置也互不影响

### 3.6 没有记录时返回默认档位

代码：

```cpp
if (it == noiseReductionModeRecordMap_.end()) {
    mode = NOISE_REDUCTION_MODE_FIDELITY;
    return SUCCESS;
}
```

这一步非常关键：

- 没查到记录不算失败
- 直接返回 `SUCCESS`
- 同时把输出参数 `mode` 设为默认档位

当前默认档位是：

- `NOISE_REDUCTION_MODE_FIDELITY`

所以调用方收到成功结果，并不代表用户一定手动设置过档位，也可能只是：

- 当前没有历史配置
- 系统给了默认档位

### 3.7 查到记录时直接返回记录值

代码：

```cpp
mode = it->second;
return SUCCESS;
```

这里没有额外逻辑，直接把 map 里的值返回。

## 4. 这个函数不负责什么

`GetNoiseReductionMode` 只负责“查记录”，不负责以下逻辑：

- 不负责权限校验
- 不负责判断当前 LIVE 流是否正在运行
- 不负责 LIVE winner 仲裁
- 不负责引擎下发
- 不负责 capability 更新

这些逻辑分别在其他位置处理：

- 权限校验：
  - [audio_policy_server.cpp](/C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/service/service_main/src/audio_policy_server.cpp)
- LIVE 重评估：
  - `EvaluateLiveNoiseReductionMode`
- 引擎下发：
  - `TryApplyNoiseReductionModeToEngineLocked`
- capability 更新：
  - `UpdateDeviceNoiseReductionCapability`

## 5. 与 SetNoiseReductionMode 的关系

`SetNoiseReductionMode` 和 `GetNoiseReductionMode` 是一对配套接口：

### SetNoiseReductionMode 做的事

- 校验模式是否合法
- 校验设备是否合法
- 写入 `noiseReductionModeRecordMap_`
- 持久化
- 满足条件时下发给引擎

### GetNoiseReductionMode 做的事

- 读取 `noiseReductionModeRecordMap_`
- 没有记录时返回默认值

所以可以把这两个接口理解成：

- `SetNoiseReductionMode`：写配置
- `GetNoiseReductionMode`：读配置

## 6. 一个典型调用链

以 JS 页面调用为例：

1. 页面拿到当前 LIVE 流信息
2. 取出：
   - `clientUid`
   - `deviceDescriptors[0]`
3. 调用：

```ts
effectManager.getNoiseReductionMode(clientUid, device)
```

4. 经过 NAPI、client manager、IPC 后，最终落到：

```cpp
AudioEffectService::GetNoiseReductionMode(...)
```

5. 返回结果有两种情况：

- 查到历史记录  
  返回历史设置值

- 查不到历史记录  
  返回默认值 `FIDELITY`

## 7. 关键结论

`AudioEffectService::GetNoiseReductionMode` 的核心逻辑可以总结成一句话：

**在保证“uid 合法、设备是本机 MIC”的前提下，按“uid + device”查配置记录；有记录返回记录值，没有记录返回默认档位 `FIDELITY`。**

## 8. 建议如何调试

如果你想验证这个函数是否按预期工作，建议重点看这几类输入：

### 场景一：首次查询

- 输入一个合法 uid
- 输入一个本机 MIC 设备
- 之前未设置过档位

预期：

- 返回 `SUCCESS`
- `mode == NOISE_REDUCTION_MODE_FIDELITY`

### 场景二：设置后查询

- 先调用 `SetNoiseReductionMode`
- 再对同一个 `uid + device` 调 `GetNoiseReductionMode`

预期：

- 返回 `SUCCESS`
- `mode` 等于刚刚设置的值

### 场景三：非法设备

- 输入非 MIC
- 输入远端设备
- 输入空指针

预期：

- 返回 `ERR_INVALID_PARAM`

### 场景四：不同 uid 查询同一个设备

- A 应用设置了纯净人声
- B 应用未设置

预期：

- A 查到 `PURE_VOCALS`
- B 查到默认值 `FIDELITY`

