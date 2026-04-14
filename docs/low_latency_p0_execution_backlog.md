# 低时延 P0 执行任务清单

## 1. 目标

把低时延测试与分析文档转换成可执行 backlog，优先面向：

1. P0 门禁集
2. 并发与设备切换高风险场景
3. 当前仓已有 UT/Fuzz/示例的复用
4. CI 接入顺序

配套文档：

- [low_latency_full_analysis.md](D:\Audio\Master0412\multimedia_audio_framework\low_latency_full_analysis.md)
- [low_latency_test_cases.md](D:\Audio\Master0412\multimedia_audio_framework\low_latency_test_cases.md)
- [low_latency_engineering_execution_plan.md](D:\Audio\Master0412\multimedia_audio_framework\low_latency_engineering_execution_plan.md)

## 2. 角色约定

| 角色 | 含义 |
| --- | --- |
| 框架开发 | 负责 UT、集成脚本、mock、问题修复 |
| 测试开发 | 负责自动化编排、CI 接入、结果产出 |
| 系统测试 | 负责手工场景、整机验证、设备矩阵 |
| 性能专项 | 负责时延、CPU、功耗和压力测试 |
| Owner | 对应模块 owner，负责最终收口 |

## 3. P0 backlog 总表

| 任务ID | 类别 | 用例/目标 | 当前状态 | 动作 | 建议角色 | CI阶段 | 风险 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| P0-001 | UT | `FAS-UT-001~008` fast stream 基础 | 部分已有 | 对照 `fast_audio_stream_unit_test.cpp` 补齐缺口 | 框架开发 | Commit | 高 |
| P0-002 | UT | `APIC-UT-001~010` process client 基础 | 部分已有 | 补 `CheckIfSupport/Release/standby/resync` | 框架开发 | Commit | 高 |
| P0-003 | UT | `APIS-UT-001~008` process server 核心 | 部分已有 | 补 `ConfigProcessBuffer/InitRendererStream/权限/隐私灯` | 框架开发 | Commit | 高 |
| P0-004 | UT | `AEP-UT-001~015` endpoint 核心 | 部分已有 | 补 `PrepareDeviceBuffer/LinkProcessStream/ZeroVolumeCheck` | 框架开发 | MR | 高 |
| P0-005 | UT | `HSI-UT-001~008` HDI fast sink/source | 已有部分 | 补边界和异常值 | 框架开发 | Commit | 中 |
| P0-006 | Policy UT | `POL-UT-001~007` fast/ultra fast/pipetype | 已有部分 | 补 `GetFlagForMmapStream/GetFlagForUltraFastStream/GetFastStreamSupport` | 框架开发 | Commit | 高 |
| P0-007 | API UT | `API-UT-001~004` fast status + buffer duration | 已有部分 | 补死锁与边界值 | 框架开发 | Commit | 中 |
| P0-008 | 集成 | `INT-PLAY-001` fast playback 主链 | 缺 | 新增集成脚本 | 测试开发 + 框架开发 | MR | 高 |
| P0-009 | 集成 | `INT-CAP-001` fast capture 主链 | 缺 | 新增集成脚本 | 测试开发 + 框架开发 | MR | 高 |
| P0-010 | 集成 | `INT-VOIP-001~003` VoIP fast 主链 | 缺 | 新增 VoIP 集成脚本 | 测试开发 + 框架开发 | MR | 高 |
| P0-011 | 集成 | `INT-UF-001~005` ultra fast gating + period + 3ms | 缺 | 新增 ultra fast 集成脚本 | 测试开发 + 框架开发 | MR | 高 |
| P0-012 | 集成 | `INT-PLAY-004/005` render format convert | 缺 | 新增格式转换校验脚本 | 测试开发 | MR | 高 |
| P0-013 | 手工 | `MAN-001~018` P0/P1 手工场景 | 缺 | 建测试单并安排设备执行 | 系统测试 | 发布前 | 高 |
| P0-014 | 回归 | `REG-UF` ultra fast 回归组 | 缺 | 建专项集 | Owner + 测试开发 | MR | 高 |
| P0-015 | 回归 | `REG-STB` standby 回归组 | 缺 | 建专项集 | Owner + 测试开发 | MR | 高 |
| P0-016 | 回归 | `REG-RLS` release/join 回归组 | 缺 | 建专项集 | Owner + 测试开发 | MR | 高 |
| P0-017 | 回归 | `REG-BT` Bluetooth/A2DP 回归组 | 缺 | 建专项集 | Owner + 系统测试 | 发布前 | 高 |
| P0-018 | 回归 | `REG-LP` loopback 回归组 | 缺 | 建专项集 | Owner + 系统测试 | 发布前 | 高 |
| P0-019 | 回归 | `REG-CVT` resample/format convert 回归组 | 缺 | 建专项集 | Owner + 测试开发 | MR | 高 |
| P0-020 | 压力 | `STR-001~009` 基础压力集 | 缺 | 先选 3 个高风险项落地 | 性能专项 + 测试开发 | Nightly | 高 |

## 4. 当前已有资产复用表

| 任务ID | 现有资产 | 可直接复用 | 建议 |
| --- | --- | --- | --- |
| P0-001 | `fast_audio_stream_unit_test.cpp` | 高 | 在原文件补 case，避免新建碎片文件 |
| P0-002 | `audio_process_in_client_unit_test.cpp` | 高 | 继续在现有 client UT 中扩展 |
| P0-003 | `audio_process_in_server_unit_test.cpp` | 高 | 补 server 转换链、权限、隐私灯 |
| P0-004 | `audio_endpoint_unit_test.cpp`、`audio_endpoint_plus_unit_test.cpp` | 高 | endpoint 相关优先落到 plus UT |
| P0-005 | `fast_audio_render_sink_unit_test.cpp`、`fast_audio_capture_source_unit_test.cpp` | 高 | 直接补边界和异常值 |
| P0-006 | `audio_pipe_selector_unit_test.cpp`、`audio_core_service_private_unit_test` | 中 | 优先补 policy 层分支 |
| P0-007 | renderer/capturer UT | 中 | 用现有 getter/setter UT 扩展 |
| P0-008~011 | 示例程序 + OHAudio example | 中 | 可做 smoke，但建议另写集成脚本 |
| P0-020 | 当前缺少成体系压力脚本 | 低 | 需新建脚本或测试工程 |

## 5. 任务拆解

### 5.1 高优先 UT 任务

| 子任务ID | 任务 | 文件建议 | 产出 |
| --- | --- | --- | --- |
| UT-FAST-01 | fast stream 准入/状态流转 | `services/audio_service/test/unittest/client/fast_audio_stream_unit_test.cpp` | 新增 case |
| UT-FAST-02 | process client callback loop/standby/release | `services/audio_service/test/unittest/client/audio_process_in_client_unit_test.cpp` | 新增 case |
| UT-FAST-03 | process server `ConfigProcessBuffer/InitRendererStream` | `services/audio_service/test/unittest/audio_process_in_server_unit_test.cpp` | 新增 case |
| UT-FAST-04 | endpoint key/PrepareDeviceBuffer/ZeroVolumeCheck | `services/audio_service/test/unittest/audio_endpoint_unit_test/src/audio_endpoint_plus_unit_test.cpp` | 新增 case |
| UT-FAST-05 | render/capture sink/source 异常值 | `frameworks/native/hdiadapter_new/test/unittest/sink/*.cpp`、`source/*.cpp` | 新增 case |
| UT-FAST-06 | policy fast/ultra fast 约束 | `services/audio_policy/test/unittest/...` | 新增 case |

### 5.2 集成脚本任务

| 子任务ID | 任务 | 建议形式 | 产出 |
| --- | --- | --- | --- |
| INT-01 | fast playback smoke | native example / gtest integration | 可运行脚本 |
| INT-02 | fast capture smoke | native example / gtest integration | 可运行脚本 |
| INT-03 | VoIP fast smoke | 场景化 integration | 可运行脚本 |
| INT-04 | ultra fast gating smoke | integration + 配置注入 | 可运行脚本 |
| INT-05 | format convert smoke | PCM/F32/S32 输入脚本 | 可运行脚本 |

### 5.3 手工执行任务

| 子任务ID | 任务 | 设备 | 产出 |
| --- | --- | --- | --- |
| MAN-01 | speaker/earpiece/ultra fast | 基础池 | 手工报告 |
| MAN-02 | Bluetooth A2DP/offload | 蓝牙池 | 手工报告 |
| MAN-03 | USB ARM / DP | 外设池 | 手工报告 |
| MAN-04 | loopback / wireless loopback | 特性池 | 手工报告 |
| MAN-05 | standby / release / 设备切换 | 基础池 + 蓝牙池 | 手工报告 |

## 6. 并发与设备切换专项任务

### 6.1 并发专项 backlog

| 任务ID | 场景 | 关键方法 | 用例 |
| --- | --- | --- | --- |
| CON-001 | fast 数量超限 | `CheckFastStreamOverLimitToNormal` | `POL-UT-009`、`STR-003/004` |
| CON-002 | callback loop release/join | `JoinCallbackLoop`、`Release` | `REG-RLS-001`、`STR-002` |
| CON-003 | state change callback 并发 | `GetFastStatus`、callback | `API-UT-005/006`、`STR-010` |
| CON-004 | inner capture 并发 | `EnableFastInnerCap`、dup path | `AEP-UT-018/019`、`STR-011` |
| CON-005 | standby 并发 | `KeepLoopRunning`、`CheckStandBy` | `REG-STB-002/003`、`STR-008` |

### 6.2 设备切换专项 backlog

| 任务ID | 场景 | 关键方法 | 用例 |
| --- | --- | --- | --- |
| DEV-001 | speaker <-> bluetooth | `GenerateEndpointKey`、`GetFlagForMmapStream` | `MAN-016`、`REG-BT-003` |
| DEV-002 | A2DP offload on/off | endpoint key + route rebuild | `MAN-006`、`REG-BT-002` |
| DEV-003 | USB ARM | `GenerateEndpointKey`、`GetFastSink` | `MAN-007`、`REG-USB-001` |
| DEV-004 | loopback started 前选设备 | `FastAudioRenderSink::Init`、policy 选择 | `MAN-009`、`REG-LP-001` |
| DEV-005 | default output device/skipForce | `SetDefaultOutputDevice` | `INT-PLAY-008` |

## 7. CI 接入顺序

| 顺序 | Job 名称建议 | 内容 |
| --- | --- | --- |
| 1 | `ll_smoke_ut` | `fast_audio_stream_unit_test`、`audio_process_in_client_unit_test`、`audio_process_in_server_unit_test`、`audio_endpoint_unit_test` |
| 2 | `ll_policy_ut` | `audio_pipe_selector_unit_test` + core service 相关 UT |
| 3 | `ll_integration_smoke` | `INT-PLAY-001`、`INT-CAP-001`、`INT-VOIP-001`、`INT-UF-001` |
| 4 | `ll_regression_core` | `REG-UF`、`REG-STB`、`REG-RLS`、`REG-CVT` |
| 5 | `ll_device_matrix` | Bluetooth / USB ARM / loopback |
| 6 | `ll_nightly_stress` | `STR-001~009` |

## 8. 第一周可落地版本

| 天数 | 目标 |
| --- | --- |
| Day1 | 补 `fast_audio_stream`、`audio_process_in_client`、`audio_process_in_server` P0 UT |
| Day2 | 补 `audio_endpoint`、HDI sink/source、policy P0 UT |
| Day3 | 建 `INT-PLAY-001`、`INT-CAP-001`、`INT-UF-001` smoke |
| Day4 | 跑 Bluetooth/USB ARM/loopback 手工 P0 |
| Day5 | 接 CI 的 `ll_smoke_ut` 和 `ll_policy_ut` |

## 9. 验收标准

| 验收项 | 标准 |
| --- | --- |
| 文档闭环 | 分析、测试、执行计划三份文档一致 |
| P0 UT | 全部落地且稳定通过 |
| P0 集成 | 至少 4 个 smoke 可在流水线执行 |
| 高风险手工场景 | Bluetooth、USB ARM、loopback、standby、release 至少各跑 1 轮 |
| 缺陷闭环 | 每个发现的缺陷可定位到层级与场景 |

## 10. 下一步直接动作

1. 先把 `P0-001 ~ P0-007` 变成开发任务。
2. 由测试开发创建 `ll_smoke_ut`、`ll_policy_ut` job。
3. 由系统测试组织 `MAN-005` 设备切换与并发专项执行。
4. 每个提交 touching 低时延核心文件时，必须关联至少一个 backlog 任务或回归用例。

