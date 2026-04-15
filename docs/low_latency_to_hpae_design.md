# 低时延归一到 HPAE 设计

## 1. 设计目标

当前音频框架已有普通 HPAE 播放通路和独立的低时延通路。本次设计目标是把低时延播放逐步归一到 HPAE 架构中，使低时延在客户端入口、服务端建流、策略层开口、HPAE renderer manager 选择上都进入统一体系。

本轮设计基于当前已经合入的代码，不是初始规划版本。也就是说，文档描述的是“当前实现状态 + 当前边界”，而不是只描述理想目标。

核心目标分成两段：

1. 低时延起流前半段统一进入 HPAE 前置链路
2. 低时延服务端输出侧引入 `HpaeFastRendererManager` / `HpaeFastSinkOutputNode`

核心开关仍然是：

- `persist.multimedia.enable_new_route`

## 2. 当前实现总览

### 2.1 开关关闭

- 客户端 `FAST_STREAM / VOIP_STREAM` 仍创建 `FastAudioStream`
- 服务端低时延仍走原低时延路径
- 策略层低时延仍可能走 `OpenNotPaAudioPort`

### 2.2 开关打开

- 客户端 `FAST_STREAM / VOIP_STREAM` 改为创建 `RendererInClient`
- `RendererInClient` 通过 `CreateAudioProcess` 进入服务端 IPC 建流
- 服务端 `IsNormalIpcStream()` 直接返回 `true`
- 策略层低时延 routeFlag 进入 `OpenPaAudioPort`
- `OpenPaAudioPort` 在 `engineFlag == 1` 下继续进入 `ProAudioServiceAdapterImpl -> HpaeManager::OpenAudioPort`
- HPAE 在 sink class 为 `primary_mmap` / `primary_mmap_voip` / `a2dp_fast` 时，选择 `HpaeFastRendererManager`
- move-stream 后通过 `OPERATION_UPDATE_SPANSIZE / UPDATE_SPANSIZE` 同步 server/client spanSize
- 客户端 callback buffer 默认时长跟随低时延 span，而不是继续沿用普通播放时长

## 3. 客户端设计

### 3.1 低时延流类选择

相关文件：

- `frameworks/native/audiorenderer/src/audio_renderer.cpp`
- `services/audio_service/client/src/i_audio_stream.cpp`

当前逻辑：

- `AUDIO_OUTPUT_FLAG_FAST | AUDIO_OUTPUT_FLAG_VOIP`
  - 映射为 `VOIP_STREAM`
  - `originalFlag / rendererFlags = AUDIO_FLAG_VOIP_FAST`
- `AUDIO_OUTPUT_FLAG_FAST`
  - 映射为 `FAST_STREAM`
  - `originalFlag / rendererFlags = AUDIO_FLAG_MMAP`

客户端入口选择如下：

```mermaid
flowchart LR
    A[AudioRenderer::DecideStreamClassAndUpdateRendererInfo] --> B{FAST/VOIP?}
    B -- FAST --> C[rendererFlags = AUDIO_FLAG_MMAP]
    B -- VOIP_FAST --> D[rendererFlags = AUDIO_FLAG_VOIP_FAST]
    C --> E[IAudioStream::GetPlaybackStream]
    D --> E
    E --> F{persist.multimedia.enable_new_route}
    F -- 0 --> G[FastAudioStream]
    F -- 1 --> H[RendererInClient]
```

### 3.2 RendererInClient 配置透传

相关文件：

- `services/audio_service/client/src/renderer_in_client.cpp`

当前逻辑：

- `ConstructConfig()` 允许以下 flag 原样透传：
  - `AUDIO_FLAG_NORMAL`
  - `AUDIO_FLAG_MMAP`
  - `AUDIO_FLAG_VOIP_FAST`
  - `AUDIO_FLAG_VOIP_DIRECT`
  - `AUDIO_FLAG_DIRECT`
  - `AUDIO_FLAG_3DA_DIRECT`

因此新路由打开后，低时延 `AUDIO_FLAG_MMAP / AUDIO_FLAG_VOIP_FAST` 可以继续进入 `CreateAudioProcess`。

客户端 buffer 适配补充：

- `RendererInClientInner::GetDefaultCallbackBufferDurationInUs()` 对低时延 renderer 单独计算默认时长
- 默认 callback quantum 以一个 server span 为主，不再完全沿用普通播放默认 bufferDuration
- 收到 `UPDATE_SPANSIZE` 后，`RendererInClientInner` 会重新 `InitSharedBuffer()`，callback 模式下继续
  `InitCallbackBuffer()`
- `WaitForBufferNeedOperate()` / `WriteCacheData()` 的等待超时也需要同步沿用低时延客户端口径；
  当前已从普通 `1500ms` 改为低时延专用 `40ms`，与 legacy `AudioProcessInClient` 对齐

## 4. 服务端前半段设计

### 4.1 CreateAudioProcess 分流

相关文件：

- `services/audio_service/server/src/audio_server.cpp`

当前逻辑：

- `IsNormalIpcStream()` 先读取 `persist.multimedia.enable_new_route`
- 开关为 `1` 时直接返回 `true`
- 因此当前实现不是“只让低时延走 IPC”
- 而是“新路由打开后，所有 `CreateAudioProcess` 都统一走 `IpcStreamInServer`”

时序如下：

```mermaid
sequenceDiagram
    participant RIC as RendererInClient
    participant AS as AudioServer
    participant IIS as IpcStreamInServer
    participant RIS as RendererInServer

    RIC->>AS: CreateAudioProcess(config,...)
    AS->>AS: IsNormalIpcStream(config)
    AS->>IIS: Create IpcStreamInServer
    IIS->>RIS: Create RendererInServer
```

### 4.2 策略层 OpenAudioPort 分流

相关文件：

- `services/audio_policy/server/service/service_main/src/audio_core_service_private.cpp`
- `services/audio_policy/server/domain/volume/src/audio_adapter_manager.cpp`
- `frameworks/native/audioadapter/src/pro_audio_service_adapter_impl.cpp`
- `services/audio_engine/manager/src/hpae_manager.cpp`

当前逻辑：

- `ProcessOutputPipeNew()`
  - 调用 `OpenNewAudioPortAndRoute()`
- `OpenNewAudioPortAndRoute()`
  - 调用 `AudioAdapterManager::OpenAudioPort()`
- `AudioAdapterManager::IsPaRoute()`
  - 在 `persist.multimedia.enable_new_route == 1` 且命中低时延 routeFlag 时返回 `true`
- `OpenAudioPort()`
  - 低时延进入 `OpenPaAudioPort()`

当前低时延判定包含：

- `AUDIO_OUTPUT_FLAG_FAST`
- `AUDIO_OUTPUT_FLAG_VOIP_FAST`
- `AUDIO_INPUT_FLAG_FAST`
- `AUDIO_INPUT_FLAG_VOIP_FAST`

`OpenPaAudioPort()` 输出侧行为：

- 低时延输出不再走 `CreateHdiSinkPort()`
- 改为：
  - `GetSinkIdInfoAndIdType()`
  - 按 routeFlag 设置 `attr.audioStreamFlag`
  - 调用 `CreateSinkPort()`
- 然后在 `engineFlag == 1` 场景下调用：
  - `ProAudioServiceAdapterImpl::OpenAudioPort(lib, moduleInfo)`
  - `HpaeManager::OpenAudioPort(audioModuleInfo)`

时序如下：

```mermaid
sequenceDiagram
    participant CSP as AudioCoreServicePrivate
    participant AAM as AudioAdapterManager
    participant ASA as ProAudioServiceAdapterImpl
    participant HM as HpaeManager

    CSP->>CSP: ProcessOutputPipeNew(pipeInfo,...)
    CSP->>CSP: OpenNewAudioPortAndRoute(pipeInfo, paIndex)
    CSP->>AAM: OpenAudioPort(pipeInfo, paIndex)
    AAM->>AAM: IsPaRoute(routeFlag)
    AAM->>AAM: OpenPaAudioPort(pipeInfo, paIndex, moduleArgs)
    AAM->>AAM: CreateSinkPort(...)
    AAM->>ASA: OpenAudioPort(lib, moduleInfo)
    ASA->>HM: OpenAudioPort(audioModuleInfo)
```

## 5. 服务端后半段设计

### 5.1 RendererInServer 到 HPAE

相关文件：

- `services/audio_service/server/src/renderer_in_server.cpp`
- `services/audio_service/server/src/i_stream_manager.cpp`
- `services/audio_service/server/src/hpae_adapter_manager.cpp`
- `services/audio_service/server/src/hpae_renderer_stream_impl.cpp`

当前逻辑：

- `RendererInServer::Init()`
  - 调用 `IStreamManager::GetPlaybackManager(managerType_).CreateRender(...)`
- 普通 `PLAYBACK` manager
  - 在 HPAE 场景下返回 `HpaeAdapterManager`
- `HpaeAdapterManager`
  - 创建 `HpaeRendererStreamImpl`
- `HpaeRendererStreamImpl::InitParams()`
  - 调用 `IHpaeManager::GetHpaeManager().CreateStream(streamInfo)`

这条链仍然是低时延接入 HPAE 的服务端总入口。

### 5.2 HPAE renderer manager 选择

相关文件：

- `services/audio_engine/manager/src/i_hpae_renderer_manager.cpp`

当前逻辑：

- 如果 sink class 是：
  - `primary_mmap`
  - `primary_mmap_voip`
  - `a2dp_fast`
- 则 `IHpaeRendererManager::CreateRendererManager()` 选择：
  - `HpaeFastRendererManager`

否则仍按原分支选择：

- `HpaeOffloadRendererManager`
- `HpaeInnerCapturerManager`
- `HpaeInjectorRendererManager`
- `HpaeRendererManager`

因此当前实现已经把“低时延 sink class”单独切到了 fast manager。

## 6. HpaeFastRendererManager 设计

### 6.1 职责

相关文件：

- `services/audio_engine/manager/include/hpae_fast_renderer_manager.h`
- `services/audio_engine/manager/src/hpae_fast_renderer_manager.cpp`

当前实现中的职责划分如下：

1. 管理 fast sink 对应的播放 session
2. 创建并持有：
   - `HpaeFastSinkOutputNode`
   - `HpaeMixerNode`
   - 每 session 一组 `HpaeAudioFormatConverterNode`
   - 每 session 一组 `HpaeGainNode`
   - 每 session 一个 `HpaeSinkInputNode`
3. 处理 start / pause / flush / drain / stop / release
4. 通过 `HpaeSignalProcessThread` 驱动 `DoProcess()`

### 6.2 初始化流程

`InitSinkInner()` 当前流程：

1. 根据 `HpaeSinkInfo` 组装 `HpaeNodeInfo`
2. 创建 `HpaeFastSinkOutputNode`
3. 设置 timeout suspend 阈值
4. 获取 fast render sink 实例
5. 组装 `IAudioSinkAttr`
6. 调用 `HpaeFastSinkOutputNode::RenderSinkInit(attr)`
7. 创建 `HpaeMixerNode`
8. 将 `sinkOutputNode_` 连接到 `mixerNode_`

### 6.3 CreateStream 流程

`CreateStream()` 当前流程：

1. `CheckStreamInfo(streamInfo)`
2. `CreateInputSession(streamInfo)`
3. `CreateFastNodes(nodeInfo)`
4. 初始化 per-session node map
5. 将 session 状态置为 `HPAE_SESSION_PREPARED`
6. 通知 sink `STREAM_CHANGE_TYPE_ADD`

### 6.4 Start/Stop 连接关系

`Start(sessionId)` 当前流程：

1. 找到 `HpaeSinkInputNode`
2. `SetState(HPAE_SESSION_RUNNING)`
3. `ConnectInputCluster(sessionId)`
4. `SetSessionFade(sessionId, OPERATION_STARTED)`

`ConnectInputCluster(sessionId)` 当前当前连接关系是：

```mermaid
flowchart LR
    A[HpaeSinkInputNode] --> B[HpaeAudioFormatConverterNode]
    B --> C[HpaeGainNode]
    C --> D[HpaeMixerNode]
    D --> E[HpaeFastSinkOutputNode]
```

这说明当前代码里 fast path 的实际连接关系是：

- `SinkInput -> Converter -> Gain -> Mixer -> FastSinkOutput`

而不是之前草稿里“直接 PluginNode -> SinkOutput”的那种抽象版本。

## 7. HpaeFastSinkOutputNode 设计

### 7.1 职责

相关文件：

- `services/audio_engine/node/include/hpae_fast_sink_output_node.h`
- `services/audio_engine/node/src/hpae_fast_sink_output_node.cpp`

当前实现中的职责：

1. 获取 fast render sink
2. 初始化 / 启停 / flush / deinit sink
3. 获取 MMAP buffer 信息
4. 创建 `OHAudioBuffer`
5. 维护 `LinearPosTimeModel`
6. 周期调用 `GetMmapHandlePosition()`
7. 读取上游 `HpaePcmBuffer`
8. 转换后写入 MMAP buffer
9. 根据超时和上游连接数判断是否 suspend
10. move-stream 后刷新自身 spanSize
11. 承接零音量停流/恢复、绑核、最终输出 PCM dump、最大振幅统计

### 7.2 初始化流程

`RenderSinkInit(attr)` 当前流程：

1. `audioRendererSink_->Init(attr)`
2. `PrepareDeviceBuffer()`
3. `PrepareDeviceBuffer()` 内部继续：
   - `GetAdapterBufferInfo()`
   - 设置 `frameLen` / `spanCount`
   - 按 `AudioEndpointInner::PrepareDeviceBuffer()` 的方式计算 `spanDuration` 和 `serverAheadReadTime`
   - `OHAudioBuffer::CreateFromRemote(...)`
   - `InitAudiobuffer(true)`
   - `InitTransBuffer()`

这里 `InitTransBuffer()` 不仅初始化 `transBuffer_`，也会按目标输出侧 `dstSpanSizeInByte_` 重置 `renderFrameData_`。因此 `renderFrameData_` 的大小现在是“目标 MMAP/DSP span 大小”，而不是构造时输入节点 frame 的大小。

这里还要注意：

- `RenderSinkInit()` 后会同步做 sink volume 初始化
- 当前输出设备类型会在 node 内缓存，并通过 sink callback 更新
- 这样 `ZeroVolumeCheck()` 不需要每轮跨模块查询设备
- 固定 `-1ms` 提前量在共享内存会被 DSP 读空并清零的场景下不够安全，当前已改成和
  `AudioEndpoint` 一致的动态 ahead 时间计算

### 7.3 DoProcess 流程

当前 `DoProcess()` 逻辑：

1. 校验 sink 和 `dstAudioBuffer_`
2. `CheckIfSuspend()`
3. 如果需要，`ReSyncPosition()`
4. `CheckTimeAndBufferReady()`
5. `GetRenderFrameDataInner(pcmBuffer)`
6. `WriteToDeviceBuffer(pcmBuffer, curWritePos)`
7. `CheckJank(curWritePos)`
8. `PrepareNextLoop(curWritePos, wakeUpTime)`
   - 更新 `dstAudioBuffer_` 的 `CurWriteFrame/CurReadFrame`
   - `wakeUpTime = nextHdiReadTime - serverAheadReadTime_`
9. `CheckWakeUpTime(wakeUpTime)`
10. `ClockTime::AbsoluteSleep(wakeUpTime)`

stop/start 重入修正：

- `RenderSinkStart()` 后会重新置 `needReSyncPosition_ = true`
- `ReSyncPosition()` 不再只重置时间模型，还会像 `AudioEndpoint::ReSyncPosition()` 一样同步
  `ResetCurReadWritePos(nextWritePos, nextWritePos, false)`
- 这样 stop 后再次 start 时，fast sink output 的 `writeIndex/readIndex` 会一起对齐到新的设备 handle，
  不再出现“writeIndex 沿用旧值、readIndex 回到 0”的差异

维测补充：

- `HpaeFastSinkOutputNode::WriteToDeviceBuffer()` 已接入 `VolumeTools::DfxOperation()`
- 维测对象是已经准备写入 `dstAudioBuffer_` / DSP buffer 的最终输出数据
- 这与迁移前 `AudioEndpoint` 的方式保持一致：
  - trace 中可看到数据数值
  - 日志中可看到连续有声音/无声音及对应帧段信息
- 同时已接入 `DumpFileUtil` 的 PCM dump，能够直接保留写给 DSP 的实际 PCM 数据
- 当前还在最终输出侧补齐了静音状态检测：
  - `UpdateSilentState()` 针对最终写 DSP 的 buffer 做持续静音判断
  - server 侧 `ResSched` 上报仍保留在 `RendererInServer`

重构注意点补充：

- 低时延从 `AudioEndpoint` 迁移到 `HpaeFastSinkOutputNode` 时，不能只迁移数据同步和时序控制
- `ConfigOutputPoint()` 里对 sink 的属性初始化也要同步迁移
- 当前已经补齐 sink volume 初始化：
  - `AUDIO_FLAG_VOIP_FAST` 使用共享 `STREAM_VOICE_CALL` 音量
  - 其他 fast sink 显式初始化为 `1.0`
- 当前已经补齐播放线程 bind-core 逻辑：
  - `AudioEndpointInner::BindCore` -> `HpaeFastSinkOutputNode::BindCore`
- 当前已经补齐零音量检测停流逻辑：
  - `ZeroVolumeCheck` / `HandleZeroVolumeStopEvent` / `HandleZeroVolumeStartEvent`
  - `keepRunning` 已从 stream 透传到 sink output，用于避免保活流被误停
  - 零音量停流只停止底层 sink，不打断 HPAE 主循环，便于后续非零数据恢复
  - 当前设备类型在 `RenderSinkInit()` 时缓存，`ZeroVolumeCheck()` 直接使用缓存值，不再每次跨模块查询
- 当前已经补齐 playback latency measurement：
  - `InitLatencyMeasurement` / `CheckPlaySignal`
- 当前已经补齐 `GetMaxAmplitude` 查询链：
  - `HpaeFastSinkOutputNode` 统计
  - `HpaeFastRendererManager` / `HpaeManager` 聚合
  - `AudioService::GetMaxAmplitude()` 已补 HPAE fast path fallback
- 当前实现里，如果本轮输入数据小于目标 span，写设备前需要按最终 span 维度处理尾部数据，
  避免 `renderFrameData_` 与最终 `writeBuf.buffer` 在听感上出现不一致
- 另一个已经踩到的坑是：`writeBuf.buffer` 对应 DSP 共享内存，DSP 读走数据后会清空共享内存；
  如果写线程只按固定 `-1ms` 提前量唤醒，发生调度抖动时会与 DSP 形成并发读写，导致 dump 听感卡顿。
  当前已改成按 `spanDuration` 动态计算 `serverAheadReadTime_`
- 另一个已经踩到的坑是：`HpaeSinkInputNode::OnStreamInfoChange()` 每轮都会调用 `OnRequestLatency()`；
  如果 fast manager 在这里继续向下调用 `sinkOutputNode_->GetLatency()`，就会让 `FastAudioRenderSink::GetLatency()`
  跟随 low-latency span 周期高频执行。参考 `AudioEndpoint`，数据线程只需要高频获取
  `GetMmapHandlePosition()`，不需要每轮获取 sink latency。当前 fast path 已改成：
  `OnRequestLatency()` 只统计 HPAE 软件链路 latency，sink/device latency 仅在
  `HpaeRendererStreamImpl::GetLatency()/GetCurrentPosition()` 查询路径中获取
- 这类属性如果漏迁，容易出现“DSP 入参正常但实际设备无声”的问题，应作为后续重构校验项

时序如下：

```mermaid
sequenceDiagram
    participant M as HpaeFastRendererManager
    participant FSO as HpaeFastSinkOutputNode
    participant SI as HpaeSinkInputNode
    participant SINK as IAudioRenderSink
    participant BUF as OHAudioBuffer

    M->>FSO: DoProcess()
    FSO->>FSO: CheckIfSuspend()
    FSO->>FSO: ReSyncPosition() / CheckTimeAndBufferReady()
    FSO->>SI: GetRenderFrameDataInner()
    SI-->>FSO: HpaePcmBuffer
    FSO->>SINK: GetMmapHandlePosition()
    FSO->>BUF: GetWriteBuffer(curWritePos,...)
    FSO->>BUF: SetCurWriteFrame(curWritePos + span)
    FSO->>BUF: SetCurReadFrame(curWritePos + span)
    FSO->>FSO: CheckJank()
    FSO->>FSO: PrepareNextLoop()
    FSO->>FSO: CheckWakeUpTime()
    FSO->>FSO: AbsoluteSleep(wakeUpTime)
```

### 7.4 与 AudioEndpoint 的关系

当前 `HpaeFastSinkOutputNode` 已经把 `AudioEndpoint` 中以下职责搬了进来：

- `GetAdapterBufferInfo`
- `PrepareDeviceBuffer`
- `InitAudiobuffer`
- `AsyncGetPosTime`
- `GetDeviceHandleInfo`
- `CheckAllBufferReady`
- `CheckTimeAndBufferReady`
- `PrepareNextLoop`
- `GetPredictNextReadTime`
- `CheckWakeUpTime`
- `CheckJank`
- `CheckSyncInfo`
- `ReSyncPosition`

但它还只是“第一版低时延输出节点”：

- 当前写设备逻辑仍是 skeleton
- 还没有把 `AudioEndpoint` 的全部 MMAP 同步细节完全迁入
- 也没有接入更深层的 fast output cluster

当前已收口的一点是：

- `CheckJank` 已经按 `AudioEndpointInner::CheckJank` 的方式实现
- 也就是通过同步帧关系和两次时间差来判断是否卡顿，并通过 `AudioPerformanceMonitor` 统一上报

## 8. 当前代码对应的完整链路

### 8.1 OpenAudioPort 链路

```mermaid
sequenceDiagram
    participant ACS as AudioCoreServicePrivate
    participant AAM as AudioAdapterManager
    participant ASA as ProAudioServiceAdapterImpl
    participant HM as HpaeManager

    ACS->>AAM: OpenAudioPort(pipeInfo, paIndex)
    AAM->>AAM: IsPaRoute(routeFlag)
    AAM->>AAM: OpenPaAudioPort(...)
    AAM->>ASA: OpenAudioPort(lib, moduleInfo)
    ASA->>HM: OpenAudioPort(audioModuleInfo)
    HM->>HM: CreateRendererManager(audioModuleInfo,...)
    HM->>HM: IHpaeRendererManager::CreateRendererManager(sinkInfo)
    HM-->>ASA: OnOpenAudioPortCb
```

### 8.2 CreateStream 链路

```mermaid
sequenceDiagram
    participant AR as AudioRenderer
    participant RIC as RendererInClient
    participant AS as AudioServer
    participant RIS as RendererInServer
    participant HM as HpaeManager
    participant FRM as HpaeFastRendererManager
    participant FSO as HpaeFastSinkOutputNode
    participant SI as HpaeSinkInputNode

    AR->>RIC: GetPlaybackStream(FAST/VOIP)
    RIC->>AS: CreateAudioProcess(config,...)
    AS->>RIS: Create RendererInServer
    RIS->>HM: CreateStream(streamInfo)
    HM->>FRM: CreateStream(streamInfo)
    FRM->>SI: CreateInputSession(streamInfo)
    FRM->>FRM: CreateFastNodes(nodeInfo)
    FRM->>FSO: manager thread later drives DoProcess()
```

### 8.3 MoveStream + SpanSize 同步链路

低时延迁移到 HPAE 后，不再沿用原低时延“销毁重建流”的做法，而是改成复用流并同步 spanSize。

当前实现中的主链路如下：

```mermaid
sequenceDiagram
    participant ACS as AudioCoreService
    participant HM as HpaeManager
    participant FRM as HpaeFastRendererManager
    participant FSO as HpaeFastSinkOutputNode
    participant HRS as HpaeRendererStreamImpl
    participant RIS as RendererInServer
    participant RIC as RendererInClientInner

    ACS->>HM: MoveSinkInputByIndexOrName(...)
    HM->>FRM: MoveStream(sessionId, sinkName)
    FRM->>HM: TriggerCallback(MOVE_SINK_INPUT,...)
    HM->>FRM: AddNodeToSink(sinkInputNode)
    FRM->>FSO: RefreshSpanSize()
    FSO-->>FRM: new spanSizeInFrame
    FRM->>HM: TriggerCallback(UPDATE_SPAN_SIZE,...)
    HM->>HRS: OnStatusUpdate(OPERATION_UPDATE_SPANSIZE)
    HRS->>HM: GetStreamSpanSize(...)
    HRS->>RIS: OnStatusUpdate(OPERATION_UPDATE_SPANSIZE)
    RIS->>RIS: RefreshServerBufferForSpanSizeUpdate()
    RIS->>RIC: OnOperationHandled(UPDATE_SPANSIZE)
    RIC->>RIC: InitSharedBuffer()
    RIC->>RIC: InitCallbackBuffer() when renderMode == CALLBACK
```

这一条链路满足下面三个约束：

1. 低时延 spanSize 的真值来源是 `HpaeFastSinkOutputNode`
2. move 发生时由 renderer manager 向 sink output 获取新的 spanSize
3. server/client buffer 通过 callback 重新同步，但 stream 本身不销毁重建

实现细节补充：

- `HpaeFastRendererManager::AddSingleNodeToSink()` 在 move 到新 sink 后，会先调用
  `HpaeFastSinkOutputNode::RefreshSpanSize()`
- 然后基于新的 output `frameLen` 调用 `AdjustFrameLen()` 回写 `sinkInputNode` 的 `nodeInfo.frameLen`
- `GetStreamSpanSize()` 取到的是回写后的 `sinkInputNode` span，因此后续
  `HpaeRendererStreamImpl -> RendererInServer -> RendererInClientInner` 链路看到的是 move 后的新值

## 9. RingBuffer 弹性化

相关文件：

- `services/audio_service/server/src/hpae_renderer_stream_impl.cpp`

当前实现中，`HpaeRendererStreamImpl::InitRingBuffer()` 不再只按“当前 spanSize * 固定倍数”创建最小 ring buffer，而是参考 server buffer 的思路，按更大的预留容量创建 `AudioRingCache`。

设计意图是：

1. spanSize 变化时尽量复用 ring buffer
2. 仅在必要时通过 `ReConfig()` 调整，而不是销毁重建
3. 降低 move-stream 时因为 spanSize 变化导致的频繁 buffer 重建

对应实现点：

- `InitRingBuffer()` 使用更大的预留容量初始化 `AudioRingCache`
- `UpdateSpanSize()` 在收到 `OPERATION_UPDATE_SPANSIZE` 后更新本地 `spanSizeInFrame_`
- 如果 ring buffer 存在，则按新的要求做 `ReConfig()`

### 9.1 HpaeRendererStreamImpl 中 span 相关状态

当前已经跟随 `OPERATION_UPDATE_SPANSIZE` 刷新的状态：

- `spanSizeInFrame_`
- `minBufferSize_`
- `ringBufferCapacityInBytes_`
- `ringBuffer_` 容量（通过 `ReConfig(..., true)` 复用已有缓存）

当前不需要随 span 单独重置、保持原值的状态：

- `byteSizePerFrame_`
  - 由 stream format/channel 决定，move-stream 不改变格式时无需刷新
- `usedSampleRate_`
  - 由 stream config 决定，低时延 move 不改变采样率
- `preBufSizeInBytes_`
  - 按预缓冲时长换算出的字节阈值，不是按 span 个数保存的状态
- `preBufDone_`
  - 仅表示预缓冲门限是否满足，不作为 span 真值缓存
- `mutePaddingFrames_`
  - 记录运行期补静音帧累计值，与 span 更新没有直接耦合

因此当前 `HpaeRendererStreamImpl` 的 span 更新边界是明确的：

1. 对外暴露给 server/client 的 span 由 `spanSizeInFrame_` 承担
2. 跟随 span 变化调整的本地 buffer 能力由 `minBufferSize_` 和 `ringBuffer_` 承担
3. 其他字段继续以 stream format/sampleRate 为真值，不在 move-span 回调里重复刷新

## 10. 当前设计边界

当前文档描述的是“最新已提交代码”，因此也保留当前边界：

1. 新路由开关打开后，`IsNormalIpcStream()` 影响范围大于“只迁移低时延”
2. `OpenPaAudioPort()` 输出侧仍为了兼容历史 routeFlag 同时识别 `VOIP` / `VOIP_FAST`
3. `HpaeFastRendererManager` / `HpaeFastSinkOutputNode` 已经落地，但仍是第一版 fast-path 架构
4. `RendererInServer` 当前为了刷新 spanSize，会重建 server shared buffer；因此“流对象复用”已实现，但“共享内存数据完全无损复用”仍有残余风险
5. 更深层的 DSP buffer 对齐、完整时序校验、输出 cluster 细化，仍需继续补全

## 11. 结论

基于当前“和同事一起工作的代码”，低时延归一到 HPAE 已经形成了两段式架构：

1. 前半段：
   - 客户端低时延 -> `RendererInClient`
   - 服务端统一经 IPC
   - 策略层开口 -> `OpenPaAudioPort`
   - HPAE 开口 -> `HpaeManager::OpenAudioPort`
2. 后半段：
   - fast sink class -> `HpaeFastRendererManager`
   - per-session low-latency node graph
   - output side -> `HpaeFastSinkOutputNode`

这份文档应作为当前版本的主设计文档，后续如果 `HpaeFastOutputCluster`、更深层 MMAP 同步逻辑继续合入，应在此基础上继续增量更新。

## 12. Trace 点位设计

### 12.1 播放端 Trace 点位

`HpaeFastSinkOutputNode` 的 trace 点位参照 `AudioEndpoint` 设计，用于性能分析和时序调试：

| Trace 点位 | 描述 | 位置 |
| --- | --- | --- |
| `loop_trace wakeT: curT:` | 主循环 trace，包含 wakeUpTime 和 curTime | `DoProcess()` |
| `ReSyncPosition` | 位置重同步 trace | `DoProcess()` 内 |
| `WriteDstBuffer=>curWritePos` | 写入目标 buffer trace | `DoProcess()` 内 |
| `GetMmapHandlePosition` | 获取 mmap handle 位置 trace | `GetDeviceHandleInfo()` |
| `GetDeviceHandleInfo frames=> nanoTime at curNano` | handle 信息 trace（帧位置和时间） | `GetDeviceHandleInfo()` |
| `PrepareNextLoop nextHandlePos` | 准备下一轮循环 trace | `PrepareNextLoop()` |
| `GetPredictNextRead` | 预测下次读取时间 trace | `PrepareNextLoop()` 内 |
| `Sync: writeIndex: readIndex:` | 同步信息 trace（写入/读取索引） | `CheckSyncInfo()` |
| `HandleZeroVolumeStartEvent sessionId` | 零音量恢复事件 trace | `HandleZeroVolumeStartEvent()` |
| `HandleZeroVolumeStopEvent sessionId` | 零音量停流事件 trace | `HandleZeroVolumeStopEvent()` |

### 12.2 录音端 Trace 点位

`HpaeFastSourceInputNode` 的 trace 点位参照 `AudioEndpoint` 录音逻辑设计：

| Trace 点位 | 描述 | 位置 |
| --- | --- | --- |
| `DoProcess nodeId` | 主处理 trace | `DoProcess()` |
| `ReSyncPosition` | 位置重同步 trace | `DoProcess()` 内 |
| `ReadSrcBuffer=<curReadPos` | 读取源 buffer trace | `DoProcess()` 内 |
| `record_loop_trace wakeT: curT:` | 录音主循环 trace | `DoProcess()` 内 |
| `GetMmapHandlePosition` | 获取 mmap handle 位置 trace | `GetDeviceHandleInfo()` |
| `GetDeviceHandleInfo frames=> nanoTime at curNano` | handle 信息 trace | `GetDeviceHandleInfo()` |
| `PrepareNextLoop curReadPos` | 准备下一轮循环 trace | `PrepareNextLoop()` |
| `GetPredictNextWrite` | 预测下次写入时间 trace | `PrepareNextLoop()` 内 |

### 12.3 Trace 使用规范

1. **命名规范**：trace 名称应包含类名和方法名，便于在 trace 分析工具中定位
2. **关键参数**：重要的帧位置、时间戳应包含在 trace 名称中，如 `frames=>xxx nanoTime xxx at xxx`
3. **嵌套处理**：使用 `Trace::End()` 手动结束 trace，用于标记 HDI IPC 调用等耗时操作
4. **调试用途**：trace 主要用于：
   - 分析唤醒时间偏差（wakeUpTime vs curTime）
   - 定位 buffer 同步问题（writeIndex vs readIndex）
   - 分析 HDI GetMmapHandlePosition 调用耗时
   - 定位零音量停流/恢复事件时序
