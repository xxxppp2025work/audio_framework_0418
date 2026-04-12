# 低时延归一到 HPAE 分析记录

## 1. 分析目标

目标是把低时延播放通路归一到 HPAE 通路，重点确认两类链路：

1. 通路选择与打开链路
2. 流建立链路

本次只聚焦客户端、音频服务端、音频策略侧、HPAE 适配层，不展开 HpaeManager 内部更深的图节点创建逻辑。

随着后续迁移继续推进，当前分析范围还需要覆盖：

1. `HpaeFastRendererManager` / `HpaeFastSinkOutputNode`
2. move-stream 时的 spanSize 动态刷新
3. 客户端 callback/shared buffer 对低时延 span 的适配

## 2. 智能探索范围

### 2.1 代码结构发现

按以下目录和关键文件做结构扫描：

- `frameworks/native`
  - 客户端渲染、录制、adapter、公用参数工具
- `services/audio_service`
  - 音频服务端、`renderer_in_server`、`ipc stream`
- `services/audio_policy`
  - 通路选择、pipe 打开、route 与 flag 映射
- `services/audio_engine`
  - `HpaeManager`、renderer manager、stream create
- `test`
  - 现有 UT 分布，仅作为验证入口参考，本轮不新增 UT

### 2.2 关键字探索

按以下关键字做聚类搜索：

- 低时延相关：`fast`、`endpoint`、`process`
- 普通 IPC 播放相关：`renderer_in_server`、`renderer_in_client`
- HPAE 相关：`hpae`、`proAudio`
- 打开端口相关：`OpenAudioPort`、`OpenPaAudioPort`、`OpenNotPaAudioPort`
- 建流相关：`CreateAudioProcess`、`CreateRender`、`CreateStream`

## 3. 关键代码定位

### 3.1 客户端入口

- `services/audio_service/client/src/i_audio_stream.cpp`
  - `IAudioStream::GetPlaybackStream`
  - 决定 `FAST_STREAM / VOIP_STREAM` 创建 `FastAudioStream` 还是 `RendererInClient`

- `frameworks/native/audiorenderer/src/audio_renderer.cpp`
  - `DecideStreamClassAndUpdateRendererInfo`
  - 决定低时延 flag 如何映射到 `rendererFlags / originalFlag / streamClass`

- `services/audio_service/client/src/renderer_in_client.cpp`
  - `ConstructConfig`
  - `InitIpcStream`
  - 发起 `CreateAudioProcess`

### 3.2 服务端建流入口

- `services/audio_service/server/src/audio_server.cpp`
  - `IsNormalIpcStream`
  - 决定是否进入 `IpcStreamInServer`

- `services/audio_service/server/src/renderer_in_server.cpp`
  - `Init`
  - `ProcessManagerType`
  - 调用 `IStreamManager::GetPlaybackManager(...).CreateRender(...)`

- `services/audio_service/server/src/i_stream_manager.cpp`
  - 普通播放 manager 在 HPAE 场景下返回 `HpaeAdapterManager`

- `services/audio_service/server/src/hpae_adapter_manager.cpp`
  - `CreateRender`
  - `CreateRendererStream`

- `services/audio_service/server/src/hpae_renderer_stream_impl.cpp`
  - `InitParams`
  - 调用 `IHpaeManager::GetHpaeManager().CreateStream(...)`
  - `InitRingBuffer`
  - `OnStatusUpdate(OPERATION_UPDATE_SPANSIZE)`

### 3.3 策略层打开端口

- `services/audio_policy/server/service/service_main/src/audio_core_service_private.cpp`
  - `ProcessOutputPipeNew`
  - `OpenNewAudioPortAndRoute`

- `services/audio_policy/server/domain/volume/src/audio_adapter_manager.cpp`
  - `OpenAudioPort`
  - `OpenPaAudioPort`
  - `OpenNotPaAudioPort`
  - `IsPaRoute`

- `frameworks/native/audioadapter/src/pro_audio_service_adapter_impl.cpp`
  - `ProAudioServiceAdapterImpl::OpenAudioPort`
  - 调用 `IHpaeManager::GetHpaeManager().OpenAudioPort(...)`

- `services/audio_engine/manager/src/hpae_manager.cpp`
  - `HpaeManager::OpenAudioPort`
  - `HpaeManager::CreateStream`

### 3.4 HPAE fast 输出与 span 同步

- `services/audio_engine/manager/src/hpae_fast_renderer_manager.cpp`
  - fast sink class 对应的 renderer manager
  - move-stream 后负责刷新 sink output span 并回调上层

- `services/audio_engine/node/src/hpae_fast_sink_output_node.cpp`
  - `DoProcess`
  - `PrepareDeviceBuffer`
  - `PrepareNextLoop`
  - `WriteToDeviceBuffer`
  - `RefreshSpanSize`

- `services/audio_service/client/src/renderer_in_client_public.cpp`
  - `UPDATE_SPANSIZE` 后重新 `InitSharedBuffer()` / `InitCallbackBuffer()`

## 4. 分析结论

### 4.1 打开端口链路

目标链路在仓库内真实存在：

`ProcessOutputPipeNew`
-> `OpenNewAudioPortAndRoute`
-> `AudioAdapterManager::OpenAudioPort`
-> `OpenPaAudioPort`
-> `ProAudioServiceAdapterImpl::OpenAudioPort`
-> `HpaeManager::OpenAudioPort`

当前需要补的是：让低时延 route 在新路由开关打开时命中 `OpenPaAudioPort`，而不是继续走 `OpenNotPaAudioPort`。

当前代码已进一步落地为：

1. `IsLowLatencyRoute()` 已统一覆盖 `FAST / VOIP_FAST`
2. 输出低时延命中 `OpenPaAudioPort()` 后，复用原 `CreateSinkPort` 的 `idInfo/idType` 逻辑
3. 端口打开后继续进入 `ProAudioServiceAdapterImpl -> HpaeManager::OpenAudioPort`

### 4.2 建流链路

目标链路在仓库内真实存在：

`audio_renderer.cpp`
-> `RendererInClient`
-> `CreateAudioProcess`
-> `IpcStreamInServer`
-> `RendererInServer`
-> `HpaeAdapterManager`
-> `HpaeRendererStreamImpl`
-> `HpaeManager::CreateStream`

当前需要补的是：

1. 客户端让低时延创建 `RendererInClient`
2. 低时延 flag 能透传到 `RendererInServer`
3. 服务端在新路由开关打开时让对应流走 IPC 建流

当前代码已继续补上后半段：

1. sink class 为 `primary_mmap` / `primary_mmap_voip` / `a2dp_fast` 时，HPAE 选择 `HpaeFastRendererManager`
2. 低时延输出在 HPAE 内由 `HpaeFastSinkOutputNode` 承接 MMAP buffer、时序、写 DSP、DFX、PCM dump
3. move-stream 时，新的 spanSize 从 sink `GetMmapBufferInfo()` 回流到 `HpaeRendererStreamImpl`、
   `RendererInServer` 和 `RendererInClientInner`
4. 客户端 callback buffer 默认时长已跟随低时延 span 调整，不再完全沿用普通播放 buffer
5. DSP 与框架共用的写 buffer 会在 DSP 读走后被清空，因此提前唤醒时间不能再固定写死为 `-1ms`，
   需要按 `spanDuration` 计算 ahead 时间以覆盖调度抖动

### 4.3 发现的关键风险

1. 普通 `FAST` 与 `VOIP_FAST` 的 flag 语义容易混用，必须区分 `AUDIO_FLAG_MMAP` 和 `AUDIO_FLAG_VOIP_FAST`
2. `persist.multimedia.enable_new_route` 当前是统一开关，打开后影响面大于“只迁移低时延”
3. HpaeManager 之后的更深层创建逻辑不在本次实现范围，需要在文档里明确边界
4. 低时延 spanSize 的真值来源已从 policy xml 转向 sink `GetMmapBufferInfo()`；move-stream 后需要继续围绕这一点做联调确认
5. `OpenPaAudioPort()` 输出低时延分支里仍残留 `AUDIO_OUTPUT_FLAG_VOIP` 与 `VOIP_FAST` 混用判断，后续联调时需要重点关注
