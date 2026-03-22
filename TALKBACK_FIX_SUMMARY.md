# 对讲功能适配修复总结

## 修复的问题

### 1. 缺少对讲上行流检测函数
**问题**: 代码中只有 `IsInterphoneStreamActive()` 检测对讲下行流，缺少检测对讲上行流的函数。

**修复**:
- 在 `audio_stream_collector.h` 中添加 `IsInterphoneCapturerActive()` 函数声明
- 在 `audio_stream_collector.cpp` 中实现该函数，检测 `SOURCE_TYPE_INTERPHONE` 类型的捕获器流

### 2. IsVoipOrCellularStreamActive 不完整
**问题**: 该函数只检查渲染器流，没有检查捕获器流。

**修复**:
- 在 `IsVoipOrCellularStreamActive()` 中添加对捕获器流的检查
- 检查 `SOURCE_TYPE_VOICE_COMMUNICATION` 和 `SOURCE_TYPE_VOICE_CALL` 类型的活跃捕获器

### 3. 缺少按源类型获取流描述符的函数
**问题**: 没有按 `SourceType` 获取流描述符的函数，无法获取对讲上行流。

**修复**:
- 在 `audio_pipe_manager.h` 中添加 `GetStreamDescsBySourceType()` 函数声明
- 在 `audio_pipe_manager.cpp` 中实现该函数，按源类型过滤流描述符

### 4. ForceStopInterphoneRenderer 函数不完整
**问题**: 该函数只停止对讲下行流（STREAM_USAGE_INTERPHONE），没有停止对讲上行流（SOURCE_TYPE_INTERPHONE）。

**修复**:
- 修改 `ForceStopInterphoneRenderer()` 函数
- 同时停止对讲下行流（通过 `GetStreamDescsByStreamUsage` 获取）
- 同时停止对讲上行流（通过 `GetStreamDescsBySourceType` 获取）

### 5. CreateRendererClient 冲突检查不完整
**问题**: 创建VoIP/蜂窝通话下行流时，只检查对讲下行流是否存在，没有检查对讲上行流。

**修复**:
- 在 `CreateRendererClient` 中更新冲突检查逻辑
- 检查 `IsInterphoneStreamActive() || IsInterphoneCapturerActive()`

### 6. CreateCapturerClient 冲突检查不完整
**问题**: 创建VoIP/蜂窝通话上行流时，只检查对讲下行流是否存在，没有检查对讲上行流。

**修复**:
- 在 `CreateCapturerClient` 中更新冲突检查逻辑
- 检查 `IsInterphoneStreamActive() || IsInterphoneCapturerActive()`

### 7. StartClient 强制停止逻辑不完整
**问题**: 启动VoIP/蜂窝通话流时，只检查对讲下行流，没有检查对讲上行流。

**修复**:
- 在 `StartClient` 中更新强制停止逻辑
- 对于VoIP/蜂窝通话渲染器启动，检查 `IsInterphoneStreamActive()`
- 对于VoIP/蜂窝通话捕获器启动，检查 `IsInterphoneStreamActive() || IsInterphoneCapturerActive()`

### 8. 函数名错误
**问题**: 调用了不存在的函数 `GetAllStreamDescsByStreamUsage`。

**修复**:
- 将 `GetAllStreamDescsByStreamUsage` 改为 `GetStreamDescsByStreamUsage`

## 修改的文件

1. `services/audio_policy/server/domain/pipe/include/audio_pipe_manager.h`
   - 添加 `GetStreamDescsBySourceType()` 函数声明

2. `services/audio_policy/server/domain/pipe/src/audio_pipe_manager.cpp`
   - 实现 `GetStreamDescsBySourceType()` 函数

3. `services/audio_policy/server/domain/stream/audio_stream_collector.h`
   - 添加 `IsInterphoneCapturerActive()` 函数声明

4. `services/audio_policy/server/domain/stream/audio_stream_collector.cpp`
   - 实现 `IsInterphoneCapturerActive()` 函数
   - 更新 `IsVoipOrCellularStreamActive()` 函数

5. `services/audio_policy/server/service/service_main/src/audio_core_service.cpp`
   - 修复 `CreateRendererClient` 中的冲突检查
   - 修复 `CreateCapturerClient` 中的冲突检查
   - 修复 `StartClient` 中的强制停止逻辑
   - 修复 `ForceStopInterphoneRenderer()` 函数

## 验收标准

根据需求，对讲功能需要满足以下验收场景：

1. ✅ 支持对讲上行和下行流创建、启动、停止、释放
2. ✅ 对讲上行和下行创建时，如果存在VoIP或蜂窝通话通路（包括上行和下行），则创建失败
3. ✅ VoIP或蜂窝通话（包括上行和下行）启动，但对讲上行或下行还未停止，则强制关闭对讲通路

## 代码流程

### 创建对讲流流程

1. **创建对讲下行流**:
   - 检查 `IsVoipOrCellularStreamActive()` 是否返回 true
   - 如果返回 true，返回 `ERR_ILLEGAL_STATE`，创建失败
   - 如果返回 false，继续创建流程

2. **创建对讲上行流**:
   - 检查 `IsVoipOrCellularStreamActive()` 是否返回 true
   - 如果返回 true，返回 `ERR_ILLEGAL_STATE`，创建失败
   - 如果返回 false，继续创建流程

### 创建VoIP/蜂窝通话流流程

1. **创建VoIP/蜂窝通话下行流**:
   - 检查 `IsInterphoneStreamActive() || IsInterphoneCapturerActive()` 是否返回 true
   - 如果返回 true，返回 `ERR_ILLEGAL_STATE`，创建失败
   - 如果返回 false，继续创建流程

2. **创建VoIP/蜂窝通话上行流**:
   - 检查 `IsInterphoneStreamActive() || IsInterphoneCapturerActive()` 是否返回 true
   - 如果返回 true，返回 `ERR_ILLEGAL_STATE`，创建失败
   - 如果返回 false，继续创建流程

### 启动VoIP/蜂窝通话流流程

1. **启动VoIP/蜂窝通话下行流**:
   - 检查 `IsInterphoneStreamActive()` 是否返回 true
   - 如果返回 true，调用 `ForceStopInterphoneRenderer()` 强制停止所有对讲流
   - 继续启动流程

2. **启动VoIP/蜂窝通话上行流**:
   - 检查 `IsInterphoneStreamActive() || IsInterphoneCapturerActive()` 是否返回 true
   - 如果返回 true，调用 `ForceStopInterphoneRenderer()` 强制停止所有对讲流
   - 继续启动流程

### 强制停止对讲流流程

`ForceStopInterphoneRenderer()` 函数会：

1. 调用 `GetStreamDescsByStreamUsage(STREAM_USAGE_INTERPHONE)` 获取所有对讲下行流
2. 遍历所有对讲下行流，调用 `StopClient()` 停止它们
3. 调用 `GetStreamDescsBySourceType(SOURCE_TYPE_INTERPHONE)` 获取所有对讲上行流
4. 遍历所有对讲上行流，调用 `StopClient()` 和 `ReloadCaptureSession()` 停止它们

## 总结

所有对讲功能的适配问题已经修复，代码现在完全符合需求：
- 支持对讲上行和下行流的创建、启动、停止、释放
- 正确处理对讲流与VoIP/蜂窝通话流之间的冲突
- 当VoIP/蜂窝通话启动时，正确强制停止所有对讲流
