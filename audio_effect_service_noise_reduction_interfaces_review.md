# AudioEffectService 降噪接口评审文档

## 1. 评审范围

本文评审以下 6 个降噪相关接口及其调用链：

- `setNoiseReductionMode`
- `getNoiseReductionMode`
- `getSupportedNoiseReductionModes`
- `updateDeviceNoiseReductionCapability`
- `onNoiseReductionSettingChange`
- `offNoiseReductionSettingChange`

对应代码位置：

- NAPI 层
  - [napi_audio_effect_manager.cpp](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp)
  - [napi_audio_effect_manager.h](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.h)
- 服务端实现
  - [audio_effect_service.cpp](C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/src/audio_effect_service.cpp)
  - [audio_effect_service.h](C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/include/audio_effect_service.h)
- 类型声明
  - [@ohos.multimedia.audio.d.ts](C:/code/multimedia_audio_framework_zhibo/@ohos.multimedia.audio.d.ts)

## 2. 接口职责总览

这 6 个接口可以分成三类：

1. 模式配置接口
- `setNoiseReductionMode`
- `getNoiseReductionMode`

2. 设备能力接口
- `getSupportedNoiseReductionModes`
- `updateDeviceNoiseReductionCapability`

3. 设置变更通知接口
- `onNoiseReductionSettingChange`
- `offNoiseReductionSettingChange`

它们之间的关系是：

- `setNoiseReductionMode` 负责按 `uid + device` 记录当前降噪模式，并在满足条件时把配置下发到 HAL。
- `getNoiseReductionMode` 负责查询当前 `uid + device` 的已记录模式。
- `getSupportedNoiseReductionModes` 负责查询某个设备支持的模式列表。
- `updateDeviceNoiseReductionCapability` 负责刷新某个设备的能力集合，并在必要时修正已有记录。
- `on/offNoiseReductionSettingChange` 负责在 NAPI 层维护回调注册表，并在 `setNoiseReductionMode` 成功后向对应设备回调推送配置动作。

## 3. NAPI 层接口解读

### 3.1 `setNoiseReductionMode`

对应实现：
- [napi_audio_effect_manager.cpp](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp#L376)

参数校验顺序：

1. `argc == 3`
2. `GetParamWithSync` 成功拿到 `NapiAudioEffectMgr`
3. `clientUid` 是有效非负整数
4. `device` 可被解析成 `AudioDeviceDescriptor`
5. `noiseReductionMode` 是合法枚举值

调用逻辑：

- 参数校验通过后，调用 `audioEffectMngr_->SetNoiseReductionMode(clientUid, device, mode)`
- 调用成功后，NAPI 层会执行 `NotifyNoiseReductionSettingChange(...)`

评审关注点：

- 这是同步接口，返回值为 `void`
- 成功后立即在 NAPI 层触发 JS 回调通知，不是由服务端异步主动推送
- 回调通知依据的是“设备 key 匹配”，不是 `uid` 维度

### 3.2 `getNoiseReductionMode`

对应实现：
- [napi_audio_effect_manager.cpp](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp#L411)

参数校验顺序：

1. `argc == 2`
2. manager unwrap 成功
3. `clientUid` 合法
4. `device` 合法

调用逻辑：

- 调用 `audioEffectMngr_->GetNoiseReductionMode(clientUid, device, mode)`
- 将返回的 `mode` 同步写入 `result`

评审关注点：

- 这是同步接口，返回 `NoiseReductionMode`
- 返回的是“记录值”，不是 HAL 当前实际工作状态

### 3.3 `getSupportedNoiseReductionModes`

对应实现：
- [napi_audio_effect_manager.cpp](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp#L440)

参数校验顺序：

1. `argc == 1`
2. manager unwrap 成功
3. `device` 合法

调用逻辑：

- 调用 `audioEffectMngr_->GetSupportedNoiseReductionModes(device, modes)`
- 将返回的模式列表构造成 JS 数组

评审关注点：

- 返回的是当前设备支持的全部档位
- 支持列表来自 capability map，若没有设备特定 capability，则回退为默认模式列表

### 3.4 `updateDeviceNoiseReductionCapability`

对应实现：
- [napi_audio_effect_manager.cpp](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp#L466)

参数校验顺序：

1. `argc == 1`
2. manager unwrap 成功
3. `capability` 对象合法
4. `capability.device` 可被解析
5. `supportedModes` 是数组，长度在合法范围内，且元素是合法模式

调用逻辑：

- 调用 `audioEffectMngr_->UpdateDeviceNoiseReductionCapability(capability)`

评审关注点：

- NAPI 层已经提前约束了 `supportedModes` 不能为空、且不能包含非法枚举
- 服务端仍会再做一次 `NormalizeNoiseReductionModes`

### 3.5 `onNoiseReductionSettingChange`

对应实现：
- [napi_audio_effect_manager.cpp](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp#L487)

调用逻辑：

1. 校验 `argc == 2`
2. 校验 `device` 合法
3. 校验 `callback` 是函数
4. 创建 `napi_ref`
5. 使用 `deviceKey` 作为注册维度缓存到 `noiseReductionCallbackList_`
6. 若同一设备、同一回调已存在，则忽略重复订阅

评审关注点：

- 回调注册维度是 `deviceKey`
- 没有跨进程注册逻辑，纯 NAPI 本地维护
- 重复订阅有去重

### 3.6 `offNoiseReductionSettingChange`

对应实现：
- [napi_audio_effect_manager.cpp](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp#L525)

调用逻辑：

1. 允许 1 或 2 个参数
2. 第一个参数必须是 `device`
3. 第二个参数可选，若传则必须是函数
4. 若只传 `device`，移除该设备下全部回调
5. 若传 `device + callback`，只移除指定回调

评审关注点：

- 取消订阅粒度合理，支持“全删”和“定点删”
- 仍然基于 `deviceKey` 做匹配

## 4. 服务端接口解读

### 4.1 `AudioEffectService::SetNoiseReductionMode`

对应实现：
- [audio_effect_service.cpp](C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/src/audio_effect_service.cpp#L1267)

核心逻辑：

1. 校验 `clientUid`
2. 校验 `device` 必须是本地输入 MIC
3. 校验 `mode` 合法
4. 加锁 `noiseReductionMutex_`
5. 首次访问时加载持久化记录
6. 读取该设备支持模式列表
7. 校验当前模式是否被该设备支持
8. 以 `uid + deviceKey` 为 key 记录模式
9. 持久化记录
10. 若当前请求命中 live winner，则同步更新 `liveWinnerMode_`
11. 若当前请求不该立即生效，则只记录并返回
12. 若应该立即生效，则通过 `TryApplyNoiseReductionModeToHalLocked()` 下发到 HAL

评审关注点：

- 成功返回不代表一定已经立即生效到 HAL
- 生效条件取决于 `ShouldApplyRequestedNoiseReductionModeLocked()`
- 当前实现下发的是 `live_effect_enable=NRON/VOICE`

### 4.2 `AudioEffectService::GetNoiseReductionMode`

对应实现：
- [audio_effect_service.cpp](C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/src/audio_effect_service.cpp#L1293)

核心逻辑：

1. 校验 `clientUid`
2. 校验设备必须是支持的本地 MIC
3. 加锁并确保数据已加载
4. 在 `noiseReductionModeRecordMap_` 里按 `uid + deviceKey` 查询
5. 若没有记录，则回退到 `NOISE_REDUCTION_MODE_FIDELITY`

评审关注点：

- 返回的是记录值，不读取 HAL 实际参数
- 默认值策略固定为 `FIDELITY`

### 4.3 `AudioEffectService::GetSupportedNoiseReductionModes`

对应实现：
- [audio_effect_service.cpp](C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/src/audio_effect_service.cpp#L1310)

核心逻辑：

1. 校验设备必须是支持的本地 MIC
2. 加锁并确保数据已加载
3. 查 capability map
4. 若 capability 不存在，则返回默认两档：
   - `FIDELITY`
   - `PURE_VOCALS`

评审关注点：

- 返回值依赖 capability map 是否有该设备记录
- 未更新能力前，行为是“默认全支持”

### 4.4 `AudioEffectService::UpdateDeviceNoiseReductionCapability`

对应实现：
- [audio_effect_service.cpp](C:/code/multimedia_audio_framework_zhibo/services/audio_policy/server/domain/effect/src/audio_effect_service.cpp#L1321)

核心逻辑：

1. 校验设备必须是支持的本地 MIC
2. 复制 `supportedModes`
3. `NormalizeNoiseReductionModes()`：
   - 去除非法模式
   - 排序
   - 去重
4. 若规范化后为空，则返回失败
5. 更新 `noiseReductionCapabilityMap_`
6. 持久化 capability
7. 扫描该设备已有的模式记录
8. 若已有记录中的模式不再被 capability 支持，则回退为 `FIDELITY`
9. 如果发生回退，重新持久化模式记录

评审关注点：

- 这是能力收敛入口，会影响已有配置记录
- capability 变化可能改变 `getSupportedNoiseReductionModes()` 返回值
- capability 不只影响未来的 `set`，也会修正过去的已记录值

## 5. 设置变更回调机制

### 5.1 触发点

触发函数：
- [NotifyNoiseReductionSettingChange](C:/code/multimedia_audio_framework_zhibo/frameworks/js/napi/audiomanager/napi_audio_effect_manager.cpp#L254)

触发时机：

- 仅在 `SetNoiseReductionMode` NAPI 调用成功后触发

回调内容：

- `device`
- `noiseReductionMode`
- `appName`

当前 `appName` 行为：

- 由 NAPI 层直接写入，当前实现通常为空字符串

### 5.2 限制

- 这是 NAPI 层本地回调，不是服务端事件总线
- 只有当前进程内、当前 manager 对象维护的回调列表会收到通知
- `getNoiseReductionMode`、`updateDeviceNoiseReductionCapability` 不会触发该回调

## 6. 关键数据结构

### 6.1 记录维度

模式记录：

- key: `uid + "," + deviceKey`
- value: `NoiseReductionMode`

设备 key：

- `deviceType + "." + macAddress + "." + networkId`

### 6.2 capability 维度

能力记录：

- key: `deviceKey`
- value: `vector<NoiseReductionMode>`

### 6.3 回调注册维度

回调注册：

- key: `deviceKey`
- value: callback ref list

## 7. 风险与关注点

### 7.1 接口语义风险

- `getNoiseReductionMode` 返回的是配置值，不是 HAL 当前生效值
- `setNoiseReductionMode` 成功时不一定即时下发 HAL

### 7.2 配置与能力耦合

- `updateDeviceNoiseReductionCapability` 会回退已有记录，这一点若没有产品对齐，容易引发“用户设置被改写”的认知偏差

### 7.3 回调机制局限

- 设置变更回调只在本进程 NAPI 层维护
- 若未来需要跨进程或系统级通知，这套机制不够

### 7.4 参数校验边界

- NAPI 已限制 capability 的 `supportedModes` 数组长度和元素合法性
- 服务端再次做规范化，双层校验是合理的，但需要注意两层行为是否保持一致

## 8. 已有测试覆盖与建议补充

当前 UT 已覆盖：

- LIVE winner 选择与切换
- 本地 MIC 限制
- `Set -> Get` 基本链路
- capability 更新后支持列表变化
- capability 更新后记录回退
- 空 capability / 规范化后空 capability 失败

建议继续补充：

1. `onNoiseReductionSettingChange` 重复订阅去重
2. `offNoiseReductionSettingChange(device)` 全量移除
3. `offNoiseReductionSettingChange(device, callback)` 定向移除
4. `setNoiseReductionMode` 成功但 `ShouldApplyRequestedNoiseReductionModeLocked() == false` 时，验证回调仍会触发
5. `getSupportedNoiseReductionModes` 在 capability 未更新前的默认返回值验证

## 9. 评审结论

这 6 个接口整体设计是闭环的：

- `set/get` 负责模式配置
- `getSupported/updateCapability` 负责设备能力
- `on/off` 负责前端订阅与反馈

从代码职责划分看，NAPI 层、服务层、持久化层的边界比较清晰。

最值得在评审会上明确确认的点有两个：

1. `getNoiseReductionMode` 是否只需要返回“记录值”
2. `updateDeviceNoiseReductionCapability` 主动回退已记录模式是否符合产品预期
