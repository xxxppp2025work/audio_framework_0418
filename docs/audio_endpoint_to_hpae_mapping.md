# AudioEndpoint 到 HPAE 对照表

## 1. 审计结论

本次对 `services/audio_service/server/src/audio_endpoint.cpp` 中实际实现的
`AudioEndpointInner::` 方法做了全量审计。

审计结论不是“AudioEndpoint 的所有代码段都已经迁移到 HPAE”，而是：

1. 低时延播放输出侧的核心 MMAP / DSP 写数 / 定时调度 / 维测 / span 更新逻辑，已经主要迁移到 HPAE。
2. 迁移后的核心承接文件不是单个文件，而是被拆分到了多个 HPAE 组件：
   - `services/audio_engine/node/include/hpae_fast_sink_output_node.h`
   - `services/audio_engine/node/src/hpae_fast_sink_output_node.cpp`
   - `services/audio_engine/manager/include/hpae_fast_renderer_manager.h`
   - `services/audio_engine/manager/src/hpae_fast_renderer_manager.cpp`
   - `services/audio_engine/node/src/hpae_sink_input_node.cpp`
   - `services/audio_engine/node/src/hpae_audio_format_converter_node.cpp`
   - `services/audio_engine/node/src/hpae_gain_node.cpp`
   - `services/audio_engine/node/src/hpae_mixer_node.cpp`
   - `services/audio_service/server/include/hpae_renderer_stream_impl.h`
   - `services/audio_service/server/src/hpae_renderer_stream_impl.cpp`
   - `services/audio_service/server/src/renderer_in_server.cpp`
   - `services/audio_service/client/src/renderer_in_client.cpp`
   - `services/audio_service/client/src/renderer_in_client_public.cpp`
3. `AudioEndpoint` 中与录制、inner-cap、dup stream、capture inject、多 client process list 聚合、record workloop 等强耦合的代码，没有整体搬进当前 low-latency HPAE 播放路径。
4. 如果目标是“完全下线 AudioEndpoint 播放侧实现”，当前代码状态仍未满足，还需要继续迁移或明确保留 legacy 边界。

为便于阅读，下表按“职责域”分组。对于多个方法完全属于同一子功能、且当前结论完全一致的，放在同一行说明。

状态说明：

- `已迁移`：当前 HPAE 中已有明确承接实现。
- `部分迁移`：核心意图已迁，但不是 1:1 搬运，或部分细节仍保留在 legacy。
- `未迁移`：当前 low-latency HPAE 播放路径中没有等价承接。
- `不在本次范围`：录制/捕获/inject/dup 等不属于当前“低时延播放归一到 HPAE”主线。

## 2. 设备输出与 MMAP 时序相关方法

| AudioEndpoint 方法 | 当前 HPAE 承接位置 | 状态 | 说明 |
| --- | --- | --- | --- |
| `ConfigOutputPoint` | `HpaeFastRendererManager::InitSinkInner` + `HpaeFastSinkOutputNode::RenderSinkInit` + `InitSinkVolume` + `InitDumpFile` | 部分迁移 | 打开 sink、准备 MMAP、初始化 volume、PCM dump 已迁；`AudioEndpoint` 里的 endpoint 级状态机没有 1:1 迁入。 |
| `GetFastSink` | `HpaeFastSinkOutputNode::GetRenderSinkInstance` | 已迁移 | 负责获取 fast render sink。 |
| `InitSinkAttr` | `HpaeFastRendererManager::InitSinkInner` | 已迁移 | `IAudioSinkAttr` 在 manager 中组装。 |
| `GetAdapterBufferInfo` | `HpaeFastSinkOutputNode::GetAdapterBufferInfo` | 已迁移 | 通过 `GetMmapBufferInfo()` 获取 fd / span / total / byteSize。 |
| `InitTransBuffer` | `HpaeFastSinkOutputNode::InitTransBuffer` | 已迁移 | 已按 DSP/MMAP span 大小重建中转 buffer。 |
| `PrepareDeviceBuffer` | `HpaeFastSinkOutputNode::PrepareDeviceBuffer` | 已迁移 | 负责创建 `OHAudioBuffer`、初始化 trans buffer。 |
| `InitAudiobuffer` | `HpaeFastSinkOutputNode::InitAudiobuffer` | 已迁移 | 负责初始化本地 `OHAudioBuffer` 状态。 |
| `ReSyncPosition` | `HpaeFastSinkOutputNode::ReSyncPosition` | 已迁移 | 已接 `GetMmapHandlePosition()` 与本地位置模型重同步。 |
| `GetDeviceHandleInfo` | `HpaeFastSinkOutputNode::GetDeviceHandleInfo` | 已迁移 | 已直接调用 sink `GetMmapHandlePosition()`。 |
| `GetPredictNextReadTime` | `HpaeFastSinkOutputNode::GetPredictNextReadTime` | 已迁移 | 使用 `LinearPosTimeModel` 预测。 |
| `PrepareNextLoop` | `HpaeFastSinkOutputNode::PrepareNextLoop` | 已迁移 | 已更新 `CurWriteFrame/CurReadFrame`，并计算下一次唤醒时间。 |
| `CheckWakeUpTime` | `HpaeFastSinkOutputNode::CheckWakeUpTime` | 已迁移 | 同步了 wakeup 修正。 |
| `CheckTimeAndBufferReady` | `HpaeFastSinkOutputNode::CheckTimeAndBufferReady` | 已迁移 | 已有 wakeup cost 检查和 buffer-ready 检查。 |
| `AsyncGetPosTime` | `HpaeFastSinkOutputNode::AsyncGetPosTime` | 已迁移 | 保留了异步位置更新时间线程。 |
| `StartThread` | `HpaeSignalProcessThread` + `HpaeFastSinkOutputNode::AsyncGetPosTime` | 部分迁移 | `AudioEndpoint` 的 workloop 线程被替换成 manager 驱动的 signal process thread。 |
| `EndpointWorkLoopFuc` | `HpaeSignalProcessThread -> HpaeFastRendererManager::Process -> HpaeFastSinkOutputNode::DoProcess` | 部分迁移 | workloop 已迁为 HPAE 架构，但不再沿用 endpoint 自己的 process list 驱动。 |
| `KeepWorkloopRunning` | `HpaeFastRendererManager::IsRunning` + `HpaeFastSinkOutputNode::CheckIfSuspend` | 部分迁移 | 核心“是否继续跑”逻辑改成 manager/sink 双层判断。 |
| `StartDevice` | `HpaeFastRendererManager::StartRenderSink` + `HpaeFastSinkOutputNode::RenderSinkStart` | 部分迁移 | 设备启动迁入，但 endpoint 状态机细节没有原样保留。 |
| `DelayStopDevice` | `HpaeFastSinkOutputNode::CheckIfSuspend` / `timeoutStopCount_` | 部分迁移 | 当前是 sink output 的 suspend/timeout 策略，不是原 endpoint 延迟停设备的完整实现。 |
| `StopDevice` | `HpaeFastRendererManager::StopOutputNode` + `HpaeFastSinkOutputNode::RenderSinkStop/RenderSinkDeInit` | 部分迁移 | 设备停止和 deinit 已迁入。 |
| `HandleStartDeviceFailed` | 无明确等价实现 | 未迁移 | 当前 fast manager 初始化失败直接回调错误，没有保留原 endpoint 的失败收口逻辑。 |
| `UpdateVirtualDeviceHandleInfo` | 无明确等价实现 | 未迁移 | 当前 fast sink output 没有这层“虚拟设备 handle”补偿接口。 |

## 3. 低时延写数、时序、jank、维测相关方法

| AudioEndpoint 方法 | 当前 HPAE 承接位置 | 状态 | 说明 |
| --- | --- | --- | --- |
| `ProcessToEndpointDataHandle` | `HpaeSinkInputNode` + `HpaeAudioFormatConverterNode` + `HpaeGainNode` + `HpaeMixerNode` + `HpaeFastSinkOutputNode::WriteToDeviceBuffer` | 部分迁移 | 旧方法里的“取数据/混音/音量/格式转换/写设备”被拆散到 HPAE node graph。 |
| `ProcessData` | `HpaeAudioFormatConverterNode` + `HpaeGainNode` + `HpaeMixerNode` | 部分迁移 | 算法责任迁入 node graph，但不再是 endpoint 中央函数。 |
| `GetAllReadyProcessData` | `HpaeSinkInputNode::DoProcess` 上游节点拉取 | 部分迁移 | 功能形态改变，不再维护 endpoint 的 process list。 |
| `GetAllReadyProcessDataSub` | 同上 | 部分迁移 | 同上。 |
| `CalculateVolume` | `HpaeGainNode` / `RendererInServer` / stream volume 链路 | 部分迁移 | 音量不再在 endpoint 集中计算。 |
| `ConstructEnforcedToneVolume` | 无明确等价实现 | 未迁移 | 当前 fast HPAE 路径未看到这段强制 tone volume 逻辑。 |
| `SetupMoveCallback` | `HpaeManager::HandleMoveSinkInput` + `RendererInServer::RefreshServerBufferForSpanSizeUpdate` | 部分迁移 | move 的 callback 链存在，但不再在 endpoint 中按老方式处理。 |
| `CheckAllBufferReady` | `HpaeFastSinkOutputNode::CheckAllBufferReady` | 部分迁移 | 只保留了 sink 级 ready 时序判断；旧 endpoint 里逐 process 检查、standby 检查没有完整迁入。 |
| `WaitAllProcessReady` | 无明确等价实现 | 未迁移 | 当前 HPAE sink output 没有旧 endpoint 的 process-ready 等待逻辑。 |
| `CheckJank` | `HpaeFastSinkOutputNode::CheckJank` | 已迁移 | 已按 `AudioEndpointInner::CheckJank` 思路对齐。 |
| `CheckSyncInfo` | `HpaeFastSinkOutputNode::CheckSyncInfo` | 已迁移 | 同步帧关系检查已迁入。 |
| `RecordCheckSyncInfo` | 无明确等价实现 | 未迁移 | 录制侧同步检查没有迁入当前播放输出路径。 |
| `WriteToProcessBuffers` | `RendererInServer` / `RendererInClientInner` buffer 链 | 部分迁移 | server/client buffer 写入职责移到 stream/server/client 链路，不在 sink output。 |
| `ReadFromEndpoint` | 无明确等价实现 | 不在本次范围 | 这是从 endpoint 读数据的录制/回读侧逻辑。 |
| `RecordEndpointWorkLoopFuc` | 无明确等价实现 | 不在本次范围 | 录制 workloop 未迁入当前播放 HPAE fast path。 |

## 4. sink 属性、状态、维测相关方法

| AudioEndpoint 方法 | 当前 HPAE 承接位置 | 状态 | 说明 |
| --- | --- | --- | --- |
| `SetVolume(AudioStreamType, float)` | `HpaeFastSinkOutputNode::InitSinkVolume` | 部分迁移 | 初始化 volume 已补齐；但 endpoint 对外 `SetVolume` 形式没有 1:1 暴露。 |
| `ZeroVolumeCheck` | `HpaeFastSinkOutputNode::ZeroVolumeCheck` | 部分迁移 | 已迁入，但当前只对 fast playback 直接相关状态生效。 |
| `HandleZeroVolumeStartEvent` | `HpaeFastSinkOutputNode::HandleZeroVolumeStartEvent` | 已迁移 | 非零数据恢复时自启动底层 sink。 |
| `HandleZeroVolumeStopEvent` | `HpaeFastSinkOutputNode::HandleZeroVolumeStopEvent` | 已迁移 | 零音量持续 4s 后停止底层 sink，但保持 HPAE 主循环继续检测恢复。 |
| `ResetZeroVolumeState` | `HpaeFastSinkOutputNode::ResetZeroVolumeState` | 已迁移 | 与 zero-volume 状态机一起迁入。 |
| `CheckUpdateState` | 无明确等价实现 | 未迁移 | 当前 fast sink output 无独立同名接口，但已在写 DSP 前内联补齐最大振幅统计逻辑。 |
| `GetMaxAmplitude` | `HpaeFastSinkOutputNode::GetMaxAmplitude` + `HpaeFastRendererManager::GetMaxAmplitude` + `HpaeManager::GetMaxAmplitude` + `AudioService::GetMaxAmplitude` fallback | 已迁移 | HPAE fast playback 已能返回最大振幅。 |
| `InitLatencyMeasurement` / `DeinitLatencyMeasurement` | `HpaeFastSinkOutputNode::InitLatencyMeasurement` / `DeinitLatencyMeasurement` | 已迁移 | playback latency measurement 已迁入 sink output。 |
| `CheckPlaySignal` | `HpaeFastSinkOutputNode::CheckPlaySignal` | 已迁移 | 通过写 DSP 前的最终 buffer 做 signal detect。 |
| `CheckRecordSignal` | 无明确等价实现 | 不在本次范围 | record 侧未迁入当前播放 fast path。 |
| `WriteMuteDataSysEvent` | `RendererInServer::WriteMuteDataSysEvent` + `HpaeFastSinkOutputNode::UpdateSilentState` | 部分迁移 | server 侧静音上报仍在；最终 DSP 输出侧也已补最终 buffer 的静音状态判断。 |
| `IsInvalidBuffer` | `RendererInServer::IsInvalidBuffer` | 部分迁移 | 同类检查保留在 server 侧，不在 sink output。 |
| `ReportDataToResSched` | `RendererInServer::ReportDataToResSched` | 部分迁移 | 当前 HPAE 播放路径已有 server 侧 ResSched 上报；最终输出侧目前只补静音状态判断，不重复上报。 |
| `ProcessUpdateAppsUidForPlayback` | `HpaeFastRendererManager::UpdateAppsUid` + `HpaeFastSinkOutputNode::UpdateAppsUid` | 部分迁移 | app uid 更新有承接；当前还补齐了 `keepRunning` 向 sink output 的透传。 |
| `ProcessUpdateAppsUidForRecord` | 无明确等价实现 | 不在本次范围 | 录制侧未迁。 |
| `BindCore` | `HpaeFastSinkOutputNode::BindCore` | 已迁移 | 在 HPAE fast workloop 所在线程内完成绑核。 |
| `GetStatus` | `HpaeFastSinkOutputNode::GetSinkState` / manager `IsRunning` | 部分迁移 | 状态被拆到 sink output 与 manager。 |
| `UpdateEndpointStatus` | 无明确等价实现 | 未迁移 | 当前没有完整 endpointStatus 状态机。 |
| `GetStatusStr` | 无明确等价实现 | 未迁移 | 调试状态串没有对应迁移。 |
| `IsEndpointUltraFast` | 无明确等价实现 | 未迁移 | 当前 low-latency->HPAE 只覆盖 fast/voip fast，不包含 endpoint ultra fast 特化。 |

## 5. stream / server-client buffer / move-span 相关方法

| AudioEndpoint 方法 | 当前 HPAE 承接位置 | 状态 | 说明 |
| --- | --- | --- | --- |
| `GetPreferBufferInfo` | `HpaeFastSinkOutputNode::GetSpanSizeInFrame` + `RendererInServer::ConfigServerBuffer` | 部分迁移 | buffer 偏好信息被拆到 sink output 与 server buffer。 |
| `LinkProcessStream` | `RendererInServer::Init` + `HpaeAdapterManager::CreateRendererStream` + `HpaeRendererStreamImpl::InitParams` + `HpaeFastRendererManager::CreateStream` | 部分迁移 | 建流路径已变成 RendererInServer/HPAE manager。 |
| `LinkProcessStreamExt` | 同上 | 部分迁移 | 已拆入新的 CreateStream/manager node map。 |
| `UnlinkProcessStream` | `RendererInServer::Release` + `HpaeFastRendererManager::DestroyStream` | 部分迁移 | 释放链路存在，但不再是 endpoint process-list 移除。 |
| `AddProcessStreamToList` | `HpaeFastRendererManager::sinkInputNodeMap_` / `converterNodeMap_` / `gainNodeMap_` | 部分迁移 | 旧 list 模式改成 HPAE node map。 |
| `OnStart` | `RendererInServer::Start` + `HpaeRendererStreamImpl::Start` + `HpaeFastRendererManager::Start` | 已迁移 | 已通过 server/stream/manager 链承接。 |
| `OnPause` | `RendererInServer::Pause` + `HpaeRendererStreamImpl::Pause` + `HpaeFastRendererManager::Pause` | 已迁移 | 同上。 |
| `OnStreamMute` | `RendererInServer::SetMute` / manager `SetMute` | 部分迁移 | mute 能力存在，但不再以 endpoint 为中心。 |
| `CheckAudioHapticsSync` | `RendererInClientInner::SetAudioHapticsSyncId` / server-client 链路 | 部分迁移 | 相关链路还在，但未迁入 fast sink output。 |
| `StopByRestore` | `RendererInServer::StopByRestore` 风格逻辑未见于 fast sink output | 未迁移 | 当前 HPAE fast sink output 无对应恢复停流接口。 |
| `NotifyStreamChange` | `HpaeFastRendererManager::NotifyStreamChangeToSink` + `HpaeFastSinkOutputNode::NotifyStreamChangeToSink` | 已迁移 | sink stream change 通知已承接。 |
| `GetLinkedProcessCount` | `HpaeFastRendererManager::sinkInputNodeMap_` | 部分迁移 | 语义可由 map size 等价表达，但当前无完全同名接口。 |

## 6. move-stream / span-size 相关结论

| AudioEndpoint 相关行为 | 当前 HPAE 承接位置 | 状态 | 说明 |
| --- | --- | --- | --- |
| move 后重新确认 sink span | `HpaeFastSinkOutputNode::RefreshSpanSize` | 已迁移 | 已从 sink `GetMmapBufferInfo()` 重新取 span。 |
| output span 回写 input node | `HpaeFastRendererManager::AddSingleNodeToSink` + `AdjustFrameLen` | 已迁移 | 已补齐回写。 |
| stream span 状态更新 | `HpaeRendererStreamImpl::UpdateSpanSize` | 已迁移 | 已更新 `spanSizeInFrame_` / `minBufferSize_` / ring buffer。 |
| server buffer 重同步 | `RendererInServer::RefreshServerBufferForSpanSizeUpdate` | 已迁移 | 当前通过重建 server shared buffer 完成。 |
| client shared buffer 重同步 | `RendererInClientInner::InitSharedBuffer` / `InitCallbackBuffer` | 已迁移 | 已通过 `UPDATE_SPANSIZE` 回调承接。 |

## 7. inner-cap / dup / inject / record 相关方法

这些方法当前没有迁进“低时延播放归一到 HPAE”主线，仍然主要属于 legacy `AudioEndpoint` 范畴，或属于其他独立功能：

| AudioEndpoint 方法 | 当前结论 | 说明 |
| --- | --- | --- |
| `ShouldInnerCap` | 未迁移 | inner-cap 判断仍依赖 endpoint/process list。 |
| `GetInnerCapConfig` | 未迁移 | dup/inner-cap 配置未迁入当前 fast sink output。 |
| `InitDupStream` | 未迁移 | dup playback 仍走 legacy 逻辑。 |
| `InitDupBuffer` | 未迁移 | 同上。 |
| `EnableFastInnerCap` | 未迁移 | 同上。 |
| `DisableFastInnerCap()` | 未迁移 | 同上。 |
| `DisableFastInnerCap(int32_t)` | 未迁移 | 同上。 |
| `HandleDisableFastCap` | 未迁移 | 同上。 |
| `MixToDupStream` | 未迁移 | dup 流混音未迁入 HPAE fast sink。 |
| `ProcessToDupStream` | 未迁移 | 同上。 |
| `CreateDupBufferInner` | 未迁移 | 同上。 |
| `WriteDupBufferInnerForCallbackModeInner` | 未迁移 | 同上。 |
| `WriteDupBufferInnerForWriteModeInner` | 未迁移 | 同上。 |
| `WriteDupBufferInner` | 未迁移 | 同上。 |
| `IsDupRenderCallbackMode` | 未迁移 | dup 侧辅助逻辑未迁。 |
| `IsDualStream` | 未迁移 | dup/dual 相关判断未迁。 |
| `AddCaptureInjector` | 未迁移 | capture inject 不在当前 low-latency 播放迁移范围。 |
| `RemoveCaptureInjector` | 未迁移 | 同上。 |
| `PeekRendererInjectData` | 未迁移 | 同上。 |
| `ConvertDataFormat` | 未迁移 | 这里是 inject/peek 特化转换，不是 playback fast sink 那条转换链。 |
| `MixRendererAndCaptureData` | 未迁移 | inject 场景未迁。 |
| `CreateAndCfgLimiter` | 未迁移 | inject/mix limiter 未迁。 |
| `LimitMixData` | 未迁移 | 同上。 |
| `InjectToCaptureDataProc` | 未迁移 | 同上。 |
| `ConfigInputPoint` | 不在本次范围 | 录制输入点逻辑。 |
| `GetFastSource` | 不在本次范围 | 录制输入点逻辑。 |
| `InitSourceAttr` | 不在本次范围 | 录制输入点逻辑。 |
| `RecordReSyncPosition` | 不在本次范围 | record 侧。 |
| `GetPredictNextWriteTime` | 不在本次范围 | record 侧。 |
| `RecordPrepareNextLoop` | 不在本次范围 | record 侧。 |
| `RecordCheckSyncInfo` | 不在本次范围 | record 侧。 |
| `RecordEndpointWorkLoopFuc` | 不在本次范围 | record 侧。 |
| `ReadFromEndpoint` | 不在本次范围 | 从 endpoint 读数据的路径。 |

## 8. 逐行块检查后的补充结论

几个最关键的“不是单方法 1:1 映射，而是代码块被拆散”的位置如下：

### 8.1 `ConfigOutputPoint`

旧代码中的这几个代码块，已拆散到 HPAE：

1. 获取 fast sink
   - 现在在 `HpaeFastSinkOutputNode::GetRenderSinkInstance`
2. sink `Init`
   - 现在在 `HpaeFastSinkOutputNode::RenderSinkInit`
3. MMAP buffer 初始化
   - 现在在 `HpaeFastSinkOutputNode::PrepareDeviceBuffer`
4. sink volume 初始化
   - 现在在 `HpaeFastSinkOutputNode::InitSinkVolume`
5. PCM dump 初始化
   - 现在在 `HpaeFastSinkOutputNode::InitDumpFile`
6. bind-core
   - 现在在 `HpaeFastSinkOutputNode::BindCore`
7. playback latency measurement
   - 现在在 `HpaeFastSinkOutputNode::InitLatencyMeasurement` / `CheckPlaySignal`
8. zero-volume 检测停启
   - 现在在 `HpaeFastSinkOutputNode::ZeroVolumeCheck`
9. 最大振幅统计
   - 现在在 `HpaeFastSinkOutputNode::GetMaxAmplitude`，并通过 HPAE manager 聚合

### 8.2 `ProcessToEndpointDataHandle`

旧代码中“聚合所有 process 数据 -> 做音量/格式/混音 -> 写设备”的一整段，不再集中在单个函数里，而是拆成了 HPAE graph：

1. `HpaeSinkInputNode`
   - 向客户端/stream 拉数据
2. `HpaeAudioFormatConverterNode`
   - 做格式转换
3. `HpaeGainNode`
   - 做增益/音量处理
4. `HpaeMixerNode`
   - 做多流混音
5. `HpaeFastSinkOutputNode`
   - 写 MMAP / DSP buffer

这说明这里是“架构替换”，不是“逐行平移”。

### 8.3 `PrepareNextLoop`

旧代码中的以下行为，当前已经明确同步到 HPAE：

1. 计算 `nextHandlePos`
2. 计算 `wakeUpTime`
3. 更新 `dstAudioBuffer_` 的 `CurWriteFrame`
4. 更新 `dstAudioBuffer_` 的 `CurReadFrame`
5. workloop 尾部按 `wakeUpTime` 睡眠

### 8.4 `WriteToDeviceBuffer`

旧代码中的维测与 dump，当前在 HPAE 已补齐：

1. `VolumeTools::DfxOperation()`
   - trace 数值
   - 连续有声/无声日志
2. `DumpFileUtil::WriteDumpFile()`
   - dump 实际写给 DSP 的 PCM

## 9. 最终结论

如果问题是：

“历史的 `AudioEndpoint`，现在在 HPAE 里面主要变成了哪些文件？”

答案是：

1. 设备输出/MMAP 时序核心：
   - `hpae_fast_sink_output_node.h/.cpp`
2. 通路管理与 workloop 驱动：
   - `hpae_fast_renderer_manager.h/.cpp`
3. 上游取流、格式转换、增益、混音：
   - `hpae_sink_input_node.cpp`
   - `hpae_audio_format_converter_node.cpp`
   - `hpae_gain_node.cpp`
   - `hpae_mixer_node.cpp`
4. server/client stream 与 shared buffer 同步：
   - `hpae_renderer_stream_impl.h/.cpp`
   - `renderer_in_server.cpp`
   - `renderer_in_client.cpp`
   - `renderer_in_client_public.cpp`

如果问题是：

“AudioEndpoint 的所有代码段，是否已经都迁移到 HPAE？”

答案是：

不是。

当前只完成了“低时延播放输出主链”的核心迁移；`AudioEndpoint` 里大量 legacy 功能块仍未迁入当前 HPAE fast playback 路径，尤其是：

- record/input 侧
- inner-cap / dup stream
- capture inject
- endpoint 级 process list 聚合
- 若干 res-sched / endpoint 状态机 辅助逻辑

因此，当前应把“AudioEndpoint -> HPAE”的状态定义为：

- `播放低时延输出核心链路已迁移`
- `AudioEndpoint 全量代码未迁完`

## 10. Trace 点位迁移对照

### 10.1 播放端 Trace 点位

`AudioEndpoint` 中的关键 trace 点位已迁移到 `HpaeFastSinkOutputNode`：

| AudioEndpoint Trace | HPAE Trace | 状态 |
| --- | --- | --- |
| `AudioEndpoint::loop_trace wakeT: curT:` | `HpaeFastSinkOutputNode::loop_trace wakeT: curT:` | 已迁移 |
| `AudioEndpoint::ReSyncPosition` | `HpaeFastSinkOutputNode::ReSyncPosition` | 已迁移 |
| `AudioEndpoint::WriteDstBuffer=>curWritePos` | `HpaeFastSinkOutputNode::WriteDstBuffer=>curWritePos` | 已迁移 |
| `AudioEndpoint::GetMmapHandlePosition` | `HpaeFastSinkOutputNode::GetMmapHandlePosition` | 已迁移 |
| `AudioEndpoint::GetDeviceHandleInfo frames=>` | `HpaeFastSinkOutputNode::GetDeviceHandleInfo frames=>` | 已迁移 |
| `AudioEndpoint::PrepareNextLoop nextHandlePos` | `HpaeFastSinkOutputNode::PrepareNextLoop nextHandlePos` | 已迁移 |
| `AudioEndpoint::GetPredictNextRead` | `HpaeFastSinkOutputNode::GetPredictNextRead` | 已迁移 |
| `AudioEndpoint::ProcessData` | `HpaeFastSinkOutputNode::DoProcess` | 已迁移 |
| `Sync: writeIndex: readIndex:` | `Sync: writeIndex: readIndex:` | 已迁移 |

### 10.2 录音端 Trace 点位

`AudioEndpoint` 录音侧 trace 点位已迁移到 `HpaeFastSourceInputNode`：

| AudioEndpoint Trace | HPAE Trace | 状态 |
| --- | --- | --- |
| `AudioEndpoint::ReadDstBuffer=<curReadPos` | `HpaeFastSourceInputNode::ReadSrcBuffer=<curReadPos` | 已迁移 |
| `AudioEndpoint::record_loop_trace wakeT: curT:` | `HpaeFastSourceInputNode::record_loop_trace wakeT: curT:` | 已迁移 |
| 录音 GetMmapHandlePosition | `HpaeFastSourceInputNode::GetMmapHandlePosition` | 已迁移 |
| 录音 GetDeviceHandleInfo | `HpaeFastSourceInputNode::GetDeviceHandleInfo frames=>` | 已迁移 |
| 录音 PrepareNextLoop | `HpaeFastSourceInputNode::PrepareNextLoop curReadPos` | 已迁移 |
| 录音 GetPredictNextWrite | `HpaeFastSourceInputNode::GetPredictNextWrite` | 已迁移 |
| 录音 ReSyncPosition | `HpaeFastSourceInputNode::ReSyncPosition` | 已迁移 |

### 10.3 Trace 使用说明

- HPAE trace 点位遵循 AudioEndpoint 的命名风格
- trace 名称包含类名和方法名，便于在 trace 分析工具中定位
- 关键帧位置和时间戳包含在 trace 名称中
- 使用 `Trace::End()` 手动结束 trace，标记 HDI IPC 调用等耗时操作
