# 低时延接入 HPAE 设计

## 1. 当前方案总览

当前代码已经演进为“新路由开关控制”的方案，核心开关是：

- `persist.multimedia.enable_new_route`

开关关闭时，播放侧保持原有行为。

开关打开时：

1. `FAST_STREAM / VOIP_STREAM` 的播放流在客户端入口改为创建 `RendererInClient`。
2. 服务端 `IsNormalIpcStream()` 直接返回 `true`，所有 `CreateAudioProcess` 请求都走 `IpcStreamInServer` 路径。
3. 策略层 `IsPaRoute()` 对低时延路由做条件化放行，使其进入 `OpenPaAudioPort()`。

## 2. 创建链路

### 2.1 开关关闭

```mermaid
flowchart LR
    A[IAudioStream::GetPlaybackStream FAST_STREAM] --> B[FastAudioStream]
    B --> C[AudioProcessInClient]
    C --> D[AudioService::GetAudioProcess]
```

### 2.2 开关打开

```mermaid
flowchart LR
    A[IAudioStream::GetPlaybackStream FAST_STREAM/VOIP_STREAM] --> B[RendererInClient]
    B --> C[AudioServer::CreateAudioProcess]
    C --> D[AudioServer::IsNormalIpcStream == true]
    D --> E[IpcStreamInServer]
    E --> F[RendererInServer]
    F --> G[HpaeAdapterManager]
    G --> H[HpaeRendererStreamImpl]
    H --> I[HpaeManager::CreateStream]
```

### 2.3 通路选择/打开详细链路

```mermaid
flowchart LR
    A[AudioCoreService::ProcessOutputPipeNew] --> B[AudioCoreService::OpenNewAudioPortAndRoute]
    B --> C[AudioAdapterManager::OpenAudioPort]
    C --> D[AudioAdapterManager::OpenPaAudioPort]
    D --> E[ProAudioServiceAdapterImpl::OpenAudioPort]
    E --> F[HpaeManager::OpenAudioPort]
```

### 2.4 CreateRendererClient/OpenAudioPort 时序图

```mermaid
sequen
+ceDiagram
    participant AR as AudioRenderer
    participant ICP as AudioCoreServicePrivate
    participant APS as AudioPolicyManager
    participant AAM as AudioAdapterManager
    participant ASA as ProAudioServiceAdapterImpl
    participant HM as HpaeManager

    Note over AR: 低时延流已通过 CreateRendererClient 选中低时延 routeFlag
    ICP->>ICP: ProcessOutputPipeNew(pipeInfo, flag, reason)
    ICP->>ICP: OpenNewAudioPortAndRoute(pipeInfo, paIndex)
    ICP->>APS: OpenAudioPort(pipeInfo, paIndex)
    APS->>AAM: OpenAudioPort(pipeInfo, paIndex)
    AAM->>AAM: IsPaRoute(routeFlag)
    AAM->>AAM: OpenPaAudioPort(pipeInfo, paIndex, moduleArgs)
    AAM->>AAM: IsLowLatencyRoute(routeFlag)
    AAM->>AAM: GetSinkIdInfoAndIdType(...)
    AAM->>AAM: CreateSinkPort(...)
    alt engineFlag == 1
        AAM->>ASA: OpenAudioPort(lib, moduleInfo)
        ASA->>HM: OpenAudioPort(audioModuleInfo)
        HM-->>ASA: OnOpenAudioPortCb / portId
        ASA-->>AAM: paIndex / portId
    else engineFlag != 1
        AAM->>ASA: OpenAudioPort(lib, moduleArgs)
        ASA-->>AAM: paIndex
    end
    AAM-->>APS: ioHandle
    APS-->>ICP: ioHandle
```

### 2.5 CreateStream 时序图

```mermaid
sequenceDiagram
    participant AR as audio_renderer.cpp
    participant RIC as RendererInClient
    participant AS as AudioServer
    participant IIS as IpcStreamInServer
    participant RIS as RendererInServer
    participant ISM as IStreamManager
    participant HAM as HpaeAdapterManager
    participant HRS as HpaeRendererStreamImpl
    participant HM as HpaeManager

    AR->>RIC: GetPlaybackStream(FAST_STREAM/VOIP_STREAM)
    RIC->>RIC: ConstructConfig()
    RIC->>AS: CreateAudioProcess(config, ...)
    AS->>AS: IsNormalIpcStream(config)
    AS->>IIS: Create IpcStreamInServer
    IIS->>RIS: Create RendererInServer
    RIS->>RIS: ProcessManagerType()
    RIS->>ISM: GetPlaybackManager(PLAYBACK)
    ISM-->>RIS: HpaeAdapterManager
    RIS->>HAM: CreateRender(processConfig, stream)
    HAM->>HAM: CreateRendererStream(processConfig, deviceName)
    HAM->>HRS: new HpaeRendererStreamImpl(processConfig, ...)
    HRS->>HRS: InitParams(deviceName)
    HRS->>HM: CreateStream(streamInfo)
    HM-->>HRS: SUCCESS
    HRS-->>HAM: rendererStream
    HAM-->>RIS: stream
    RIS-->>IIS: stream ready
    IIS-->>AS: ipc stream ready
    AS-->>RIC: ipcProxy
```

## 3. 关键代码点

### 3.1 客户端入口

文件：

- `services/audio_service/client/src/i_audio_stream.cpp`

当前逻辑：

- `streamClass == FAST_STREAM || streamClass == VOIP_STREAM` 时，读取 `persist.multimedia.enable_new_route`
- 开关为 `1` 时，创建 `RendererInClient::GetInstance(...)`
- 否则仍创建 `FastAudioStream`
- 普通 `FAST` 映射为 `AUDIO_FLAG_MMAP`
- `VOIP FAST` 继续映射为 `AUDIO_FLAG_VOIP_FAST`

### 3.2 RendererInClient 配置透传

文件：

- `services/audio_service/client/src/renderer_in_client.cpp`

当前逻辑：

- `ConstructConfig()` 已允许：
  - `AUDIO_FLAG_MMAP`
  - `AUDIO_FLAG_VOIP_FAST`
  - `AUDIO_FLAG_NORMAL`
  - `AUDIO_FLAG_VOIP_DIRECT`
  - `AUDIO_FLAG_DIRECT`
  - `AUDIO_FLAG_3DA_DIRECT`

因此低时延 `rendererFlags` 不会在这里被清零。

### 3.3 服务端分流

文件：

- `services/audio_service/server/src/audio_server.cpp`

当前逻辑：

- `IsNormalIpcStream()` 先读取 `persist.multimedia.enable_new_route`
- 开关打开时直接 `return true`

这意味着当前实现不是“只让低时延播放走 `IpcStreamInServer`”，而是“开关打开后统一走 `IpcStreamInServer`”。

### 3.4 服务端进入 HPAE 建流

文件：

- `services/audio_service/server/src/renderer_in_server.cpp`
- `services/audio_service/server/src/i_stream_manager.cpp`
- `services/audio_service/server/src/hpae_adapter_manager.cpp`
- `services/audio_service/server/src/hpae_renderer_stream_impl.cpp`

当前逻辑：

- `RendererInServer::Init()` 调用 `IStreamManager::GetPlaybackManager(...).CreateRender()`
- 普通播放 manager 在 HPAE 场景下返回 `HpaeAdapterManager`
- `HpaeAdapterManager` 创建 `HpaeRendererStreamImpl`
- `HpaeRendererStreamImpl::InitParams()` 调用 `IHpaeManager::GetHpaeManager().CreateStream()`

### 3.5 策略层打开端口

文件：

- `services/audio_policy/server/domain/volume/src/audio_adapter_manager.cpp`
- `services/audio_policy/server/service/service_main/src/audio_core_service_private.cpp`
- `frameworks/native/audioadapter/src/pro_audio_service_adapter_impl.cpp`
- `services/audio_engine/manager/src/hpae_manager.cpp`

当前逻辑：

- `ProcessOutputPipeNew()` 调用 `OpenNewAudioPortAndRoute()`
- `OpenNewAudioPortAndRoute()` 调用 `AudioAdapterManager::OpenAudioPort()`
- `IsPaRoute()` 先读取 `persist.multimedia.enable_new_route`
- 对 `IsLowLatencyRoute(routeFlag)` 返回开关值
- 其余 direct/hwdecoding 仍保持原分流

`OpenPaAudioPort()` 中：

- 输出侧如果命中 `IsLowLatencyRoute(routeFlag)`，不走 `CreateHdiSinkPort()`
- 改为复用原 `OpenNotPaAudioPort()` 的低时延输出逻辑：
  - `GetSinkIdInfoAndIdType()`
  - 按 route flag 设置 `attr.audioStreamFlag`
  - 调用 `CreateSinkPort()`
- 在 `engineFlag == 1` 场景下继续调用 `ProAudioServiceAdapterImpl::OpenAudioPort(...)`
- `ProAudioServiceAdapterImpl::OpenAudioPort(...)` 最终调用 `HpaeManager::OpenAudioPort(...)`

普通输出仍走 `CreateHdiSinkPort()`

## 4. 当前低时延判定

当前 `IsLowLatencyRoute(uint32_t routeFlag)` 的实现包含：

- `AUDIO_OUTPUT_FLAG_FAST`
- `AUDIO_OUTPUT_FLAG_VOIP_FAST`
- `AUDIO_INPUT_FLAG_FAST`
- `AUDIO_INPUT_FLAG_VOIP_FAST`

## 5. 当前方案的实际含义

综合现状，当前代码表达的是：

1. 用系统参数统一控制是否启用“新路由”
2. 新路由打开后，低时延播放从客户端入口切到 `RendererInClient`
3. 低时延普通流使用 `AUDIO_FLAG_MMAP`，低时延 VOIP 流使用 `AUDIO_FLAG_VOIP_FAST`
4. 服务端按统一 IPC 路径建流，并继续进入 `HpaeRendererStreamImpl -> HpaeManager::CreateStream`
5. 策略层对低时延 routeFlag 放行到 `OpenPaAudioPort`，并继续进入 `HpaeManager::OpenAudioPort`

## 6. 残余问题

1. `OpenPaAudioPort()` 输出侧为了兼容历史 route flag，仍同时识别 `AUDIO_OUTPUT_FLAG_VOIP` / `AUDIO_OUTPUT_FLAG_VOIP_FAST`。
2. `IsNormalIpcStream()` 开关打开后放行所有流，影响范围大于“只迁移低时延”。
