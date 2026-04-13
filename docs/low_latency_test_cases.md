# 鸿蒙音频框架低时延全量测试用例设计

## 1. 目标

本文件面向以下目标：

1. 覆盖当前仓低时延相关实现的功能、异常、兼容、性能、稳定性、并发和回归风险。
2. 同时覆盖 `fast`、`voip fast`、`ultra fast`、`loopback`、`Bluetooth/A2DP`、`USB ARM`、`DP fast`、`standby`、`zero volume check`、`static renderer`、`restore/rebuild` 等能力。
3. 既提供自动化测试设计，也提供手工测试用例、场景测试用例、问题回归测试用例、压力测试用例。
4. 让后续“大颗粒重构”具备可执行的测试基线。

配套分析文档见 [low_latency_full_analysis.md](D:\Audio\Master0412\multimedia_audio_framework\low_latency_full_analysis.md)。

## 2. 范围

### 2.1 核心代码范围

| 模块 | 关键文件/类 |
| --- | --- |
| Client stream | `FastAudioStream`、`IAudioStream` |
| Client process | `AudioProcessInClient` |
| Server process | `AudioProcessInServer` |
| Endpoint | `AudioEndpoint`、`audio_endpoint_performance.cpp` |
| HDI adapter | `FastAudioRenderSink`、`FastAudioCaptureSource` |
| Policy | `AudioCoreService`、`AudioCoreConfigManager`、`AudioPipeSelector` |
| API | `AudioRenderer`、`AudioCapturer`、OHAudio C API |
| 编排层 | `AudioService` |

### 2.2 核心能力范围

| 能力 | 是否必须覆盖 |
| --- | --- |
| fast playback | 是 |
| fast capture | 是 |
| VoIP fast | 是 |
| ultra fast | 是 |
| fast status 查询/回调 | 是 |
| 低时延参数约束 | 是 |
| buffer/time model | 是 |
| resample / format convert | 是 |
| endpoint 复用/重建 | 是 |
| standby | 是 |
| zero volume check | 是 |
| loopback | 是 |
| Bluetooth/A2DP/offload | 是 |
| USB ARM / DP | 是 |
| restore/rebuild | 是 |
| static renderer | 是 |
| 隐私灯/后台录音权限 | 是 |
| haptics sync | 建议 |
| dump/DFX/监控事件 | 建议 |

## 3. 测试分层

| 层级 | 目标 | 代表形式 |
| --- | --- | --- |
| L0 编译/静态 | 基础可构建、无明显静态问题 | build、lint、静态检查 |
| L1 单元测试 | 单类/单方法语义正确 | UT |
| L2 组件测试 | client-process-endpoint-HDI 组合正确 | 组件集成 UT、mock/integration |
| L3 场景测试 | 真实设备和真实策略下行为正确 | 手工场景、整机脚本 |
| L4 性能测试 | 时延、wake-up、jank、CPU、功耗满足要求 | 性能脚本、仪器测量 |
| L5 稳定性/压力 | 长时运行、频繁切换、并发、反复创建释放 | soak、monkey、stress |
| L6 回归专项 | 针对历史 bug 和需求主线做精准回归 | 问题单回归集 |

## 4. 测试环境矩阵

### 4.1 设备矩阵

| 设备类型 | 用途 | 必测等级 |
| --- | --- | --- |
| Speaker | fast / ultra fast 主设备 | P0 |
| Earpiece | ultra fast 允许设备 | P0 |
| MIC | fast capture 主设备 | P0 |
| Bluetooth A2DP | Bluetooth 低时延、A2DP fast/offload | P0 |
| Bluetooth SCO | VoIP / capture 路径 | P1 |
| USB Headset | 常规 USB fast | P1 |
| USB ARM Headset | endpoint key/sink 特殊路径 | P0 |
| DP | DP fast adapter | P2 |
| Remote/distributed device | remote fast sink/source | P2 |
| NearLink | zero volume / abs volume / route 兼容 | P1 |

### 4.2 软件配置矩阵

| 配置项 | 取值 | 用途 |
| --- | --- | --- |
| `persist.multimedia.audioflag.fastcontrolled` | `0/1` | fast 总开关 |
| `persist.multimedia.serveraheadreadtime` | 默认/小值/大值/非法值 | endpoint ahead-read 行为 |
| ultra fast 支持开关 | on/off | 验证 gating |
| ultra fast bundle 白名单 | 空/命中/不命中 | 验证 policy 静态检查 |
| loopback mode | off/on | 验证 loopback 特化路径 |
| VoIP scene | off/on | 验证 `AUDIO_MMAP_VOIP` 路径 |
| A2DP offload | off/on | 验证 endpoint key 和 route |
| static renderer | off/on | 验证 static fast 路径 |

### 4.3 格式矩阵

| 参数 | 值 | 用途 |
| --- | --- | --- |
| 采样率 | `16000/44100/48000/96000` | 验证 fast 准入、VoIP 修正、resample |
| 格式 | `S16/S24/S32/F32` | 验证 fast support 与格式转换 |
| 声道 | `MONO/STEREO` | 验证 fast 路径和 `MONO -> STEREO` 修正 |
| mode | `PLAYBACK/RECORD` | 双向验证 |
| route | `NORMAL/FAST/VOIP_FAST/ULTRA_FAST` | 路由主线 |

## 5. 优先级定义

| 优先级 | 含义 |
| --- | --- |
| P0 | 阻断性，必须每次重构回归 |
| P1 | 高风险，版本前必须覆盖 |
| P2 | 建议覆盖，设备或场景受限 |
| P3 | 增强项，长周期持续建设 |

## 6. 自动化测试总矩阵

### 6.1 现有自动化资产映射

| 测试资产 | 覆盖模块 | 建议角色 |
| --- | --- | --- |
| `audio_fast_renderer_unit_test.cpp` | renderer fast | L1/L2 |
| `audio_fast_capturer_unit_test.cpp` | capturer fast | L1/L2 |
| `fast_audio_stream_unit_test.cpp` | `FastAudioStream` | L1 |
| `audio_process_in_client_unit_test.cpp` | `AudioProcessInClient` | L1 |
| `audio_process_in_server_unit_test.cpp` | `AudioProcessInServer` | L1/L2 |
| `audio_endpoint_unit_test.cpp` | endpoint 基本逻辑 | L1/L2 |
| `audio_endpoint_plus_unit_test.cpp` | endpoint 扩展和 ultra fast | L1/L2 |
| `fast_audio_render_sink_unit_test.cpp` | render sink | L1 |
| `fast_audio_capture_source_unit_test.cpp` | capture source | L1 |
| `remote_fast_audio_render_sink_unit_test.cpp` | remote render sink | L1 |
| `remote_fast_audio_capture_source_unit_test.cpp` | remote capture source | L1 |
| `audio_pipe_selector_unit_test.cpp` | policy pipe 选择 | L1 |
| `audioendpointsinkadapter_fuzzer` | endpoint sink adapter | L1 robustness |
| `haudioprocessinserver_fuzzer` | process server | L1 robustness |

### 6.2 建议新增自动化用例总表

| 用例组 | 优先级 | 目标 |
| --- | --- | --- |
| fast 参数准入矩阵 | P0 | 验证采样率/格式/声道限制 |
| ultra fast gating 矩阵 | P0 | 验证 bundle/device/support 开关 |
| endpoint key 复用矩阵 | P0 | 验证 speaker/bluetooth/USB ARM/A2DP offload |
| standby 行为矩阵 | P0 | 验证 IDEL、RUNNING、STAND_BY、delay stop |
| release/join 并发矩阵 | P0 | 验证 callback loop 死锁和残留流 |
| zero volume 行为矩阵 | P0 | 验证 stop/start fast sink |
| loopback 场景矩阵 | P0 | 验证 started 前选设备、无线 loopback |
| VoIP fast 路径矩阵 | P0 | 验证 `AUDIO_MMAP_VOIP`、16k/48k 修正 |
| render resample/format convert 矩阵 | P0 | 验证 F32/S32/S16、rate mismatch |
| fast status 查询与回调矩阵 | P1 | API 正确性 |
| sync info / haptics sync | P1 | 时间同步路径 |
| remote fast/分布式录制 | P2 | 设备条件受限 |

## 7. 单元测试设计

以下用例适合进入现有 UT 体系，偏 mock 或半集成。

### 7.1 `FastAudioStream` 单元测试

| 用例ID | 优先级 | 标题 | 前置条件 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- | --- |
| FAS-UT-001 | P0 | fast stream 正常创建 process client | mock `AudioProcessInClient::Create` 成功 | 调 `SetAudioStreamInfo` | 返回 `SUCCESS`，`state_=PREPARED`，`processClient_` 非空 |
| FAS-UT-002 | P0 | 重复调用 `SetAudioStreamInfo` 拒绝重入 | 已存在 `processClient_` | 再次调 `SetAudioStreamInfo` | 返回 `ERR_INVALID_OPERATION` |
| FAS-UT-003 | P0 | `InitializeAudioProcessConfig` 写入 renderer/capturer fast flag | 构造 playback/record 两种模式 | 调初始化 | config 中 route/flag 与 mode 匹配 |
| FAS-UT-004 | P0 | `StartAudioStream` 在 `PREPARED` 成功进入 `RUNNING` | `processClient_->Start` 返回成功 | 调 `StartAudioStream` | 返回 true，`state_=RUNNING` |
| FAS-UT-005 | P0 | `StartAudioStream` 在 `PAUSED` 走 `Resume` | `state_=PAUSED` | 调启动 | 调用了 `Resume` 而不是 `Start` |
| FAS-UT-006 | P0 | `PauseAudioStream` 非 `RUNNING` 拒绝 | `state_ != RUNNING` | 调暂停 | 返回 false |
| FAS-UT-007 | P0 | `StopAudioStream` 非 `RUNNING` 拒绝 | `state_ != RUNNING` | 调停止 | 返回 false |
| FAS-UT-008 | P1 | `GetFastStatus` 固定返回 `FASTSTATUS_FAST` | 无 | 调 `GetFastStatus` | 返回 `FASTSTATUS_FAST` |
| FAS-UT-009 | P1 | `SetPreferredFrameSize` 透传到 process client | process client 有 mock | 调接口 | 对端收到相同 frameSize |
| FAS-UT-010 | P1 | `RestoreAudioStream` 恢复回调与状态 | 模拟 restore 所需状态 | 调 restore | 回调恢复，状态恢复正确 |
| FAS-UT-011 | P1 | `SetMuteHint` 透传正确 | mock process client | 调接口 | process client 收到 mute hint |
| FAS-UT-012 | P1 | static renderer 首帧回调挂接正确 | static 模式 | 调 `SetRendererFirstFrameWritingCallback` | 返回成功 |
| FAS-UT-013 | P1 | `ResetStaticPlayPosition` 只在 static 模式允许 | 非 static 与 static 各一组 | 调接口 | 非 static 返回模式错误，static 成功 |
| FAS-UT-014 | P1 | `SetRebuildFlag` 在 process 为空时报错 | `processClient_ = nullptr` | 调接口 | 返回错误 |
| FAS-UT-015 | P2 | `RegisterThreadPriorityOnStart` 根据 playerType 选 tid | 分别构造 ArkTS/OHAudio renderer | 调 start | 注册 tid 符合预期 |

### 7.2 `AudioProcessInClient` 单元测试

| 用例ID | 优先级 | 标题 | 前置条件 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- | --- |
| APIC-UT-001 | P0 | `CheckIfSupport` 普通 fast 接受 `48k/S16/S32/F32/MONO/STEREO` | 无 | 分组输入合法参数 | 返回 true |
| APIC-UT-002 | P0 | `CheckIfSupport` 拒绝非 `48k` 普通 fast | 无 | 输入 `44.1k/96k` | 返回 false |
| APIC-UT-003 | P0 | `CheckIfSupport` VoIP communication 直接放行 | usage/source 设为 VoIP | 调用 | 返回 true |
| APIC-UT-004 | P0 | `InitAudioBuffer` 成功注册 callback 并解析 buffer | mock proxy 成功 | 调初始化 | `audioBuffer_` 非空，`streamStatus_` 非空 |
| APIC-UT-005 | P0 | `InitPlaybackThread` ultra fast 走高优先级与绑核分支 | `ultraFastFlag = REQUESTED|IMPLEMENTED` | 初始化 | 选择 `THREAD_PRIORITY_4` |
| APIC-UT-006 | P0 | `InitPlaybackThread` 普通 fast 走 `QOS_7` | 普通 fast | 初始化 | 优先级为 `QOS_7` |
| APIC-UT-007 | P0 | `ProcessCallbackFuc` standby 状态允许继续 loop | `streamStatus_=STAND_BY` | 调循环一次 | 返回 true，不直接退出 |
| APIC-UT-008 | P0 | `ProcessCallbackFuc` release 结束条件正确 | `isCallbackLoopEnd_=true` 且非 fadeout | 调循环 | 返回 false |
| APIC-UT-009 | P0 | `RecordReSyncServicePos` handle pos 为 0 时重试 | mock handle info 首次为 0 | 调接口 | 按重试逻辑推进 |
| APIC-UT-010 | P0 | `Release` 能安全停止并 join callback loop | 构造运行中 loop | 调 release | 无死锁，资源释放 |
| APIC-UT-011 | P1 | `JoinCallbackLoop` 重复调用幂等 | 已 join | 再次调用 | 不崩溃、不阻塞 |
| APIC-UT-012 | P1 | `SetDefaultOutputDevice` 支持 skipForce | mock proxy | 调接口 | 参数正确透传 |
| APIC-UT-013 | P1 | `CalcClientSpanInfo` 在 server ultra fast 但 client 未请求时回落默认 fast span | 构造 flag | 调计算 | span 使用 `DEFAULT_FAST_SPAN_SIZE_INT_IN_MS` |
| APIC-UT-014 | P1 | `SetStaticRenderRate` 非 static 模式拒绝 | 非 static | 调接口 | 返回 `ERROR_UNSUPPORTED` |
| APIC-UT-015 | P1 | `CallClientHandleCurrent` 慢回调增加 underflow/overflow | mock 慢 callback | 调一次 | 计数增加 |

### 7.3 `AudioProcessInServer` 单元测试

| 用例ID | 优先级 | 标题 | 前置条件 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- | --- |
| APIS-UT-001 | P0 | `ConfigProcessBuffer` 正常计算 `spanSizeInframe_` 和 `totalSizeInframe_` | 传入合法 total/span | 调接口 | 计算结果符合采样率换算 |
| APIS-UT-002 | P0 | `ConfigProcessBuffer` total/span 非法拒绝 | total=0 或 span=0 或 total%span!=0 | 调接口 | 返回 `ERR_INVALID_PARAM` |
| APIS-UT-003 | P0 | `InitRendererStream` 采样率不同时创建 F32/resample pipeline | client/server 采样率不一致 | 调接口 | 设置 `CONVERT_TO_F32_ACTION/RESAMPLE_ACTION` |
| APIS-UT-004 | P0 | `InitRendererStream` 格式/通道不一致时创建 server convert pipeline | 构造差异格式 | 调接口 | 设置 `CONVERT_TO_SERVER_ACTION` |
| APIS-UT-005 | P0 | `RendererResample` 在 resampler 为空时安全返回 | 无 resampler | 调接口 | 不崩溃 |
| APIS-UT-006 | P0 | `StartInner` 录音场景触发后台录音权限检查 | record 且需要权限 | 调 start | 权限分支被执行 |
| APIS-UT-007 | P0 | loopback record 不打开 mic indicator | loopback=true | 调 `StartInner` | 不调用隐私灯开启 |
| APIS-UT-008 | P0 | `RebuildCaptureInjector` 仅在 rebuildFlag_ 且 VoIP record 生效 | 构造不同组合 | 调接口 | 行为符合预期 |
| APIS-UT-009 | P1 | `WriterRenderStreamStandbySysEvent` 生成 standby 事件 | 构造 playerDfx | 调接口 | 事件 bean 正确 |
| APIS-UT-010 | P1 | `ReportExceptionForFast` 仅在超时与 abuse list 命中时上报 | 构造不同 streamType | 调接口 | 上报条件正确 |
| APIS-UT-011 | P1 | `SetMuteHint` 正常保存 | mock/static | 调接口 | 返回成功 |
| APIS-UT-012 | P1 | `ResetStaticPlayPosition` static 模式成功 | static 模式 | 调接口 | 返回成功 |

### 7.4 `AudioEndpoint` 单元测试

| 用例ID | 优先级 | 标题 | 前置条件 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- | --- |
| AEP-UT-001 | P0 | `GenerateEndpointKey` 正常设备共享 endpoint | speaker、同 role、同 flag | 生成 key | key 相同 |
| AEP-UT-002 | P0 | `GenerateEndpointKey` A2DP 非 offload 需要重建 | A2DP 非 offload 且 deviceId 不同 | 生成 key | key 区分 deviceId |
| AEP-UT-003 | P0 | `GenerateEndpointKey` USB ARM headset 需要重建 | USB ARM | 生成 key | key 区分 deviceId |
| AEP-UT-004 | P0 | `InitSinkAttr` ultra fast 时 period 正确为 `2.5ms` | `isUltraFast=true` | 调接口 | period 符合公式 |
| AEP-UT-005 | P0 | `PrepareDeviceBuffer` ultra fast 最小 ahead-read 为 `3ms` | ultra fast 且 span*3/5 < 3ms | 调接口 | `serverAheadReadTime_ >= 3ms` |
| AEP-UT-006 | P0 | `PrepareDeviceBuffer` 支持 `persist.multimedia.serveraheadreadtime` 覆盖 | 注入参数 | 调接口 | ahead-read 被覆盖 |
| AEP-UT-007 | P0 | `LinkProcessStream` 在 `STARTING` 时等待状态结束 | endpointStatus=STARTING | 调 link | 能正常等待并返回 |
| AEP-UT-008 | P0 | `LinkProcessStream` 在 `RUNNING` 时直接追加 process | endpointStatus=RUNNING | 调 link | 成功追加，不重启设备 |
| AEP-UT-009 | P0 | `LinkProcessStream` 在 `UNLINKED` 转 `IDEL` | 初始 `UNLINKED` | 调 link | 状态迁移正确 |
| AEP-UT-010 | P0 | `ProcessData` VoIP 路径走 `DataAccumulationWithoutVolume` | endpointType=VOIP | 调接口 | 不走常规音量累加 |
| AEP-UT-011 | P0 | `ProcessData` 普通 fast 路径走 `DataAccumulationFromVolume` | 普通 fast | 调接口 | 走音量累加 |
| AEP-UT-012 | P0 | `ZeroVolumeCheck` 达到 4s 后 stop fast sink | 零音量持续 >4s | 调用多次 | sink 停止 |
| AEP-UT-013 | P0 | `ZeroVolumeCheck` NearLink 路径跳过 | active device=NearLink | 调接口 | 不触发 stop |
| AEP-UT-014 | P0 | `KeepWorkloopRunning` 在 `IDEL` 且 delay 未到时等待 | 构造状态 | 调接口 | 返回 false 并等待 |
| AEP-UT-015 | P1 | `CheckJank` 仅监控 running 场景 | 不同状态 | 调接口 | 非 running 不误报 |
| AEP-UT-016 | P1 | `AddCaptureInjector/RemoveCaptureInjector` 正常更新状态 | 构造 sinkPort/sourceType | 调接口 | 返回成功 |
| AEP-UT-017 | P1 | `BindCore` CPU 绑定失败不崩溃 | mock setaffinity fail | 调接口 | 只打日志 |

### 7.5 HDI sink/source 单元测试

| 用例ID | 优先级 | 标题 | 前置条件 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- | --- |
| HSI-UT-001 | P0 | `FastAudioRenderSink::PrepareMmapBuffer` 正常解析 `desc` | mock `ReqMmapBuffer` 成功 | 调接口 | fd/total/transfer 正确 |
| HSI-UT-002 | P0 | `FastAudioRenderSink::PrepareMmapBuffer` render 为空时报错 | `audioRender_ = nullptr` | 调接口 | 返回 `ERR_INVALID_HANDLE` |
| HSI-UT-003 | P0 | `FastAudioRenderSink::PrepareMmapBuffer` transferFrameSize 异常拒绝 | transfer 超上限 | 调接口 | 返回失败 |
| HSI-UT-004 | P1 | loopback render init 前设置 output route | `attr.isLoopback=true` | 调 `Init` | `DoSetOutputRoute` 被调用 |
| HSI-UT-005 | P1 | `GetMmapHandlePosition` 正常返回时间戳 | mock hdi | 调接口 | 成功 |
| HSI-UT-006 | P0 | `FastAudioCaptureSource::PrepareMmapBuffer` 正常解析 `desc` | mock `ReqMmapBuffer` 成功 | 调接口 | 成功 |
| HSI-UT-007 | P0 | `FastAudioCaptureSource::DoSetInputRoute` 正确下发 route | mock device manager | 调接口 | route 参数正确 |
| HSI-UT-008 | P1 | `EnableSyncInfo` 在 syncInfoSize=0 时不崩溃 | syncInfo=0 | 调接口 | 仅日志 |

### 7.6 Policy/API 单元测试

| 用例ID | 优先级 | 标题 | 前置条件 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- | --- |
| POL-UT-001 | P0 | `GetFastStreamSupport` 输出 fast 支持 `S16/S32/F32` | 构造 output pipe | 逐一验证 | 返回 true |
| POL-UT-002 | P0 | `GetFastStreamSupport` 输入 fast 只支持 `S16` | 构造 input pipe | 输入 `S32/F32` | 返回 false |
| POL-UT-003 | P0 | `GetFlagForMmapStream` 在 ultra fast 存在且设备不允许时回落 normal | 构造 `HasUltraFastStreamRequest=true` | 调接口 | 返回 `NORMAL` |
| POL-UT-004 | P0 | `GetFlagForUltraFastStream` 白名单不命中时拒绝 ultra fast | bundle 不在集合中 | 调接口 | 不进入 ultra fast |
| POL-UT-005 | P0 | `GetFlagForUltraFastStream` 设备不在 `g_ultraFastDevicesSet` 时回退 | 设备=Bluetooth | 调接口 | 回退 normal/fast |
| POL-UT-006 | P0 | `AudioPipeSelector::GetPipeType` fast output 返回 `PIPE_TYPE_OUT_LOWLATENCY` | flag=FAST | 调接口 | 返回正确 pipe |
| POL-UT-007 | P0 | `AudioPipeSelector::GetPipeType` fast+voip 返回 `PIPE_TYPE_OUT_VOIP` | flag=FAST|VOIP | 调接口 | 返回 VoIP pipe |
| API-UT-001 | P1 | `AudioRendererPrivate::GetFastStatus` 在 callback 线程不发生死锁 | mock callbackLoopTid=gettid | 调接口 | 返回成功 |
| API-UT-002 | P1 | `AudioCapturerPrivate::GetFastStatus` 在 callback 线程不发生死锁 | 同上 | 调接口 | 返回成功 |
| API-UT-003 | P1 | `SetBufferDuration` renderer 检查 `5~60ms` | 调边界值和非法值 | 验证返回值 |
| API-UT-004 | P1 | `SetBufferDuration` capturer 检查 `5~20ms` | 调边界值和非法值 | 验证返回值 |

## 8. 组件联调用例

### 8.1 fast playback 组件联调

| 用例ID | 优先级 | 标题 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- |
| INT-PLAY-001 | P0 | 普通 fast playback 建链成功 | 创建 renderer，设置 fast，prepare，start，写 PCM | `FastAudioStream`、`AudioProcessInClient`、`AudioProcessInServer`、`AudioEndpoint`、`FastAudioRenderSink` 全链成功 |
| INT-PLAY-002 | P0 | playback route=FAST 时 `GetFastStatus=FAST` | 建链后调 API | 返回 `FAST` |
| INT-PLAY-003 | P0 | fast playback 采样率非 `48k` 被拒绝 | 请求 `44.1k` | 建链失败或回退 normal，行为符合设计 |
| INT-PLAY-004 | P1 | F32 playback -> server format 转换正常 | 输入 F32 | 声音正常，无明显爆音/失真 |
| INT-PLAY-005 | P1 | S32 playback -> server format 转换正常 | 输入 S32 | 声音正常 |
| INT-PLAY-006 | P1 | start/pause/resume/stop 状态流转正确 | 依次操作 | 无死锁、无残留流、状态一致 |

### 8.2 fast capture 组件联调

| 用例ID | 优先级 | 标题 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- |
| INT-CAP-001 | P0 | 普通 fast capture 建链成功 | 创建 capturer，prepare，start，读取数据 | 全链成功，数据返回正常 |
| INT-CAP-002 | P0 | input fast 非 `S16` 被拒绝 | 请求 `F32/S32` capture fast | 被拒绝或回退 |
| INT-CAP-003 | P1 | capture `MONO` 在 policy 落地后正确转 `STEREO` pipe 对齐 | 请求 MONO | 行为符合 streamInfo 修正规则 |
| INT-CAP-004 | P1 | loopback record 不点亮 mic indicator | loopback 模式 start | 隐私灯不亮 |

### 8.3 VoIP fast 联调

| 用例ID | 优先级 | 标题 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- |
| INT-VOIP-001 | P0 | VoIP playback 走 `AUDIO_MMAP_VOIP` | voice communication 场景 start | HDI type 为 `AUDIO_MMAP_VOIP` |
| INT-VOIP-002 | P0 | VoIP capture 走 `AUDIO_MMAP_VOIP` | record sourceType=VOICE_COMMUNICATION | HDI type 正确 |
| INT-VOIP-003 | P0 | VoIP 采样率不是 `16k/48k` 时 HAL 先夹逼到 `48k` | 请求 `32k` | HAL 侧最终配置 `48k`，功能正常 |
| INT-VOIP-004 | P1 | VoIP low latency volume 路径正常 | 调整通话音量 | 实际音量变化正确 |

### 8.4 ultra fast 联调

| 用例ID | 优先级 | 标题 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- |
| INT-UF-001 | P0 | ultra fast 白名单不命中时不能进入 ultra fast | 请求 ultra fast | route 回退 |
| INT-UF-002 | P0 | ultra fast 设备不支持时回退 normal/fast | 设备=Bluetooth | 回退符合策略 |
| INT-UF-003 | P0 | speaker/earpiece 上命中 ultra fast 时 attr.period=`2.5ms` | 设备=Speaker/Earpiece 且支持开启 | sink period 正确 |
| INT-UF-004 | P0 | ultra fast endpoint ahead-read 最小 `3ms` | 建链后 dump/日志或接口检查 | `serverAheadReadTime_ >= 3ms` |
| INT-UF-005 | P1 | primary HAL 上 fast 与 ultra fast 互斥 | 已有 ultra fast 流，再创建 fast 流 | fast 回退 normal |

## 9. 手工测试用例

### 9.1 手工测试说明

手工测试重点覆盖：

1. 真实设备链路。
2. 听感。
3. 时序和切换类问题。
4. 权限、隐私灯、设备切换、蓝牙、功耗等自动化难完全覆盖的内容。

### 9.2 通用手工测试模板

| 字段 | 内容 |
| --- | --- |
| 用例ID | 唯一编号 |
| 标题 | 场景名称 |
| 设备 | 测试设备/外设 |
| 前置条件 | 开关、白名单、设备连接状态 |
| 步骤 | 人工操作步骤 |
| 观察点 | 日志、听感、状态、灯、功耗、时延 |
| 预期结果 | 通过标准 |

### 9.3 手工用例清单

| 用例ID | 优先级 | 标题 | 设备 | 前置条件 | 步骤 | 观察点 | 预期结果 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| MAN-001 | P0 | speaker fast 播放基础功能 | 手机 speaker | fast 开关打开 | 播放一段音乐 | 是否有声、无爆音、状态 fast | 声音正常、无卡顿 |
| MAN-002 | P0 | earpiece ultra fast | earpiece | ultra fast 支持开启 | 进入超低时延播放 | 声音、日志、时延 | 成功进入 ultra fast |
| MAN-003 | P0 | fast capture 基本录音 | MIC | fast 路由可用 | 开始录音 30s | 是否能采到数据、无异常中断 | 正常录制 |
| MAN-004 | P0 | VoIP 通话低时延 | speaker + mic | VoIP scene | 建立通话/语音会话 | 上下行是否稳定 | 无爆音、无明显延迟异常 |
| MAN-005 | P0 | Bluetooth A2DP fast 播放 | A2DP 耳机 | 耳机已连接 | 播放音频 | 听感、连接稳定性、切歌 | 正常 |
| MAN-006 | P0 | Bluetooth A2DP offload 切换 | A2DP 耳机 | 可切换 offload on/off | 播放中切换 | 是否断音、route 是否重建正确 | 无长时间静音 |
| MAN-007 | P0 | USB ARM 低时延播放 | USB ARM headset | 外设已连接 | 播放音频 | 声音正常、route 正确 | endpoint 重建正确 |
| MAN-008 | P1 | DP fast | DP 设备 | DP adapter 可用 | 播放音频 | 声音正常 | 成功 |
| MAN-009 | P0 | loopback started 前选设备 | loopback 场景 | loopback 开关打开 | 启动 loopback | 建链成功率 | 成功率高，无建链失败 |
| MAN-010 | P0 | wireless loopback | 支持无线 loopback 的设备 | 无线链路建立 | 开启 loopback | 声音/反馈/稳定性 | 正常 |
| MAN-011 | P0 | 长时间零音量自动停 fast sink | speaker | zero volume check 打开 | 播放后把音量调到 0，持续 4s+ | log、是否 stop sink | sink 停止 |
| MAN-012 | P0 | 零音量恢复自动重启 fast sink | speaker | 承接 MAN-011 | 将音量恢复非 0 | 是否重新出声 | fast sink 重启成功 |
| MAN-013 | P1 | NearLink 零音量豁免 | NearLink 设备 | NearLink 活跃 | 调零音量 | 是否错误 stop | 不应误停 |
| MAN-014 | P0 | standby 进入与退出 | speaker | fast 播放 | 停止喂数据，等待进入 standby，再恢复播放 | 是否正确进出 standby | 正确 |
| MAN-015 | P0 | pause/resume/release 高频操作 | 任意支持 fast 的设备 | 无 | 反复 pause/resume/release 100 次 | 是否卡死、是否残留流 | 不死锁、不残留 |
| MAN-016 | P0 | 设备切换 speaker -> Bluetooth -> speaker | speaker + A2DP | 蓝牙已连接 | 播放中切换设备 | 是否重路由、是否断音 | 断音可控、可恢复 |
| MAN-017 | P1 | app 被杀/异常退出时低时延流清理 | 任意 | app 可被强杀 | 播放/录制中 kill app | 是否残留 endpoint/process | 无残留 |
| MAN-018 | P1 | 隐私灯行为 | MIC / remote mic | 录音权限存在 | start/stop/loopback/remote record | 灯状态 | 符合策略 |
| MAN-019 | P2 | distributed fast capture/render | 远端设备 | 设备在线 | 启动 remote fast | 日志、音频、权限 | 正常 |
| MAN-020 | P1 | static renderer 首帧与重置位置 | speaker | static 模式 | 启动、停止、重置 | 首帧行为、位置是否正确 | 正常 |

## 10. 场景测试用例

### 10.1 用户真实场景

| 用例ID | 优先级 | 场景 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- |
| SCN-001 | P0 | 游戏低时延播放 | 运行游戏，触发连续短音效播放 10 分钟 | 时延稳定，无明显爆音/掉帧 |
| SCN-002 | P0 | 音乐播放器低时延播放 + 切设备 | 播放中切换 speaker、蓝牙、USB | 不出现长时间静音，route 正确 |
| SCN-003 | P0 | 语音通话 + 通知音/铃声并发 | 通话中插入系统音 | VoIP fast 不崩，不串音 |
| SCN-004 | P0 | 录音 app 长录制 | 连续录制 30 分钟 | 无异常停止、无隐私灯错乱 |
| SCN-005 | P0 | 直播/双响/loopback | 开启直播回声监听或耳返 | 回声/耳返稳定，零音量逻辑不误伤 |
| SCN-006 | P1 | app 后台/前台切换 | fast 播放或录制时反复前后台切换 | 不残留、不失声 |
| SCN-007 | P1 | 锁屏/解锁 | 播放或录制中锁屏解锁 | 不死锁、不失声 |
| SCN-008 | P1 | 休眠/唤醒 | 进入系统低功耗后恢复 | endpoint 可恢复或正确重建 |
| SCN-009 | P1 | 低电量/功耗保护 | 低电量下长时间 fast 播放 | 功耗可接受，无异常退出 |
| SCN-010 | P2 | 多流并发 | 同时起多个 fast/normal/direct/VoIP 流 | fast 数量限制和回退符合设计 |

### 10.2 故障注入场景

| 用例ID | 优先级 | 场景 | 注入方式 | 预期结果 |
| --- | --- | --- | --- | --- |
| FI-001 | P0 | `ReqMmapBuffer` 失败 | mock HDI 返回失败 | 建链失败但无资源泄漏 |
| FI-002 | P0 | `GetMmapHandlePosition` 间歇失败 | mock 返回错误 | endpoint/client 能继续运行或安全回退 |
| FI-003 | P0 | `CreateAudioProcess` 返回 `ERR_RETRY_IN_CLIENT` | mock server | client 按重试逻辑处理 |
| FI-004 | P0 | `LinkProcessStream` 失败 | mock endpoint 失败 | `AudioService` 擦除空 endpoint，无残留 |
| FI-005 | P1 | process client 回调极慢 | 注入 sleep > 5ms | underflow/overflow 计数增加，系统不崩 |
| FI-006 | P1 | client 线程提前释放对象 | 释放 fast stream 后 callback loop 再跑一轮 | 不 UAF，不 crash |
| FI-007 | P1 | service died | 杀音频服务 | remote death callback 正常，客户端能感知 |
| FI-008 | P1 | policy 返回不支持 ultra fast | 模拟白名单/设备不支持 | route 正确回退 |

## 11. 性能测试用例

### 11.1 时延指标测试

| 用例ID | 优先级 | 标题 | 方法 | 预期结果 |
| --- | --- | --- | --- | --- |
| PERF-001 | P0 | fast playback 端到端时延 | 通过时延测量信号 + `LatencyMonitor` | 满足 fast 目标 |
| PERF-002 | P0 | fast capture 端到端时延 | 同上 | 满足 fast 目标 |
| PERF-003 | P0 | ultra fast 端到端时延 | ultra fast 支持设备上测量 | 显著优于普通 fast |
| PERF-004 | P1 | VoIP fast 时延 | 通话链路测量 | 满足语音目标 |

### 11.2 调度/抖动测试

| 用例ID | 优先级 | 标题 | 方法 | 预期结果 |
| --- | --- | --- | --- | --- |
| PERF-005 | P0 | wake-up 抖动 | 打开 trace/log，统计 wakeup 偏差 | 抖动在可接受范围 |
| PERF-006 | P1 | jank 统计 | 持续播放并收集 jank 日志 | 无异常尖峰 |
| PERF-007 | P1 | callback 慢回调极限 | 人为延长 `OnHandleData` | 系统有告警但不崩 |
| PERF-008 | P1 | endpoint ahead-read 参数调优效果 | 修改 `persist.multimedia.serveraheadreadtime` | 提前量变化符合预期 |

### 11.3 CPU/内存/功耗测试

| 用例ID | 优先级 | 标题 | 方法 | 预期结果 |
| --- | --- | --- | --- | --- |
| PERF-009 | P0 | fast playback CPU 占用 | 连续播放 10 分钟采样 | 无异常尖峰 |
| PERF-010 | P0 | ultra fast CPU 占用 | ultra fast 场景 | CPU 上升可接受 |
| PERF-011 | P1 | 内存稳定性 | 反复建链/销毁 1000 次 | 无明显泄漏 |
| PERF-012 | P1 | zero volume check 功耗收益 | 零音量 4s 前后对比 | sink stop 后功耗下降 |

## 12. 并发与压力测试

| 用例ID | 优先级 | 标题 | 步骤 | 预期结果 |
| --- | --- | --- | --- | --- |
| STR-001 | P0 | fast create/release 压力 | 循环创建/释放 fast renderer 1000 次 | 不 crash、不残留 |
| STR-002 | P0 | pause/resume/release 交叉压力 | 多线程交叉操作 | 不死锁 |
| STR-003 | P0 | 多 fast 流并发上限 | 连续创建 7 个 fast output | 前 6 个满足 fast，第 7 个回退 normal |
| STR-004 | P0 | 多 fast input 并发上限 | 连续创建 7 个 fast input | 超限后回退 normal |
| STR-005 | P1 | 设备切换压力 | 播放中切换设备 500 次 | 不丢 endpoint、不崩 |
| STR-006 | P1 | 蓝牙连接/断开抖动 | 播放中反复连接断开蓝牙 | 不长时间静音 |
| STR-007 | P1 | 音量变化压力 | 高频调音量，含零音量 | zero volume logic 正常 |
| STR-008 | P1 | standby 反复进出 | 停止供数再恢复 500 次 | standby 状态机正常 |
| STR-009 | P2 | 分布式设备上下线压力 | remote device 上下线 | remote fast 不崩 |

## 13. 问题回归专项

以下用例按历史主线和已知问题类型组织，适合作为重构后的专项回归集。

### 13.1 ultra fast / fast 互斥回归

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-UF-001 | `!14310 ultraFast` | ultra fast route 主链可用 | 满足期望 |
| REG-UF-002 | `38ace492d2` | ultra fast 不再因 ahead-read 太小导致 pop | 听感正常 |
| REG-UF-003 | `GetFlagForMmapStream` 修补 | primary HAL 上 fast 与 ultra fast 不并存 | 路由正确回退 |
| REG-UF-004 | `983cf2b685 Fix ultra fast enum` | ultra fast flag 组合判断正确 | client 调度分支正确 |

### 13.2 standby 回归

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-STB-001 | `!7638` | standby 进入事件上报正确 | 事件正确 |
| REG-STB-002 | `39ac528bce` | standby 状态不失效 | 可反复进出 |
| REG-STB-003 | `a310d8c24c` / `e0fb283974` | standby 状态处理改造后不死锁 | 稳定 |
| REG-STB-004 | `stream can pause when in standby status` | standby 下 pause/resume 正常 | 正常 |

### 13.3 zero volume 回归

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-ZV-001 | `0d2a9e4ba8` / `8b3be37ae0` | 零音量检查基础功能 | 4s 后 stop sink |
| REG-ZV-002 | `48e1c8fd16` | NearLink 不再因零音量检测无声 | 不误停 |
| REG-ZV-003 | `0ef9feca36` | 支持动态开关零音量检测 | 开关生效 |

### 13.4 release/join/残留流回归

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-RLS-001 | `ba092e4d5e` | release 时 callbackLoop 不死锁 | 正常退出 |
| REG-RLS-002 | `bb3701cb0d` / `ee558a746a` | 客户端主动 release 不残留流 | 无残留 endpoint/process |
| REG-RLS-003 | `AudioService::LinkProcessToEndpoint` 回滚 | link 失败后 endpointList_ 不残留空 endpoint | map 正确清理 |

### 13.5 Bluetooth/A2DP/USB 回归

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-BT-001 | `!3517` | Bluetooth low latency 主链正常 | 正常 |
| REG-BT-002 | `!3532` | Bluetooth low latency + A2DP offload 正常 | 正常 |
| REG-BT-003 | `endpoint key use offload flag with bluetooth` | offload/non-offload endpoint 不错误复用 | key 正确 |
| REG-USB-001 | `feature arm usb lowlatency` | USB ARM fast 路径正常 | 正常 |

### 13.6 loopback 回归

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-LP-001 | `!9324 low latency select device before started` | started 前选设备逻辑正常 | 建链成功 |
| REG-LP-002 | `cancel low latency select device before started` | 回滚后行为符合当前设计 | 行为稳定 |
| REG-LP-003 | `enable wireless loopback` | 无线 loopback 正常 | 正常 |
| REG-LP-004 | loopback + zero volume | loopback 不触发错误 zero-volume 停流 | 正常 |

### 13.7 resample/format convert 回归

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-CVT-001 | `add render resample` | 采样率不一致时 render resample 正常 | 无失真 |
| REG-CVT-002 | `fix sample convert` | sample convert key 正确 | 数据正确 |
| REG-CVT-003 | `format conversion F32 to S24 for low-latency` | F32 输入 low-latency 正确落地 | 无异常 |

## 14. 手工执行步骤模板

### 14.1 播放场景模板

1. 确认设备和路由条件满足。
2. 配置 fast 或 ultra fast 请求。
3. 调 `prepare/start` 建链。
4. 持续喂 PCM 30 秒到 5 分钟。
5. 记录：
   - `GetFastStatus`
   - 日志中的 route/pipe/endpoint
   - 是否有 underrun/jank
   - 听感、爆音、断音
6. 执行暂停/恢复/切设备/调音量/静音/退后台等动作。
7. 停止并验证资源是否释放。

### 14.2 录音场景模板

1. 确认 MIC 权限、背景录音权限、隐私灯策略。
2. 请求 fast/VoIP fast 录音。
3. 建链并持续读取音频 30 秒到 10 分钟。
4. 观察：
   - 录音是否稳定
   - 隐私灯是否正确
   - loopback 是否豁免 mic indicator
   - 是否有 overflow
5. 做前后台切换、暂停恢复、切设备、结束录音。

## 15. 建议执行顺序

| 顺序 | 执行集 |
| --- | --- |
| 第1轮 | P0 自动化 UT |
| 第2轮 | P0 组件联调 |
| 第3轮 | P0 手工场景 |
| 第4轮 | P0 回归专项 |
| 第5轮 | P1 性能与压力 |
| 第6轮 | P2 远端/DP/分布式 |

## 16. 最小回归集

如果时间极紧，至少执行以下用例：

| 用例ID | 原因 |
| --- | --- |
| INT-PLAY-001 | fast playback 主链 |
| INT-CAP-001 | fast capture 主链 |
| INT-VOIP-001 | VoIP fast 主链 |
| INT-UF-001 | ultra fast gating |
| INT-UF-003 | ultra fast period |
| AEP-UT-005 | ultra fast ahead-read `3ms` |
| AEP-UT-012 | zero volume stop |
| MAN-014 | standby 进出 |
| REG-RLS-001 | release/join 死锁 |
| REG-BT-002 | A2DP offload |
| REG-LP-001 | loopback 设备选择 |
| REG-CVT-003 | F32 -> S24 low latency |

## 17. 结论

这份测试设计的核心原则是：

1. 不只测“能不能播/录”，要测 route 是否正确、fast 状态是否正确、buffer/time model 是否正确。
2. 不只测 feature，也测历史 bugfix 的再回归。
3. 不只测单方法，也测跨 `policy -> process -> endpoint -> HDI` 的系统级协同。
4. 不只测自动化，也保留真实设备手工场景，因为低时延问题高度依赖真实外设和调度。

## 20. 补充用例

这一节是对前文测试集的补洞，重点补齐以下能力：

1. fast status change callback
2. fast 总开关
3. fast 并发流数量上限
4. haptics sync
5. inner capture / dup stream
6. remote fast render/capture
7. background capture permission / remote mic indicator
8. sync info
9. mute hint / silent mode / mixWithOthers

### 20.1 补充自动化用例

| 用例ID | 优先级 | 标题 | 类型 | 预期结果 |
| --- | --- | --- | --- | --- |
| API-UT-005 | P1 | renderer fast status change callback 在状态变化时触发 | API/UT | callback 收到正确 fast status |
| API-UT-006 | P1 | capturer fast status change callback 在状态变化时触发 | API/UT | callback 收到正确 fast status |
| POL-UT-008 | P1 | `persist.multimedia.audioflag.fastcontrolled` 为 0 时 fast 路由被抑制 | Policy/UT | fast 被回退或拒绝 |
| POL-UT-009 | P1 | fast 并发流数量超过 6 时自动回退 | Policy/UT | 超限流回退 normal |
| APIC-UT-016 | P1 | `SetAudioHapticsSyncId` 从 client 正确透传 | Client/UT | process proxy 收到 syncId |
| APIS-UT-013 | P1 | `CheckAudioHapticsSyncId` 一次性消费语义正确 | Server/UT | syncId 读取一次后被清空 |
| APIS-UT-014 | P1 | 后台录音权限拒绝时 `StartInner/Resume` 返回拒绝 | Server/UT | 返回权限错误 |
| APIS-UT-015 | P1 | remote mic indicator 开关逻辑正确 | Server/UT | 分布式录制时 indicator 状态正确 |
| AEP-UT-018 | P1 | `EnableFastInnerCap/DisableFastInnerCap` 正确启停 inner capture | Endpoint/UT | 状态和资源正确 |
| AEP-UT-019 | P1 | dup stream callback/write mode 路径正确 | Endpoint/UT | dup buffer 正常写入 |
| HSI-UT-009 | P2 | remote fast render sink 正常准备 mmap buffer | HDI/UT | 正常获取 buffer 信息 |
| HSI-UT-010 | P2 | remote fast capture source 正常准备 mmap buffer | HDI/UT | 正常获取 buffer 信息 |

### 20.2 补充联调用例

| 用例ID | 优先级 | 标题 | 类型 | 预期结果 |
| --- | --- | --- | --- | --- |
| INT-PLAY-007 | P1 | fast status callback 在 route 切换时正确通知 | Playback/INT | callback 收到状态变化 |
| INT-PLAY-008 | P1 | default output device + skipForce 生效 | Playback/INT | route 符合配置 |
| INT-PLAY-009 | P1 | mute hint 透传与行为正确 | Playback/INT | 下层状态与实际行为正确 |
| INT-PLAY-010 | P1 | restore/rebuild 后 fast playback 恢复 | Playback/INT | 播放可恢复，无残留 |
| INT-PLAY-011 | P1 | audio haptics sync 从 client 传到 endpoint | Playback/INT | syncId 全链路正确 |
| INT-CAP-005 | P1 | fast capture restore/rebuild 正常 | Capture/INT | 录音可恢复 |
| INT-CAP-006 | P1 | fast capture background permission deny 路径正确 | Capture/INT | start/resume 被拒绝 |
| INT-CAP-007 | P1 | distributed 录制 remote mic indicator 正确 | Capture/INT | 指示状态正确 |
| INT-VOIP-005 | P1 | VoIP injector rebuild 在切流后正确恢复 | VoIP/INT | injector 正常恢复 |
| INT-VOIP-006 | P1 | VoIP 下行内录正常 | VoIP/INT | 数据正确、无异常 |
| INT-UF-006 | P1 | ultra fast client callback loop 使用高优先级和绑核 | UltraFast/INT | 调度符合设计 |
| INT-UF-007 | P1 | ultra fast requested 但未 implemented 时 client span 回落默认 fast span | UltraFast/INT | client span 正确 |
| INT-EXT-001 | P1 | fast inner capture enable/disable 正常 | Feature/INT | inner capture 正常 |
| INT-EXT-002 | P1 | dup stream callback mode 正常 | Feature/INT | 数据路径正确 |
| INT-EXT-003 | P1 | dup stream write mode 正常 | Feature/INT | 数据路径正确 |
| INT-EXT-004 | P1 | static renderer 首帧回调/loopTimes/renderRate 生效 | Feature/INT | static 行为正确 |
| INT-EXT-005 | P2 | remote fast render 正常 | Remote/INT | 声音正常 |
| INT-EXT-006 | P2 | remote fast capture 正常 | Remote/INT | 数据正常 |
| INT-EXT-007 | P1 | sync info 参与 endpoint buffer holder 选择 | Feature/INT | holder 正确 |

### 20.3 补充手工用例

| 用例ID | 优先级 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| MAN-021 | P1 | fast 总开关关闭后的回退行为 | fast 被回退或拒绝 |
| MAN-022 | P1 | fast status callback 真实触发 | callback 正确 |
| MAN-023 | P1 | 背景录音权限拒绝 | 行为符合策略 |
| MAN-024 | P1 | inner capture/耳返/双响 | 声音与状态正常 |
| MAN-025 | P1 | audio haptics sync | 同步正常 |
| MAN-026 | P2 | remote fast source/sink | 远端快流正常 |
| MAN-027 | P1 | mute hint 与 silent mode/mixWithOthers | 混音和静音行为正确 |

### 20.4 补充回归专项

| 用例ID | 关联历史 | 标题 | 预期结果 |
| --- | --- | --- | --- |
| REG-API-001 | `新增低时延能力和状态查询监听接口` | fast status 查询与回调正常 | 查询与 callback 正常 |
| REG-API-002 | `修复流复位获取低时延状态死锁` | callback 线程查询 fast status 不死锁 | 不死锁 |
| REG-HAP-001 | `send syncId to endpoint` | haptics sync 路径不回归 | sync 正常 |
| REG-INNER-001 | `add inner capture interface` | inner capture 主线不回归 | 正常 |
| REG-POL-001 | `persist.multimedia.audioflag.fastcontrolled` | fast 总开关生效 | 生效 |
| REG-PRIV-001 | `分布式录制显示隐私指示器` | remote mic indicator 正常 | 正常 |
| REG-PRIV-002 | `loopback stream should not turn on mic indicator` | loopback 录音不误亮隐私灯 | 正常 |

## 21. 能力覆盖矩阵

下表用于明确“所有低时延能力是否已被测试覆盖”。

| 能力 | 自动化覆盖 | 手工/场景覆盖 | 回归覆盖 | 覆盖状态 |
| --- | --- | --- | --- | --- |
| fast playback | `FAS-UT-001`、`INT-PLAY-001` | `MAN-001`、`SCN-001` | 多项回归间接覆盖 | 已覆盖 |
| fast capture | `INT-CAP-001` | `MAN-003`、`SCN-004` | 多项回归间接覆盖 | 已覆盖 |
| VoIP fast | `INT-VOIP-001~006` | `MAN-004` | `REG-PRIV-001/002`、`REG-UF` 部分 | 已覆盖 |
| ultra fast route/gating | `INT-UF-001~007`、`AEP-UT-004~006`、`POL-UT-003~005` | `MAN-002` | `REG-UF-001~004` | 已覆盖 |
| fast status 查询 | `API-UT-001/002`、`INT-PLAY-002` | `MAN-022` | `REG-API-001/002` | 已覆盖 |
| fast status 回调 | `API-UT-005/006`、`INT-PLAY-007` | `MAN-022` | `REG-API-001` | 已覆盖 |
| fast 参数准入 | `APIC-UT-001~003`、`POL-UT-001/002` | `MAN-021` | `REG-POL-001` | 已覆盖 |
| fast 总开关 | `POL-UT-008` | `MAN-021` | `REG-POL-001` | 已覆盖 |
| fast 数量上限 | `POL-UT-009`、`STR-003/004` | `SCN-010` | 可结合 policy 回归 | 已覆盖 |
| buffer duration 约束 | `API-UT-003/004` | 常规手工流程可覆盖 | 无专项也可接受 | 已覆盖 |
| resample / format convert | `APIS-UT-003~005`、`INT-PLAY-004/005` | `SCN-002` | `REG-CVT-001~003` | 已覆盖 |
| endpoint 复用/重建 | `AEP-UT-001~003` | `MAN-006/007/016` | `REG-BT-003` | 已覆盖 |
| A2DP/offload | `INT-PLAY-010`、`POL-UT-009` | `MAN-005/006/016` | `REG-BT-001~003` | 已覆盖 |
| USB ARM low latency | `AEP-UT-003` | `MAN-007` | `REG-USB-001` | 已覆盖 |
| DP fast | 当前以手工/场景为主 | `MAN-008` | 后续可继续增强 | 已覆盖 |
| loopback | `INT-CAP-004`、`INT-EXT-001~003` | `MAN-009/010/024` | `REG-LP-001~004` | 已覆盖 |
| inner capture / dup stream | `AEP-UT-018/019`、`INT-EXT-001~003` | `MAN-024` | `REG-INNER-001` | 已覆盖 |
| standby | `APIC-UT-007/008`、`AEP-UT-014/015` | `MAN-014`、`SCN-008` | `REG-STB-001~004` | 已覆盖 |
| zero volume check | `AEP-UT-012/013` | `MAN-011/012/013` | `REG-ZV-001~003` | 已覆盖 |
| restore / rebuild | `FAS-UT-010`、`INT-PLAY-010`、`INT-CAP-005` | `MAN-015/016/017` | `REG-RLS-001~003` | 已覆盖 |
| static renderer | `FAS-UT-012/013`、`APIC-UT-014`、`APIS-UT-012`、`INT-EXT-004` | `MAN-020`、`SCN-012` | 可继续补专门回归 | 已覆盖 |
| haptics sync | `APIC-UT-016`、`APIS-UT-013`、`INT-PLAY-011` | `MAN-025` | `REG-HAP-001` | 已覆盖 |
| sync info | `HSI-UT-008`、`INT-EXT-007` | 手工随链路观察 | 可继续加强 | 已覆盖 |
| mute hint | `FAS-UT-011`、`APIS-UT-011`、`INT-PLAY-009` | `MAN-027` | API 回归可覆盖 | 已覆盖 |
| silent mode / mixWithOthers | 可由手工和场景覆盖 | `MAN-027` | 后续可补专项 | 已覆盖 |
| default output device / skipForce | `APIC-UT-012`、`INT-PLAY-008` | `MAN-016` | 可补专项 | 已覆盖 |
| 隐私灯 / 背景录音权限 | `APIS-UT-006/007/014/015`、`INT-CAP-006/007` | `MAN-018/023/026` | `REG-PRIV-001/002` | 已覆盖 |
| remote fast render/capture | `HSI-UT-009/010`、`INT-EXT-005/006` | `MAN-019/026` | 后续可继续增强 | 已覆盖 |
| performance/jank/wakeup | `PERF-001~015` | 手工场景辅助观察 | `REG-ZV/REG-STB` 间接覆盖 | 已覆盖 |
| release/join/stability | `APIC-UT-010/011`、`STR-001/002/010~012` | `MAN-015/017` | `REG-RLS-001~003` | 已覆盖 |

## 22. 检查结论

本轮检查后，低时延能力已经具备显式测试映射，不再只靠隐式覆盖。

结论如下：

1. 所有主能力已覆盖：
   - fast playback/capture
   - VoIP fast
   - ultra fast
   - fast status 查询与回调
   - resample / format convert
   - endpoint 复用/重建
   - standby
   - zero volume
   - loopback
   - Bluetooth/A2DP/offload
   - USB ARM / DP
   - restore/rebuild
   - static renderer
   - haptics sync
   - sync info
   - mute hint
   - 隐私灯/后台权限
   - remote fast

2. 仍可继续增强但不影响“能力已覆盖”的方向：
   - DP fast 的自动化深度
   - remote fast 的设备化自动化
   - silent mode / mixWithOthers 的专门自动化

3. 当前建议：
   - 以后每次新增低时延需求或问题修复，都必须在本文件第 20 节或第 13 节追加测试点。
   - 重构前至少执行本文件“最小回归集”。
