# HpaeFastSinkOutputNode 设计说明

## 1. 文档目的

本文档只描述当前代码中的 `HpaeFastSinkOutputNode` 设计与职责，不再描述早期草稿中的理想架构。

当前代码对应文件：

- `services/audio_engine/node/include/hpae_fast_sink_output_node.h`
- `services/audio_engine/node/src/hpae_fast_sink_output_node.cpp`
- `services/audio_engine/manager/include/hpae_fast_renderer_manager.h`
- `services/audio_engine/manager/src/hpae_fast_renderer_manager.cpp`

## 2. 当前定位

`HpaeFastSinkOutputNode` 是 HPAE 低时延输出节点，当前由 `HpaeFastRendererManager` 持有并驱动。

它的定位不是普通 `HpaeSinkOutputNode` 的直接替代，而是面向 MMAP/共享内存输出的低时延专用 sink output node。

## 3. 当前关系图

当前代码中的真实关系如下：

```mermaid
flowchart LR
    A[HpaeFastRendererManager] --> B[HpaeFastSinkOutputNode]
    C[HpaeSinkInputNode] --> D[HpaeAudioFormatConverterNode]
    D --> E[HpaeGainNode]
    E --> F[HpaeMixerNode]
    F --> B
    B --> G[IAudioRenderSink]
    B --> H[OHAudioBuffer]
```

说明：

- `HpaeFastRendererManager` 负责线程和 session 管理
- 每个 session 拥有：
  - `HpaeSinkInputNode`
  - `HpaeAudioFormatConverterNode`
  - `HpaeGainNode`
- 多个 session 经过共享的 `HpaeMixerNode`
- `HpaeFastSinkOutputNode` 作为最终输出节点连接在 mixer 后面

## 4. 当前处理流程

### 4.1 初始化

`HpaeFastRendererManager::InitSinkInner()` 当前流程：

1. 根据 `HpaeSinkInfo` 组装 `HpaeNodeInfo`
2. 创建 `HpaeFastSinkOutputNode`
3. 设置 suspend timeout
4. 获取 render sink 实例
5. 组装 `IAudioSinkAttr`
6. `RenderSinkInit(attr)`
7. 创建 `HpaeMixerNode`
8. `sinkOutputNode_->Connect(mixerNode_)`

### 4.2 CreateStream

`HpaeFastRendererManager::CreateStream()` 当前流程：

1. `CheckStreamInfo(streamInfo)`
2. `CreateInputSession(streamInfo)`
3. `CreateFastNodes(nodeInfo)`
4. 建立 per-session node map
5. session 进入 `HPAE_SESSION_PREPARED`

### 4.3 Start

`HpaeFastRendererManager::Start(sessionId)` 当前流程：

1. session 置为 `HPAE_SESSION_RUNNING`
2. `ConnectInputCluster(sessionId)`
3. `SetSessionFade(sessionId, OPERATION_STARTED)`

### 4.4 DoProcess

`HpaeFastSinkOutputNode::DoProcess()` 当前流程：

1. 校验 `audioRendererSink_` 与 `dstAudioBuffer_`
2. `CheckIfSuspend()`
3. 必要时 `ReSyncPosition()`
4. `CheckTimeAndBufferReady()`
5. `GetRenderFrameDataInner(pcmBuffer)`
6. `WriteToDeviceBuffer(pcmBuffer, curWritePos)`
7. `CheckJank(curWritePos)`
8. `PrepareNextLoop(curWritePos, wakeUpTime)`
   - 更新 `dstAudioBuffer_` 的 `CurWriteFrame/CurReadFrame`
9. `CheckWakeUpTime(wakeUpTime)`
10. `ClockTime::AbsoluteSleep(wakeUpTime)`

维测补充：

- `WriteToDeviceBuffer()` 在把数据写入 `dstAudioBuffer_` 后，会调用 `VolumeTools::DfxOperation()`
- 这会复用 `AudioEndpoint` 之前的维测方式：
  - 通过 `Trace::Count(logUtilsTag_, minVolume)` 把送给 DSP 数据的数值打到 trace
  - 通过 `AudioLogUtils::ProcessVolumeData(...)` 输出连续有声音/无声音以及对应帧段统计
- 因此当前 fast sink output 已经可以直接证明“送给 DSP 的数据是什么样子”
- 同时也会复用 `DumpFileUtil` 增加 PCM dump：
  - `RenderSinkInit()` 后打开 `hpae_fast_sink_hdi_audio_*.pcm`
  - `WriteToDeviceBuffer()` 每次把真正写给 DSP 的数据追加写入 dump 文件
  - `RenderSinkDeInit()` / 析构时关闭 dump 文件
- 因此当前 fast sink output 已经可以直接证明“送给 DSP 的数据是什么样子”
- 此外当前已在最终输出侧补齐静音状态检测：
  - `UpdateSilentState()` 会对真正写给 DSP 的最终 buffer 做静音判断
  - 这意味着 HPAE fast sink output 现在可以直接观察“最终输出是否持续静音”
  - 但 `ResSched` 上报当前仍主要保留在 `RendererInServer` 侧

迁移重构注意点：

- `RenderSinkInit()` 不能只完成 `Init + PrepareDeviceBuffer`
- 还必须补齐 `AudioEndpoint::ConfigOutputPoint()` 里已有的 sink 属性初始化逻辑
- 当前已补齐的关键项包括：
  - sink volume 初始化
    - `VOIP_FAST` 读取共享 `STREAM_VOICE_CALL` 音量并下发给 sink
    - 普通 fast sink 显式下发 `1.0`
  - 播放线程 bind-core
    - `AudioEndpointInner::BindCore` 已迁到 `HpaeFastSinkOutputNode::BindCore`
  - 零音量检测停流/恢复
    - `ZeroVolumeCheck` / `HandleZeroVolumeStopEvent` / `HandleZeroVolumeStartEvent`
    - `keepRunning` 已从 stream 透传到 sink output，用于避免保活流被误停
    - 零音量停流只停止底层 sink，不中断 HPAE 主循环，便于后续非零数据自动恢复
    - 当前设备类型在 `RenderSinkInit()` 时缓存到 node 内部，`ZeroVolumeCheck()` 直接使用缓存值
    - 不再通过 `PolicyHandler` / binder 每 5ms 查询当前设备，避免跨 so 依赖和性能损耗
  - playback latency measurement
    - `InitLatencyMeasurement` / `CheckPlaySignal`
  - 最大振幅统计
    - `GetMaxAmplitude` 已迁到 `HpaeFastSinkOutputNode`，并通过 HPAE manager 聚合对外暴露
- 如果遗漏这类属性初始化，可能出现“送给 DSP 的 PCM 数据有声音，但设备实际无声”的表象问题

补充说明：

- `renderFrameData_` 是写入 MMAP/DSP buffer 前的中转 buffer
- 它不应该以构造时输入 `HpaeNodeInfo` 的原始 frame 大小固定
- 它应当与目标输出 span 大小一致
- 当前代码已改为在 `PrepareDeviceBuffer() -> InitTransBuffer()` 阶段，按 `dstSpanSizeInByte_` 重新分配

时序如下：

```mermaid
sequenceDiagram
    participant FRM as HpaeFastRendererManager
    participant FSO as HpaeFastSinkOutputNode
    participant SI as HpaeSinkInputNode
    participant SINK as IAudioRenderSink
    participant BUF as OHAudioBuffer

    FRM->>FSO: DoProcess()
    FSO->>FSO: CheckIfSuspend()
    FSO->>FSO: ReSyncPosition / CheckTimeAndBufferReady
    FSO->>SI: GetRenderFrameDataInner()
    SI-->>FSO: HpaePcmBuffer
    FSO->>SINK: GetMmapHandlePosition()
    FSO->>BUF: GetWriteBuffer(...)
    FSO->>BUF: SetCurWriteFrame(...)
    FSO->>BUF: SetCurReadFrame(...)
    FSO->>FSO: CheckJank()
    FSO->>FSO: PrepareNextLoop()
    FSO->>FSO: CheckWakeUpTime()
    FSO->>FSO: AbsoluteSleep(wakeUpTime)
```

### 4.5 MoveStream 时的 spanSize 刷新

当前代码中，`HpaeFastSinkOutputNode` 已支持在 move-stream 场景下刷新自身 spanSize。

入口在：

- `HpaeFastRendererManager::AddSingleNodeToSink()`

处理方式：

1. manager 调用 `sinkOutputNode_->RefreshSpanSize(isUpdated)`
2. `RefreshSpanSize()` 重新调用 `GetMmapBufferInfo()`
3. 若 `dstSpanSizeInframe_ / dstByteSizePerFrame_ / fd / syncInfoSize` 有变化
   - 更新 `GetNodeInfo().frameLen`
   - 更新 `readTimeModel_ / writeTimeModel_`
   - 重新创建 `OHAudioBuffer`
   - 重新初始化 span 状态
   - 重新初始化 `transBuffer_ / renderFrameData_`
4. manager 再根据新的 output span 调整 input node frameLen
5. manager 通过 `UPDATE_SPAN_SIZE` 回调给上层

这意味着当前 `HpaeFastSinkOutputNode` 已经是低时延 spanSize 的真值来源。

补充说明：

- `HpaeFastRendererManager::AddSingleNodeToSink()` 不仅刷新 sink output 自身的 span
- 还会把新的 output `frameLen` 通过 `AdjustFrameLen()` 回写到对应 `HpaeSinkInputNode`
- 因此 `GetStreamSpanSize()` 返回的是 move 后已经对齐 output 时长的新值，而不是旧 sink 残留值

## 5. 当前 public 接口

当前类对外暴露的主要接口：

- `DoProcess`
- `Reset`
- `ResetAll`
- `Connect`
- `DisConnect`
- `GetRenderSinkInstance`
- `RenderSinkInit`
- `RenderSinkStart`
- `RenderSinkStop`
- `RenderSinkDeInit`
- `RenderSinkFlush`
- `GetRenderFrameData`
- `GetSinkState`
- `SetSinkState`
- `GetPreOutNum`
- `SetTimeoutStopThd`
- `UpdateAppsUid`
- `NotifyStreamChangeToSink`
- `GetLatency`

## 6. 当前 private 能力

当前已经落到类内的低时延/MMAP 相关方法：

- `PrepareDeviceBuffer`
- `GetAdapterBufferInfo`
- `InitTransBuffer`
- `InitAudiobuffer`
- `AsyncGetPosTime`
- `StopUpdateThread`
- `TriggerPrepareNextLoop`
- `IsCheckingSuspend`
- `CheckIfSuspend`
- `ReSyncPosition`
- `GetDeviceHandleInfo`
- `CheckAllBufferReady`
- `CheckTimeAndBufferReady`
- `PrepareNextLoop`
- `GetPredictNextReadTime`
- `CheckWakeUpTime`
- `CheckJank`
- `CheckSyncInfo`
- `GetRenderFrameDataInner`
- `WriteToDeviceBuffer`
- `BindCore`
- `InitLatencyMeasurement`
- `DeinitLatencyMeasurement`
- `CheckPlaySignal`
- `ZeroVolumeCheck`
- `HandleZeroVolumeStartEvent`
- `HandleZeroVolumeStopEvent`
- `ResetZeroVolumeState`
- `GetMaxAmplitude`

## 7. 与 AudioEndpoint 的对应关系

当前代码中，`HpaeFastSinkOutputNode` 已经把 `AudioEndpoint` 里的下列低时延职责搬进 HPAE node 层：

- MMAP buffer 信息获取
- `OHAudioBuffer` 构建
- span 初始化
- 设备 handle pos 获取
- 线性时间模型更新
- resync
- 下一拍时间预测
- wakeup 时间修正
- 超时 suspend
- jank 检查
- 写入 MMAP buffer

此外在 move-stream 场景下，它还承担：

- 重新获取 `GetMmapBufferInfo()`
- 重新确认当前 sink 的 spanSize
- 在必要时刷新本地 `OHAudioBuffer` 与中转 buffer

其中 `CheckJank` 当前已经和 `AudioEndpointInner::CheckJank` 对齐，采用相同的方法：

1. 仅在 sink 处于 `STREAM_MANAGER_RUNNING` 时执行
2. 若 `syncInfoSize_ != 0`，先调用 `CheckSyncInfo(curWritePos)`
3. `CheckSyncInfo()` 内部通过比较 `sync write frame` 和 `sync read frame` 判断写指针是否慢于读指针
4. 当出现 `write < read` 时，使用 `ClockTime::GetCurNano() - lastWriteTime_` 计算间隔
5. 通过 `AudioPerformanceMonitor::ReportWriteSlow(adapterType_, cost)` 上报卡顿
6. 每次 `CheckJank()` 完成后调用 `AudioPerformanceMonitor::RecordTimeStamp(adapterType_, ClockTime::GetCurNano())`

这说明当前 fast sink 的卡顿判断已经不是简单的固定阈值比较，而是与 `AudioEndpoint` 一样，通过“两次时间差 + 同步帧关系”来判断。

但是还没有完全迁完 `AudioEndpoint` 的所有细节，当前仍然是第一版实现：

- `WriteToDeviceBuffer()` 仍带有明显的 skeleton 注释
- 一些更完整的时序/对齐判断还未完全覆盖
- 当前没有独立的 fast output cluster
- move-stream 后虽然已经能把新 spanSize 通知到 `RendererInServer/RendererInClientInner`
  - 但 `RendererInServer` 当前仍通过重建 server shared buffer 来刷新 span
  - 因此共享内存中的残留数据在 move 时仍存在丢失风险

## 8. 当前成员变量

当前实现中最关键的状态变量包括：

- `InputPort<HpaePcmBuffer*> inputStream_`
- `std::shared_ptr<IAudioRenderSink> audioRendererSink_`
- `uint32_t renderId_`
- `IAudioSinkAttr sinkOutAttr_`
- `StreamManagerState state_`
- `LinearPosTimeModel readTimeModel_`
- `LinearPosTimeModel writeTimeModel_`
- `std::shared_ptr<OHAudioBuffer> dstAudioBuffer_`
- `int dstBufferFd_`
- `uint32_t dstTotalSizeInframe_`
- `uint32_t dstSpanSizeInframe_`
- `uint32_t dstByteSizePerFrame_`
- `uint32_t syncInfoSize_`
- `std::unique_ptr<uint8_t[]> transBuffer_`
- `size_t dstSpanSizeInByte_`
- `uint64_t curWritePos_`
- `std::vector<char, AlignedAllocator<char, 16>> renderFrameData_`
- `std::thread updatePosTimeThread_`
- `std::atomic<bool> stopUpdateThread_`
- `bool isCheckingSuspend_`
- `bool needReSyncPosition_`
- `std::atomic<uint64_t> posInFrame_`
- `std::atomic<int64_t> timeInNano_`

关于 `renderFrameData_`：

- 它不是输入数据长度的缓存
- 它是发往 `dspBuffer` 之前的中转缓存
- 它的大小需要与目标 MMAP span 的字节大小保持一致
- 当前实现已经改成通过 `dstSpanSizeInByte_` 动态调整

## 9. 当前边界与限制

这份文档只描述当前代码已合入的能力，不额外承诺未完成部分。

当前边界：

1. `HpaeFastSinkOutputNode` 已经存在并可被 fast manager 驱动
2. MMAP buffer 和 `OHAudioBuffer` 初始化能力已落地
3. move-stream 场景下已经支持刷新 spanSize 并重建本地 MMAP 相关缓冲对象
4. `DoProcess()` 已具备基础同步和写 buffer 框架
5. `CheckJank` 已经改成与 `AudioEndpoint` 一致的同步帧/时间差判断方式
6. 但更深层的 DSP buffer 对齐与完整时序校验仍需后续继续完善

## 10. 结论

基于当前“和同事一起工作的代码”，`HpaeFastSinkOutputNode` 已经不再只是概念设计，而是：

- 已被 `HpaeFastRendererManager` 接入
- 已进入 `IHpaeRendererManager::CreateRendererManager` 选择路径
- 已承担低时延输出节点的 MMAP 初始化和基础处理流程

后续如果引入 fast output cluster、补齐更完整的 `AudioEndpoint` 低时延时序逻辑，应继续在本文档基础上做增量更新。
