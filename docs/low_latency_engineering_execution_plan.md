# 低时延工程化测试执行计划

## 1. 目标

把 [low_latency_test_cases.md](D:\Audio\Master0412\multimedia_audio_framework\low_latency_test_cases.md) 里的测试设计落成可执行工程计划，重点覆盖：

1. 低时延并发
2. 设备切换
3. 路由回退与重建
4. standby / release / restore
5. Bluetooth / A2DP offload / USB ARM / loopback
6. ultra fast gating

## 2. 分工建议

| 工作流 | 负责角色 | 输出物 |
| --- | --- | --- |
| L1/L2 自动化 UT 补齐 | 框架开发 | 新 UT、mock、fuzz 增补 |
| 组件联调脚本 | 框架开发 + 测试开发 | 自动化集成脚本 |
| 手工设备场景 | 系统测试/音频专项测试 | 手工报告、问题单 |
| 性能与功耗 | 性能专项 | 时延、CPU、功耗报告 |
| CI 门禁建设 | CI/质量平台 | job、阈值、红线规则 |
| 回归基线维护 | 模块 owner | 每个需求/bugfix 对应回归用例 |

## 3. 设备池建议

| 池子 | 设备 |
| --- | --- |
| 基础池 | Speaker、MIC、Earpiece |
| 蓝牙池 | A2DP 耳机、SCO 设备 |
| 外设池 | USB Headset、USB ARM Headset、DP 设备 |
| 分布式池 | remote render/capture 设备 |
| 特性池 | NearLink、支持 haptics 的设备 |

## 4. 执行阶段

### 4.1 第一期：P0 门禁集

| 类别 | 必过项 |
| --- | --- |
| UT | fast 准入、endpoint key、ultra fast period、ahead-read、release/join、zero volume |
| 联调 | fast playback/capture、VoIP fast、ultra fast gating、A2DP offload、loopback |
| 手工 | standby 进出、设备切换、USB ARM、Bluetooth |
| 回归 | `REG-UF`、`REG-STB`、`REG-RLS`、`REG-BT`、`REG-LP`、`REG-CVT` |

### 4.2 第二期：P1 扩展集

| 类别 | 必过项 |
| --- | --- |
| API | fast status callback、mute hint、default output device |
| 特性 | static renderer、haptics sync、inner capture/dup |
| 权限 | background capture deny、remote mic indicator |
| 性能 | wakeup/jank/CPU/功耗 |

### 4.3 第三期：P2 设备扩展集

| 类别 | 必过项 |
| --- | --- |
| 分布式 | remote fast render/capture |
| DP | DP fast |
| 复杂场景 | 多设备、多流并发、车机/座舱 |

## 5. CI 门禁建议

### 5.1 Commit 级

| 门禁 | 规则 |
| --- | --- |
| build | 低时延相关 target 必须全量编过 |
| UT smoke | `fast_audio_stream_unit_test`、`audio_process_in_client_unit_test`、`audio_process_in_server_unit_test`、`audio_endpoint_unit_test` 必跑 |
| policy smoke | `audio_pipe_selector_unit_test` 必跑 |

### 5.2 MR 级

| 门禁 | 规则 |
| --- | --- |
| 全量 UT | 低时延 UT 套件全跑 |
| 集成测试 | `INT-PLAY-001`、`INT-CAP-001`、`INT-VOIP-001`、`INT-UF-001`、`INT-UF-003` |
| 回归集 | `REG-RLS-001`、`REG-STB-002`、`REG-BT-002`、`REG-LP-001`、`REG-CVT-003` |

### 5.3 发布前

| 门禁 | 规则 |
| --- | --- |
| 手工场景 | `MAN-001~018` 至少跑完 P0/P1 |
| 性能基线 | `PERF-001~012` 必出报告 |
| 压力测试 | `STR-001~009` 必出 soak 结果 |

## 6. 并发与设备切换专项

### 6.1 并发专项

| 专项 | 关键测试 |
| --- | --- |
| fast 数量限制 | `STR-003/004`、`POL-UT-009` |
| callback loop 并发 | `STR-002`、`REG-RLS-001` |
| status change 并发 | `API-UT-005/006`、`STR-010` |
| inner capture 并发 | `AEP-UT-018/019`、`STR-011` |
| policy concurrency | `SCN-010`、`STR-003/004` |

### 6.2 设备切换专项

| 专项 | 关键测试 |
| --- | --- |
| speaker <-> bluetooth | `MAN-016`、`STR-005/006`、`REG-BT-003` |
| bluetooth offload/non-offload | `MAN-006`、`REG-BT-002/003` |
| USB ARM 切换 | `MAN-007`、`REG-USB-001` |
| loopback started 前选设备 | `MAN-009`、`REG-LP-001` |
| default output device/skipForce | `INT-PLAY-008`、`APIC-UT-012` |

## 7. 指标门槛建议

| 指标 | 建议门槛 |
| --- | --- |
| 功能正确率 | P0 用例通过率 100% |
| P1 用例通过率 | >= 95% |
| 崩溃/死锁 | 0 |
| 残留 endpoint/process | 0 |
| zero volume 误触发 | 0 |
| ultra fast route 错误进入率 | 0 |
| fast 数量超限未回退 | 0 |

## 8. 缺陷归因模板

| 维度 | 可选值 |
| --- | --- |
| 分类 | 功能缺陷 / 并发缺陷 / 路由缺陷 / 性能缺陷 / 设备兼容缺陷 / DFX缺陷 |
| 层级 | Policy / Client / Process / Endpoint / HDI / API / AudioService |
| 场景 | fast / VoIP fast / ultra fast / loopback / Bluetooth / USB ARM / standby / restore |
| 严重性 | Blocker / Critical / Major / Minor |

## 9. 每次需求或 bugfix 的最小工程动作

| 变更类型 | 必做动作 |
| --- | --- |
| 新增低时延特性 | 更新 `low_latency_full_analysis.md`、补自动化用例、补至少 1 个手工场景 |
| 修复低时延 bug | 在 `low_latency_test_cases.md` 增加回归用例 |
| 改动并发/设备切换逻辑 | 必跑并发专项 + 设备切换专项 |
| 改动 ultra fast | 必跑 `REG-UF` + `INT-UF` |
| 改动 endpoint/process timing | 必跑 `standby/release/zero volume/perf` |

## 10. 建议下一步

1. 把 `P0 门禁集` 先映射成 CI job。
2. 由模块 owner 把第 6 节并发与设备切换专项认领到具体人。
3. 每个历史高风险方法至少绑定一个固定回归用例。
4. 后续需求和问题单不允许只改代码不改测试矩阵。

