# 低时延归一到 HPAE 验证说明

## 1. 验证范围

本轮验证聚焦以下内容：

1. 代码实现是否与设计链路一致
2. 低时延 flag 是否能进入 HPAE 相关打开端口和建流链路
3. 文档是否覆盖分析、设计、实现边界和残余风险

按当前要求，本轮先不新增 UT，UT 等完整开发后统一补充。

## 2. 静态验证结果

### 2.1 客户端入口

- `services/audio_service/client/src/i_audio_stream.cpp`
  - 新路由打开时，`FAST_STREAM / VOIP_STREAM` 创建 `RendererInClient`

- `frameworks/native/audiorenderer/src/audio_renderer.cpp`
  - 普通低时延修正为 `AUDIO_FLAG_MMAP`
  - VOIP 低时延保持 `AUDIO_FLAG_VOIP_FAST`

- `services/audio_service/client/src/renderer_in_client.cpp`
  - `ConstructConfig` 允许 `AUDIO_FLAG_MMAP / AUDIO_FLAG_VOIP_FAST`
  - `InitIpcStream` 通过 `CreateAudioProcess` 进入服务端
  - `GetDefaultCallbackBufferDurationInUs()` 已对低时延 renderer 单独计算
  - 低时延等待超时已从普通 `1500ms` 调整为 `40ms`，与 legacy fast client 对齐

### 2.2 打开端口链路

- `services/audio_policy/server/domain/volume/src/audio_adapter_manager.cpp`
  - `IsPaRoute` 使用 `persist.multimedia.enable_new_route`
  - `IsLowLatencyRoute` 已覆盖 `FAST / VOIP_FAST`
  - 输出低时延命中 `OpenPaAudioPort`
  - `OpenPaAudioPort` 调用 `audioServiceAdapter_->OpenAudioPort(..., AudioModuleInfo)`

- `frameworks/native/audioadapter/src/pro_audio_service_adapter_impl.cpp`
  - `OpenAudioPort` 继续调用 `IHpaeManager::GetHpaeManager().OpenAudioPort(audioModuleInfo)`

### 2.3 建流链路

- `services/audio_service/server/src/audio_server.cpp`
  - 新路由打开时，`IsNormalIpcStream` 返回 `true`

- `services/audio_service/server/src/renderer_in_server.cpp`
  - `Init` 调用 `IStreamManager::GetPlaybackManager(...).CreateRender`

- `services/audio_service/server/src/i_stream_manager.cpp`
  - 普通播放在 HPAE 场景下使用 `HpaeAdapterManager`

- `services/audio_service/server/src/hpae_adapter_manager.cpp`
  - 创建 `HpaeRendererStreamImpl`

- `services/audio_service/server/src/hpae_renderer_stream_impl.cpp`
  - `InitParams` 调用 `IHpaeManager::GetHpaeManager().CreateStream`
  - `OnStatusUpdate(OPERATION_UPDATE_SPANSIZE)` 已刷新本地 span

### 2.4 HPAE fast output 与 span 同步

- `services/audio_engine/node/src/hpae_fast_sink_output_node.cpp`
  - `DoProcess()` 已在 `PrepareNextLoop()` 后调用 `AbsoluteSleep(wakeUpTime)`
  - `PrepareNextLoop()` 已调用 `SetCurWriteFrame()` / `SetCurReadFrame()`
  - 提前唤醒时间已不再使用固定 `-1ms`，而是按 `spanDuration` 计算 `serverAheadReadTime_`
  - `WriteToDeviceBuffer()` 已接入 DFX、PCM dump、静音检测、最大振幅统计
  - `RenderSinkStart()` 后会重新触发 `needReSyncPosition_`
  - `ReSyncPosition()` 已补齐 `ResetCurReadWritePos(nextWritePos, nextWritePos, false)`，
    用于修正 stop 后再次 start 时的 `writeIndex/readIndex` 不一致
- `services/audio_engine/manager/src/hpae_fast_renderer_manager.cpp`
  - `OnRequestLatency()` 已不再在每轮 fast 数据处理中调用 `sinkOutputNode_->GetLatency()`
  - HDI sink latency 改为只在 `HpaeRendererStreamImpl` 的显式查询路径中获取，与 `AudioEndpoint` 行为对齐
- `services/audio_service/server/src/renderer_in_server.cpp` /
  `services/audio_service/common/src/futex_tool.cpp`
  - 已补 client/server 共享 buffer `readFrame` 推进与 futex wake 链路的 trace，便于定位 wake 丢失或 timeout 边界竞争

- `services/audio_engine/manager/src/hpae_fast_renderer_manager.cpp`
  - move-stream 后会调用 `sinkOutputNode_->RefreshSpanSize()`

- `services/audio_service/server/src/renderer_in_server.cpp`
  - `OPERATION_UPDATE_SPANSIZE` 已刷新 server buffer 并通知 client

- `services/audio_service/client/src/renderer_in_client_public.cpp`
  - `UPDATE_SPANSIZE` 后会重新 `InitSharedBuffer()`，callback 模式下重建 callback buffer

## 3. Review 结论

### 3.1 本轮已收口问题

1. `RendererInClient::GetInstance` 参数不匹配问题已修正
2. 普通 `FAST` 的低时延 flag 已从混用 `AUDIO_FLAG_VOIP_FAST` 调整为 `AUDIO_FLAG_MMAP`
3. `VOIP_FAST` 已纳入 `IsLowLatencyRoute` 判定

### 3.2 当前仍需联调确认

1. `persist.multimedia.enable_new_route` 打开后，普通流统一进入 IPC 的影响面是否符合预期
2. 低时延普通流与 VOIP 低时延流在设备切换、重建流场景下的行为是否一致
3. `OpenPaAudioPort -> ProAudioServiceAdapterImpl -> HpaeManager::OpenAudioPort` 在线上环境中的回调和时序是否稳定
4. `RendererInServer -> HpaeRendererStreamImpl -> HpaeManager::CreateStream` 在真实设备上的首包、停启、切路由行为是否符合预期
5. `HpaeFastSinkOutputNode` 输出给 DSP 的最终 span 数据，与 `renderFrameData_` 的有效长度和尾部补零是否一致
6. DSP 读取共享内存后会清空 buffer 的场景下，`serverAheadReadTime_` 是否足以覆盖线程调度抖动
7. `RendererInClientInner` 在低时延 callback 模式下，`WaitForBufferNeedOperate()` 的 timeout 是否恢复到 fast client 预期

## 4. 本轮未做内容

1. 未执行完整 `hb build`
2. 未执行集成联调
3. 未新增 UT
