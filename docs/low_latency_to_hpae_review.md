# 低时延接入 HPAE 审查记录

## 1. 已同步到当前代码的结论

当前工作区代码已经不是最初的“只迁移低时延播放”最小方案，而是一个“新路由开关驱动”的版本：

1. `persist.multimedia.enable_new_route == 1` 时，客户端 `FAST_STREAM / VOIP_STREAM` 创建 `RendererInClient`
2. 服务端 `IsNormalIpcStream()` 直接返回 `true`
3. 策略层 `IsPaRoute()` 根据低时延路由和开关决定是否走 `OpenPaAudioPort()`
4. `OpenPaAudioPort()` 输出低时延分支复用了原 `OpenNotPaAudioPort()` 的 `CreateSinkPort` 逻辑

## 2. 已确认一致的点

- `services/audio_service/client/src/i_audio_stream.cpp`
  - 已改为开关控制客户端入口切换
- `services/audio_service/client/src/renderer_in_client.cpp`
  - 已允许 `AUDIO_FLAG_MMAP / AUDIO_FLAG_VOIP_FAST` 透传
- `services/audio_service/server/src/audio_server.cpp`
  - 已改为开关控制统一进入 IPC 路径
- `services/audio_policy/server/domain/volume/src/audio_adapter_manager.cpp`
  - 已把输出低时延在 `OpenPaAudioPort()` 中改为复用 `CreateSinkPort` 逻辑

## 3. 当前风险

1. `OpenPaAudioPort()` 输出低时延分支为了兼容历史 route flag，当前同时识别 `AUDIO_OUTPUT_FLAG_VOIP`
   与 `AUDIO_OUTPUT_FLAG_VOIP_FAST` 来设置 `AUDIO_FLAG_VOIP_FAST`。
2. `IsNormalIpcStream()` 开关打开后对所有流返回 `true`，影响面大于“只迁移低时延”。
3. 当前轮次按要求未补 UT，后续应在完整开发后统一补足。
4. 当前环境未执行完整构建和运行验证。

## 4. 建议联调关注点

1. 打开 `persist.multimedia.enable_new_route` 后，普通流是否也被一并切入了 IPC 新路径。
2. `VOIP_FAST` 路由是否真的能命中 `IsPaRoute()` 和 `OpenPaAudioPort()` 的低时延分支。
3. 输出低时延进入 `OpenPaAudioPort()` 后，`idInfo/idType/audioStreamFlag` 是否与期望一致。
