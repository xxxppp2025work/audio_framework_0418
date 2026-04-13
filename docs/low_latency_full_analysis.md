# 鸿蒙音频框架低时延全量规格与特性梳理

## 1. 分析范围

| 项 | 内容 |
| --- | --- |
| 仓库 | `multimedia_audio_framework` |
| 当前分支 | `master` |
| 分析时间 | 2026-04-12 |
| 重点关键词 | `low latency`、`fast`、`ultra fast`、`endpoint`、`processIn`、`mmap`、`standby`、`loopback` |
| 核心类 | `AudioEndpoint`、`FastAudioRenderSink`、`FastAudioCaptureSource`、`AudioProcessInClient`、`AudioProcessInServer`、`FastAudioStream` |
| 关联策略层 | `AudioCoreService`、`AudioPipeSelector`、`AudioCoreConfigManager`、`audio_policy_config_parser` |
| 关联对外接口 | C API、Inner API、OHAudio API、`IAudioStream` |

## 2. 一句话结论

| 结论项 | 结论 |
| --- | --- |
| 低时延主通路 | 当前仓的低时延主通路是 `FastAudioStream -> AudioProcessInClient -> AudioProcessInServer -> AudioEndpoint -> FastAudioRenderSink/FastAudioCaptureSource -> HDI mmap`。 |
| 核心机制 | 以 `mmap + 共享音频缓冲区 + 独立 callback loop + endpoint workloop + policy fast pipe` 为主。 |
| 默认 fast 周期 | 默认 fast span 为 `5ms`。 |
| ultra fast 周期 | ultra fast 输出周期为 `2.5ms`。 |
| fast 并发上限 | 策略层 `MAX_FAST_STREAM_COUNT = 6`，endpoint 层 `MAX_LINKED_PROCESS = 6`。 |
| fast 参数范围 | 普通 fast 播放要求 `48kHz + PCM + MONO/STEREO + S16/S32/F32`；普通 fast 录制要求更严，策略层只接受 `S16`。 |
| ultra fast 当前状态 | 代码链路已具备，但当前分支 `supportUltraFastBundleSet_` 为空，说明功能框架已在，产品白名单未打开。 |
| 设备限制 | ultra fast 当前只允许 `DEVICE_TYPE_SPEAKER`、`DEVICE_TYPE_EARPIECE`；primary HAL 上 fast 与 ultra fast 不允许并存。 |
| Bluetooth/A2DP | 已有蓝牙低时延、A2DP offload、绝对音量、重建 endpoint、快速切换等配套能力。 |
| 重构关注点 | 当前低时延并不是单类能力，而是 API、policy、endpoint、process、HDI、性能监控、standby、静音、loopback、Bluetooth 的系统级联动。 |

## 3. 端到端架构视图

```text
App / OHAudio / AudioRenderer / AudioCapturer
    -> IAudioStream::GetPlaybackStream/GetRecordStream
    -> FastAudioStream
    -> AudioProcessInClient
       - callback loop
       - shared buffer handle info sync
       - thread priority / core binding
    -> IPC / IAudioProcess
    -> AudioProcessInServer
       - process buffer config
       - resample / format convert
       - listener -> AudioEndpoint
    -> AudioEndpoint
       - endpoint key reuse
       - workloop / mix / read / write
       - zero-volume / standby / jank / latency measurement
    -> FastAudioRenderSink / FastAudioCaptureSource
       - HDI mmap buffer
       - AUDIO_MMAP_NOIRQ / AUDIO_MMAP_VOIP
    -> HDI / device

策略控制面:
AudioCoreService / AudioPipeSelector / AudioCoreConfigManager / AudioPolicyConfigParser
    -> 决定是否进入 FAST / VOIP FAST / ULTRA FAST / NORMAL route
```

## 4. 对外规格与可见能力

### 4.1 API/枚举规格

| 规格项 | 值/行为 | 代码位置 |
| --- | --- | --- |
| C API 延迟模式 | `AUDIOSTREAM_LATENCY_MODE_NORMAL = 0` | `interfaces/kits/c/common/native_audiostream_base.h` |
| C API 低时延模式 | `AUDIOSTREAM_LATENCY_MODE_FAST = 1` | 同上 |
| C API 超低时延模式 | `AUDIOSTREAM_LATENCY_MODE_ULTRA_FAST = 11` | 同上 |
| C API FastStatus | `AUDIOSTREAM_FASTSTATUS_NORMAL = 0`，`AUDIOSTREAM_FASTSTATUS_FAST = 1` | 同上 |
| Inner API FastStatus | `FASTSTATUS_INVALID / NORMAL / FAST` | `interfaces/inner_api/native/audiocommon/include/audio_info.h` |
| ultra fast 标记 | `ULTRA_NONE / ULTRA_REQUESTED / ULTRA_IMPLEMENTED` | `audio_info.h` |
| 蓝牙/星闪录制偏好 | `PREFERRED_DEFAULT / PREFERRED_LOW_LATENCY / PREFERRED_HIGH_QUALITY` | `audio_info.h` |
| Renderer 获取 fast 状态 | `OH_AudioRenderer_GetFastStatus` | `interfaces/kits/c/audio_renderer/native_audiorenderer.h` |
| Capturer 获取 fast 状态 | `OH_AudioCapturer_GetFastStatus` | `interfaces/kits/c/audio_capturer/native_audiocapturer.h` |
| FastStatus 对外语义 | 只暴露 `NORMAL/FAST`，并没有单独暴露 `ULTRA_FAST` 状态；ultra fast 由 route/flag 决定 | API 设计现状 |

### 4.2 Buffer duration 相关规格

| 规格项 | 范围/行为 | 代码位置 |
| --- | --- | --- |
| Renderer `SetBufferDuration` | 允许 `5ms ~ 60ms` | `frameworks/native/audiorenderer/src/audio_renderer.cpp` |
| Capturer `SetBufferDuration` | 允许 `5ms ~ 20ms` | `frameworks/native/audiocapturer/src/audio_capturer.cpp` |
| Fast span 默认值 | `DEFAULT_FAST_SPAN_SIZE_INT_IN_MS = 5` | `frameworks/native/audioutils/include/audio_utils.h` |
| Ultra fast 周期 | `ULTRA_FAST_PERIOD_TIME_IN_MS = 2.5` | 同上 |

## 5. 路由、格式、并发与准入约束

### 5.1 fast/ultra fast 路由约束

| 约束项 | 规则 | 代码位置 |
| --- | --- | --- |
| fast 输出 pipe | `AUDIO_OUTPUT_FLAG_FAST -> PIPE_TYPE_OUT_LOWLATENCY` | `services/audio_policy/server/domain/pipe/src/audio_pipe_selector.cpp` |
| fast 输入 pipe | `AUDIO_INPUT_FLAG_FAST -> PIPE_TYPE_IN_LOWLATENCY` | 同上 |
| voip fast 输出 pipe | `AUDIO_OUTPUT_FLAG_FAST + AUDIO_OUTPUT_FLAG_VOIP -> PIPE_TYPE_OUT_VOIP` | 同上 |
| voip fast 输入 pipe | `AUDIO_INPUT_FLAG_FAST + AUDIO_INPUT_FLAG_VOIP -> PIPE_TYPE_IN_VOIP` | 同上 |
| fast 流数量上限 | `MAX_FAST_STREAM_COUNT = 6`；超限后回落 normal | `audio_pipe_selector.cpp` |
| endpoint 链接进程上限 | `AudioEndpoint::MAX_LINKED_PROCESS = 6` | `services/audio_service/server/include/audio_endpoint.h` |
| fast 默认最大实例 | `DEFAULT_MAX_FAST_NORMAL_INSTANCES = 6` | `audio_core_config_manager.cpp` |
| fast 控制总开关 | 系统参数 `persist.multimedia.audioflag.fastcontrolled` | `frameworks/native/audioutils/src/audio_params_utils.cpp` |
| primary HAL 并发限制 | primary 上 `fast` 与 `ultra fast` 不能并存 | `services/audio_policy/server/service/service_main/src/audio_core_service.cpp` |
| ultra fast 设备集 | 当前只允许 `SPEAKER`、`EARPIECE` | `services/audio_policy/server/service/service_main/include/audio_core_service.h` |
| ultra fast bundle 白名单 | 当前分支 `supportUltraFastBundleSet_` 为空 | `audio_core_service_private.cpp` |
| 直接结论 | 当前代码具备 ultra fast 通路，但产品白名单默认未打开，静态检查会拦住大部分业务 | 综合判断 |

### 5.2 fast 参数支持矩阵

| 场景 | 采样率 | 格式 | 声道 | 其他规则 | 代码位置 |
| --- | --- | --- | --- | --- | --- |
| `IAudioStream` fast 播放/录制基础校验 | 仅 `48kHz` | `S16/S32/F32` | `MONO/STEREO` | 编码需 `PCM` | `services/audio_service/client/src/i_audio_stream.cpp`、`audio_process_in_client.cpp` |
| `AudioProcessInClient::CheckIfSupport` 普通 fast | 仅 `48kHz` | `S16/S32/F32` | `MONO/STEREO` | 非 VoIP 走此规则 | `audio_process_in_client.cpp` |
| `AudioProcessInClient::CheckIfSupport` VoIP fast | 直接 `true` | 放宽 | 放宽 | `VOICE_COMMUNICATION/VIDEO_COMMUNICATION/SOURCE_TYPE_VOICE_COMMUNICATION` 特判 | 同上 |
| fast 输出策略层支持格式 | `S16/S32/F32` | 与 pipe stream prop 匹配 | `MONO` 参与匹配前会映射成 `STEREO` | 输出 fast 可做格式适配 | `audio_core_config_manager.cpp` |
| fast 输入策略层支持格式 | 仅 `S16` | 与 pipe stream prop 匹配 | `MONO` 匹配前转 `STEREO` | 输入 fast 更保守 | 同上 |
| fast 输出格式落地 | 如果原始格式在 `FAST_OUTPUT_SUPPORTED_FORMATS` 中，则最终按 pipe 的 `propInfo->format_` 落地 | 可能发生 `F32 -> S24/S16/S32` 的 pipe 对齐 | `audio_core_config_manager.cpp` |
| voip fast 输入采样率 | HAL 仅先配 `16k` 或 `48k`，后续在 endpoint/server 再重采样 | 典型是录制侧兜底策略 | `audio_core_config_manager.cpp`、`audio_process_in_server.cpp` |

## 6. 时间模型、buffer 与线程调度规格

### 6.1 mmap/buffer 规格

| 项 | 值/行为 | 代码位置 |
| --- | --- | --- |
| HDI fast render/capture 申请总 buffer | `40ms` | `frameworks/native/hdiadapter_new/sink/fast_audio_render_sink.cpp`、`source/fast_audio_capture_source.cpp` |
| 申请方式 | `ReqMmapBuffer(reqBufferFrameSize)` | 同上 |
| fast HDI 模式 | `AUDIO_MMAP_NOIRQ` | 同上 |
| fast VoIP HDI 模式 | `AUDIO_MMAP_VOIP` | 同上 |
| endpoint span 时长计算 | `dstSpanSizeInframe / sampleRate` | `services/audio_service/server/src/audio_endpoint.cpp` |
| endpoint 预读提前量 | 默认 `spanDuration * 3/5`，最小 `1ms`；ultra fast 最小 `3ms`；还允许 `persist.multimedia.serveraheadreadtime` 覆盖 | 同上 |
| 录制 wakeup 延时 | 普通录制 `4ms`，VoIP 录制 `20ms` | 同上 |
| playback 停设备延迟 | `3s` | 同上 |
| recorder 停设备延迟 | 普通 `200ms`，link recorder `2s` | 同上 |
| endpoint workloop 长睡眠兜底 | `5ms` | `audio_endpoint_private.h` |
| client fast callback 等待周期 | fast `2.5ms`，VoIP `10ms` | `audio_process_in_client.cpp` |
| client 写缓存超时 | `40ms` | 同上 |
| pause/resume 重同步阈值 | 超过 `10s` 触发 resync | 同上 |

### 6.2 线程/QoS/绑核

| 组件 | 调度行为 | 代码位置 |
| --- | --- | --- |
| `AudioEndpoint` 播放线程 | `BindCore()` 绑核到 CPU `2..N`，并尝试设置 endpoint thread priority | `services/audio_service/server/src/audio_endpoint.cpp` |
| `AudioProcessInClient` 播放 callback loop | 普通 fast 用 `THREAD_PRIORITY_QOS_7`；当 `ULTRA_REQUESTED | ULTRA_IMPLEMENTED` 同时成立时，绑定 big/mid core 且提到 `THREAD_PRIORITY_4` | `audio_process_in_client.cpp` |
| `FastAudioStream::StartAudioStream` | 启动时给用户线程/调用线程注册调度优先级 | `services/audio_service/client/src/fast_audio_stream.cpp` |
| `AudioProcessInServer::RegisterThreadPriority` | 服务端保存 schedule guard，按 `METHOD_START/METHOD_WRITE_OR_READ` 管理 | `audio_process_in_server.cpp` |

## 7. 核心组件职责表

| 组件 | 核心职责 | 低时延特性 | 关键方法/点位 |
| --- | --- | --- | --- |
| `IAudioStream` | 决定是普通流还是 fast 流 | `FAST_STREAM/VOIP_STREAM` 时实例化 `FastAudioStream` | `GetPlaybackStream`、`GetRecordStream` |
| `FastAudioStream` | low latency 对外流对象与状态机 | 保存 renderer/capturer info；创建 `AudioProcessInClient`；统一 start/pause/stop/release；对外返回 `FASTSTATUS_FAST` | `SetAudioStreamInfo`、`StartAudioStream`、`GetFastStatus` |
| `AudioProcessInClient` | 客户端低时延 process 封装 | 共享 buffer、callback loop、写入/读取、handle info 同步、underrun/overflow、restore/static 支持 | `InitAudioBuffer`、`ProcessCallbackFuc`、`RecordProcessCallbackFuc` |
| `AudioProcessInServer` | 服务端 process 流与 buffer 管理 | process buffer 配置、重采样、格式转换、权限/隐私灯、capture injector、thread priority | `ConfigProcessBuffer`、`InitRendererStream`、`InitCapturerStream` |
| `AudioEndpoint` | 设备级 fast endpoint | endpoint 复用、mmap device buffer、播放混音、录制分发、standby、zero-volume、latency measurement | `GenerateEndpointKey`、`LinkProcessStream`、`EndpointWorkLoopFuc` |
| `FastAudioRenderSink` | fast 输出 HDI sink | `CreateRender + ReqMmapBuffer + Start/Stop + GetMmapHandlePosition`；AUDIO_MMAP_NOIRQ/VOIP | `Init`、`CreateRender`、`PrepareMmapBuffer` |
| `FastAudioCaptureSource` | fast 输入 HDI source | `CreateCapture + ReqMmapBuffer + Start/Stop + GetMmapHandlePosition` | `Init`、`CreateCapture`、`PrepareMmapBuffer` |
| `AudioPipeSelector` | 选择 fast/normal/voip/offload pipe | fast pipe 类型映射、并发限流 | `GetPipeType`、fast count 相关逻辑 |
| `AudioCoreConfigManager` | fast 参数与设备配置能力判定 | fast 格式/采样率/声道支持、voip fast HAL 参数对齐 | `GetFastStreamSupport`、`UpdateBasicStreamInfo` |
| `AudioCoreService` | 路由 flag 生成与 ultra fast 静态检查 | fast 与 ultra fast 互斥、A2DP/white-list 判断、ultra fast enable/rollback | `GetFlagForMmapStream`、`GetFlagForUltraFastStream` |

## 8. 全量低时延特性清单

### 8.1 基础通路特性

| 特性 | 方向 | 说明 | 关键实现 |
| --- | --- | --- | --- |
| fast 播放 mmap 通路 | Playback | 通过 `FastAudioStream -> AudioProcessInClient -> AudioProcessInServer -> AudioEndpoint -> FastAudioRenderSink` 建立低时延播放链路 | `fast_audio_stream.cpp`、`audio_process_in_client.cpp`、`audio_process_in_server.cpp`、`audio_endpoint.cpp`、`fast_audio_render_sink.cpp` |
| fast 录制 mmap 通路 | Record | 通过 `FastAudioStream -> AudioProcessInClient -> AudioProcessInServer -> AudioEndpoint -> FastAudioCaptureSource` 建立低时延录音链路 | 同上 |
| 共享内存 process-endpoint 框架 | 双向 | 进程与服务端基于共享 buffer 和 handle info 协同推进帧位置 | `OHAudioBuffer` 使用点位分布于 client/server/endpoint |
| endpoint 复用 | 双向 | 同一设备/role/endpointFlag 共用 endpoint，减少重建成本 | `AudioEndpoint::GenerateEndpointKey` |
| endpoint 按设备重建 | Playback/Record | A2DP 非 offload、USB ARM headset 等场景主动纳入 key，避免错误复用 | `GenerateEndpointKey` |
| fast 流状态上报 | 双向 | `GetFastStatus` 向上暴露 fast 状态；renderer/capturer 都有接口 | `FastAudioStream::GetFastStatus`、renderer/capturer 对外 API |

### 8.2 调度与性能特性

| 特性 | 说明 | 关键实现 |
| --- | --- | --- |
| endpoint 独立 workloop | 服务端播放和录制各自独立循环，按 handle pos/time 驱动 | `EndpointWorkLoopFuc`、`RecordEndpointWorkLoopFuc` |
| async pos/time 线程 | `GetMmapHandlePosition` 可能阻塞，通过独立线程更新设备位置时间模型 | `AudioEndpointInner::AsyncGetPosTime` |
| 客户端 callback loop | 客户端在专用线程上处理 `OnHandleData`，减少 Binder 往返与主线程抖动 | `InitPlaybackThread`、`InitRecordThread` |
| endpoint 绑核 | fast mixer 绑核到 CPU 2..N | `AudioEndpointInner::BindCore` |
| ultra fast 提升优先级 | ultra fast 客户端 callback loop 绑 big/mid core 且提升线程优先级 | `AudioProcessInClientInner::InitPlaybackThread` |
| 启动时提升调用线程优先级 | 用户调用 `Start` 的线程会被注册为高优先级 | `FastAudioStream::RegisterThreadPriorityOnStart` |
| 性能监控/静音监控 | fast 路径接入 `AudioPerformanceMonitor`、静音监控与时间戳记录 | `audio_process_in_server.cpp`、`fast_audio_render_sink.cpp` |
| 时延测量 | endpoint 支持 `LatencyMeasurement`、`LatencyMonitor`、信号检测 | `audio_endpoint_performance.cpp` |

### 8.3 格式转换与重采样特性

| 特性 | 说明 | 关键实现 |
| --- | --- | --- |
| renderer 侧 F32 预转换 | client 与 server 采样率不同且原始格式不是 `F32` 时，先转 `F32` 再重采样 | `AudioProcessInServer::InitRendererStream`、`RendererConvertF32` |
| renderer 侧重采样 | client/server sample rate 不同时启用 `HPAE::ProResampler` | `RendererResample` |
| renderer 侧服务端格式对齐 | resample 后如果与 server format/channel 不一致，再做 `AutoConvert` | `RendererConvertServer` |
| capturer 侧转换/重采样 | 录制侧根据 server/client 差异做格式与采样率适配 | `InitCapturerStream`、`CaptureDataResampleProcess` 一组函数 |
| fast 输出格式按 pipe 落地 | fast output 最终 format 由 pipe stream prop 决定，允许对齐到 server 侧格式 | `AudioCoreConfigManager::UpdateBasicStreamInfo` |
| VoIP fast HAL 采样率夹逼 | HAL 先配置到 `16k/48k`，逻辑面再做重采样 | `UpdateStreamSampleInfo` |

### 8.4 混音、音量、静音与异常特性

| 特性 | 说明 | 关键实现 |
| --- | --- | --- |
| endpoint 多 client 混音 | 非 VoIP 路径使用 `DataAccumulationFromVolume`；VoIP 路径使用不带音量混合的累加 | `AudioEndpointInner::ProcessData` |
| VoIP fast 不走常规音量累加 | VoIP mmap 路径直接数据累加，不叠加常规 shared volume 逻辑 | 同上 |
| zero volume check | 低时延路径对零音量持续状态做检测与事件处理 | `ZeroVolumeCheck` 相关逻辑在 `audio_endpoint.cpp` |
| enforced tone 固定音量 | `STREAM_SYSTEM_ENFORCED` 可走固定音量分支 | `ConstructEnforcedToneVolume` |
| app/system/dnd/mdm 多维音量叠乘 | endpoint 端组合系统音量、app volume、系统 app volume、免打扰、MDM 静音等因子 | `CalculateVolume` |
| underrun/overflow 计数 | 客户端 `OnHandleData` 慢时统计 underflow/overflow | `AudioProcessInClientInner::CallClientHandleCurrent` |
| fast abuse 异常上报 | 对指定 streamType 的 fast 滥用做 fault event 上报 | `AudioProcessInServer::ReportExceptionForFast` |

### 8.5 standby、静音、重同步与恢复特性

| 特性 | 说明 | 关键实现 |
| --- | --- | --- |
| endpoint standby/idel | endpoint 有 `UNLINKED/IDEL/STARTING/RUNNING/STOPPING/STOPPED` 状态机 | `audio_endpoint.h` |
| 低时延 standby 上报 | 服务端对 standby、silent 等状态做事件上报 | `WriterRenderStreamStandbySysEvent` 等 |
| 延迟 stop 设备 | 当无活跃流时不立即 stop HDI，降低频繁抖动 | `DelayStopDevice`、多个 delay 常量 |
| handle info 重同步 | pause/resume/启动后通过 `RequestHandleInfo`、time model 重置服务端位置 | client 与 endpoint 双侧都存在 |
| restore/rebuild | `FastAudioStream`、`AudioProcessInClient` 支持 restore status/rebuild flag | `fast_audio_stream.cpp`、`audio_process_in_client.cpp` |
| static 模式支持 | fast 路径支持 static buffer、loopTimes、static render rate、first frame callback | client/server 双侧 |

### 8.6 设备、Bluetooth、loopback、内录特性

| 特性 | 说明 | 关键实现 |
| --- | --- | --- |
| 蓝牙低时延 | fast route 支持 Bluetooth A2DP 设备专门 sink/type 处理 | `AudioEndpointInner::GetFastSink`、策略层一组蓝牙 fast 提交 |
| A2DP offload 配套 | 已有低时延 + A2DP offload 联动、格式调整、重建 endpoint 等历史演进 | 策略层与 Bluetooth sink/history |
| abs volume/nearlink abs volume | 低时延蓝牙链路支持绝对音量/星闪绝对音量协同 | `CalculateVolume` 条件与历史 MR |
| USB ARM headset 低时延 | endpoint key/sink 选择单独处理 ARM USB | `GenerateEndpointKey`、`GetFastSink` |
| DP fast | `InitSinkAttr` 可将 adapterName 切到 `dp` 并设置 pin | `audio_endpoint.cpp` |
| loopback 低时延 | 支持 loopback；fast sink init 时对 loopback 特判先设 route；近几个版本持续增强无线 loopback 与设备选择时序 | `FastAudioRenderSink::Init` 与 2025-2026 历史提交 |
| fast inner capture | endpoint 支持 `EnableFastInnerCap/DisableFastInnerCap`，并有 dup buffer/dup stream 机制 | `audio_endpoint.cpp` |
| capture injector / VoIP 下行内录 | 录制场景下支持 injector rebuild/release，近期有 “内录 voip 下行流” 演进 | `audio_process_in_server.cpp` 与 2026 历史 |
| 隐私指示灯 | fast record/remote mic 打开关闭隐私灯与权限记录 | `AudioProcessInServer::TurnOnMicIndicator/TurnOnRemoteMicIndicator` |

### 8.7 ultra fast 特性

| 特性 | 当前实现状态 | 说明 |
| --- | --- | --- |
| 路由 flag | 已实现 | `AUDIO_FLAG_ULTRA_FAST` 进入 `GetFlagForUltraFastStream`。 |
| 客户端标记 | 已实现 | `ULTRA_REQUESTED/ULTRA_IMPLEMENTED` 双 bit 管理。 |
| HDI 周期 | 已实现 | endpoint 输出 attr period 按 `2.5ms` 计算。 |
| 客户端线程调度优化 | 已实现 | ultra fast callback loop 绑核并提升优先级。 |
| endpoint 预读提前量最小值 | 已实现 | ultra fast 至少 `3ms` ahead read。 |
| 设备限制 | 已实现 | 当前只允许 `speaker/earpiece`。 |
| bundle 白名单 | 未打开 | 当前分支 `supportUltraFastBundleSet_` 为空。 |
| 产品可用性判断 | 保守结论 | 代码完备度明显提高，但当前分支更像“框架 ready，产品 gating 关闭”。 |

## 9. 关键类深挖

### 9.1 `FastAudioStream`

| 点 | 结论 |
| --- | --- |
| 角色 | low latency 对外统一抽象，向上兼容 `IAudioStream`，向下管理 `AudioProcessInClient`。 |
| 进入条件 | `IAudioStream::GetPlaybackStream/GetRecordStream` 选择 `FAST_STREAM/VOIP_STREAM` 时创建。 |
| 状态 | `NEW -> PREPARED -> RUNNING/PAUSED/STOPPED`。 |
| 关键行为 | 初始化 process config、保存回调、转发 buffer desc/enqueue、启动时提升线程优先级、支持 restore/static/haptics。 |
| fast 状态语义 | `GetFastStatus()` 固定返回 `FASTSTATUS_FAST`，说明只要进入该类就被视为 fast stream。 |

### 9.2 `AudioProcessInClient`

| 点 | 结论 |
| --- | --- |
| 角色 | fast client 端的共享 buffer + callback 调度器。 |
| 初始化关键点 | `RegisterProcessCb -> ResolveBufferBaseAndGetServerSpanSize -> 获取 streamStatus -> 计算 client span -> 启动 callback loop`。 |
| 参数校验 | 非 VoIP 仅支持 `48kHz + PCM + MONO/STEREO + S16/S32/F32`。 |
| ultra fast 兼容 | 线程优先级、绑核、client span 计算都考虑了 ultra fast flag。 |
| 性能风险点 | `OnHandleData` 超过阈值会增加 underflow/overflow，并可能触发 underrun info。 |

### 9.3 `AudioProcessInServer`

| 点 | 结论 |
| --- | --- |
| 角色 | low latency 服务端 process 流实例，直接连接 endpoint。 |
| 关键能力 | buffer 创建、resample、format convert、listener 通知 endpoint、隐私灯、后台录制权限、capture injector。 |
| 数据面关键点 | 播放路径先 `ConvertToF32 -> Resample -> ConvertToServer`；录制路径按 source/client 差异做对应转换。 |
| 服务端调度 | 维护 thread priority schedule guard。 |
| 运维能力 | standby 事件、DFX、异常上报、静音/无数据帧统计。 |

### 9.4 `AudioEndpoint`

| 点 | 结论 |
| --- | --- |
| 角色 | 真正贴近设备的 low latency 聚合点。 |
| 关键能力 | 设备 mmap buffer 获取、播放混音、录制分发、workloop 调度、standby、zero volume、latency measurement。 |
| 关键路径 | `LinkProcessStream -> StartDevice -> EndpointWorkLoopFuc/RecordEndpointWorkLoopFuc -> PrepareNextLoop/RecordPrepareNextLoop`。 |
| 复用/重建策略 | endpoint key 基于 `networkId + recreateEndpointFlag/deviceId + deviceRole + endpointFlag`。 |
| Bluetooth/USB 特例 | A2DP 非 offload、USB ARM headset 都会影响 endpoint 重建或 sink 选择。 |

### 9.5 `FastAudioRenderSink` / `FastAudioCaptureSource`

| 点 | 结论 |
| --- | --- |
| 角色 | low latency HDI 适配层。 |
| 关键能力 | `CreateRender/CreateCapture`、`ReqMmapBuffer`、`Start/Stop/Resume/Pause`、`GetMmapHandlePosition`、`UpdateAppsUid`。 |
| 缓冲模型 | 总 buffer `40ms`，transfer frame size 由 HDI 返回。 |
| HDI 类型 | 普通 fast 走 `AUDIO_MMAP_NOIRQ`，VoIP 走 `AUDIO_MMAP_VOIP`。 |
| loopback 特殊处理 | render sink 初始化时 loopback 流会先设置 output route，以保证低时延创建成功。 |

## 10. 测试与回归资产

| 维度 | 相关用例/目录 |
| --- | --- |
| fast renderer | `frameworks/native/audiorenderer/test/unittest/renderer_test/src/audio_fast_renderer_unit_test.cpp` |
| fast capturer | `frameworks/native/audiocapturer/test/unittest/capturer_test/src/audio_fast_capturer_unit_test.cpp` |
| fast stream client | `services/audio_service/test/unittest/client/fast_audio_stream_unit_test.cpp` |
| process client | `services/audio_service/test/unittest/client/audio_process_in_client_unit_test.cpp`、`audio_process_in_client_second_unit_test.cpp` |
| process server | `services/audio_service/test/unittest/audio_process_in_server_unit_test.cpp` |
| endpoint | `services/audio_service/test/unittest/audio_endpoint_unit_test/src/audio_endpoint_unit_test.cpp`、`audio_endpoint_plus_unit_test.cpp` |
| pipe selector | `services/audio_policy/test/unittest/audio_pipe_selector_unit_test/src/audio_pipe_selector_unit_test.cpp` |
| fast render sink/source | `frameworks/native/hdiadapter_new/test/unittest/sink/fast_audio_render_sink_unit_test.cpp`、`source/fast_audio_capture_source_unit_test.cpp` |
| remote fast render/capture | `remote_fast_audio_render_sink_unit_test.cpp`、`remote_fast_audio_capture_source_unit_test.cpp` |
| fuzz | `test/fuzztest/audioendpointsinkadapter_fuzzer`、`test/fuzztest/haudioprocessinserver_fuzzer` |

## 11. 历史演进与合入线索

### 11.1 说明

| 项 | 说明 |
| --- | --- |
| 远端 | `https://gitcode.com/openharmony/multimedia_audio_framework.git` |
| MR 链接规则 | 推导为 `https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/<MR号>` |
| Commit 链接规则 | 推导为 `https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/<commit>` |
| 可访问性说明 | 我用 `curl -I -L` 验证过这两类 URL 路径可返回 `HTTP 200`，但 GitCode 可能对未登录/CLI 请求返回 WAF 占位页；浏览器打开通常更容易看到真实页面。 |

### 11.2 建议优先关注的低时延历史合入

| 日期 | MR/提交 | 主题 | 链接 |
| --- | --- | --- | --- |
| 2026-03-10 | `!14310` / `192e63513b` | `ultraFast` 合入 master，当前分支 ultra fast 主线来源 | [MR !14310](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/14310) / [commit 192e63513b](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/192e63513b) |
| 2026-03-20 | `38ace492d2` | 将 ultrafast `serverAheadReadTime` 最小值修正到 `3ms` | [commit 38ace492d2](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/38ace492d2) |
| 2026-02-02 | `dfb543f59c` / `b20886c3ec` | low-latency 场景下 `F32 -> S24` 格式转换 | [commit dfb543f59c](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/dfb543f59c) / [commit b20886c3ec](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/b20886c3ec) |
| 2026-02-03 ~ 2026-02-24 | `2e337f3d94`、`48722db394`、`5891cb9af8` 等 | `low latency select device before started` 与其后续演化 | [commit 2e337f3d94](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/2e337f3d94) |
| 2026-04-09 | `!14615` / `e0fb283974` | `standby3`，低时延 standby 继续增强 | [MR !14615](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/14615) / [commit e0fb283974](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/e0fb283974) |
| 2025-05-29 | `!9208` / `1837a0a5e9` | endpoint config 阶段即创建 fast sink/source | [MR !9208](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/9208) / [commit 04f4500004](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/04f4500004) |
| 2025-06-07 | `!9324` / `ba340569eb` | low latency 在 started 前先选设备 | [MR !9324](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/9324) / [commit 1b956b9246](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/1b956b9246) |
| 2025-02-27 | `!7638` / `5df965424a` | 服务端上报低时延音频流 standby/silent 事件 | [MR !7638](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/7638) / [commit 708f5d52b9](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/708f5d52b9) |
| 2025-04-07 ~ 2026-03-04 | `!8365`、`!8381`、`0ef9feca36` | zero volume check 及其后续开关化 | [MR !8365](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/8365) / [MR !8381](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/8381) |
| 2024-05-19 | `!3679` / `f9191029ae` | `Support voip low latency`，VoIP fast 主线来源 | [MR !3679](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/3679) / [commit fd6bb425ff](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/fd6bb425ff) |
| 2024-05-24 | `!3742` / `f50dec029b` | 低时延 fade in/out | [MR !3742](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/3742) / [commit 07325808cc](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/07325808cc) |
| 2024-04-30 | `!3517` / `8990fc656d` | 蓝牙低时延主线 | [MR !3517](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/3517) / [commit 411f8012a0](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/411f8012a0) |
| 2024-05-05 | `!3530` / `5962a60881` | 蓝牙低时延绝对音量 | [MR !3530](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/3530) / [commit 12bbaa7a3f](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/12bbaa7a3f) |
| 2024-05-05 | `!3532` / `35f76253bc` | 蓝牙低时延支持 A2DP offload | [MR !3532](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/3532) / [commit 429c5a109e](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/429c5a109e) |
| 2023-07-24 | `!1727` / `49e606dc39` | FastAudioStream 中间适配层合入 | [MR !1727](https://gitcode.com/openharmony/multimedia_audio_framework/-/merge_requests/1727) / [commit 49e606dc39](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/49e606dc39) |
| 2022-12-26 | `614827387a` | process-endpoint 框架、匿名共享内存、audio process IPC、timed data process | [commit 614827387a](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/614827387a) |
| 2022-09-30 | `07676f03a7` | low latency server mmap 使用共享内存方法接入 HDI | [commit 07676f03a7](https://gitcode.com/openharmony/multimedia_audio_framework/-/commit/07676f03a7) |

## 12. 对“大颗粒重构”的直接建议

| 重构主题 | 建议 |
| --- | --- |
| 分层边界 | 把 `route/policy`、`process buffer`、`endpoint timing`、`HDI mmap`、`volume/standby/dfx` 彻底拆层；当前这些能力仍有跨层耦合。 |
| 能力抽象 | 把 `fast`、`voip fast`、`ultra fast` 统一抽象成 route profile，而不是 scattered flag。 |
| 时序模型 | `handle pos/time`、`ahead read time`、`delay stop`、`standby` 建议沉淀成独立 timing policy 模块。 |
| 数据转换 | `format/channel/resample` 建议从 `AudioProcessInServer` 拆成统一 convert pipeline。 |
| 设备适配 | Bluetooth/A2DP/USB ARM/DP/remote/loopback 的 endpoint key 与 sink/source 选择逻辑适合下沉到 device profile 层。 |
| ultra fast 上线条件 | 当前最大阻塞点不是实现缺失，而是白名单和产品配置未打开；重构时要把“框架支持”和“产品启用”明确区分。 |
| 回归基线 | 本文第 10 节的 UT/Fuzz 清单建议作为重构前后最小回归集。 |

## 13. 最终判断

| 维度 | 判断 |
| --- | --- |
| 功能完备度 | fast/voip fast 已较完整；ultra fast 已成型但默认未开放。 |
| 耦合度 | 高，尤其是 `AudioEndpoint`、`AudioProcessInServer`、`AudioCoreService` 三块。 |
| 演进速度 | 2024-2026 针对低时延的提交非常密集，说明该方向仍在持续重构中。 |
| 重构优先级 | 应优先抽离 timing、route profile、device profile、convert pipeline、standby/zero-volume/dfx 这几条横切关注点。 |

## 14. 方法与代码行归因准则

### 14.1 归因标签

| 标签 | 含义 | 典型特征 |
| --- | --- | --- |
| `F` | 需求特性 | 新增链路、新增模式、新增设备支持、新增 API、新增通路能力 |
| `B` | bugfix/回归修复 | 处理 race、UAF、死锁、时间戳异常、设备切换异常、standby 失效、格式错误 |
| `D` | 防御性/稳态代码 | `CHECK_AND_RETURN`、空指针、边界校验、超时兜底、overflow 防护 |
| `R` | 重构/结构整理 | 拆函数、改命名、挪责任边界、替换 flag/枚举表达 |
| `O` | 观测/DFX/日志 | trace、打点、sys event、dump、监控、统计 |
| `G` | 胶水/转发接口 | getter/setter、简单透传、对上层接口适配 |

### 14.2 如何判断“这一行是不是一个特性”

| 代码形态 | 判断 |
| --- | --- |
| 创建对象、决定 route、切换模式、建立 buffer、启动线程、执行 mix/resample/format convert | 优先判为 `F` |
| 只做 `CHECK`、空指针、参数范围、`if (!xxx) return`、互斥保护、唤醒/超时兜底 | 优先判为 `D`；若 commit message 明确写 `fix`，则判为 `B + D` |
| `wait_for`、`delayStopTime`、`ReSync`、`UpdateHandleInfo`、`futex`、`join`、`callbackLoop` 生命周期边界 | 通常不是新特性，而是 `B/D`，因为主要用于稳定时序和并发 |
| log、trace、event bean、res sched、dump、performance monitor | 优先判为 `O` |
| 纯 getter/setter/透传到 `processClient_` 或 `processProxy_` | 优先判为 `G` |
| `ULTRA_FAST`、`loopback`、`A2DP offload`、`arm usb`、`mute hint`、`static renderer`、`injector`、`haptics sync` | 优先判为 `F`，后续修补再叠 `B` |

### 14.3 逐行推敲后的总规律

| 结论 | 说明 |
| --- | --- |
| `CHECK_*` 大量存在 | 这些大多不是能力点，而是 fast/mmap 链路的生存性代码。 |
| 真正的“能力核心行”集中在 | route 决策、buffer 参数计算、time model、mix/resample、线程优先级、设备类型特判。 |
| 最容易变成 bugfix 的区域 | standby、device switch、loopback、release/join、timestamp/resync、A2DP/USB 特例。 |
| 最容易被误认为 feature 的代码 | `SetDefaultOutputDevice`、`GetFastStatus`、日志与监控、简单 setter；很多其实只是接口外露或状态同步。 |
| 最值得重构抽象的热点 | `PrepareDeviceBuffer`、`ConfigProcessBuffer`、`InitRendererStream`、`LinkProcessStream`、`ProcessCallbackFuc`、`GenerateEndpointKey`。 |

## 15. 文件级历史拆解

### 15.1 `services/audio_service/client/src/fast_audio_stream.cpp`

| 维度 | 结论 |
| --- | --- |
| 文件定位 | 低时延对外流对象，负责把上层 API 行为映射到 process client。 |
| 主线来源 | 2023-07-24 `!1727` 引入 `FastAudioStream` 适配层。 |
| 明显需求演进 | loopback、fast status 查询/监听、speed/pitch、mute hint、static renderer、ultra fast、haptics sync、默认输出设备切换、隐私指示器配合。 |
| 明显 bugfix 演进 | remote death callback、restore 同线程检查、获取 timestamp 修复、preferred frame size 恢复、rebuild/release 残留、race on tid、switch device start play。 |
| 当前结构判断 | 大量接口是 `G`，真正有设计价值的方法主要是 `InitializeAudioProcessConfig`、`SetAudioStreamInfo`、`Start/Pause/Stop/Release`、restore/static 系列。 |

### 15.2 `services/audio_service/client/src/audio_process_in_client.cpp`

| 维度 | 结论 |
| --- | --- |
| 文件定位 | 低时延客户端 callback loop、共享 buffer、futex、时间戳同步的核心。 |
| 主线来源 | 2022-12-26 process-endpoint 框架；2023-07-05 开始具备独立 fast client 约束逻辑。 |
| 明显需求演进 | float32 支持、VoIP video communication、ultra fast、static renderer、mute hint、silent mode、syncId、keepRunning 对外能力。 |
| 明显 bugfix 演进 | join 死锁、release crash、standby 失效、underrun 后时钟不准、pause/stop/release futex 唤醒、过量上层取数、first frame slow、frame count 不固定 240。 |
| 当前结构判断 | 这个文件是低时延“稳定性债务”最重的一层，`B/D` 占比高于 `F`。 |

### 15.3 `services/audio_service/server/src/audio_process_in_server.cpp`

| 维度 | 结论 |
| --- | --- |
| 文件定位 | 服务端 process 流和 server buffer、转换链、权限/隐私/注入器中枢。 |
| 主线来源 | 2022-12-26 process-endpoint/IPC/共享内存主线。 |
| 明显需求演进 | render resample、static renderer、standby、mute hint、ultra fast、播放打点、内录 VoIP 下行流、远端隐私指示器。 |
| 明显 bugfix 演进 | release 残留、后台录音权限接续、first frame、sample convert、injector rebuild/device switch、pause 事件顺序、streamStatus 非法变化。 |
| 当前结构判断 | 该文件已经同时承担 feature pipeline 与 policy/permission/dfx，重构时最应拆分。 |

### 15.4 `services/audio_service/server/src/audio_endpoint.cpp`

| 维度 | 结论 |
| --- | --- |
| 文件定位 | 低时延设备级 endpoint，负责设备 buffer、播放混音、录制分发、workloop 与设备生灭。 |
| 主线来源 | 2022-12-26 process-endpoint 框架；之后持续成为低时延 bugfix 最密集文件。 |
| 明显需求演进 | endpoint key、多 endpoint/复用、Bluetooth fast、A2DP offload、dual/dup stream、zero volume check、standby、arm usb、dp fast、ultra fast、double ring、loopback/wireless loopback。 |
| 明显 bugfix 演进 | start/stop race、buffer/status null、jank 误报、standby 失效、设备切换音量/静音异常、星闪零音量、ultrafast pop、Bluetooth recreate。 |
| 当前结构判断 | 这是低时延全链路最核心、也最脆弱的文件；feature、bugfix、DFX、device special-case 全堆在一起。 |

### 15.5 `frameworks/native/hdiadapter_new/sink/fast_audio_render_sink.cpp`

| 维度 | 结论 |
| --- | --- |
| 文件定位 | 低时延输出 HDI mmap sink。 |
| 主线来源 | 2025-02 HDI adapter refactor part1/part2 后形成当前实现主体。 |
| 明显需求演进 | sync info、device switching、dp fast、arm usb、loopback before started、nearlink/output dm 适配。 |
| 明显 bugfix 演进 | nullptr、防超时、format support、setAudioScene、日志与安全修复。 |
| 当前结构判断 | 该文件 feature 相对稳定，`B/D` 主要集中在 HDI 调用和 buffer 边界。 |

### 15.6 `frameworks/native/hdiadapter_new/source/fast_audio_capture_source.cpp`

| 维度 | 结论 |
| --- | --- |
| 文件定位 | 低时延输入 HDI mmap source。 |
| 主线来源 | 2025-02 HDI adapter refactor。 |
| 明显需求演进 | nearlink recognition、高保真通路、sync info、arm usb、pc rear headset 适配。 |
| 明显 bugfix 演进 | dead lock、adapterName 异常、nullptr、input route 修复、first frame。 |
| 当前结构判断 | 与 render sink 相比，source 更偏设备侧输入路由和 scene/input type 适配。 |

## 16. 方法级归因清单

### 16.1 `FastAudioStream` 方法级归因

说明：未单列的简单 getter/setter、位置回调设置、纯透传读写接口，默认归类为 `G`，不是独立需求点。

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `FastAudioStream()` | 构造 fast stream 基础状态 | `F` | 来源于 2023 `FastAudioStream` 适配层合入 |
| `SetRendererInfo` | 写入 renderer info，并给 process client 透传 voip 隐私标记 | `F + G` | 后续与 VoIP/隐私能力绑定 |
| `SetCapturerInfo` | 写入 capturer info | `G` | 主要是透传 |
| `InitializeAudioProcessConfig` | 组装 fast process 配置 | `F` | 是 fast 通路初始化核心，不是 bugfix |
| `SetAudioStreamInfo` | 创建 process client、校验参数、注册 tracker、初始化 callback handler | `F + D` | 2024-09 当前主体成形；2025-03 用 `weak_from_this` 防 UAF；2025-11 恢复旧 preferred frame size |
| `InitCallbackHandler` | 创建状态回调 handler | `G + O` | 2025-03 附近引入，偏接口完整性 |
| `HandleStateChangeEvent` | 处理异步状态回调 | `G` | 状态机胶水 |
| `GetAudioTime` | 透传到 process client 获取音频时间戳 | `G` | `2025-07 fix getaudiotimestampinfo when low latency` 说明相关路径曾是 bugfix 热点 |
| `SetVolume` / `GetVolume` | fast 音量接口 | `G` | 与 process client 透传 |
| `SetMute` / `GetMute` | 静音控制 | `G` | 与 back mute、mute hint、silent mode 一起构成接口层 |
| `SetMuteHint` | 给 app 提供 mute hint | `F` | `2026-03 Feature add api for app to set mute hint` |
| `GetBufferDesc` / `Enqueue` | callback 模式下拿 buffer 和送回数据 | `F` | fast write/read 的基本面 |
| `SetPreferredFrameSize` | 设置 preferred frame size | `F + B` | 与 recreate、restore 联动，历史有恢复旧 frame size 修复 |
| `RegisterThreadPriorityOnStart` | 启动时给调用线程加调度优先级 | `F` | 低时延启动稳定性关键能力 |
| `StartAudioStream` | `PREPARED/STOPPED/PAUSED -> RUNNING`，并触发线程优先级注册 | `F` | 是对上层最重要的启动入口 |
| `PauseAudioStream` | 暂停 fast 流 | `G + B` | 与 callback loop / futex / standby 一起受多次修复影响 |
| `StopAudioStream` | 停止 fast 流 | `G + B` | 常与 release、restore、残留流修复联动 |
| `ReleaseAudioStream` | 销毁 process client，负责 join/release/reset | `F + B + D` | 历史有 release crash、join 时序、残留流修复 |
| `GetFramesWritten` / `GetFramesRead` | 暴露帧统计 | `G + O` | 用于状态观测和上层统计 |
| `SetRendererSamplingRate` / `SetBufferSizeInMsec` | 对外 fast 参数接口 | `G` | 参数最终落到 process client / stream |
| `GetStreamClass` | 固定返回 fast stream class | `G` | 接口语义性方法 |
| `OnFirstFrameWriting` / `ResetFirstFrameState` | static/首帧处理 | `F + B` | `2026-02 first sound frame check`、`2026-01 static firstframe callback` |
| `RestoreAudioStream` | restore 快速流 | `F + B` | restore 是多轮 bugfix 热点 |
| `GetFastStatus` | 固定 fast 语义 | `G` | 本身不是“实现 fast 的方法”，只是对外状态映射 |
| `SetCallbacksWhenRestore` | restore 后重新挂回 callback | `F + B` | 典型恢复路径补丁 |
| `SetRebuildFlag` | 告诉 process/client 需要重建 | `F + B` | 常见于切设备/注入器/restore 路径 |
| `GetKeepRunning` | 给上层暴露 keepRunning | `G` | `2025-11 add low_latency keeprunning api` |
| `ResetStaticPlayPosition` | static 渲染重置播放位置 | `F + B` | `2026-03 fix resetStaticPlayPosition and lastFrame concurrency` |

### 16.2 `AudioProcessInClient` 方法级归因

说明：这个文件里 `Wait*`、`KeepLoopRunning*`、`UpdateHandleInfo`、`JoinCallbackLoop` 等方法，大概率都不应被视为业务需求点，而是低时延时序稳定性代码。

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `Create` | 通过 IPC 创建 process，并重试 `ERR_RETRY_IN_CLIENT` | `F + D` | `retry in client` 明显是稳态增强 |
| `CheckIfSupport` | fast 参数准入校验 | `F` | 2024-07 放开 VoIP communication，2025-02 放开 `S16/S32/F32` |
| `InitAudioBuffer` | `RegisterProcessCb -> ResolveBuffer -> streamStatus` | `F` | 共享 buffer 初始化核心 |
| `CalcClientSpanInfo` | 计算 client span，区分 ultra fast/requested/implemented | `F + B` | `Ultra fast` 主线核心之一 |
| `CalcDefaultClientSpanSize` | 服务端 ultra fast 但 client 未请求时回落到默认 fast span | `F` | 体现 route/体验兼容策略 |
| `InitPlaybackThread` | 创建播放 callback loop，设置 callback tid/priority/ultra fast bind core | `F + B + D` | 2026-01 ultra fast flag 修正；2025-05/06 tid/join/race 修复集中 |
| `InitRecordThread` | 创建录制 callback loop | `F + D` | 与 playback 对称，但更偏录制稳定性 |
| `SaveDataCallback` | 保存回调对象 | `G` | 接口胶水 |
| `GetBufferDesc` | 从共享 buffer 获取客户端可写 buffer | `F` | callback 模式核心 |
| `Enqueue` | 把客户端写好的数据推进 ring buffer | `F + B` | 与超时、buffer ready、上层取数过量相关 |
| `CallClientHandleCurrent` | 调上层 `OnHandleData` 并统计慢回调导致的 underflow/overflow | `F + O + B` | 明显兼具业务与稳定性监测 |
| `UpdateHandleInfo` | 用服务端 handle pos/time 更新本地 time model | `B + D` | 典型时序稳态代码，不是新特性 |
| `GetPredictNextHandleTime` | 基于线性时间模型预测下个 handle 时间 | `F + D` | 用于播放时序 |
| `KeepLoopRunning` | client 状态机等待 | `B + D` | standby、pause、stop 的并发稳定性基础 |
| `ProcessCallbackFuc` | 播放 callback 主循环：buffer ready、status 检查、静态操作、调上层写数据 | `F + B + D` | 2025-07 修 standby；2025-08 修 callbackLoop 结束/死锁 |
| `RecordProcessCallbackFuc` | 录制 callback 主循环 | `F + B + D` | 常与 resync、隐私、后台权限联动 |
| `RecordReSyncServicePos` | 录制重同步 handle pos | `B + D` | 纯稳定性逻辑 |
| `CheckAndWaitBufferReadyForPlayback` | 等客户端/服务端 buffer ready | `B + D` | 与 futex、超时、standby 强相关 |
| `CheckAndWaitBufferReadyForRecord` | 录制 buffer ready | `B + D` | 同上 |
| `Pause` / `Resume` / `Stop` | 生命周期透传并维护 loop/futex | `G + B` | 2025-07 起多次修 pause/stop/release 唤醒与 standby |
| `JoinCallbackLoop` | 回收 callback 线程 | `B + D` | `2025-06 ahead join callbackLoop`、`2025-08 join 死锁修复` |
| `Release` | 停止、唤醒、join、释放 proxy/buffer | `F + B + D` | 典型 release crash / 残留流热点 |
| `IsRestoreNeeded` / `GetRestoreInfo` / `SetRestoreInfo` | 恢复机制 | `F + B` | 切流/设备切换相关 |
| `RegisterThreadPriority` | 注册线程优先级 | `F` | fast 调度核心能力 |
| `SetRebuildFlag` | 切流/注入器/restore 的 rebuild 标志 | `F + B` | 与 server 侧 capture injector 修复联动 |
| `SetVoipNoPrivacyFlag` | VoIP 隐私控制 | `F` | 与 fast VoIP 及隐私灯联动 |
| `CheckOperations` | static/realtime 操作调度点 | `F + B` | static renderer 支持 |
| `SetStaticBufferEventCallback` / `SetLoopTimes` / `SetStaticRenderRate` / `ResetStaticPlayPosition` | static 模式能力集合 | `F` | 2025-12/2026-03 连续演进 |

### 16.3 `AudioProcessInServer` 方法级归因

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `Create` | 创建服务端 process stream | `F` | process-endpoint 主线 |
| `ResolveBufferBaseAndGetServerSpanSize` | 把 server buffer 暴露给 client | `F` | 共享内存 fast 通路根能力 |
| `StartInner` | 做权限、隐私灯、policy start、listener `OnStart`、injector rebuild | `F + B + D` | 录制权限、隐私灯、release 残留、standby 都汇聚在这里 |
| `Pause` / `Resume` / `Stop` / `Release` | 生命周期与 listener/DFX/注入器清理 | `F + B` | 事件顺序、残留流、pause only remove in pause 等问题反复出现 |
| `ConfigProcessBuffer` | 根据 server span 计算 client/server frame 大小并创建 process buffer | `F + B + D` | 2022-12 基础实现；2025-11 render/capture 初始化拆分；2026-01 ultra fast spanTime/totalSize 进入 |
| `InitRendererStream` | renderer 侧建立 `F32 -> resample -> server format` 流水线 | `F` | 2025-11 大块能力落地；2026-01 sample convert 修补 |
| `InitCapturerStream` | 录制侧转换 buffer 准备 | `F` | 录制格式/采样率适配 |
| `RendererConvertF32` | 转 F32 | `F` | 纯转换 feature |
| `RendererResample` | 重采样 | `F` | 纯转换 feature |
| `RendererConvertServer` | 转成 server 目标格式/通道 | `F` | 纯转换 feature |
| `NeedUseTempBuffer` / `PrepareRingBuffer` / `PrepareStreamDataBuffer*` | ring buffer 准备和中间 buffer 切换 | `F + D` | 防止越界与不连续写入 |
| `CheckBGCapturer` / `CheckBgRecordPermission` | 后台录制权限检查 | `F + B` | 中断恢复、后台权限接续都在修这里 |
| `TurnOnMicIndicator` / `TurnOffMicIndicator` | 本地隐私指示灯 | `F` | 近几个版本持续增强 |
| `TurnOnRemoteMicIndicator` / `TurnOffRemoteMicIndicator` | 分布式录制隐私指示灯 | `F` | 2026-03/04 分布式录制相关增强 |
| `RebuildCaptureInjector` / `ReleaseCaptureInjector` | VoIP 录制注入器重建和释放 | `F + B` | injector rebuild/device switch 是高频 bugfix 点 |
| `RegisterProcessCb` | 绑定 client 进程回调 | `F + D` | 生存性接口 |
| `RegisterThreadPriority` | 为 client/start/callback loop 绑定调度 guard | `F` | 低时延调度保障 |
| `WriterRenderStreamStandbySysEvent` | standby 事件上报 | `O` | `!7638` 对应能力 |
| `ReportExceptionForFast` | fast abuse 异常上报 | `O` | 偏运维，不是功能点 |
| `SetDefaultOutputDevice` | 设置默认输出设备 | `G + F` | 与切流/skipForce 配套 |
| `SetAudioHapticsSyncId` / `CheckAudioHapticsSyncId` | audio haptics 同步 | `F` | 2025-07 附近能力合入 |
| `RestoreSession` / `StopSession` | session 恢复与中断停止 | `F + B` | 切流/restore 热点 |
| `WriteToSpecialProcBuf` | 录制特化写入逻辑，总入口之一 | `F` | 内录/VoIP/格式转换都在这里收敛 |
| `SetLoopTimes` / `SetStaticRenderRate` / `ProcessAndSetStaticBuffer` / `ResetStaticPlayPosition` | static renderer 组合能力 | `F + B` | 2025-12 与 2026-03 多次修正 |

### 16.4 `AudioEndpoint` 方法级归因

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `GenerateEndpointKey` | endpoint 复用/重建 key 生成 | `F + B` | 2024-06 修 endpoint key；2025-09 same sink/key；2025-12 加 A2DP/ARM USB recreate |
| `CreateEndpoint` | 创建 endpoint 实例并做 config | `F` | 基础能力 |
| `Config` | 录放统一配置入口 | `F` | 是 endpoint 建立总入口 |
| `ConfigInputPoint` | 配置 fast source | `F` | 录制通路 |
| `ConfigOutputPoint` | 配置 fast sink、prepare device buffer、设置初始音量 | `F + B` | loopback、voice volume、USB 重建都在修这里 |
| `GetFastSink` / `GetFastSource` | 按 local/remote/bluetooth/usb/voip 选择 sink/source | `F + B` | Bluetooth、remote、ARM USB、VoIP 的设备特判中心 |
| `InitSinkAttr` | 计算 sink attr，含 ultra fast `2.5ms period` | `F` | ultra fast 主能力点之一 |
| `InitSourceAttr` | 计算 source attr | `F` | 对录制重要 |
| `GetAdapterBufferInfo` | 从 HDI 拉 mmap buffer info | `F + D` | 生存性关键点 |
| `PrepareDeviceBuffer` | 计算 spanDuration/serverAheadReadTime、创建 endpoint buffer、clear/init trans buffer | `F + B + D` | 2025-04 支持系统参数覆盖；2025-05 sync info；2026-03 ultra fast 最小 `3ms` 修复 |
| `InitAudiobuffer` | 初始化 endpoint buffer 读写状态 | `F + D` | 基础 buffer 生命周期 |
| `RecordReSyncPosition` / `ReSyncPosition` | handle pos/time 重同步 | `B + D` | 纯时序稳定性代码 |
| `StartDevice` / `StopDevice` / `DelayStopDevice` | 设备层生命周期控制 | `F + B + D` | fast bugfix 密集区域，关系到 release/start/standby/电源 |
| `HandleStartDeviceFailed` | 失败收敛 | `B + D` | 明确不是 feature |
| `OnStart` / `OnPause` / `OnStreamMute` | 响应 process stream 生命周期 | `G + F` | endpoint 与 process 粘合层 |
| `LinkProcessStream` | 把 process stream 接到 endpoint，并驱动 endpoint 状态流转 | `F + B + D` | 2025-07 补 stream volume；2025-09/2026-02 修 delayStop/status/start 时序 |
| `UnlinkProcessStream` | 解绑 process 并清 volume，必要时停设备 | `F + B` | 与残留流/释放时序相关 |
| `CheckAllBufferReady` / `WaitAllProcessReady` | 等 client buffer ready | `B + D` | 主要用于混音时序稳定 |
| `ProcessData` | 核心混音：VoIP 不走 volume 混音，普通 fast 走有 volume 累加，再做 zero-volume check | `F + B + O` | 2025-06 volume accumulate；2025-10 VoIP no-volume mix；2026-01 loopback zero-volume 修复 |
| `CalculateVolume` | 组合系统音量、app volume、MDM、DND、system app、virtual keyboard 等 | `F + B` | 低时延音量逻辑长期演进热点 |
| `GetAllReadyProcessData*` | 收集可读 client 数据并组织 move callback | `F + B + D` | 与 loopback、空指针、client 索引移动相关 |
| `ProcessToEndpointDataHandle` | 播放路径把 process 数据写到 endpoint | `F` | 实际数据处理关键路径 |
| `ProcessToDupStream` / `InitDupStream` / `InitDupBuffer` / `WriteDupBufferInner*` | 内部耳返/双流/dup buffer 机制 | `F + B` | 2025-09 以后双响/耳返相关历史频繁 |
| `ReadFromEndpoint` / `WriteToProcessBuffers` | 录制路径从 endpoint 读数据并分发到 process stream | `F` | 录制数据面关键路径 |
| `InjectToCaptureDataProc` / `AddCaptureInjector` / `RemoveCaptureInjector` | capture inject / VoIP 下行注入 | `F + B` | 与内录 VoIP、injector rebuild 联动 |
| `CheckJank` / `CheckSyncInfo` / `RecordCheckSyncInfo` | jank/sync 监测 | `O + B` | 多次修误报与只监控 running |
| `GetPredictNextReadTime` / `GetPredictNextWriteTime` | time model 预测 | `F + D` | endpoint 时序核心 |
| `PrepareNextLoop` / `RecordPrepareNextLoop` | 下一轮 wakeup 和读写指针推进 | `F + D` | fast 周期调度核心 |
| `AsyncGetPosTime` | 异步拉取设备 pos/time | `F + B + D` | 解决 IPC 取 pos/time 可能阻塞周期的问题 |
| `KeepWorkloopRunning` | endpoint 状态机等待/睡眠逻辑 | `B + D` | 典型稳态方法 |
| `EndpointWorkLoopFuc` / `RecordEndpointWorkLoopFuc` | 播放/录制主 workloop | `F` | endpoint 的实质执行体 |
| `BindCore` | 绑核到 CPU 2..N | `F` | 低时延性能能力 |
| `UpdateEndpointStatus` | endpoint 状态迁移 | `G + B` | 2025-2026 围绕 state timely/standby 修了很多轮 |
| `IsEndpointUltraFast` | 对外暴露 ultra fast 属性 | `G` | 状态接口 |

### 16.5 `FastAudioRenderSink` 方法级归因

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `Init` | 创建 render、准备 mmap buffer、loopback 时提前设 route | `F + B` | `low latency select device before started` 直接影响这一层 |
| `CreateRender` | 调 HDI `CreateRender` | `F` | HDI 能力入口 |
| `PrepareMmapBuffer` | 申请 `40ms` mmap buffer，保存 fd/总帧数/transferFrameSize/syncInfo | `F + D` | 2025-02 初始实现，2025-04 补空指针，2025-12 enable sync info |
| `CheckPositionTime` / `PreparePosition` | 启动后校验 position time | `B + D` | 防止设备时间戳异常 |
| `Start` / `Stop` / `Resume` / `Pause` | sink 生命周期 | `F + D` | 带 XCollie、power lock、pipe status |
| `GetLatency` / `GetPresentationPosition` / `GetMmapHandlePosition` | 对上提供时延和位置 | `G + F` | 底层能力映射 |
| `UpdateAppsUid` | 把活跃 uid 下发给 power manager | `F + O` | 不是音频数据能力，但与功耗治理相关 |
| `SetSinkMuteForSwitchDevice` | 切设备时静音 | `B` | 明显用于切设备保护 |

### 16.6 `FastAudioCaptureSource` 方法级归因

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `Init` | 创建 capture、准备 mmap buffer、初始化 pipe 信息 | `F` | 输入 fast 建链入口 |
| `CreateCapture` | 调 HDI `CreateCapture` | `F` | HDI 能力入口 |
| `PrepareMmapBuffer` | 申请 `40ms` mmap buffer | `F + D` | 2025-02 初始实现，2025-04/12 之后多次补稳态与 sync info |
| `DoSetInputRoute` | 设置输入 route | `F + B` | `fast source set input route` 明确是 bugfix 热点 |
| `SetAudioScene` | 配 scene/input type | `F + B` | 曾有 `fix setaudioscene` |
| `UpdateActiveDevice` | 更新输入设备 | `F` | 设备切换相关 |
| `GetMmapHandlePosition` | 读取 capture pos/time | `F` | 录制时序关键接口 |
| `EnableSyncInfo` | 开启 syncInfo | `F` | 与 endpoint/position sync 联动 |
| `Start` / `Stop` / `Resume` / `Pause` | capture 生命周期 | `F + D` | 设备和线程稳态保护 |
| `InitAudioSampleAttr` / `ConvertToHDIAudioInputType` / `GetAudioCategory` | 组装 HDI 输入参数 | `F` | 设备/场景适配能力 |

## 17. 逐段代码推敲后的热点判断

### 17.1 哪些段落更像“需求特性”

| 文件 | 代码段/方法 | 原因 |
| --- | --- | --- |
| `fast_audio_stream.cpp` | `InitializeAudioProcessConfig`、`SetAudioStreamInfo`、`StartAudioStream` | 决定 fast 流建立、参数注入、生命周期进入 |
| `audio_process_in_client.cpp` | `InitPlaybackThread`、`InitRecordThread`、`GetBufferDesc/Enqueue`、`ProcessCallbackFuc` | 决定 client callback 模式和 fast 数据面 |
| `audio_process_in_server.cpp` | `ConfigProcessBuffer`、`InitRendererStream`、`WriteToSpecialProcBuf` | 决定 server buffer 和格式转换流水线 |
| `audio_endpoint.cpp` | `GenerateEndpointKey`、`PrepareDeviceBuffer`、`ProcessData`、`EndpointWorkLoopFuc` | 决定 endpoint 复用、设备时序、混音模型和主循环 |
| `fast_audio_render_sink.cpp` / `fast_audio_capture_source.cpp` | `PrepareMmapBuffer`、`CreateRender/CreateCapture` | 决定 HDI mmap 低时延能力是否成立 |

### 17.2 哪些段落更像“bugfix/稳态代码”

| 文件 | 代码段/方法 | 原因 |
| --- | --- | --- |
| `audio_process_in_client.cpp` | `JoinCallbackLoop`、`UpdateHandleInfo`、`CheckAndWaitBufferReady*`、`RecordReSyncServicePos` | 明显围绕线程退出、futex、重同步、时钟偏差 |
| `audio_process_in_server.cpp` | `CheckBgRecordPermission`、`TurnOn/OffMicIndicator`、`RebuildCaptureInjector` | 大量是权限、隐私与状态一致性修复 |
| `audio_endpoint.cpp` | `DelayStopDevice`、`KeepWorkloopRunning`、`HandleStartDeviceFailed`、`CheckJank` | 明显是防止 start/stop 抖动、死循环、误报、资源泄露 |
| `fast_audio_render_sink.cpp` | `CheckPositionTime`、`PrepareMmapBuffer` 中的校验和容错 | 典型 HDI 稳态保护 |
| `fast_audio_capture_source.cpp` | `DoSetInputRoute`、空指针和格式校验路径 | 典型设备路由 bugfix 区 |

### 17.3 哪些段落是“纯接口胶水”

| 文件 | 代码段/方法 | 判断 |
| --- | --- | --- |
| `FastAudioStream` | 大量 `Get*` / `Set*` 透传到 `processClient_` | 不是独立需求，主要是把 fast 能力暴露到 `IAudioStream` |
| `AudioProcessInClient` | `SetVolume/GetVolume/SetMute/GetMute/GetLatency/GetFrames*` | 主要是 `IAudioProcess` 包装 |
| `AudioProcessInServer` | `GetStreamInfo/GetAudioSessionId/GetUsage/GetSource` | 为 endpoint 提供访问接口 |
| HDI sink/source | `DumpInfo`、简单 `GetVolume`、`GetMaxAmplitude` | 多数是适配层接口完整性 |

### 17.4 最值得做“拆层重构”的 10 个方法

| 方法 | 当前问题 | 建议拆分方向 |
| --- | --- | --- |
| `FastAudioStream::SetAudioStreamInfo` | 参数组装、创建 process、tracker、callback 初始化混在一起 | 拆成 config builder / process bootstrap / tracker bind |
| `AudioProcessInClientInner::ProcessCallbackFuc` | 状态机、buffer ready、static 操作、callback 调用耦合 | 拆成 wait policy / data callback stage / static op stage |
| `AudioProcessInClientInner::InitPlaybackThread` | 线程启动、优先级、ultra fast、tid 设置耦合 | 拆成 thread profile builder |
| `AudioProcessInServer::ConfigProcessBuffer` | span 计算、mode 分支、buffer 创建、状态初始化耦合 | 拆成 span policy / buffer allocator |
| `AudioProcessInServer::InitRendererStream` | F32 转换、重采样、server convert 三层 pipeline 写死 | 抽象成 convert graph |
| `AudioEndpoint::GenerateEndpointKey` | 设备特判持续增长 | 抽出 device profile / endpoint reuse policy |
| `AudioEndpointInner::PrepareDeviceBuffer` | mmap 参数、ahead time、sysparam、sync info、buffer 创建混合 | 抽成 endpoint timing policy |
| `AudioEndpointInner::LinkProcessStream` | 状态迁移、volume 注册、delay stop、start device 混合 | 抽成 endpoint lifecycle orchestrator |
| `AudioEndpointInner::ProcessData` | VoIP/普通/zero-volume/volume count 逻辑混合 | 抽成 mixer policy |
| `AudioEndpointInner::EndpointWorkLoopFuc` | 时序、jank、mix、next loop、uid 更新混在一起 | 抽成 workloop stages |

## 18. 策略层方法级归因

这一节补的是“低时延能不能成立”的控制面，而不是数据面。

### 18.1 文件级判断

| 文件 | 定位 | 当前判断 |
| --- | --- | --- |
| `audio_core_service.cpp` | 生成 stream route flag | `F` 为主，`B` 集中在 ultra fast 与设备切换互斥处理 |
| `audio_core_service_private.cpp` | ultra fast 静态检查、白名单、设备集 | `F + D`，同时保留明显的产品 gating 痕迹 |
| `audio_core_config_manager.cpp` | 判断 fast stream 是否支持、做 streamInfo 落地修正 | `F` 为主，格式/采样率约束很硬 |
| `audio_pipe_selector.cpp` | flag 到 pipeType 的映射与 fast 数量控制 | 是整个低时延策略面的“真路由器” |

### 18.2 关键方法归因

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `AudioCoreService::GetFlagForMmapStream` | 根据设备类型、bundle、是否存在 ultra fast request，决定 `AUDIO_OUTPUT_FLAG_FAST/NORMAL` | `F + B + D` | 2025-08 引入 A2DP/fast allow；2026-03 ultra fast 合入后新增 fast/ultra fast 互斥保护 |
| `AudioCoreService::GetFlagForUltraFastStream` | 对 ultra fast 做静态检查：`isSupportUltraFast_`、bundle 白名单、设备集、回退 normal/fast | `F + D` | 2026-01/03 ultra fast 主线 |
| `AudioCoreConfigManager::GetFastStreamSupport` | 检查当前设备 pipe 是否支持 fast，且格式/采样率/声道符合要求 | `F + D` | 2025-05 初版；2026-03 把输出 fast 支持格式固化为 `S16/S32/F32`、输入 fast 收紧到 `S16` |
| `AudioCoreConfigManager::UpdateStreamSampleInfo` | 对 fast VoIP 录制把 HAL 配置夹逼到 `16k/48k` | `F` | 2025-09 明确加入“HAL only support 16k/48k，endpoint 再重采样”策略 |
| `AudioCoreConfigManager::UpdateBasicStreamInfo` | 把 MONO 修正成 STEREO、把 output fast format 落地成 pipe prop format | `F + D` | 2025-07/09 持续修正通道与 format 落地 |
| `AudioPipeSelector::GetInputNormalPipeType` | 输入 route flag 到 pipe type 的映射 | `F` | fast 输入直接映射 `PIPE_TYPE_IN_LOWLATENCY` 或 `PIPE_TYPE_IN_VOIP` |
| `AudioPipeSelector::GetPipeType` | 输出/输入统一 pipe type 选择器 | `F` | 2025-03 起成为策略层主入口 |
| `AudioPipeSelector` fast count 限流逻辑 | fast 流超过 `MAX_FAST_STREAM_COUNT=6` 回落 normal | `F + D` | 是资源保护，不是 bugfix |

### 18.3 策略层逐行推敲结论

| 代码段 | 判断 |
| --- | --- |
| `GetFlagForMmapStream` 中“primary HAL 上 fast 与 ultra fast 不共存”的几行 | 明确属于 `B + D`，是在 ultra fast 合入后用来兜住已有 fast 路由 |
| `GetFlagForUltraFastStream` 中 bundle 白名单和设备集检查 | 属于产品 gating，不是 bugfix，也不是单纯胶水 |
| `GetFastStreamSupport` 中输入 fast 只允许 `S16`、输出 fast 允许 `S16/S32/F32` | 是强规格，不建议在重构时做隐式放宽 |
| `UpdateBasicStreamInfo` 中 `MONO -> STEREO` 修正 | 更像“HAL/pipe 落地兼容策略”，不是面向业务的功能点 |
| `AudioPipeSelector` 中 `FAST -> LOWLATENCY`、`FAST+VOIP -> VOIP` | 是整个 low latency 设计的核心路由语义，必须保持稳定 |

## 19. API 层与性能监控层补充

### 19.1 API 层低时延能力暴露

| 方法/接口 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `AudioRendererPrivate::GetFastStatus` | 对外查询 renderer 当前是否处于 fast 状态 | `F + B + D` | 2025-05 `新增低时延能力和状态查询监听接口`；2025-05-31 修“流复位获取低时延状态死锁”时加入 callbackLoop 线程免锁判断 |
| `AudioRendererPrivate::FastStatusChangeCallback` | 向上层分发 fast status 变化事件 | `F + G` | 与 fast status 查询接口同批演进 |
| `AudioCapturerPrivate::GetFastStatus` | 对外查询 capturer 当前是否处于 fast 状态 | `F + B + D` | 与 renderer 同路径，历史相同 |
| `OH_AudioRenderer_GetFastStatus` | C API renderer fast 状态查询 | `F + G` | 对上层能力出入口 |
| `OH_AudioCapturer_GetFastStatus` | C API capturer fast 状态查询 | `F + G` | 对上层能力出入口 |
| `AudioRendererPrivate::SetBufferDuration` | renderer buffer duration 限制到 `5ms~60ms` | `F + D` | 属于 low latency 参数约束外露 |
| `AudioCapturerPrivate::SetBufferDuration` | capturer buffer duration 限制到 `5ms~20ms` | `F + D` | 属于 low latency 参数约束外露 |
| `AudioRendererPrivate::Set/GetLoudnessGain` 的 low latency 限制 | 仅允许特定 `streamUsage` 且必须是 low latency/direct 路径 | `F + D` | 2025-07 相关返回码和限制文案修正 |

### 19.2 `audio_endpoint_performance.cpp` 归因

| 方法 | 当前职责 | 归因 | 历史线索 |
| --- | --- | --- | --- |
| `InitLatencyMeasurement` | 初始化 `SignalDetectAgent`，打开 latency measurement 模式 | `F + O` | 2025-03 `split endpoint.cpp` 后独立成性能文件 |
| `DeinitLatencyMeasurement` | 关闭 latency measurement | `O` | 配套释放 |
| `CheckPlaySignal` | 在 fast playback 路径检测信号峰值并读取 DSP 时间戳 | `F + O` | 明确是时延测量功能，不是业务播放 feature |
| `CheckRecordSignal` | 在 fast capture 路径检测信号峰值并读取 DSP 时间戳 | `F + O` | 对称能力 |
| `ZeroVolumeCheck` | 监测长期零音量并在 `4s` 后 stop fast sink | `F + B + O` | 2025-03 首批 zero volume check；2025-12 修 NearLink 无声；2026-03 增加开关化 |
| `HandleZeroVolumeStartEvent` | 零音量恢复后重启 fast sink 并 resync | `B + D` | 典型恢复逻辑 |
| `HandleZeroVolumeStopEvent` | 长时间零音量后停止 fast sink | `F + B` | 是功耗/静音相关 feature，但实现明显带 bugfix 色彩 |
| `CheckStandBy` | 检查 endpoint 是否需要进入 IDEL/延迟 stop | `F + B + D` | 2025-2026 standby 系列提交频繁触达 |

### 19.3 API/性能层推敲结论

| 结论 | 说明 |
| --- | --- |
| `GetFastStatus` 本身不是 fast 核心实现 | 它更像“能力查询与状态观测接口”，但近历史里确实修过死锁，所以属于 `F + B` |
| `SetBufferDuration` 是约束外露而不是内部调度实现 | 真正决定周期的是 fast span / HDI period / endpoint ahead-read |
| `audio_endpoint_performance.cpp` 基本不决定通路成立与否 | 它主要负责 DFX、时延测量、零音量停启与 standby 辅助策略 |
| zero volume check 已经从单纯 DFX 变成通路行为 | 因为它会真正 stop/start fast sink，所以重构时不能只当日志逻辑处理 |

## 20. 关键方法时间线

### 20.1 `AudioEndpointInner::PrepareDeviceBuffer`

| 顺序 | 提交 | 判断 |
| --- | --- | --- |
| 1 | `7093c194c5` `SecK_NullPointerDereferenceChecker告警消除` | `B + D`，补 buffer/status 空指针防护 |
| 2 | `228fbf8639` `audio设备定义整改` | `R`，设备定义/接口调整 |
| 3 | `3a75a40aa2` `Some compulsive behavior` | `D`，spanDuration 约束增强 |
| 4 | `abb37a823d` `set buffer time` | `F + D`，加入 `persist.multimedia.serveraheadreadtime` 可配置项 |
| 5 | `cfa6279686` `add sync info check for fast` | `F`，引入 syncInfo holder |
| 6 | `cfba5b19f4` `use heap buffer to speed up volume-mix works in fast` | `F + B`，通过 heap `transBuffer_` 提升 fast 混音效率 |
| 7 | `38ace492d2` `fix: set ultrafast serverAheadReadTime minimum to 3ms` | `B`，超低时延 pop 风险的直接修复 |

### 20.2 `AudioEndpointInner::LinkProcessStream`

| 顺序 | 提交 | 判断 |
| --- | --- | --- |
| 1 | `7e5ef090da` `Refactor` | `R`，整理链接流程 |
| 2 | `9c4165aff9` / `880614a349` `fix endpoint when stream start` | `B`，处理启动时 endpoint 状态不一致 |
| 3 | `b69a130b9a` `tts inject` | `F`，与注入器/录制场景联动 |
| 4 | `f216c93dc2` `EndpointCheck` | `B + D`，状态更新和检查加强 |
| 5 | `66f0248482` `update: 更新文件 audio_endpoint.cpp` | `R/B`，局部修整 |
| 6 | `1d1ae4b5a4` / `7905b18bf5` | `O/R`，日志与宏整理 |
| 7 | `35393165fa` `fix atomic` | `B`，延迟 stop 时间和状态原子问题修复 |

### 20.3 `AudioProcessInClientInner::ProcessCallbackFuc`

| 顺序 | 提交 | 判断 |
| --- | --- | --- |
| 1 | `07325808cc` `support low lantency fade in and out` | `F`，fast callback 中接入 fade 行为 |
| 2 | `05c7219fb5` `清理告警有符号和无符号混用` | `D`，静态检查修复 |
| 3 | `2a341db42d` / `487ef909e3` | `O`，减少低时延线程日志噪音 |
| 4 | `cc20552373` `unrequest client thread priority when release stream` | `B`，释放后调度回收 |
| 5 | `e5c7642319` `Detach callback loop when release` | `B`，release 生命周期修复 |
| 6 | `495697b6f5` `lowlatency ohaduiobufferbase` | `F + R`，底层 buffer 抽象变化 |
| 7 | `39ac528bce` `修复低时延standby失效` | `B`，放宽 `STREAM_STAND_BY` 状态处理 |
| 8 | `ba092e4d5e` `修复低时延release时概率出现callbackloop join死锁问题` | `B`，典型高风险并发修复 |
| 9 | `17a7eecbd1` `fix bugs` | `B`，接入 `CheckOperations` 支撑 static/realtime 操作 |

### 20.4 `AudioProcessInServer::InitRendererStream`

| 顺序 | 提交 | 判断 |
| --- | --- | --- |
| 1 | `49c31c0211` `add render resample` | `F`，首次形成 renderer 侧重采样/转换链 |
| 2 | `aa201c23a7` `fix sample convert` | `B`，修补转换 key/格式适配 |
| 3 | `620f0f8b5d` `Ultra fast` | `F`，为 ultra fast span/time 模型配套 |
| 4 | `1364b47c88` `!13370 merge ultra_fast into master` | `F` 主线合并 |

### 20.5 `AudioEndpoint::GenerateEndpointKey`

| 顺序 | 提交 | 判断 |
| --- | --- | --- |
| 1 | `34b7697580` `Fix multi endpoint` | `B`，修复多 endpoint 共存问题 |
| 2 | `9b68606adb` `Fix endpoint key` | `B`，修 endpoint key |
| 3 | `124ef2c520` `endpoint key use offload flag with bluetooth` | `F + B`，引入 Bluetooth/A2DP offload 区分 |
| 4 | `5a9b8e0371` `same sink with same endpoint key` | `B + R`，收紧 endpoint 复用规则 |
| 5 | `6c65a33f43` / `ba9797977d` `feature arm usb lowlatency` | `F`，USB ARM headset 纳入重建策略 |
| 6 | `620f0f8b5d` `Ultra fast` | `F`，ultra fast 也进入 key/flag 体系 |

### 20.6 `FastAudioRenderSink::PrepareMmapBuffer`

| 顺序 | 提交 | 判断 |
| --- | --- | --- |
| 1 | `0791a7bccd` `hdi adapter refactor part1` | `F`，形成 render mmap buffer 主体实现 |
| 2 | `83b94e0b24` `hdiadapter bugfix: add nullptr check` | `B + D`，补空指针保护 |
| 3 | `cfa6279686` `add sync info check for fast` | `F`，接入 sync info |
| 4 | `6c65a33f43` `feature arm usb lowlatency` | `F`，USB 低时延场景适配 |
| 5 | `7905b18bf5` `统一命名规范` | `R`，宏/错误处理样式统一 |

### 20.7 `FastAudioCaptureSource::PrepareMmapBuffer`

| 顺序 | 提交 | 判断 |
| --- | --- | --- |
| 1 | `60da7e6d71` `hdi adapter refactor part2` | `F`，形成 capture mmap buffer 主体实现 |
| 2 | `818573ca9b` `hdiadapter bugfix: add nullptr check` | `B + D` |
| 3 | `a5df34b387` `Rectify the issue of printing memory addresses in logs.` | `O`，日志整改 |
| 4 | `6c65a33f43` `feature arm usb lowlatency` | `F` |
| 5 | `7905b18bf5` `统一命名规范` | `R` |

## 21. 当前分支可确认支持的低时延能力总表

| 能力 | 状态 | 说明 |
| --- | --- | --- |
| fast playback | 支持 | 主通路完备 |
| fast capture | 支持 | 主通路完备 |
| VoIP fast playback/capture | 支持 | route、pipe、HDI type、隐私灯、injector 都已接通 |
| ultra fast route | 支持但受 gating | 代码通路存在，白名单默认未开 |
| fast status 查询 | 支持 | renderer/capturer/C API/OHAudio 均有 |
| fast status 变化回调 | 支持 | renderer 侧已有 callback |
| fast 参数检查 | 支持 | 采样率/格式/声道有硬约束 |
| fast 重采样/格式转换 | 支持 | server 侧 renderer/capture 两条流水线 |
| HDI mmap shared buffer | 支持 | render/source 都是 `40ms` buffer 模型 |
| sync info | 支持 | endpoint 与 HDI adapter 都有处理 |
| endpoint 复用与重建 | 支持 | 按 networkId/deviceId/deviceRole/flag 区分 |
| Bluetooth low latency | 支持 | A2DP fast、A2DP offload、绝对音量、重建策略俱全 |
| USB ARM 低时延 | 支持 | sink 选择、endpoint key、device route 都做了特判 |
| DP fast | 支持 | `adapterName == dp` 时可下发 |
| loopback low latency | 支持 | 包括无线 loopback、started 前选设备等历史增强 |
| fast inner capture / dup stream | 支持 | endpoint 内部能力已接通 |
| zero volume check | 支持 | 且已经能真实 stop/start fast sink |
| standby | 支持 | 但历史上是高频 bugfix 区域 |
| restore/rebuild | 支持 | fast stream/process client/server 都有配套 |
| static renderer in fast path | 支持 | loopTimes、renderRate、firstFrame、reset play position |
| audio haptics sync | 支持 | syncId 已能从 client 传到 endpoint |
| mute hint | 支持 | 2026 新增能力 |
| 隐私指示灯/后台录音权限 | 支持 | fast record / remote mic 都有配套 |

## 22. 文件内全方法索引

这一节的目标不是重复解释所有方法，而是把“每个文件里到底有哪些方法”收敛成索引，方便大颗粒重构时查边界。

### 22.1 `fast_audio_stream.cpp` 全方法索引

| 分类 | 方法 |
| --- | --- |
| 构造/初始化 | `FastAudioStream`、`SetClientID`、`SetClientDeviceId`、`SetRendererInfo`、`SetCapturerInfo`、`InitializeAudioProcessConfig`、`SetAudioStreamInfo`、`InitCallbackHandler` |
| 状态事件/回调 | `SafeSendCallbackEvent`、`OnHandle`、`HandleStateChangeEvent`、`ParamsToStateCmdType`、`SetStreamCallback`、`SetRendererWriteCallback`、`SetRendererFirstFrameWritingCallback`、`SetCapturerReadCallback` |
| 基础查询 | `GetAudioStreamInfo`、`GetAudioSessionID`、`GetAudioPipeType`、`GetState`、`GetAudioTime`、`GetAudioPosition`、`GetBufferSize`、`GetFrameCount`、`GetLatency`、`GetLatencyWithFlag`、`GetFramesWritten`、`GetFramesRead`、`GetAudioTimestampInfo` |
| 流参数/控制 | `SetAudioStreamType`、`SetRendererSamplingRate`、`GetRendererSamplingRate`、`SetBufferSizeInMsec`、`SetPreferredFrameSize`、`UpdateLatencyTimestamp` |
| 音量/静音/音效 | `SetVolume`、`GetVolume`、`SetLoudnessGain`、`GetLoudnessGain`、`SetMute`、`SetBackMute`、`GetMute`、`SetMuteHint`、`SetDuckVolume`、`GetDuckVolume`、`SetSilentModeAndMixWithOthers`、`GetSilentModeAndMixWithOthers`、`SetChannelBlendMode`、`SetVolumeWithRamp`、`SetLowPowerVolume`、`GetLowPowerVolume`、`GetSingleStreamVolume`、`GetAudioEffectMode`、`SetAudioEffectMode` |
| render/capture mode | `SetRenderRate`、`GetRenderRate`、`SetRenderMode`、`GetRenderMode`、`SetCaptureMode`、`GetCaptureMode` |
| buffer queue/data path | `GetBufferDesc`、`GetBufQueueState`、`Enqueue`、`Read`、`Write`、`Write(pcm+meta)` |
| 生命周期 | `RegisterThreadPriorityOnStart`、`StartAudioStream`、`PauseAudioStream`、`StopAudioStream`、`FlushAudioStream`、`DrainAudioStream`、`ReleaseAudioStream`、`Clear` |
| underflow/overflow/remote death | `GetUnderflowCount`、`GetOverflowCount`、`SetUnderflowCount`、`SetOverflowCount`、`RegisterRemoteDiedCallback`、`UnregisterRemoteDiedCallback` |
| 位置回调 | `SetRendererPositionCallback`、`UnsetRendererPositionCallback`、`SetRendererPeriodPositionCallback`、`UnsetRendererPeriodPositionCallback`、`SetCapturerPositionCallback`、`UnsetCapturerPositionCallback`、`SetCapturerPeriodPositionCallback`、`UnsetCapturerPeriodPositionCallback` |
| 录音属性/隐私 | `SetInnerCapturerState`、`SetWakeupCapturerState`、`SetCapturerSource`、`SetPrivacyType`、`CheckInnerCapVoIP`、`RequestUserPrivacyAuthority`、`UpdatePlaybackCaptureConfig`、`SetPlaybackCaptureStartStateCallback` |
| tracker/切流/restore | `GetStreamClass`、`SetStreamTrackerState`、`GetSwitchInfo`、`SetSwitchInfoTimestamp`、`UpdateRegisterTrackerInfo`、`RestoreAudioStream`、`SetSwitchingStatus`、`SetCallbacksWhenRestore`、`GetRestoreInfo`、`SetRestoreInfo`、`CheckRestoreStatus`、`SetRestoreStatus`、`FetchDeviceForSplitStream`、`SetDefaultOutputDevice`、`GetDefaultOutputDevice` |
| callback loop / 线程 | `SetCallStartByUserTid`、`SetCallbackLoopTid`、`GetCallbackLoopTid`、`ResetCallbackLoopTid`、`JoinCallbackLoop`、`GetKeepRunning` |
| ultra/static/haptics | `GetFastStatus`、`SetAudioHapticsSyncId`、`SetRebuildFlag`、`GetStopFlag`、`IsRestoreNeeded`、`IsDataCallbackSet`、`SetStaticBufferInfo`、`SetStaticBufferEventCallback`、`SetStaticTriggerRecreateCallback`、`SetLoopTimes`、`OnFirstFrameWriting`、`ResetFirstFrameState`、`ResetStaticPlayPosition` |
| bundle/杂项 | `SetInMainThreadState`、`GetRendererInfo`、`SetSourceDuration`、`SetSpeed`、`SetPitch`、`GetSpeed`、`GetOffloadEnable`、`GetSpatializationEnabled`、`GetHighResolutionEnabled`、`GetBundleName`、`SetBundleName` |

### 22.2 `audio_process_in_client.cpp` 全方法索引

| 分类 | 方法 |
| --- | --- |
| 创建/销毁 | `AudioProcessInClientInner`、`GetAudioServerProxy`、`AudioServerDied`、`AudioProcessInClient::Create`、`~AudioProcessInClientInner` |
| 基础查询 | `GetSessionID`、`GetAudioTime`、`GetBufferSize`、`GetFrameCount`、`GetLatency`、`GetFramesWritten`、`GetFramesRead` |
| 音量/静音 | `SetVolume(float)`、`GetVolume`、`SetMute`、`GetMute`、`SetMuteHint`、`SetDuckVolume`、`GetDuckVolume`、`SetSourceDuration`、`SetVolume(int32_t)` |
| underflow/overflow/remote death | `GetUnderflowCount`、`GetOverflowCount`、`SetUnderflowCount`、`SetOverflowCount`、`RegisterRemoteDiedCallback`、`UnregisterRemoteDiedCallback` |
| 初始化与线程 | `SetPreferredFrameSize`、`UpdateLatencyTimestamp`、`InitAudioBuffer`、`InitPlaybackThread`、`InitRecordThread`、`Init` |
| callback 注册 | `SaveDataCallback`、`SaveUnderrunCallback`、`SetFirstFrameWritingCallback` |
| 读路径 | `WaitForReadableSpace`、`NotifyStreamSilentChange`、`ReadFromProcessClient` |
| 写路径 | `GetBufferDesc`、`CopyWithVolume`、`ProcessVolume`、`ProcessData(BufferDesc, BufferDesc)`、`ProcessData(BufferDesc, RingBufferWrapper)`、`WaitForWritableSpace`、`WriteDataChunk`、`WaitIfBufferEmpty`、`Enqueue` |
| 生命周期 | `Start`、`Pause`、`Resume`、`Stop`、`JoinCallbackLoop`、`Release` |
| callback loop 内部 | `CallClientHandleCurrent`、`UpdateHandleInfo`、`GetPredictNextHandleTime`、`CallExitStandBy`、`GetStatusInfo`、`ExitStandByIfNeed`、`KeepLoopRunning`、`RecordProcessCallbackFuc`、`RecordReSyncServicePos`、`RecordFinishHandleCurrent`、`DoFadeInOut`、`CheckAndWaitBufferReadyForPlayback`、`CheckAndWaitBufferReadyForRecord`、`ProcessCallbackFuc`、`KeepLoopRunningIndependent` |
| 准入/restore/设备 | `CheckIfSupport`、`SetDefaultOutputDevice`、`SetSilentModeAndMixWithOthers`、`GetRestoreInfo`、`SetRestoreInfo`、`CheckRestoreStatus`、`SetRestoreStatus`、`SaveAdjustStreamVolumeInfo` |
| 调度/重建/隐私 | `RegisterThreadPriority`、`GetStopFlag`、`SetRebuildFlag`、`SetVoipNoPrivacyFlag`、`CheckInnerCapVoIP`、`GetKeepRunning`、`SetAudioHapticsSyncId` |
| static 模式 | `CheckOperations`、`SetStaticBufferEventCallback`、`SetStaticTriggerRecreateCallback`、`SetLoopTimes`、`CheckStaticAndOperate`、`GetStaticPlayPosition`、`SetStaticRenderRate`、`SetIsFirstFrame`、`CalcClientSpanInfo`、`CalcClientSpanBasedOnServerSize`、`CalcDefaultClientSpanSize`、`ResetStaticPlayPosition` |

### 22.3 `audio_process_in_server.cpp` 全方法索引

| 分类 | 方法 |
| --- | --- |
| 创建/销毁/stream info | `Create`、`UpdateStreamInfo`、`RemoveStreamInfo`、`AudioProcessInServer`、`~AudioProcessInServer` |
| buffer 准备 | `PrepareRingBuffer`、`NeedUseTempBuffer`、`PrepareStreamDataBufferInner`、`PrepareStreamDataBuffer`、`ResolveBufferBaseAndGetServerSpanSize`、`ConfigProcessBuffer`、`CreateServerBuffer` |
| 生命周期 | `Start`、`StartInner`、`Pause`、`Resume`、`Stop`、`Release`、`StopSession`、`RestoreSession` |
| 权限/隐私/后台录音 | `CheckBGCapturer`、`ReportNoBgPermissionEvent`、`CheckBgRecordPermission`、`TurnOnMicIndicator`、`TurnOffMicIndicator`、`TurnOnRemoteMicIndicator`、`TurnOffRemoteMicIndicator` |
| capture injector | `RebuildCaptureInjector`、`ReleaseCaptureInjector`、`NotifyVoIPStart` |
| 进程回调/调度 | `RegisterProcessCb`、`RegisterThreadPriority` |
| 内部状态查询 | `GetSessionId`、`SetKeepRunning`、`GetKeepRunning`、`SetNonInterruptMute`、`GetMuteState`、`GetStandbyStatus`、`EnableStandby`、`GetStreamStatus`、`GetStreamInServerStatus`、`GetServerKeepRunning` |
| 访问器 | `GetStreamBuffer`、`GetStreamInfo`、`GetAudioSessionId`、`GetAudioStreamType`、`GetUsage`、`GetSource`、`GetAudioProcessConfig`、`GetAppInfo`、`GetConvertedBuffer`、`GetSpanSizeInFrame`、`GetByteSizePerFrame` |
| 渲染转换链 | `InitCapturerStream`、`InitRendererStream`、`RendererConvertF32`、`RendererConvertServer`、`RendererResample`、`IsNeedRecordResampleConv` |
| 录制转换链 | `WriteToRingBuffer`、`SetCaptureStreamInfo`、`CaptureDataResampleProcess`、`CapturerDataFormatAndChnConv`、`HandleCapturerDataParams`、`WriteToSpecialProcBuf` |
| inner-cap/静音/状态 | `SetInnerCapState`、`GetInnerCapState`、`NotifyMuteStateChange`、`GetStartMuteTime`、`SetStartMuteTime`、`GetSilentState`、`SetSilentState`、`SetSourceDuration`、`SetUnderrunCount`、`AddMuteFrameSize`、`AddNoDataFrameSize`、`AddNormalFrameSize` |
| DFX/上报 | `WriterRenderStreamStandbySysEvent`、`ReportDataToResSched`、`WriteDumpFile`、`ReportExceptionForFast`、`Dump(fd)`、`Dump(string)`、`NotifyXperfOnPlayback`、`DfxOperationAndCalcMuteFrame`、`UpdateUnderrunInfo` |
| 输出设备与杂项 | `SetDefaultOutputDevice`、`SetSilentModeAndMixWithOthers`、`SaveAdjustStreamVolumeInfo`、`SetAudioHapticsSyncId`、`CheckAudioHapticsSyncId`、`GetLastAudioDuration`、`SetRebuildFlag`、`SetVoipNoPrivacyFlag`、`GetVoipNoPrivacyFlag` |
| listener/static | `AddProcessStatusListener`、`RemoveProcessStatusListener`、`SetLoopTimes`、`SetStaticRenderRate`、`ProcessAndSetStaticBuffer`、`MarkStaticFadeOut`、`MarkStaticFadeIn`、`InitCallbackHandler`、`ReleaseCallbackHandler`、`OnHandle`、`ResetStaticPlayPosition`、`SetMuteHint` |

### 22.4 `audio_endpoint.cpp` 全方法索引

| 分类 | 方法 |
| --- | --- |
| 基础/创建 | `GenerateEndpointKey`、`CreateEndpoint`、`GetDeviceRole`、`SetMuteForSwitchDevice`、`AudioEndpointInner`、`GetEndpointName`、`GetStatus`、`Release`、`GetAudioMode`、`GetLinkedProcessCount`、`IsEndpointUltraFast` |
| 设备配置 | `Config`、`ConfigInputPoint`、`ConfigOutputPoint`、`GetFastSource`、`GetFastSink`、`InitSinkAttr`、`InitSourceAttr`、`GetAdapterBufferInfo`、`PrepareDeviceBuffer`、`InitAudiobuffer`、`InitTransBuffer`、`GetPreferBufferInfo` |
| 生命周期 | `StartThread`、`StartDevice`、`HandleStartDeviceFailed`、`DelayStopDevice`、`StopDevice`、`UpdateEndpointStatus`、`StopByRestore` |
| process stream 链接 | `OnStart`、`OnPause`、`OnStreamMute`、`AddProcessStreamToList`、`LinkProcessStream`、`AddEndpointStreamVolume`、`LinkProcessStreamExt`、`UnlinkProcessStream` |
| 状态/等待/standby | `IsAnyProcessRunning`、`IsAnyProcessRunningInner`、`GetStatusStr`、`KeepWorkloopRunning`、`CheckTimeAndBufferReady`、`CheckWakeUpTime`、`CheckStandBy` |
| 时间模型 | `RecordReSyncPosition`、`ReSyncPosition`、`GetPredictNextReadTime`、`GetPredictNextWriteTime`、`RecordPrepareNextLoop`、`PrepareNextLoop`、`GetDeviceHandleInfo`、`UpdateVirtualDeviceHandleInfo`、`AsyncGetPosTime` |
| 混音/数据准备 | `IsBufferDataInsufficient`、`CheckAllBufferReady`、`WaitAllProcessReady`、`MixToDupStream`、`ProcessData`、`GetAllReadyProcessData`、`ConstructEnforcedToneVolume`、`CalculateVolume`、`SetupMoveCallback`、`IsNearlinkAbsVolSupportStream`、`GetAllReadyProcessDataSub`、`ProcessToEndpointDataHandle` |
| 监测/同步 | `CheckJank`、`CheckSyncInfo`、`RecordCheckSyncInfo`、`CheckUpdateState`、`CheckAudioHapticsSync`、`GetMaxAmplitude` |
| 录制/分发 | `WriteToProcessBuffers`、`PeekRendererInjectData`、`ConvertDataFormat`、`MixRendererAndCaptureData`、`CreateAndCfgLimiter`、`LimitMixData`、`InjectToCaptureDataProc`、`ReadFromEndpoint` |
| workloop/调度 | `RecordEndpointWorkLoopFuc`、`BindCore`、`EndpointWorkLoopFuc`、`ProcessUpdateAppsUidForPlayback`、`ProcessUpdateAppsUidForRecord` |
| 内部耳返/双流/dup | `ShouldInnerCap`、`GetInnerCapConfig`、`InitDupStream`、`InitDupBuffer`、`EnableFastInnerCap`、`DisableFastInnerCap`、`HandleDisableFastCap`、`ProcessToDupStream`、`CreateDupBufferInner`、`WriteDupBufferInnerForCallbackModeInner`、`IsDupRenderCallbackMode`、`IsDualStream`、`WriteDupBufferInnerForWriteModeInner`、`WriteDupBufferInner` |
| injector/stream change | `AddCaptureInjector`、`RemoveCaptureInjector`、`NotifyStreamChange` |
| DFX/静音/辅助 | `IsInvalidBuffer`、`WriteMuteDataSysEvent`、`ReportDataToResSched`、`SetVolume`、`Dump` |

### 22.5 HDI sink/source 与策略/API/性能文件索引

| 文件 | 方法组 |
| --- | --- |
| `fast_audio_render_sink.cpp` | `Init/DoSetOutputRoute/DeInit/IsInited/Start/Stop/Resume/Pause/Flush/Reset/RenderFrame/GetVolumeDataCount/SetAudioParameter/SetVolume/SetVolumeWithRamp/GetVolume/GetLatency/GetPresentationPosition/GetMaxAmplitude/SetAudioMonoState/SetAudioBalanceValue/SetSinkMuteForSwitchDevice/UpdateAppsUid/DumpInfo/GetMmapBufferInfo/GetMmapHandlePosition/PcmFormatToBit/ConvertToHdiFormat/InitAudioSampleAttr/InitDeviceDesc/CreateRender/UpdateSinkState/EnableSyncInfo/PrepareMmapBuffer/ReleaseMmapBuffer/CheckPositionTime/PreparePosition` |
| `fast_audio_capture_source.cpp` | `Init/DeInit/IsInited/Start/Stop/StopInner/Resume/Pause/Flush/Reset/SetVolume/GetVolume/SetMute/GetMute/GetPresentationPosition/GetMaxAmplitude/SetAudioScene/UpdateActiveDevice/UpdateAppsUid/DumpInfo/GetMmapBufferInfo/GetMmapHandlePosition/PcmFormatToBit/ConvertToHdiFormat/ConvertToHDIAudioInputType/GetAudioCategory/InitAudioSampleAttr/InitDeviceDesc/InitSceneDesc/CreateCapture/DoSetInputRoute/EnableSyncInfo/PrepareMmapBuffer/CheckPositionTime` |
| `audio_core_service.cpp` | 低时延核心相关方法：`GetFlagForMmapStream`、low-latency/ultra-fast 相关 flag 决策、设备切换路由重选 |
| `audio_core_service_private.cpp` | 低时延核心相关方法：`GetFlagForUltraFastStream`、静态白名单与设备支持检查 |
| `audio_core_config_manager.cpp` | 低时延核心相关方法：`GetFastStreamSupport`、`UpdateStreamSampleInfo`、`UpdateBasicStreamInfo`、fast format/maxFastRenderers 配置读取 |
| `audio_pipe_selector.cpp` | 低时延核心相关方法：`GetInputNormalPipeType`、`GetPipeType`、fast stream count 限流逻辑 |
| `audio_renderer.cpp` | 低时延核心相关方法：`DecideStreamClassAndUpdateRendererInfo`、`GetFastStatus`、`FastStatusChangeCallback`、`SetBufferDuration`、low latency loudness 限制 |
| `audio_capturer.cpp` | 低时延核心相关方法：`GetFastStatus`、`SetBufferDuration`、fast status change 相关逻辑 |
| `audio_endpoint_performance.cpp` | `InitLatencyMeasurement/DeinitLatencyMeasurement/CheckPlaySignal/CheckRecordSignal/ZeroVolumeCheck/HandleZeroVolumeStartEvent/HandleZeroVolumeStopEvent/ResetZeroVolumeState/CheckStandBy/Dump` |

## 23. 关键方法代码块级拆解

### 23.1 `FastAudioStream::SetAudioStreamInfo`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| 日志 + `processClient_ == nullptr` 检查 | 防止重复初始化 process | `D` | `2025-12` logTag 与错误处理统一 |
| `state_ != NEW` 时先 `Stop + Release` | 支持重设流参数前的旧状态清理 | `B + D` | 老代码主线 + 多次 release/restore 修复背景 |
| `InitializeAudioProcessConfig` + `CheckIfSupport` | 构造 fast process config 并做准入判断 | `F` | `CheckIfSupport` 历史持续放宽到 `S16/S32/F32` |
| `weak_from_this` + `AudioProcessInClient::Create` | 避免 callback loop UAF | `B` | `2025-03 switch/refactor bugfix` 相关触达 |
| `GetFrameCount -> userSettedPreferredFrameSize_` | 用 process 实际帧数初始化 preferred frame size | `F + B` | `2025-11 recreate with old preferred frame size` |
| tracker 注册 + `InitCallbackHandler` | 对接上层状态跟踪 | `G + O` | 更偏接口收口 |

### 23.2 `AudioProcessInClientInner::InitPlaybackThread`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `weakStream.lock()` + `ResetCallbackLoopTid()` | 启动前清旧 callback tid | `B + D` | `2025-05 Use cv`、tid/race 修补背景 |
| lambda 中 `threadPriority` 缺省 `QOS_7` | 普通 fast 默认优先级 | `F` | fast 调度基本能力 |
| `ultraFastFlag == (REQUESTED | IMPLEMENTED)` -> `BindBigAndMidCore` + `THREAD_PRIORITY_4` | ultra fast 调度加速 | `F` | `2026-01 Ultra fast` + `2026-01-30 Fix ultra fast enum` |
| `SetCallbackLoopTid(gettid())` | 把 callback loop tid 回写给 stream | `F + B` | 2025 中期多次修死锁/锁顺序 |
| `RegisterThreadPriority(... METHOD_WRITE_OR_READ ...)` | 通知服务端绑定线程调度 guard | `F` | 调度链路完整性 |
| `while (keepRunning) -> ProcessCallbackFuc` | 真正的 client 播放循环 | `F` | fast 数据面主循环 |

### 23.3 `AudioProcessInClientInner::ProcessCallbackFuc`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `isCallbackLoopEnd_ && !startFadeout_` | 允许 fadeout 期间多跑一轮 | `B + D` | `2025-08 join 死锁/退出时序修复` |
| `KeepLoopRunning()` | 状态机同步 | `D` | standby/release 热点 |
| `GetCurWriteFrame` + `CheckAndWaitBufferReadyForPlayback` | 获取写指针并等待 buffer ready | `B + D` | `2025-07 standby 失效`、`2025-06 ohaudiobufferbase` |
| `status == RUNNING || STAND_BY` | 允许 standby 状态下继续推进 loop | `B` | `39ac528bce 修复低时延standby失效` |
| `CheckOperations()` | static/realtime 操作挂载点 | `F + B` | `2025-12 static renderer` 系列 |
| `CallClientHandleCurrent()` | 调上层写数据 | `F` | callback 模式核心行为 |

### 23.4 `AudioProcessInServer::ConfigProcessBuffer`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| 已配置直接返回 | 防重复配置 | `D` | 2022 主线 |
| `totalSize/spanSize` 合法性检查 | 防止非法 ring buffer 参数 | `D` | 2025-12 错误处理统一 |
| `serverStreamInfo.samplingRate != 0` | 防零采样率 | `D` | `2026-01 Ultra fast` 触达 |
| `spanTime/spanSizeInframe_/totalSizeInframe_` 计算 | client/server span 映射核心逻辑 | `F` | `2026-01 Ultra fast` 主线 |
| `DEFAULT_FAST_SPAN_SIZE_FLOAT_IN_MS == spanTime` 分支 | 兼容默认 `5ms` fast span 的总帧数计算 | `F` | fast 基本规格 |
| playback -> `InitRendererStream` / record -> `InitCapturerStream` | 两条数据面分流 | `F` | `2025-11 add render resample` |
| `CreateServerBuffer` + `streamStatus_` | 正式建立共享 process buffer | `F + D` | process-endpoint 主线 |

### 23.5 `AudioProcessInServer::InitRendererStream`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `clientRate != serverRate` 分支 | 只有采样率不同时才启用 resample pipeline | `F` | `2025-11 add render resample` |
| 非 `RESAMPLE_FORMAT` 先转 F32 | 降低后续 resample 复杂度 | `F` | 2025-11 主线 |
| 组装 `clientToResampleKey_` | 明确转换前后格式/通道 | `F + B` | `2026-01 fix sample convert` |
| 构造 `ProResampler` | 真正的重采样器接入 | `F` | fast render resample |
| `!CompareFormatAndChannel` 再转 server format | 完成终态对齐 | `F` | 支持 F32/S16/S32 与不同通道落地 |

### 23.6 `AudioEndpoint::GenerateEndpointKey`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| A2DP 非 offload -> `recreateEndpointFlag` | 蓝牙 HAL 与 offload route 不能错误复用 endpoint | `F + B` | `2025-09 endpoint key use offload flag with bluetooth` |
| USB ARM headset -> `recreateEndpointFlag` | USB ARM 单独重建 endpoint | `F` | `2025-12 feature arm usb lowlatency` |
| `networkId + deviceId/0 + deviceRole + endpointFlag` | 用最小维度表达 endpoint 复用域 | `F + R` | `2024-06 Fix multi endpoint` 到 `2025-09 same sink with same endpoint key` |

### 23.7 `AudioEndpointInner::PrepareDeviceBuffer`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `dstAudioBuffer_ != nullptr` 快返回 | 防重复准备 buffer | `D` | 老主线 |
| `GetAdapterBufferInfo` | 读取 HDI mmap buffer 参数 | `F` | endpoint 建链根能力 |
| `spanDuration_` 计算 | 建立 endpoint 周期时间模型 | `F` | 主线能力 |
| `temp = spanDuration * 3/5` | 默认 ahead-read 策略 | `F` | 老 fast 调度经验值 |
| ultra fast 最小 `3ms` | 修复 ultra fast pop | `B` | `38ace492d2` |
| `persist.multimedia.serveraheadreadtime` 覆盖 | 可配置调优 | `F + D` | `abb37a823d set buffer time` |
| `AudioBufferHolder = WITH_SYNC/NORMAL` | sync info 驱动 buffer holder 类型 | `F` | `cfa6279686 add sync info check for fast` |
| `CreateFromRemote` + `streamStatus` 非空检查 | 正式建立 endpoint buffer | `F + D` | 空指针修补多次触达 |
| 清零 buffer + `InitAudiobuffer` + `InitTransBuffer` | 初始化 fast endpoint 数据面 | `F + B` | `cfba5b19f4 use heap buffer to speed up volume-mix works in fast` |

### 23.8 `AudioEndpointInner::LinkProcessStream`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `processStream/processBuffer/streamStatus` 检查 | 入口防御 | `D` |
| `SetSessionId` + `needEndpointRunning` | 让 endpoint 知道是否需要立刻进入运行态 | `F` |
| `AddEndpointStreamVolume` | 进入 endpoint 前注册 stream volume | `F` | `2025-07 fix endpoint when stream start` 相关 |
| `STARTING` 状态 wait | 防并发 link 与 start 交错 | `B + D` |
| `RUNNING` 直接走 `LinkProcessStreamExt` | 运行中动态挂 client | `F` |
| `UNLINKED -> IDEL` | 初始化 endpoint 状态机 | `F` |
| `isDeviceRunningInIdel_` 分支 | 避免在 IDEL 状态错误停起设备 | `B + D` |
| `delayStopTime_` 重新刷新 | 处理 playback/record 不同延迟 stop 策略 | `F + B` |

### 23.9 `AudioEndpointInner::ProcessData`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `srcDataList.size() == 0` -> 清零 | 无数据时写静音帧 | `D` | 2025-10 触达 |
| `TYPE_VOIP_MMAP` -> `DataAccumulationWithoutVolume` | VoIP low latency 走“不带 shared volume 的累加” | `F` | `7078a0839b move channel format convert to server` 时期附近形成 |
| 普通 fast -> `DataAccumulationFromVolume` | 非 VoIP 走有音量叠乘的混音 | `F` | `bf77849305 fast add support s16-s32` / volume 路径增强 |
| `CountVolumeLevel` + `ZeroVolumeCheck` | 把混音结果送入零音量监测 | `F + O + B` | `2026-01 低时延耳返零音量检查修改` |
| `isExistLoopback_ ? 1 : val` | loopback 场景绕开零音量误判 | `B` | loopback 需求逼出来的修补 |

### 23.10 `FastAudioRenderSink::PrepareMmapBuffer`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `totalBufferInMs = 40` | 固定申请 `40ms` HDI buffer | `F` | fast buffer 规格 |
| `ReqMmapBuffer` | 向 HDI 申请 mmap buffer | `F` | hdi adapter 主能力 |
| `desc` 范围检查 | 防 HDI 返回非法帧数 | `D` | `2025-04 nullptr check`、`2025-12 error macro unify` |
| 计算 `frameSizeInByte/bufferTotalFrameSize/eachReadFrameSize/bufferSize_` | 建立本地 buffer 视图 | `F` |
| `EnableSyncInfo(desc.syncInfoSize)` | 打开 sync info | `F` | `2025-05 add sync info check for fast` |
| `DEBUG_DIRECT_USE_HDI` 下 `mmap` | 调试态直接映射 | `O + D` |

### 23.11 `FastAudioCaptureSource::PrepareMmapBuffer`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `40ms` buffer 申请 | fast capture 统一 buffer 规格 | `F` |
| `ReqMmapBuffer` | 从 capture HDI 取 mmap buffer | `F` |
| `desc` 合法性校验 | 防设备返回异常 | `D` |
| `frameSize/bufferTotalFrameSize/eachReadFrameSize/bufferSize_` | 建立 capture 本地视图 | `F` |
| `EnableSyncInfo` | 打开 sync info | `F` |

### 23.12 `AudioCoreService::GetFlagForMmapStream`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `streamDesc/newDeviceDescs` 检查 | 防 route 重选时空指针 | `D` | `2026-03 ultraFast` 触达 |
| `HasUltraFastStreamRequest` + 设备类型/port 检查 | 解决 fast 与 ultra fast 在 primary HAL 上的互斥 | `B + D` | `c8c4457905 ultraFast` |
| `A2DP 或 IsFastAllowed(bundle)` -> `AUDIO_OUTPUT_FLAG_FAST` | 决定普通 fast 是否成立 | `F` | `2025-08 fast allow / a2dp` 相关修补 |
| 否则回落 `NORMAL` | 默认安全回退 | `D` |

### 23.13 `AudioCoreService::GetFlagForUltraFastStream`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `isSupportUltraFast_` 检查 | 产品/芯片总开关 | `F + D` |
| bundle 白名单检查 | 产品 gating | `F + D` | 当前分支集合为空 |
| `g_ultraFastDevicesSet` 检查 | 设备能力约束 | `F` | 当前仅 `speaker/earpiece` |
| 不支持设备但 sinkPort 不是 primary | 回退到普通 mmap/fast | `B + D` | 代码注释已经明确承认这里是 route reselection 补洞 |
| `SetUltraFastRequested(true)` + `SetAudioFlag(GetFlagForMmapStream())` | 把 ultra fast 请求折算进后续 route 选择 | `F` |

### 23.14 `AudioEndpointInner::ZeroVolumeCheck`

| 代码块 | 当前代码意图 | 归因 | 证据 |
| --- | --- | --- | --- |
| `needCheckZeroVolume_` 开关 | 支持动态开启/关闭零音量检测 | `F + D` | `0ef9feca36 support open/close zero volume check` |
| Bluetooth 直接跳过 | 避免影响蓝牙低时延通路 | `B` |
| NearLink 设备跳过 | 修复星闪无声 | `B` | `48e1c8fd16 修复星闪无声` |
| `INACTIVE -> IN_TIMING -> ACTIVE` 状态机 | 长时零音量后 stop fast sink | `F` | `0d2a9e4ba8` / `8b3be37ae0` zero volume check |
| `DeleteOvertimeMonitor(adapterType_)` | 清理性能监控 | `O` | `354a30e23f fix jank check` |
| 非零音量恢复 -> `HandleZeroVolumeStartEvent` | 自动恢复 fast sink 并 resync | `B + F` |

## 24. `AudioService` 编排层补充

低时延不是 client 直接把 `AudioProcessInServer` 挂到 `AudioEndpoint`，真正的粘合层在 `AudioService`。

### 24.1 编排职责

| 方法 | 职责 | 归因 |
| --- | --- | --- |
| `GetDeviceInfoForProcess` | 向 policy 查询当前 fast/ultra fast 应该落到哪个 device/streamInfo 上；VoIP fast 时对 `16k/48k + S16 + STEREO` 做二次兜底 | `F + D` |
| `GetAudioEndpointForDevice` | 根据 `GenerateEndpointKey` 和 `ReuseEndpointType` 决定复用/重建/新建 endpoint | `F + B` |
| `LinkProcessToEndpoint` | `endpoint->LinkProcessStream` 后再把 endpoint 作为 status listener 绑到 process 上 | `F + D` |
| `UnlinkProcessToEndpoint` | 从 endpoint 卸 process，并移除 listener | `G` |
| `DelayCallReleaseEndpoint` | endpoint 延时释放调度点 | `B + D` |
| `NotifyStreamVolumeChanged` | 把系统音量变化同步给所有 low latency endpoint | `F + G` |
| `GetMaxAmplitude` | 在所有 linked fast endpoint 中取最大幅值 | `O + G` |
| `CheckBeforeVoipEndpointCreate` | 创建 VoIP endpoint 前做互斥清理，防止 fast source/voip fast source 同时存在 | `B + D` |

### 24.2 调用方向

```text
AudioRenderer/AudioCapturer
  -> IAudioStream::GetPlaybackStream/GetRecordStream
  -> FastAudioStream
  -> AudioProcessInClient::Create
  -> IStandardAudioService::CreateAudioProcess
  -> AudioServer / AudioService
     -> GetDeviceInfoForProcess
        -> CoreServiceHandler / AudioPolicy
     -> GetAudioEndpointForDevice
        -> AudioEndpoint::GenerateEndpointKey
        -> AudioEndpoint::CreateEndpoint
     -> LinkProcessToEndpoint
        -> AudioEndpointInner::LinkProcessStream
        -> AudioProcessInServer::AddProcessStatusListener(endpoint)
```

### 24.3 `AudioService` 层推敲结论

| 结论 | 说明 |
| --- | --- |
| 低时延链路真正的编排点是 `AudioService` | 这里决定 policy 返回值如何落到 process 和 endpoint 上 |
| `GetDeviceInfoForProcess` 是 policy 与数据面的桥 | 如果重构时忽略这里，VoIP `16k/48k` 兜底与 ultra fast `isUltraFast` 都会丢 |
| `GetAudioEndpointForDevice` 是 endpoint 生命周期主入口 | 复用、重建、延迟释放都在这里收口 |
| `LinkProcessToEndpoint` 失败后的回滚逻辑很关键 | 代码会在 link 失败且 endpoint 无 linked process 时直接从 `endpointList_` 删除 endpoint，避免残留 |

## 25. 重构风险清单

### 25.1 高风险方法

| 方法 | 风险级别 | 风险原因 |
| --- | --- | --- |
| `AudioEndpointInner::PrepareDeviceBuffer` | 高 | 同时决定 span、ahead-read、sync info、buffer holder、ultra fast pop 修复，是整个 endpoint 时序根基 |
| `AudioEndpointInner::LinkProcessStream` | 高 | 管状态迁移、delay stop、device running in idel、listener 接入，最容易引入残留流和 start race |
| `AudioEndpointInner::EndpointWorkLoopFuc` | 高 | 真正的播放调度主循环，任何 sleep/wakeup/change 都可能造成 underrun/jank |
| `AudioProcessInClientInner::ProcessCallbackFuc` | 高 | 上层 callback 供数时序核心，standby/release/fade/static 都挂在这里 |
| `AudioProcessInClientInner::JoinCallbackLoop` / `Release` | 高 | 历史上明确有 join 死锁、release crash、残留流问题 |
| `AudioProcessInServer::ConfigProcessBuffer` | 高 | 连接 client/server frame 语义，算错会全链路错位 |
| `AudioProcessInServer::InitRendererStream` | 高 | render resample/format convert 主 pipeline，改坏会直接出现爆音、失真、格式错 |
| `AudioCoreService::GetFlagForMmapStream` | 高 | 决定 fast/normal route，且与 ultra fast 互斥耦合 |
| `AudioCoreService::GetFlagForUltraFastStream` | 高 | 当前 ultra fast gating 的真正控制点 |
| `AudioEndpoint::GenerateEndpointKey` | 高 | endpoint 复用与设备切换策略根点，错了会造成多设备串线、错误复用、蓝牙/USB 场景异常 |

### 25.2 中风险方法

| 方法 | 风险级别 | 风险原因 |
| --- | --- | --- |
| `AudioEndpointInner::ProcessData` | 中 | 容易引入音量/VoIP/loopback 零音量误判问题 |
| `AudioEndpointInner::ZeroVolumeCheck` | 中 | 会真实停启 fast sink，和功耗、无声、NearLink 兼容都有关系 |
| `AudioProcessInClientInner::InitPlaybackThread` | 中 | 影响 ultra fast 调度和 callback tid，但边界相对清晰 |
| `FastAudioRenderSink::PrepareMmapBuffer` | 中 | 影响 HDI buffer 规格，但逻辑相对集中 |
| `FastAudioCaptureSource::PrepareMmapBuffer` | 中 | 同上 |
| `AudioCoreConfigManager::GetFastStreamSupport` | 中 | 约束变化会影响 fast 准入范围 |
| `AudioCoreConfigManager::UpdateBasicStreamInfo` | 中 | 影响 HAL 参数落地，易出格式/声道兼容问题 |
| `AudioService::GetAudioEndpointForDevice` | 中 | 主要是生命周期和 map 管理风险 |

### 25.3 低风险方法

| 方法 | 风险级别 | 原因 |
| --- | --- | --- |
| `GetFastStatus` 系列接口 | 低 | 更多是查询和回调封装 |
| `Dump` / `WriteDumpFile` / `ReportDataToResSched` | 低 | DFX 层，不直接影响音频数据路径 |
| 简单 getter/setter 透传 | 低 | 主要是接口胶水 |
| `UpdateAppsUid` | 低 | 更多影响功耗/统计，不直接影响音质与时序 |

### 25.4 建议的重构顺序

| 顺序 | 主题 | 原因 |
| --- | --- | --- |
| 1 | 先抽“只读策略对象” | 把 fast/ultra fast/voip 的 route profile、timing profile 固化，避免先动 workloop |
| 2 | 再抽 `AudioProcessInServer` 的 convert pipeline | 这是高耦合但可局部替换的一块 |
| 3 | 然后抽 `AudioEndpoint` 的 timing policy | 把 `PrepareDeviceBuffer`、`PrepareNextLoop`、`RecordPrepareNextLoop` 里的时间模型独立出来 |
| 4 | 最后再清 `AudioProcessInClient` callback loop | 这一层最容易引入 release/join/standby 回归，适合在前面抽象稳定后再动 |

### 25.5 重构前必须保留的回归点

| 回归点 | 说明 |
| --- | --- |
| fast playback/capture 基本建链 | 最小能力基线 |
| VoIP fast | 与普通 fast 不同，路径更特化 |
| ultra fast request + fallback | 要同时验证请求成功和回落 normal/fast 的行为 |
| Bluetooth A2DP fast | 包括 offload/non-offload 两条 |
| USB ARM low latency | 当前 endpoint key 已特判 |
| loopback / wireless loopback | 历史高频改动点 |
| standby / release / restore / rebuild | 最容易出回归 |
| zero volume check / NearLink | 真实影响 stop/start 行为 |
| GetFastStatus / fast status callback | API 行为回归点 |
| static renderer + first frame + reset position | 近几个版本新增能力，风险高 |
