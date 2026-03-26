# 唤醒流程定位能力改造评审文档

## 1. 需求目标
- 支持 `SOURCE_TYPE_WAKEUP` 在 FWK 阶段的可观测性增强。
- 在流程关键点写入阶段码（`stageCode`）。
- 流程失败时写入 `wakeupResult` 与 `errorCode` 字段。
- 满足两类定位场景：
  - 场景一：一级唤醒成功后到小艺首包答复前。
  - 场景二：首包答复后持续拾音阶段。

## 2. 方案概述
- 在 **Native FWK**（`AudioCapturer`）增加 wakeup 专用阶段日志，覆盖 `create/start` 入口、成功、失败路径。
- 在 **NAPI FWK 边界**（`NapiAudioCapturer`）增加 “HAP -> FWK” 与 “FWK -> HAP” 日志，补齐跨边界可追踪点。
- 失败统一携带：
  - `wakeupResult=1`
  - `errorCode=<具体错误码>`

## 3. 阶段码定义
### Native (`AudioCapturer`)
- `1101`：create 进入 framework
- `1102`：create 成功
- `1103`：create 失败
- `1201`：start 进入 framework
- `1202`：start 成功
- `1203`：start 失败

### NAPI (`NapiAudioCapturer`)
- `1001`：create 从 HAP 进入 framework
- `1002`：create 从 framework 返回 HAP 前（成功）
- `1003`：create 从 framework 返回 HAP 前（失败）
- `1204`：start 从 HAP 进入 framework
- `1205`：start 从 framework 返回 HAP 前（成功）
- `1206`：start 从 framework 返回 HAP 前（失败）

## 4. 代码变更清单
- `frameworks/native/audiocapturer/src/audio_capturer.cpp`
  - 新增 wakeup 阶段日志函数：`WriteWakeupFlowLog`
  - `AudioCapturer::CreateCapturer`：新增 create 入口/成功/失败日志
  - `AudioCapturerPrivate::StartImpl`：新增 start 入口/成功/失败日志，覆盖非法状态、切流中、中断激活失败、底层启动失败分支
- `frameworks/js/napi/audiocapturer/napi_audio_capturer.cpp`
  - 新增 NAPI 边界日志函数：`WriteWakeupNapiFlowLog`
  - `CreateAudioCapturerWrapper`：新增 create 入/出 framework 日志
  - `Start`：新增 start 入 framework 与出 framework 日志
- `frameworks/js/napi/audiocapturer/napi_audio_capturer.h`
  - 异步上下文字段初始化，避免日志读取未初始化状态

## 5. 日志格式（关键字段）
- Native：`WakeupFlow stageCode=... wakeupResult=... errorCode=... sourceType=... sessionId=...`
- NAPI：`WakeupNapiFlow stageCode=... wakeupResult=... errorCode=... sourceType=...`

## 6. 风险与回归建议
- 风险：日志量增加（仅 `SOURCE_TYPE_WAKEUP` 生效，影响可控）。
- 建议回归：
  - wakeup create 成功/失败路径
  - wakeup start 成功/失败路径
  - 非 wakeup 流类型行为不变
  - 异步 `start` Promise 成功/失败回调前日志完整性
