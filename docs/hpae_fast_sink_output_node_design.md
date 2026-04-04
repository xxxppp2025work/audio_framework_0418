# HpaeFastSinkOutputNode 设计说明

## 1. 背景

当前 HPAE 普通播放路径的输出节点以 `HpaeSinkOutputNode` 为核心，主要通过 `RenderFrame()` 向下送数。

低时延路径迁移到 HPAE 后，输出侧与普通播放不同：

1. 输出不再直接依赖普通 `RenderFrame()` 推送
2. 需要使用 MMAP/共享内存方式把数据写入 DSP buffer
3. 需要保留 `AudioEndpoint` 中已有的时间戳对齐、设备 buffer 准备、起停/flush 控制、jank 检查等能力

因此需要在 HPAE node 层新增独立的 `HpaeFastSinkOutputNode`，用于承接低时延输出设备侧逻辑。

## 2. 设计目标

`HpaeFastSinkOutputNode` 只负责低时延输出节点本身，不负责 manager 和更高层 session 生命周期调度。

它承担三类职责：

1. 设备与 MMAP buffer 管理
2. 时间戳同步与下一拍调度
3. 从上游拉取数据并写入 DSP/shared buffer

## 3. 关系图

```mermaid
flowchart LR
    A[HpaeFastRendererManager] --> B[HpaeFastSinkOutputNode]
    C[HpaeGainNode] --> D[HpaePluginNode]
    D --> E[HpaeSinkInputNode]
    E --> B
    B --> F[IAudioRenderSink]
    B --> G[OHAudioBuffer / DSP Buffer]
    E -. writeCallback / OnStreamData .-> H[HpaeRendererStreamImpl]
```

说明：

- `HpaeFastRendererManager` 负责线程驱动，循环调用 `HpaeFastSinkOutputNode::DoProcess()`
- `HpaeFastSinkOutputNode` 通过上游节点拉取数据
- `HpaeSinkInputNode` 在需要数据时，通过 `writeCallback -> OnStreamData` 触发 `HpaeRendererStreamImpl` 从客户端取数

## 4. 处理流程

```mermaid
sequenceDiagram
    participant M as HpaeFastRendererManager
    participant FSO as HpaeFastSinkOutputNode
    participant SI as HpaeSinkInputNode
    participant RS as HpaeRendererStreamImpl
    participant SINK as IAudioRenderSink

    M->>FSO: DoProcess()
    FSO->>FSO: CheckTimeAndBufferReady()
    FSO->>SI: PullOutputData()
    SI->>SI: ReadToAudioBuffer()
    SI->>RS: writeCallback / OnStreamData()
    RS-->>SI: client audio data
    SI-->>FSO: HpaePcmBuffer
    FSO->>FSO: PrepareDeviceBuffer + CheckSyncInfo
    FSO->>SINK: GetMmapHandlePosition()
    FSO->>FSO: WriteToDeviceBuffer()
    FSO->>FSO: PrepareNextLoop()
```

## 5. 职责边界

### 5.1 HpaeFastSinkOutputNode 负责

- 获取 fast render sink 实例
- 初始化/反初始化设备 sink
- 准备 MMAP buffer 和 `OHAudioBuffer`
- 调用 `GetMmapHandlePosition()` 获取设备读指针与时间戳
- 做同步检查、重同步、jank 检查
- 从上游读取 `HpaePcmBuffer`
- 将数据写入 device shared buffer
- 维护输出节点运行状态

### 5.2 HpaeFastSinkOutputNode 不负责

- manager 级线程创建与整体 session 集合管理
- HpaeManager 内部 stream collection 管理
- 上游 effect/gain/plugin 具体处理逻辑
- `HpaeRendererStreamImpl` 与客户端 IPC 细节

## 6. Public 接口设计

### 6.1 主流程

- `HpaeFastSinkOutputNode(HpaeNodeInfo &nodeInfo)`
- `~HpaeFastSinkOutputNode() override`
- `void DoProcess() override`
- `bool Reset() override`
- `bool ResetAll() override`

### 6.2 拓扑连接

- `void Connect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode) override`
- `void DisConnect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode) override`
- `size_t GetPreOutNum()`

### 6.3 设备控制

- `int32_t GetRendererSinkInstance(const std::string &deviceClass, const std::string &deviceNetId)`
- `int32_t RendererSinkInit(IAudioSinkAttr &attr)`
- `int32_t RendererSinkDeInit()`
- `int32_t RendererSinkStart()`
- `int32_t RendererSinkStop()`
- `int32_t RendererSinkFlush()`

### 6.4 状态/调度

- `StreamManagerState GetSinkState()`
- `int32_t SetSinkState(StreamManagerState sinkState)`
- `int32_t SetTimeoutStopThd(uint32_t timeoutThdMs)`
- `bool TriggerPrepareNextLoop()`
- `bool TriggerPrepareNextLoop(uint64_t curWritePos, int64_t &wakeUpTime)`
- `bool IsCheckingSuspend() const`

### 6.5 数据/时延

- `uint32_t GetLatency()`
- `const char *GetRenderFrameData()`
- `int32_t UpdateAppsUid(const std::vector<int32_t> &appsUid)`
- `int32_t UpdataAppUid(const std::vector<int32_t> &appsUid)`
- `int32_t PrepareDeviceBuffer(const AudioDeviceDescriptor &deviceInfo)`
- `int32_t PrpareDeviceBuffer(const AudioDeviceDescriptor &deviceInfo)`

## 7. Private 接口设计

### 7.1 初始化与 buffer

- `int32_t GetAdapterBufferInfo(const AudioDeviceDescriptor &deviceInfo)`
- `void InitAudioBuffer(bool resetReadWritePos)`

### 7.2 同步与时间

- `void ReSyncPosition()`
- `bool GetDeviceHandleInfo(uint64_t &frames, int64_t &nanoTime)`
- `void CheckSyncInfo(uint64_t curWritePos)`
- `int64_t GetPredictNextReadTime(uint64_t posInFrame)`
- `void AysncGetPosTime()`
- `void AsyncGetPosTime()`

### 7.3 readiness / suspend / jank

- `void CheckIfSuspend()`
- `bool CheckAllBufferReady(int64_t checkTime, uint64_t curWritePos)`
- `void CheckTimeAndBufferReady(uint64_t &curWritePos, int64_t &wakeUpTime, int64_t &curTime)`
- `void CheckWakeUpTime(int64_t &wakeUpTime)`
- `void CheckJank(uint64_t curWritePos)`
- `bool PrepareNextLoop(uint64_t curWritePos, int64_t &wakeUpTime)`

### 7.4 写设备

- `bool GetRenderFrameDataInner(HpaePcmBuffer *&pcmBuffer)`
- `int32_t WriteToDeviceBuffer(HpaePcmBuffer *pcmBuffer, uint64_t curWritePos)`

## 8. 核心成员变量

```cpp
std::shared_ptr<IAudioRenderSink> audioRendererSink_ = nullptr;
std::shared_ptr<OHAudioBuffer> dstAudioBuffer_ = nullptr;
InputPort<HpaePcmBuffer *> inputStream_;
IAudioSinkAttr sinkOutAttr_ {};
StreamManagerState state_ = STREAM_MANAGER_NEW;

int dstBufferFd_ = -1;
uint32_t renderId_ = HDI_INVALID_ID;
uint32_t dstTotalSizeInFrame_ = 0;
uint32_t dstSpanSizeInFrame_ = 0;
uint32_t dstByteSizePerFrame_ = 0;
size_t dstSpanSizeInByte_ = 0;
uint32_t syncInfoSize_ = 0;

LinearPosTimeModel readTimeModel_;
std::atomic<uint64_t> posInFrame_ = 0;
std::atomic<int64_t> timeInNano_ = 0;
std::atomic<bool> needReSyncPosition_ = false;
std::atomic<bool> isCheckingSuspend_ = false;

std::thread updatePosTimeThread_;
std::mutex updateThreadLock_;
std::condition_variable updateThreadCv_;

std::vector<char, AlignedAllocator<char, 16>> renderFrameData_;
std::vector<int32_t> appsUid_;
```

## 9. 与 AudioEndpoint 的迁移关系

建议迁移到新节点的核心能力：

- `GetAdapterBufferInfo`
- `PrepareDeviceBuffer`
- `InitAudiobuffer`
- `GetDeviceHandleInfo`
- `CheckSyncInfo`
- `CheckJank`
- `GetPredictNextReadTime`
- `PrepareNextLoop`
- `CheckTimeAndBufferReady`
- `CheckWakeUpTime`
- `AsyncGetPosTime`
- `ReSyncPosition`

不建议整体迁移的能力：

- process list 管理
- dup stream / inner capture
- record path
- injector / loopback / limiter 混音逻辑

## 10. 当前实现策略

本轮只新增 `HpaeFastSinkOutputNode` 类本身。

假设以下能力后续会补齐或已有接口可直接调用：

- `HpaeFastRendererManager`
- fast output cluster 接入
- 上游 `PluginNode` / `HpaeSinkInputNode` 低时延拉数逻辑
- 节点线程驱动与更高层状态调度

因此本轮代码目标是：

1. 先把类接口、状态变量、基础设备控制逻辑落地
2. 把 `AudioEndpoint` 的时间同步方法抽成同名/同职责接口
3. 对当前仓库还缺的协作者保持最小可编译 stub
