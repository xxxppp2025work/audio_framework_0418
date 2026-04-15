# AudioLoopback 归一到 HPAE 迁移状态检查

## 1. 分析目标

AudioLoopback 是硬件回声/卡拉 OK 特性，依赖低时延（fast）通路。低时延播放通路归一到 HPAE 后，需要确认 loopback 相关代码是否也同步迁移。

本文档基于 `docs/low_latency_to_hpae_design.md` 描述的两段式架构，逐层核对 loopback 相关逻辑的迁移状态。

## 2. AudioLoopback 对低时延的依赖关系

Loopback 是 **fast-only** 特性：

1. 客户端 `AudioLoopbackPrivate` 同时创建 fast renderer 和 fast capturer，均使用 `STREAM_FLAG_FAST`
2. 建链后验证 `IsFastRenderer()` 和 `capturerFlags == STREAM_FLAG_FAST`，失败则销毁
3. 注册 `OnFastStatusChange` 回调，任一端从 `FAST` 回退到 `NORMAL` 时自动销毁 loopback
4. HDI 层在 loopback sink init 时显式调 `DoSetOutputRoute()` 以确保低时延建链成功

## 3. 全链路 loopback 相关代码分布

以下按层级列出所有包含 loopback 逻辑的文件和关键代码块，并标注迁移状态。

### 3.1 客户端入口层

| 文件 | loopback 逻辑 | 迁移状态 | 说明 |
| --- | --- | --- | --- |
| `frameworks/native/audioloopback/src/audio_loopback.cpp` | 完整 loopback 生命周期：创建 renderer+capturer、卡拉 OK 参数、状态机、设备处理 | 不涉及迁移 | 客户端独立实现，不依赖 AudioEndpoint/HPAE 内部 |
| `frameworks/native/audiorenderer/src/audio_renderer.cpp` | `DecideStreamClassAndUpdateRendererInfo` 设置 `rendererInfo_.isLoopback` | 不涉及迁移 | flag 赋值在 renderer 层完成 |
| `frameworks/native/audiocapturer/src/audio_capturer.cpp` | 设置 `capturerInfo_.isLoopback` | 不涉及迁移 | 同上 |
| `services/audio_service/client/src/fast_audio_stream.cpp` | `InitializeAudioProcessConfig` 把 `isLoopback`/`loopbackMode` 写入 `AudioProcessConfig` | **旧路径** | `enable_new_route==1` 后不再走 `FastAudioStream`，改走 `RendererInClient` |
| `services/audio_service/client/src/renderer_in_client.cpp` | 无 loopback 逻辑 | **缺失** | 未承接 `isLoopback` 透传（`ConstructConfig` 不处理） |
| `services/audio_service/client/src/i_audio_stream.cpp` | `GetPlaybackStream` 在 `enable_new_route==1` 时选择 `RendererInClient` | **已切换** | loopback 流的客户端入口已切入新路径，但新路径没有 loopback 处理 |

### 3.2 服务端前半段（AudioServer / AudioService）

| 文件 | loopback 逻辑 | 迁移状态 | 说明 |
| --- | --- | --- | --- |
| `services/audio_service/server/src/audio_server.cpp` | `CheckMaxLoopbackInstances`：每种模式最多 1 个 loopback 实例 | **仍可用** | 在 `CreateAudioProcessInner` 中，新路径也经过此处 |
| `services/audio_service/server/src/audio_server.cpp` | `CreateAudioProcessInner` 中 loopback 计数递增 | **仍可用** | 依赖 `AudioProcessConfig` 结构体携带 `isLoopback`，新路径仍能读到 |
| `services/audio_service/server/src/audio_server.cpp` | loopback MIC 权限绕过：fast+loopback 的 MIC 不检查 inner recorder 权限 | **仍可用** | 在 `AudioServer` 层判断，不依赖 endpoint/HPAE 内部 |
| `services/audio_service/server/src/audio_server_effect.cpp` | `IsAudioLoopbackSupported`：查询 HDI 参数判断硬件是否支持 loopback | **仍可用** | 纯查询接口，不涉及通路内部 |
| `services/audio_service/server/src/audio_server_effect.cpp` | `SetKaraokeParameters`：下发卡拉 OK DSP 参数 | **仍可用** | 通过 HDI adapter 下发，不依赖 endpoint/HPAE 内部 |
| `services/audio_service/server/src/audio_service.cpp` | `SetIncMaxLoopbackStreamCnt/SetDecMaxLoopbackStreamCnt/GetCurrentLoopbackStreamCnt` | **仍可用** | 原子计数，公共接口 |
| `services/audio_service/server/src/audio_service.cpp` | `DisableLoopback`：进程销毁时发 `Karaoke_enable=disable` | **仍可用** | 在 `ProcessReleaseCallback::OnProcessRelease` 中，新路径进程释放也经过此处 |
| `services/audio_service/server/src/audio_service.cpp` | `GetAudioProcess` 中 `AudioEndpointConfig.isLoopback = config.rendererInfo.isLoopback` | **仅旧路径** | 此处给 `AudioEndpoint` 设置 config，HPAE 路径不走 `GetAudioProcess`，不经过此处 |

### 3.3 服务端后半段（AudioEndpoint -> HPAE）

#### 3.3.1 AudioEndpoint 层（legacy）

| 方法/代码块 | loopback 逻辑 | 迁移状态 | 说明 |
| --- | --- | --- | --- |
| `InitSinkAttr` | `attr.isLoopback = endpointConfig.isLoopback` | **未迁移** | 向 HDI sink attr 传递 loopback 标记，`HpaeFastSinkOutputNode::RenderSinkInit` 中无此逻辑 |
| `GetAllReadyProcessData` | 遍历 process list 检测 `isExistLoopback_` | **未迁移** | `HpaeFastRendererManager` 无 loopback 检测 |
| `ProcessData` | `val = isExistLoopback_ ? 1 : val`（零音量绕过） | **未迁移** | `HpaeFastSinkOutputNode::ZeroVolumeCheck` 没有 loopback 绕过逻辑 |

#### 3.3.2 HPAE 层（新路径）

| 文件 | loopback 逻辑 | 迁移状态 |
| --- | --- | --- |
| `services/audio_engine/manager/src/hpae_fast_renderer_manager.cpp` | **无** | **缺失** |
| `services/audio_engine/node/src/hpae_fast_sink_output_node.cpp` | **无** | **缺失** |
| `services/audio_engine/manager/src/hpae_manager.cpp` | **无** | **缺失** |
| `services/audio_service/server/src/hpae_renderer_stream_impl.cpp` | **无** | **缺失** |
| `services/audio_service/server/src/hpae_adapter_manager.cpp` | **无** | **缺失** |
| `services/audio_service/server/src/renderer_in_server.cpp` | **无** | **缺失** |

**结论：HPAE 全路径没有任何 loopback 专属逻辑。**

### 3.4 AudioProcessInServer 层（legacy）

| 方法/代码块 | loopback 逻辑 | 迁移状态 | 说明 |
| --- | --- | --- | --- |
| `StartInner` (行 457-458) | loopback capturer 跳过后台录音权限检查 | **未迁移** | `RendererInServer` 无此逻辑 |
| `Resume` (行 583-584) | 同上 | **未迁移** | 同上 |
| `WriteToSpecialProcBuf` (行 1407-1408) | loopback capturer 不写数据到 process buffer（硬件直通） | **未迁移** | HPAE 服务端处理链路无此判断 |

### 3.5 HDI Adapter 层

| 文件 | loopback 逻辑 | 迁移状态 | 说明 |
| --- | --- | --- | --- |
| `frameworks/native/hdiadapter_new/include/common/hdi_adapter_type.h` | `IAudioSinkAttr::isLoopback` 字段 | **仍可用** | 结构体字段仍在 |
| `frameworks/native/hdiadapter_new/sink/fast_audio_render_sink.cpp` | `if (attr.isLoopback) { DoSetOutputRoute(devices); }` | **条件可用** | 逻辑本身可用，但前提是 HPAE 路径能正确把 `isLoopback` 设到 `IAudioSinkAttr`，当前 HPAE 未做此设置 |

### 3.6 Policy 层

| 文件 | loopback 逻辑 | 迁移状态 | 说明 |
| --- | --- | --- | --- |
| `services/audio_policy/server/domain/pipe/src/audio_pipe_selector.cpp` | loopback 流导致已有 offload 流让路 | **仍可用** | policy 层判断，不依赖 endpoint/HPAE 内部 |
| `services/audio_policy/server/domain/stream/audio_stream_collector.cpp` | 卡拉 OK app 进后台时暂停 loopback renderer | **仍可用** | 同上 |
| `services/audio_policy/server/domain/device/src/sle/sle_audio_device_manager.cpp` | SLE 设备 loopback 支持、stream type 映射 | **仍可用** | 同上 |
| `services/audio_policy/server/service/service_main/src/audio_policy_server.cpp` | `IsAudioLoopbackSupported` 转发 | **仍可用** | 纯转发 |

## 4. 迁移差距汇总

以下列出 `enable_new_route == 1` 后，loopback 流走 HPAE 新路径时会缺失的行为：

### 4.1 高优先级：会导致功能异常

| 编号 | 缺失行为 | 原 AudioEndpoint 位置 | 影响 | 建议迁移位置 |
| --- | --- | --- | --- | --- |
| GAP-01 | **`isLoopback` 未透传到 `IAudioSinkAttr`** | `AudioEndpointInner::InitSinkAttr` | HDI 层不知道当前流是 loopback，不会在 sink init 时调 `DoSetOutputRoute()`，可能导致低时延建链失败 | `HpaeFastSinkOutputNode::RenderSinkInit` 或 `HpaeFastRendererManager::InitSinkInner` |
| GAP-02 | **零音量检测未绕过 loopback 流** | `AudioEndpointInner::ProcessData` 中 `val = isExistLoopback_ ? 1 : val` | loopback 播放被 `ZeroVolumeCheck` 误判为零音量并停 sink，导致 loopback 捕获端收不到数据 | `HpaeFastSinkOutputNode::ZeroVolumeCheck` |
| GAP-03 | **loopback capturer 数据写入未跳过** | `AudioProcessInServer::WriteToSpecialProcBuf` | loopback capturer 的数据由硬件直通，如果服务端仍往 process buffer 写数据，可能产生数据冲突或无效操作 | `RendererInServer` 或 HPAE server 链路中对应位置 |

### 4.2 中优先级：不影响核心通路但需要补齐

| 编号 | 缺失行为 | 原 AudioEndpoint 位置 | 影响 | 建议迁移位置 |
| --- | --- | --- | --- | --- |
| GAP-04 | **loopback capturer 后台录音权限检查未跳过** | `AudioProcessInServer::StartInner` / `Resume` | loopback capturer 可能在 Start/Resume 时被后台录音权限拦截 | `RendererInServer::Start` / `Resume` |
| GAP-05 | **HPAE 层无 loopback 流检测能力** | `AudioEndpointInner::GetAllReadyProcessData` 中 `isExistLoopback_` | 无法感知当前 manager 下是否有 loopback 流 | `HpaeFastRendererManager` session 管理 |

### 4.3 低优先级：链路仍可达但需要确认

| 编号 | 缺失行为 | 原位置 | 影响 | 建议 |
| --- | --- | --- | --- | --- |
| GAP-06 | **`AudioEndpointConfig.isLoopback` 未通过 HPAE 路径设置** | `AudioService::GetAudioProcess` | HPAE 路径不走 `GetAudioProcess`，不构建 `AudioEndpointConfig` | `HpaeRendererStreamImpl` 或 `HpaeFastRendererManager` 通过 `streamInfo` 传递 |
| GAP-07 | **`RendererInClient` 未显式透传 `isLoopback`** | `FastAudioStream::InitializeAudioProcessConfig` | `AudioProcessConfig` 结构体中 `rendererInfo.isLoopback` 仍由 `AudioRenderer` 设置，IPC 结构体可以携带，但 `RendererInClient` 没有像 `FastAudioStream` 那样显式赋值 | 确认 `AudioProcessConfig` 结构体序列化是否已包含 `isLoopback`；若是，则无需额外处理；若否，需在 `RendererInClient::ConstructConfig` 中补齐 |

## 5. 影响分析

### 5.1 `enable_new_route == 0` 时

loopback 走原 `FastAudioStream -> AudioProcessInClient -> AudioProcessInServer -> AudioEndpoint -> FastAudioRenderSink` 路径，所有 loopback 逻辑正常生效。

### 5.2 `enable_new_route == 1` 时

loopback 流的客户端入口被切入 `RendererInClient`，服务端被切入 `IpcStreamInServer -> RendererInServer -> HpaeAdapterManager -> HpaeRendererStreamImpl -> HpaeManager -> HpaeFastRendererManager -> HpaeFastSinkOutputNode`。

此时以下行为异常：

1. **`HpaeFastSinkOutputNode::RenderSinkInit`** 组装 `IAudioSinkAttr` 时未设置 `isLoopback`，导致 `FastAudioRenderSink::Init` 不调 `DoSetOutputRoute()`，可能影响低时延建链
2. **`HpaeFastSinkOutputNode::ZeroVolumeCheck`** 没有 loopback 绕过逻辑，loopback renderer 输出静音数据时 sink 会被误停，导致硬件回声中断
3. 服务端 loopback capturer 的权限检查和数据写入跳过逻辑未被迁移

### 5.3 不受影响的能力

以下 loopback 能力位于公共/策略层，不受 HPAE 迁移影响：

- loopback 实例数限制（`AudioServer::CheckMaxLoopbackInstances`）
- loopback 流计数管理（`AudioService` 原子计数器）
- 卡拉 OK DSP 参数下发（`SetKaraokeParameters`）
- loopback 硬件能力查询（`IsAudioLoopbackSupported`）
- loopback 流销毁时 `DisableLoopback`（`AudioService::DisableLoopback`）
- policy 并发让路（`AudioPipeSelector` offload concession）
- 卡拉 OK app 后台暂停（`AudioStreamCollector`）
- SLE/Nearlink loopback 支持
- 客户端 `AudioLoopbackPrivate` 状态机和 fast status 监控

## 6. 建议迁移方案

### 6.1 GAP-01：`isLoopback` 透传到 sink attr

需要补齐的位置：
- `HpaeFastRendererManager::InitSinkInner` 中组装 `IAudioSinkAttr` 时，从 sink info 或 session stream info 中读取 `isLoopback` 并设置到 `attr.isLoopback`
- 或者 `HpaeFastSinkOutputNode::RenderSinkInit` 中接收并传递

### 6.2 GAP-02：零音量检测绕过 loopback

需要补齐的位置：
- `HpaeFastRendererManager` 维护 `isExistLoopback_` 状态（在 `CreateStream` 时从 streamInfo 检测并缓存）
- `HpaeFastSinkOutputNode::ZeroVolumeCheck` 读取该状态，当 `isExistLoopback_ == true` 时强制 `val = 1`

### 6.3 GAP-03：loopback capturer 数据写入跳过

需要确认：当前 HPAE 路径中 capturer 的数据路径是否与 `AudioProcessInServer::WriteToSpecialProcBuf` 等价。如果是，需要在 `RendererInServer` 或 HPAE 对应位置补齐 `CHECK_AND_RETURN_RET(!isLoopback, SUCCESS)` 逻辑。

### 6.4 GAP-04：loopback capturer 后台录音权限绕过

需要在 `RendererInServer::Start` / `Resume` 中补齐对 `capturerInfo.isLoopback` 的检查，跳过后台录音权限验证。

### 6.5 GAP-05/06/07：flag 传递链

确认 `AudioProcessConfig` 结构体通过 IPC 序列化后 `isLoopback` 字段是否保留。如果保留，则 `AudioServer::CreateAudioProcessInner` 仍能读到该字段；后续需要确保该字段能从 `AudioProcessConfig` -> `RendererInServer` -> `HpaeAdapterManager` -> `HpaeRendererStreamImpl` -> `HpaeManager` -> `HpaeFastRendererManager` 完整传递。

## 7. 与已有文档的关联

| 文档 | loopback 相关内容 | 说明 |
| --- | --- | --- |
| `audio_endpoint_to_hpae_mapping.md` | 明确标注 `ReadFromEndpoint`、`ConfigInputPoint`、`GetFastSource` 等录制侧方法为"不在本次范围" | loopback 涉及的 capture 侧逻辑属于此范围 |
| `low_latency_to_hpae_design.md` | 未提及 loopback | 设计文档未覆盖 loopback 迁移 |
| `low_latency_to_hpae_validation.md` | 未提及 loopback | 验证文档未覆盖 loopback |
| `low_latency_full_analysis.md` | 有 loopback 专项测试描述 | loopback 被列为低时延核心能力之一 |
| `low_latency_test_cases.md` | 包含 loopback 回归用例（`REG-LP-001~004`）和联调用例（`INT-CAP-004`） | 这些用例在 HPAE 新路径下需要重新验证 |

## 8. 结论

AudioLoopback 归一到 HPAE 后存在 **5 个明确的功能缺失**（GAP-01~GAP-05），其中 GAP-01（sink attr 未传 isLoopback）和 GAP-02（零音量检测未绕过）最可能导致 loopback 功能异常。

当前状态：

- `enable_new_route == 0`：loopback 功能正常
- `enable_new_route == 1`：loopback 功能大概率异常，需要补齐上述 gap 后才能正常工作
