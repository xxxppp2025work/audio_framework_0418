# OpenHarmony Audio Framework - AGENTS Guide

## 仓库概述

这是 OpenHarmony `multimedia/audio_framework` 组件仓，负责音频播放、录制、音量/设备管理、路由策略、音频服务端、音频引擎，以及多种上层 API 封装。

- **组件名**: `@ohos/audio_framework`
- **子系统**: `multimedia`
- **构建系统**: `GN` + OpenHarmony `ohosar.gni` 宏
- **主要语言**: `C++20`, `C`, `GN`, `IDL`, `JavaScript/TypeScript`
- **测试框架**: `ohos_unittest`, `ohos_js_unittest`, `fuzztest`, `benchmark`

## 目录结构

```
multimedia_audio_framework/
├── frameworks/              # 框架层实现 (约814个文件)
│   ├── native/              # Native C++ API实现
│   │   ├── audiocapturer/    # 音频录制器
│   │   ├── audiorenderer/    # 音频播放器
│   │   ├── audiopolicy/      # 音频策略客户端
│   │   ├── audioeffect/      # 音频特效
│   │   ├── audioutils/       # 音频工具库
│   │   ├── audiodefinitions/  # 音频定义
│   │   ├── audioclock/       # 音频时钟
│   │   ├── audioschedule/     # 音频调度
│   │   ├── audioqosmanager/  # QoS管理
│   │   ├── audioinnercall/   # 内部调用
│   │   ├── audioadapter/      # 音频适配器
│   │   ├── hdiadapter_new/   # HDI适配器
│   │   ├── bluetoothclient/   # 蓝牙客户端
│   │   ├── ohaudio/         # OH Audio C API
│   │   ├── ohaudiosuite/     # OH Audio Suite
│   │   ├── opensles/         # OpenSLES支持
│   │   ├── toneplayer/       # 音调播放器
│   │   ├── playbackcapturer/  # 回放捕获
│   │   ├── offlineaudioeffect/# 离线音频特效
│   │   └── examples/        # 示例代码
│   ├── js/napi/             # JavaScript NAPI接口
│   │   ├── audiomanager/     # 音频管理器
│   │   ├── audiorenderer/   # 音频播放器
│   │   ├── audiocapturer/   # 音频录制器
│   │   ├── audioloopback/   # 音频回环
│   │   ├── asrcontroller/   # ASR控制器
│   │   └── common/          # 公共代码
│   ├── taihe/               # Taihe/IDL/ETS绑定
│   └── cj/                  # CJ语言绑定
├── services/               # 服务端实现 (约1276个文件)
│   ├── audio_policy/         # 音频策略服务 (约588个文件)
│   │   ├── server/
│   │   │   ├── domain/        # 核心域逻辑
│   │   │   │   ├── router/    # 路由策略
│   │   │   │   ├── device/    # 设备管理
│   │   │   │   ├── volume/    # 音量管理
│   │   │   │   ├── interrupt/  # 中断管理
│   │   │   │   ├── pipe/      # 管道管理
│   │   │   │   ├── session/   # 会话管理
│   │   │   │   ├── effect/    # 特效服务
│   │   │   │   ├── zone/      # 音频区域
│   │   │   │   ├── stream/    # 流管理
│   │   │   │   └── tone/      # 音调管理
│   │   │   ├── infra/         # 基础设施
│   │   │   │   ├── config/    # 配置解析
│   │   │   │   ├── ipc_proxy/ # IPC代理
│   │   │   │   ├── state_monitor/# 状态监控
│   │   │   │   ├── window/    # 窗口管理
│   │   │   │   ├── appclient/ # 应用客户端
│   │   │   │   └── datashare/ # 数据共享
│   │   │   └── service/       # 服务入口
│   │   ├── client/            # 客户端实现
│   │   ├── common/            # 公共代码
│   │   ├── idl/              # IDL接口定义
│   │   └── etc/              # 配置文件
│   ├── audio_service/        # 音频服务 (约699个文件)
│   │   ├── server/            # 服务端实现
│   │   ├── client/            # 客户端实现
│   │   ├── common/            # 公共代码
│   │   ├── idl/              # IDL接口定义
│   │   └── etc/              # 配置文件
│   ├── audio_engine/         # 音频引擎 (约168个文件)
│   │   ├── manager/           # 管理器
│   │   ├── node/              # 节点实现
│   │   ├── plugin/            # 插件
│   │   ├── buffer/            # 缓冲区管理
│   │   ├── monitor/           # 监控
│   │   ├── utils/             # 工具函数
│   │   └── simd/              # SIMD优化
│   └── audio_suite/          # 音频套件
│       ├── client/            # 客户端
│       └── test/             # 测试
├── interfaces/             # 接口定义 (约102个文件)
│   ├── inner_api/           # 内部API
│   │   └── native/
│   └── kits/               # 对外API
│       └── c/              # C API
├── test/                  # 测试代码 (约776个文件)
│   ├── fuzztest/           # 模糊测试
│   ├── moduletest/          # 模块测试
│   ├── demo/               # 示例应用
│   └── resource/           # 测试资源
├── sa_profile/            # SystemAbility配置
├── plugins/               # 构建辅助配置
├── figures/               # 架构图和文档图片
├── bundle.json             # 组件描述
├── config.gni             # 特性开关
└── README.md              # 仓库说明
```

## 技术栈

### 编程语言
- **C++20**: 核心服务使用（audio_service显式启用）
- **C**: 部分底层实现
- **GN**: 构建脚本语言
- **IDL**: 接口定义语言
- **JavaScript/TypeScript**: NAPI接口层

### 构建系统
- **GN**: 主要构建系统
- **OpenHarmony ohos.gni**: 构建宏和配置
- **CMake**: 仅在demo中使用

### 核心依赖库

#### 系统框架依赖
- `ipc`, `samgr`, `safwk` - IPC和系统能力
- `hilog`, `hisysevent`, `hitrace`, `hiview` - 日志和监控
- `eventhandler`, `ffrt` - 事件处理和框架运行时
- `power_manager`, `os_account` - 电源和账户管理
- `device_manager`, `bluetooth`, `usb_manager` - 设备管理

#### 音频相关依赖
- `pulseaudio` - PulseAudio支持
- `opensles` - OpenS ES支持
- `napi`, `libuv` - Node API和事件循环
- `media_foundation` - 媒体基础库
- `sonic` - 音频变速
- `cJSON`, `libxml2` - 配置解析

#### 开发工具依赖
- `bounds_checking_function` - 边界检查
- `access_token` - 访问控制
- `bundle_framework` - 包管理

## 构建系统

### 主要构建目标

#### bundle.json构建分组
```json
{
  "fwk_group": [
    "frameworks/js/napi:audio",              // JS NAPI接口
    "frameworks/cj:cj_multimedia_audio_ffi",   // CJ绑定
    "frameworks/native/ohaudio:ohaudio",        // OH Audio C API
    "frameworks/native/ohaudiosuite:ohaudiosuite", // OH Audio Suite
    "frameworks/native/opensles:opensles",      // OpenS ES
    "frameworks/taihe:audio_framework_taihe",   // Taihe绑定
    "services/audio_service:audio_sasdk"        // SA SDK
  ],
  "service_group": [
    "sa_profile:audio_service_sa_profile",        // SA配置
    "services/audio_service:audio_service_packages", // 音频服务
    "services/audio_policy:audio_policy_packages", // 策略服务
    "services/audio_suite:audio_suite_packages",  // 音频套件
    "frameworks/native/audioclock:audio_clock" // 音频时钟
  ]
}
```

### 核心库产物

#### audio_policy服务
- `audio_policy_service` - 策略服务主库
- `audio_policy_client` - 策略客户端
- `audio_foundation` - 基础库
- `audio_manager_client` - 管理器客户端
- `audio_setting_provider` - 设置提供者

#### audio_service服务
- `audio_common` - 公共库
- `audio_client` - 客户端库
- `audio_stream_client` - 流客户端
- `audio_policy_manager` - 策略管理器
- `audio_engine_manager` - 引擎管理器
- `audio_process_service` - 处理服务
- `audio_service` - 服务主库
- `audio_sasdk` - SA SDK

#### audio_engine服务
- `hpae_engine_manager` - HPAE引擎管理器
- `audio_engine_plugins` - 引擎插件
- `audio_engine_utils` - 引擎工具
- `audio_engine_node` - 引擎节点

### 特性开关

#### 启用的特性
```gni
audio_framework_feature_dtmf_tone = true           # DTMF音调
audio_framework_feature_opensl_es = true           # OpenS ES
audio_framework_feature_distributed_audio = true       # 分布式音频
audio_framework_feature_offline_effect = true        # 离线特效
audio_framework_feature_inner_capturer = true       # 内部捕获器
audio_framework_feature_low_latency = true           # 低延迟
audio_framework_feature_new_engine_flag = true       # 新引擎
audio_framework_feature_new_napi = true            # 新NAPI
sonic_enable = true                            # Sonic变速
```

#### 关闭的特性
```gni
audio_framework_feature_audiosuite_support = false    # Audio Suite
audio_framework_feature_multi_bus = false            # 多总线
audio_framework_feature_multi_zone = false           # 多区域
speex_enable = false                           # Speex编解码
```

## 测试方式

### 测试框架类型
- **ohos_unittest**: C++单元测试
- **ohos_js_unittest**: JavaScript单元测试
- **fuzztest**: 模糊测试
- **benchmark**: 性能测试
- **moduletest**: 模块测试

### 测试文件统计
- **总测试文件**: 约776个
- **C++/H文件总数**: 2215个
- **JS/TS文件**: 19个

### 主要测试分组

#### 单元测试 (audio_unit_test)
```gn
# 框架层测试
frameworks/js/napi/audiomanager/test/unittest/*          # JS管理器测试
frameworks/native/audiocapturer/test/unittest/*       # 录制器测试
frameworks/native/audiorenderer/test/unittest/*       # 播放器测试
frameworks/native/ohaudio/test/unittest/*            # OH Audio测试
frameworks/native/opensles/test/unittest/*           # OpenS ES测试

# 服务层测试
services/audio_engine/test/unittest/*                 # 引擎测试
services/audio_service/test/unittest/*               # 服务测试
services/audio_policy/test/unittest/*                # 策略测试
```

#### 模糊测试 (audio_fuzz_test)
```gn
# 策略模糊测试
fuzztest/audiopolicy_fuzzer/*                    # 约60+个策略模糊测试

# 服务模糊测试
fuzztest/audioserver_fuzzer/*                    # 服务模糊测试
fuzztest/audioservice_fuzzer/*
fuzztest/audiostream_fuzzer/*

# 引擎模糊测试
fuzztest/hpaeengine_fuzzer/*
fuzztest/hpaerenderermanager_fuzzer/*
```

#### 性能测试基准 (audio_benchmark_test)
```gn
frameworks/native/audiocapturer/test/benchmark
frameworks/native/audiorenderer/test/benchmark
frameworks/native/audiopolicy/test/benchmark
```

### 测试覆盖范围

#### audio_policy测试覆盖
- 路由策略测试
- 设备管理测试
- 音量管理测试
- 中断管理测试
- 配置解析测试
- 管道管理测试

#### audio_service测试覆盖
- 流处理测试
- 客户端测试
- 引擎适配测试
- 缓冲区管理测试
- 特效处理测试

#### audio_engine测试覆盖
- 节点测试
- 插件测试
- 管理器测试
- 缓冲区测试
- 信号处理测试

## 启动方式

### 在OpenHarmony完整源码树中

```bash
# 设置编译环境
hb set -p <product>

# 构建特定组件
hb build --target audio_policy_packages
hb build --target audio_service_packages
hb build --target audio_unit_test
```

### 使用GN/Ninja直接构建

```bash
# 生成构建文件
gn gen out/<product>

# 构建特定目标
ninja -C out/<product> audio_policy_packages
ninja -C out/<product> audio_service_packages
ninja -C out/<product> audio_unit_test
```

### 运行测试

```bash
# 单元测试
ninja -C out/<product> audio_policy_unittest_packages
ninja -C out/<product> audio_router_unittest_packages

# 模糊测试
ninja -C out/<product> audio_fuzz_test

# 性能测试
ninja -C out/<product> audio_benchmark_test
```

## 主要模块和组件

### 模块架构图
```
┌─────────────────────────────────────────────────────┐
│               应用层 (JS/TS/C)              │
│  (NAPI/CJ/Taihe bindings)                    │
└────────────────────┬────────────────────────────┘
                 │
┌────────────────────▼────────────────────────────┐
│            框架层 (Native API)             │
│  AudioRenderer, AudioCapturer, AudioManager    │
└────────────────────┬────────────────────────────┘
                 │
┌────────────────────▼────────────────────────────┐
│            客户端层 (IPC)                   │
│  audio_client, audio_policy_client,            │
│  audio_engine_manager                            │
└────────────────────┬────────────────────────────┘
                 │ IPC
┌────────────────────▼────────────────────────────┐
│            服务端层                            │
│  ┌────────────┬────────────┐               │
│  │audio_policy│audio_service│               │
│  └─────┬──────┴──────┬────┘               │
│        │             │                          │
│  ┌─────▼─────┐   ┌──▼──────────────┐      │
│  │router/device│   │audio_engine     │      │
│  └───────────┘   └─────────────────┘      │
└────────────────────┬────────────────────────────┘
                 │
┌────────────────────▼────────────────────────────┐
│          HDI层 (硬件接口)                   │
│  Audio HAL, Effect HAL                        │
└──────────────────────────────────────────────────┘
```

### 核心模块职责

#### audio_policy模块
**职责**: 音频策略和路由决策
- **设备管理**: 设备发现、状态管理、PnP支持
- **路由策略**: 多级路由链（默认、优先级、隐私、用户选择等）
- **音量管理**: 音量组、适配器管理、安全音量
- **中断管理**: 音频焦点、中断策略、独立模式
- **会话管理**: 音频会话生命周期
- **特效服务**: 空间化、协作服务
- **区域管理**: 多音频区域支持

#### audio_service模块
**职责**: 音频流处理和服务端执行
- **流管理**: 播放流、录制流、离线流
- **客户端管理**: IPC流、服务代理
- **引擎适配**: HPAE适配、PA适配、硬件解码适配
- **缓冲资源**: PCM缓冲、环形缓冲、静态缓冲
- **特效处理**: 音频特效链、离线特效
- **QoS管理**: 音频质量保证
- **DFX工具**: 性能监控、数据收集

#### audio_engine模块
**职责**: 音频处理引擎
- **节点系统**: 输入节点、输出节点、处理节点
- **插件系统**: 重采样、通道转换、特效处理
- **集群管理**: 源集群、处理集群、输出集群
- **缓冲管理**: PCM缓冲、共享缓冲
- **监控器**: 引擎状态监控、性能监控

#### frameworks模块
**职责**: 多语言API封装
- **Native API**: C++接口（AudioRenderer、Audiocapturer等）
- **OH Audio**: C API接口（NDK风格）
- **NAPI**: JavaScript接口
- **Taihe**: IDL/ETS绑定
- **CJ**: CJ语言绑定

## 关键数据流

### 音频播放流程
```
应用 → NAPI → AudioRenderer → audio_stream_client 
→ audio_service → audio_engine → HDI → 硬件
```

### 音频录制流程
```
硬件 → HDI → audio_engine → audio_service 
→ audio_stream_client → AudioCapturer → NAPI → 应用
```

### 策略决策流程
```
请求 → audio_policy_client → audio_policy_service 
→ router_chain → device_manager → 策略结果
```

## 代码统计总结

| 模块 | 文件数 | 主要语言 | 职责 |
|--------|----------|-----------|--------|
| audio_policy | 588 | C++ | 策略和路由 |
| audio_service | 699 | C++20 | 流处理和服务 |
| audio_engine | 168 | C++ | 音频引擎 |
| frameworks | 814 | C++/JS | API封装 |
| interfaces | 102 | C/C | 接口定义 |
| test | 776 | 多语言 | 测试代码 |
| **总计** | **~3,247** | | |

## 架构特点

1. **分层清晰**: 应用层→框架层→客户端层→服务层→HDI层
2. **模块化**: 策略、服务、引擎独立模块，职责明确
3. **多语言支持**: Native C++、C API、JavaScript、Taihe、CJ
4. **测试完善**: 单元测试、模糊测试、性能测试、模块测试
5. **特性丰富**: 分布式音频、低延迟、离线特效、空间化等
6. **配置灵活**: XML策略配置、特性开关、构建分组
7. **安全加固**: CFI、边界检查、访问控制、安全音量

## 贡献指南

### 开发流程

1. **修改前判断层级**
   - 改策略/设备路由: 优先看 `services/audio_policy`
   - 改流/服务端执行: 优先看 `services/audio_service`
   - 改底层处理图/算法节点: 优先看 `services/audio_engine`
   - 改应用侧 Native API: 优先看 `frameworks/native`
   - 改 JS 对外行为: 优先看 `frameworks/js/napi`

2. **检查特性开关**
   - 改代码前先确认目标是否受 `config.gni` 中的 feature gate 影响
   - 很多测试和源码会被特性开关控制

3. **遵循代码规范**
   - 成员变量命名统一采用 `xxx_` 后缀
   - 换行优先使用4格缩进
   - `*` 和 `&` 运算符统一跟随之后的变量
   - 避免使用未明确位宽的整型，选择使用 `int32_t`, `uint32_t` 等类型
   - 时间常量命名加后缀 `_MS`, `_US` 等

4. **安全编码要求**
   - 外部传入的指针使用前判空
   - 外部传入数据用于内存申请、数组长度、索引、循环条件前必须进行合法性校验
   - 成员或局部变量，尤其是指针、资源描述符、bool变量必须赋初值
   - 内存分配后必须判断是否成功
   - 禁止打印内存地址、文件路径、设备名、MAC地址等敏感信息
   - 有符号、无符号整数之间运算、比较确保不会出现溢出、反转、除0
   - 有无符号不允许混合计算，必须提前进行强转
   - map/vector/list/set等对象存在多线程并发访问场景必须加锁

5. **进程安全要求**
   - SA新增idl接口，需要根据功能控制可访问范围，通过权限、UID校验等方式校验
   - SA新增idl接口，必须同时新增fuzz用例，并进行fuzz测试
   - 类反序列化结果用于内存申请、数组长度、循环条件前必须进行合法性校验

### 测试策略

1. **改 parser/config 行为**: 补对应 `server/infra/config/parser/test`
2. **改 router 行为**: 补 `server/domain/router/test` 与 `services/audio_policy/test`
3. **改 device/pipe/session**: 先找对应 `domain/*/test`
4. **改 NAPI 行为**: 查 `frameworks/js/napi/*/test/unittest`
5. **改通用工具/底层组件**: 查 `frameworks/native/*/test/unittest` 或 `services/audio_service/test/unittest`

### 构建和测试

```bash
# 推荐的构建命令
ninja -C out/<product> audio_policy_packages
ninja -C out/<product> audio_service_packages
ninja -C out/<product> audio_unit_test

# 推荐的测试命令
ninja -C out/<product> audio_policy_unittest_packages
ninja -C out/<product> audio_router_unittest_packages
```

### Git提交规范

1. **提交前检查**
   - 运行静态扫描
   - 运行单元测试
   - 运行模糊测试（如有新增接口）
   - 填写 PR 模板

2. **提交信息格式**
   ```
   <type>(<scope>): <subject>
   
   <body>
   
   <footer>
   ```
   
   - type: feat, fix, docs, style, refactor, test, chore
   - scope: 模块名（如 audio_policy, audio_service, ohaudio 等）

3. **PR模板检查项**
   - 通用规范自检
   - 安全编码自检
   - 进程安全自检
   - XTS Result
   - TDD Result
   - Fuzz Result

## 关键文件导航

首次进入仓库时，优先看这些文件：

- `README.md` - 组件介绍与基础目录说明
- `bundle.json` - 组件依赖、构建分组、能力声明
- `config.gni` - 特性开关总表
- `test/BUILD.gn` - 全仓测试聚合入口
- `services/audio_policy/BUILD.gn` - 策略服务构建与依赖总表
- `services/audio_policy/server/domain/router/` - 路由策略实现
- `services/audio_service/BUILD.gn` - 音频服务核心库与客户端总表
- `services/audio_engine/BUILD.gn` - 音频引擎节点/插件/管理器总表
- `frameworks/js/napi/BUILD.gn` - JS NAPI 封装入口
- `frameworks/native/ohaudio/BUILD.gn` - C API/NDK 入口

## 联系方式

如有问题或需要帮助，请参考：

- `/help` - 获取使用帮助
- 提交 Issue - 报告问题
- 提交 PR - 贡献代码

---

**注意**: 本仓库不是独立应用工程，而是 OpenHarmony 大源码树中的一个组件目录。构建和测试需要在 OpenHarmony 完整源码树环境中执行。
