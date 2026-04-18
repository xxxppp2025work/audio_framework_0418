# 低时延归一 HPAE 迁移 — 未实现特性清单

## 1. 分析依据

| 项 | 内容 |
| --- | --- |
| 分析时间 | 2026-04-15 |
| 参考文档 | `low_latency_full_analysis.md`（全量特性规格）、`low_latency_to_hpae_design.md`（HPAE 设计）、`low_latency_to_hpae_validation.md`（验证状态）、`loopback_to_hpae_migration_status.md`（loopback 迁移） |
| 分析方法 | 交叉比对全量特性清单与当前 HPAE 代码实现，逐项确认迁移状态 |

## 2. Loopback 相关 GAP（全部已解决）

根据 `loopback_to_hpae_migration_status.md` 中识别的 7 个 GAP：

| GAP | 描述 | 状态 | 说明 |
| --- | --- | --- | --- |
| GAP-01 | `isLoopback` 透传到 `IAudioSinkAttr` | **已解决** | `hpae_fast_renderer_manager.cpp` 中 `attr.isLoopback = sinkInfo_.isLoopback` |
| GAP-02 | 零音量检测绕过 loopback | **已解决** | `hpae_fast_sink_output_node.cpp` 中 `ZeroVolumeCheck()` 有 `CHECK_AND_RETURN(!isExistLoopback_)` |
| GAP-03 | Loopback capturer 数据写入跳过 | **已解决** | `CapturerInServer::ReadData`(L397) 和 `OnReadData`(L466) 已有 `isLoopback` 跳过逻辑，等效于原路径 `WriteToSpecialProcBuf` 的 loopback 绕过 |
| GAP-04 | Loopback capturer 后台录音权限绕过 | **已解决** | `CapturerInServer::StartInner` 中添加 `!processConfig_.capturerInfo.isLoopback` 检查，跳过后台录音权限（硬件直通场景） |
| GAP-05 | `isExistLoopback_` 检测 | **已解决** | `HpaeFastRendererManager` 有 `loopbackSessionIds_` + 原子 `isExistLoopback_` + `UpdateLoopbackState()` |
| GAP-06 | `AudioEndpointConfig.isLoopback` 传递 | **已解决** | 通过 `HpaeStreamInfo` 替代 `AudioEndpointConfig` 传递 |
| GAP-07 | `RendererInClient` 是否透传 `isLoopback` | **已确认** | `RendererInClient::ConstructConfig` 拷贝完整 `rendererInfo_` 结构体，`audio_info.h` 中 `Marshalling/Unmarshalling` 已包含 `isLoopback` 和 `loopbackMode` 字段序列化 |

## 3. 录制通路（框架已实现，关键特性缺失）

HPAE 录制侧已有 `HpaeFastCapturerManager` + `HpaeFastSourceInputNode`，基础通路已建。但以下特性未实现：

| 缺失特性 | 原 AudioEndpoint 实现 | 影响 |
| --- | --- | --- |
| **Fast Capture Injector** | `AudioEndpoint::AddCaptureInjector` / `RemoveCaptureInjector` / `InjectToCaptureDataProc` | VoIP 录制注入能力。当前 `HpaeFastCapturerManager::AddCaptureInjector` 和 `RemoveCaptureInjector` 是空实现（no-op stub），直接返回 SUCCESS |
| **Fast Inner Capture / Dup Stream** | `AudioEndpoint::EnableFastInnerCap` / `DisableFastInnerCap` / `InitDupStream` / `InitDupBuffer` / `ProcessToDupStream` | 内录/耳返/双流机制。HPAE fast path 中完全没有 dup stream 支持；非 fast 的 `HpaeInnerCapturerManager` 存在但不能用于 fast 路径 |
| **RebuildCaptureInjector** | `AudioProcessInServer::RebuildCaptureInjector` | 录制注入器在设备切换时重建，HPAE 路径没有此能力 |
| **capturer_in_server HPAE 感知** | 旧路径通过 `AudioProcessInServer` 直连 `AudioEndpoint` | `capturer_in_server.cpp` 中没有任何 HPAE/hpae/new_route 引用，完全不感知新路径 |

## 4. 其他低时延核心特性未迁移

| 缺失特性 | 原实现位置 | 说明 |
| --- | --- | --- |
| **Audio Haptics Sync** | `AudioProcessInClient/Server::SetAudioHapticsSyncId` / `AudioEndpoint::CheckAudioHapticsSync` | HPAE 全路径（含 fast path）无任何 haptics 引用 |
| **Static Renderer** | `AudioProcessInClient/Server` 中的 `SetLoopTimes` / `SetStaticRenderRate` / `ProcessAndSetStaticBuffer` / `ResetStaticPlayPosition` / `OnFirstFrameWriting` | HPAE fast path 中未发现 static 渲染支持 |
| **Fade In/Out** | `AudioProcessInClientInner::DoFadeInOut` / `ProcessCallbackFuc` 中接入 fade | 设计文档中 `HpaeFastRendererManager::SetSessionFade` 有 fade 逻辑，但需确认是否完整覆盖了 legacy fade 行为 |

## 5. 设计文档中明确标注的边界问题

根据 `low_latency_to_hpae_design.md` 第 10 节：

| 边界问题 | 说明 |
| --- | --- |
| **DSP buffer 对齐** | 更深层的 DSP buffer 对齐、完整时序校验、输出 cluster 细化，仍需继续补全 |
| **共享内存数据无损复用** | `RendererInServer` 刷新 spanSize 时会重建 server shared buffer，"流对象复用"已实现但"共享内存数据完全无损复用"仍有残余风险 |
| **IsNormalIpcStream 影响面** | 新路由开关打开后影响所有流，而非仅低时延流 |

## 6. 验证文档中标注的仍需联调确认项

根据 `low_latency_to_hpae_validation.md` 第 3.2 节：

| 编号 | 联调确认项 |
| --- | --- |
| VAL-01 | `persist.multimedia.enable_new_route` 打开后，普通流统一进入 IPC 的影响面是否符合预期 |
| VAL-02 | 低时延普通流与 VOIP 低时延流在设备切换、重建流场景下的行为是否一致 |
| VAL-03 | `OpenPaAudioPort -> ProAudioServiceAdapterImpl -> HpaeManager::OpenAudioPort` 在线上环境中的回调和时序是否稳定 |
| VAL-04 | `RendererInServer -> HpaeRendererStreamImpl -> HpaeManager::CreateStream` 在真实设备上的首包、停启、切路由行为是否符合预期 |
| VAL-05 | `HpaeFastSinkOutputNode` 输出给 DSP 的最终 span 数据，与 `renderFrameData_` 的有效长度和尾部补零是否一致 |
| VAL-06 | DSP 读取共享内存后会清空 buffer 的场景下，`serverAheadReadTime_` 是否足以覆盖线程调度抖动 |
| VAL-07 | `RendererInClientInner` 在低时延 callback 模式下，`WaitForBufferNeedOperate()` 的 timeout 是否恢复到 fast client 预期 |

## 7. 优先级总结

### 7.1 P0 — 会导致功能异常（必须优先修复）

| 编号 | 缺失项 | 风险 |
| --- | --- | --- |
| P0-01 | GAP-03：Loopback capturer 数据写入跳过 | **已解决** — `CapturerInServer::ReadData`/`OnReadData` 已有 loopback 跳过 |
| P0-02 | GAP-04：Loopback capturer 后台录音权限绕过 | **已解决** — `CapturerInServer::StartInner` 已添加 `!isLoopback` 检查 |
| P0-03 | Fast Capture Injector 空实现 | VoIP 录制注入在 HPAE fast path 下完全无效 |
| P0-04 | GAP-07：需确认 `isLoopback` 是否通过 IPC 序列化完整传递 | **已确认** — IPC 序列化已包含 `isLoopback` 和 `loopbackMode` 字段 |

### 7.2 P1 — 功能缺失但不一定阻塞主通路

| 编号 | 缺失项 | 影响 |
| --- | --- | --- |
| P1-01 | Fast Inner Capture / Dup Stream | 内录/耳返在 fast path 不可用 |
| P1-02 | Audio Haptics Sync | 触觉反馈同步能力缺失 |
| P1-03 | Static Renderer | 静态渲染模式在 HPAE fast path 不可用 |
| P1-04 | capturer_in_server HPAE 感知 | 录制服务端完全不感知新路径，可能在边界场景行为不一致 |
| P1-05 | Fade In/Out 完整性确认 | 需确认 `SetSessionFade` 是否完整覆盖 legacy fade 行为 |

### 7.3 P2 — 设计边界 / 需联调确认

| 编号 | 缺失项 | 说明 |
| --- | --- | --- |
| P2-01 | DSP buffer 对齐完整性 | 更深层的 DSP buffer 对齐和输出 cluster 细化 |
| P2-02 | 共享内存数据无损复用 | spanSize 刷新时仍有残余风险 |
| P2-03 | VAL-01~VAL-07 联调确认 | 验证文档中标注的 7 项仍需联调确认 |
| P2-04 | IsNormalIpcStream 影响面 | 新路由开关影响所有流而非仅低时延 |

## 8. 已迁移特性确认

以下特性已在 HPAE 新路径中实现：

| 特性 | 迁移位置 |
| --- | --- |
| Fast Playback mmap 通路 | `HpaeFastRendererManager` + `HpaeFastSinkOutputNode` |
| Fast Capture mmap 通路（基础） | `HpaeFastCapturerManager` + `HpaeFastSourceInputNode` |
| 共享内存 process-endpoint 框架 | `HpaeRendererStreamImpl` RingBuffer 弹性化 |
| 客户端入口切换 | `RendererInClient` 替代 `FastAudioStream` |
| 服务端统一 IPC 建流 | `IpcStreamInServer` + `RendererInServer` |
| 策略层 OpenPaAudioPort | `AudioAdapterManager::OpenPaAudioPort` |
| HPAE sink class 路由 | `IHpaeRendererManager::CreateRendererManager` 选择 fast manager |
| Move-stream + spanSize 同步 | `RefreshSpanSize` -> `OPERATION_UPDATE_SPANSIZE` 全链路 |
| 零音量检测停流/恢复 | `HpaeFastSinkOutputNode::ZeroVolumeCheck` + loopback 绕过 |
| 绑核 | `HpaeFastSinkOutputNode::BindCore` |
| Latency Measurement | `InitLatencyMeasurement` / `CheckPlaySignal` |
| Server ahead read time 动态计算 | 按 `spanDuration` 计算，支持系统参数覆盖 |
| Loopback session 追踪 | `loopbackSessionIds_` + 原子 `isExistLoopback_` |
| Loopback sink attr 透传 | `attr.isLoopback = sinkInfo_.isLoopback` |
| Standby/Suspend | Manager 和 Output Node 双层 suspend 逻辑 |
| DFX / PCM dump / 最大振幅统计 | `WriteToDeviceBuffer` 中接入 |
| 音量初始化 | VOIP_FAST 用共享 `STREAM_VOICE_CALL` 音量，其他 fast 显式 `1.0` |

## 9. 与已有文档的关联

| 文档 | 与本文的关系 |
| --- | --- |
| `low_latency_full_analysis.md` | 全量特性规格基线，本文对照其第 8 节和第 21 节逐项检查 |
| `low_latency_to_hpae_design.md` | HPAE 设计主文档，本文在其第 10 节边界基础上展开差距分析 |
| `low_latency_to_hpae_validation.md` | 验证状态文档，本文第 6 节直接引用其待确认项 |
| `loopback_to_hpae_migration_status.md` | Loopback 专项迁移状态，本文第 2 节更新其 GAP 状态 |
| `low_latency_p0_execution_backlog.md` | P0 执行任务清单，本文识别的新 GAP 应同步补充到该 backlog |
| `audio_endpoint_to_hpae_mapping.md` | Endpoint 到 HPAE 映射关系，其中标注"不在本次范围"的录制侧方法属于本文第 3 节缺失范围 |
