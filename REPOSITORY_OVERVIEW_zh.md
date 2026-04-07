# OpenHarmony `multimedia/audio_framework` 仓库基础介绍

## 1. 仓库定位

本仓库是 OpenHarmony 多媒体子系统中的音频组件仓，组件名为 `@ohos/audio_framework`，子系统为 `multimedia`。它不是一个独立 App，也不是单一播放器/录音器库，而是一整套音频能力栈，覆盖：

- 音频播放与录制
- 音量、静音、铃声模式、音频场景管理
- 音频设备发现、切换与路由策略
- 音频服务端、策略服务端与底层引擎
- Native C++、C API、JS NAPI、Taihe/ETS 等多种上层接口
- 单元测试、模块测试、Fuzz 测试与 Benchmark

从构建形态看，本仓库属于 OpenHarmony 大源码树中的一个组件目录，典型挂载路径是：

```text
foundation/multimedia/audio_framework
```

仓库以 `GN` 为主构建系统，通过 `ohos.gni` 中的宏组织产物，常见目标类型包括：

- `ohos_shared_library`
- `audio_ohos_library`
- `ohos_unittest`
- `ohos_js_unittest`
- `ohos_executable`
- `group`

因此，理解这个仓库最好的方式，不是把它看成“一个库”，而是把它看成“OpenHarmony 音频能力的平台级组件集合”。

## 2. 仓库解决什么问题

这个仓负责把应用侧音频需求一路落到系统服务与底层执行链路上。以“播放音乐”为例，典型路径会经过：

1. 应用或系统模块调用 Native / C / JS 接口。
2. 接口层把请求转换为音频框架对象与 IPC 调用。
3. `audio_policy` 决定设备、路由、音量、中断和场景策略。
4. `audio_service` 负责流、缓冲区、客户端接入、服务端控制与执行。
5. `audio_engine` 负责更底层的处理图、节点、重采样、混音或新引擎执行。
6. 最终通过 HDI、系统服务或相关适配层把数据送到实际设备。

同理，录音、回采、蓝牙 SCO、空间音频、低时延流、离线音效等能力，也都在这个仓内找到对应模块。

## 3. 顶层目录结构

仓库顶层主要目录如下：

```text
frameworks/
interfaces/
plugins/
sa_profile/
services/
test/
bundle.json
config.gni
README.md
```

各目录职责可以概括为：

### `frameworks/`

面向不同调用侧的框架封装层，承接应用或上层模块对音频能力的访问。

常见子目录：

- `frameworks/native/`
  Native C++ / C 接口实现，以及若干适配和工具模块。
- `frameworks/js/napi/`
  对外的 JS / ArkTS NAPI 封装。
- `frameworks/taihe/`
  Taihe / ETS 绑定层。
- `frameworks/cj/`
  FFI 相关入口。

### `interfaces/`

头文件与稳定接口边界所在位置，通常是判断“这个能力应该暴露到哪一层”的第一入口。

重点子目录：

- `interfaces/inner_api/native/`
  内部 Native API
- `interfaces/kits/c/`
  对外 C API / NDK 接口

### `services/`

仓库的服务端核心实现目录，是整个音频组件的主体。

重点模块：

- `services/audio_policy/`
- `services/audio_service/`
- `services/audio_engine/`
- `services/audio_suite/`

### `sa_profile/`

SystemAbility 配置文件所在目录，用于声明音频相关系统服务 profile。

### `test/`

全仓测试聚合目录，包含：

- 单元测试
- 模块测试
- fuzz 测试
- benchmark
- demo / 示例资源

## 4. 核心模块分层理解

### 4.1 `services/audio_policy`

这是策略与路由的大本营，主要负责：

- 音频设备发现与状态管理
- 音频路由决策
- 音量、铃声、场景、焦点与中断策略
- 空间音频、区域、多设备策略扩展
- 配置文件解析和策略装载

它的代码结构比较“领域化”，常见目录包括：

- `server/domain/router/`
  路由决策链
- `server/domain/device/`
  设备发现、连接状态、蓝牙、PnP、VA 等
- `server/domain/interrupt/`
  中断与音频焦点逻辑
- `server/domain/volume/`
  音量管理
- `server/domain/pipe/`
  pipe、offload、并发等
- `server/infra/config/parser/`
  XML/策略配置解析

从 `services/audio_policy/BUILD.gn` 可以看出，主服务产物是 `audio_policy_service`，同时配套安装多个 XML 与参数配置文件，例如：

- `audio_interrupt_policy_config.xml`
- `audio_strategy_router.xml`
- `audio_usage_strategy.xml`
- `audio_device_privacy.xml`
- `audio_volume_config.xml`
- `audio_policy_global_config.xml`
- `audio_converter_config.xml`

这说明 `audio_policy` 不只是代码逻辑，也强依赖配置驱动。

如果后续开发集中在路由逻辑，需要特别关注以下文件族是否共同参与行为：

- `audio_router_center.cpp`
- `default_router.cpp`
- `public_priority_router.cpp`
- `privacy_priority_router.cpp`
- `stream_filter_router.cpp`
- `user_select_router.cpp`
- `pair_device_router.cpp`
- `audio_router_*strategy.cpp`

### 4.2 `services/audio_service`

这是音频服务执行层与客户端接入层的核心，主要负责：

- 公共音频数据结构与通用处理
- client/server 侧音频流控制
- IPC 接口对接
- 缓冲区、调度、监控、dump、DFX
- renderer / capturer 的服务端实现
- 低时延、离线音效、工作组、资源服务等

从 `services/audio_service/BUILD.gn` 可以看到几个关键产物：

- `audio_common`
  公共工具、流监控、DFX、格式转换、音量工具、环形缓存等
- `audio_stream_client`
  流客户端
- `audio_policy_manager`
  策略相关 client manager
- `audio_engine_manager`
  引擎相关 client manager
- `audio_client`
  系统管理与路由等客户端封装
- `audio_process_service`
  服务端流处理和执行逻辑
- `audio_service`
  音频系统服务主体
- `audio_sasdk`
  SA SDK 相关能力

简单理解：

- `audio_policy` 偏“决策”
- `audio_service` 偏“执行”
- `audio_engine` 偏“底层处理图与节点能力”

### 4.3 `services/audio_engine`

这是底层引擎与 HPAE 新引擎相关能力所在位置，主要负责：

- PCM buffer 与处理过程
- 重采样、通道转换等插件
- 音频节点图
- renderer / capturer manager
- 引擎监控与底层运行控制

关键产物包括：

- `audio_engine_utils`
- `audio_engine_plugins`
- `audio_engine_node`
- `hpae_engine_manager`
- `audio_engine_monitor`

这部分更偏底层处理链路。如果问题涉及：

- 节点图执行
- 混音/处理节点
- 重采样
- 引擎调度
- HPAE manager

通常都要优先检查这里。

### 4.4 `services/audio_suite`

这是音频套件、编辑和特效相关模块。从仓库结构看它是完整子模块，但默认是否进入产物取决于特性开关 `audio_framework_feature_audiosuite_support`。

这意味着：

- 代码存在，不代表默认编译启用
- 开发这部分时必须先确认 feature gate
- 对应测试目标也会随特性开关变化

### 4.5 `frameworks/native`

这是 Native 侧接口和若干底层适配封装所在目录。

常见子模块包括：

- `audiocapturer/`
- `audiorenderer/`
- `audiopolicy/`
- `ohaudio/`
- `ohaudiosuite/`
- `opensles/`
- `audioutils/`
- `audioeffect/`
- `audioclock/`
- `hdiadapter_new/`

其中：

- `ohaudio/` 是非常重要的 C API / NDK 入口。
- `audiocapturer/`、`audiorenderer/` 是 Native 上层常用接口实现。
- `audioutils/` 是大量公共工具和基础能力所在目录。
- `hdiadapter_new/` 靠近底层设备与适配层。

从 `frameworks/native/ohaudio/BUILD.gn` 可以看出，`ohaudio` 这个共享库直接依赖 `audio_client`、`audio_engine_manager`、`audio_policy_manager`、`audio_stream_client` 以及 `audio_capturer`、`audio_renderer`，说明它本质上是对整个内部体系的 C 接口包装。

### 4.6 `frameworks/js/napi`

这是 JS / ArkTS 音频能力的 NAPI 封装层。

`frameworks/js/napi/BUILD.gn` 中的主产物是：

- `audio`

覆盖能力包括：

- `audiomanager`
- `audiorenderer`
- `audiocapturer`
- `audioloopback`
- `asrcontroller`
- 大量 callback 桥接实现

从源码结构上可以看到，它不是简单导出单个 API，而是把 Native 音频能力按 JS 侧对象模型重新包装了一遍。

### 4.7 `frameworks/taihe`

这是 Taihe / ETS 绑定层。虽然不像 `native` 和 `js/napi` 那样直观高频，但它是仓库对多语言上层形态支持的一部分。

### 4.8 `interfaces`

这是理解公开边界时必须先看的目录。

一般原则：

- 要扩展内部服务能力，优先考虑 `inner_api`
- 要扩展对外 C 接口，优先考虑 `kits/c`
- 不要优先从实现目录直接暴露头文件

这对长期可维护性很重要，因为它关系到“API 属于内部协议，还是对外稳定能力”。

## 5. 对外能力形态

从仓库结构和 `bundle.json` 看，当前仓库至少提供以下几类能力出口：

- Native C++ 接口
- C API / NDK 接口
- JS NAPI 接口
- Taihe / ETS 绑定
- SA SDK 接口
- OpenSL ES 相关封装

其中 `bundle.json` 的 `fwk_group` 直接列出了主要框架层构建目标：

- `frameworks/js/napi:audio`
- `frameworks/cj:cj_multimedia_audio_ffi`
- `frameworks/native/ohaudio:ohaudio`
- `frameworks/native/ohaudiosuite:ohaudiosuite`
- `frameworks/native/opensles:opensles`
- `frameworks/taihe:audio_framework_taihe`
- `services/audio_service:audio_sasdk`

这也是从“组件交付物”角度快速理解仓库最有用的一组入口。

## 6. 关键特性开关

仓库的总开关集中在 `config.gni`。这类组件的一个重要特点是：很多代码路径是否参与编译，不只由源码存在与否决定，还由 feature flag 决定。

结合当前 `config.gni`，一些值得优先关注的开关如下：

默认开启或通常为开启：

- `audio_framework_feature_dtmf_tone = true`
- `audio_framework_feature_opensl_es = true`
- `audio_framework_feature_distributed_audio = true`
- `audio_framework_feature_offline_effect = true`
- `audio_framework_feature_inner_capturer = true`
- `audio_framework_feature_low_latency = true`
- `audio_framework_feature_new_engine_flag = true`
- `audio_framework_feature_new_napi = true`
- `audio_framework_feature_support_os_account = true`
- `audio_framework_feature_hitrace_enable = true`

默认关闭或条件开启：

- `audio_framework_feature_audiosuite_support = false`
- `audio_framework_feature_multi_bus = false`
- `audio_framework_feature_multi_zone = false`
- `audio_framework_feature_input_independent_routing_rule = false`
- `audio_framework_feature_double_pnp_detect = false`
- `speex_enable = false`

还有一部分开关会根据 `global_parts_info` 是否存在某些组件而动态切换，例如：

- USB 音频
- distributed audio
- hitrace
- config policy
- input
- power manager
- device manager
- hiview
- call manager

因此，在本仓改代码时，一个很关键的习惯是：

1. 先确认目标功能受哪些开关控制。
2. 再确认默认产品形态是否真的会编译到那条路径。
3. 补测试时也要确认对应测试目标是否被同样的开关保护。

## 7. 构建组织方式

### 7.1 组件级构建分组

`bundle.json` 中最重要的构建分组有两类：

#### `fwk_group`

面向框架/接口交付物，主要是各种上层库。

#### `service_group`

面向服务端交付物，主要包括：

- `sa_profile:audio_service_sa_profile`
- `services/audio_service:audio_service_packages`
- `services/audio_policy:audio_policy_packages`
- `services/audio_suite:audio_suite_packages`
- `frameworks/native/audioclock:audio_clock`

### 7.2 常见构建命令

这个仓库本身不是独立的 CMake 工程，因此常用方式是在 OpenHarmony 完整源码树下执行 `hb` 或 `ninja`。

常见目标示例：

```bash
hb build --target audio_policy_packages
hb build --target audio_service_packages
hb build --target audio_unit_test
hb build --target audio_policy_unittest_packages
hb build --target audio_router_unittest_packages
hb build --target audio_fuzz_test
```

如果已经有对应产品输出目录，也可直接使用：

```bash
gn gen out/<product>
ninja -C out/<product> audio_policy_packages
ninja -C out/<product> audio_service_packages
ninja -C out/<product> audio_unit_test
ninja -C out/<product> audio_policy_unittest_packages
ninja -C out/<product> audio_router_unittest_packages
```

如果当前开发集中在路由相关模块，最小构建集合通常是：

```bash
ninja -C out/<product> audio_policy_packages
ninja -C out/<product> audio_router_unittest_packages
```

## 8. 测试体系

仓库测试入口主要集中在 `test/BUILD.gn`，目前可以明确看到四类聚合目标：

- `audio_unit_test`
- `audio_module_test`
- `audio_fuzz_test`
- `audio_benchmark_test`

### 8.1 单元测试

`audio_unit_test` 聚合了大量测试，覆盖：

- JS NAPI 单测
- Native 接口单测
- `audio_policy` 单测
- `audio_service` 单测
- `audio_engine` 单测
- `toneplayer`、`opensles`、`ohaudio` 等专项单测

### 8.2 模块测试

`audio_module_test` 当前主要依赖：

- `moduletest/audiopolicy:audio_policy_module_test`

### 8.3 Fuzz 测试

`audio_fuzz_test` 是非常大的聚合入口，覆盖：

- policy
- service
- engine
- effect
- stream
- bluetooth
- xml parser
- 各种 manager / stub / monitor / router / device 相关类

这说明本仓对鲁棒性和异常输入覆盖投入较高，尤其适合在修改高风险接口、解析器、manager 或服务端 IPC 逻辑后考虑 fuzz 影响面。

### 8.4 Benchmark

`audio_benchmark_test` 当前主要包含：

- `audiocapturer`
- `audiopolicy`
- `audiorenderer`

### 8.5 测试建议

按照改动类型，通常可以这样找测试：

- 改 parser / config：看 `server/infra/config/parser/test`
- 改 router：看 `server/domain/router/test` 与 `services/audio_policy/test`
- 改 device / pipe / session：优先找各自 `domain/*/test`
- 改 NAPI：看 `frameworks/js/napi/*/test/unittest`
- 改 Native 公共工具：看 `frameworks/native/*/test/unittest`
- 改 service / engine：看 `services/audio_service/test/unittest` 与 `services/audio_engine/test/unittest`

## 9. 外部依赖与系统协同

从 `bundle.json` 和几个主 `BUILD.gn` 可以看出，这个仓高度依赖 OpenHarmony 系统能力，典型依赖包括：

- `ipc`
- `samgr`
- `safwk`
- `hilog`
- `hisysevent`
- `hitrace`
- `hiview`
- `eventhandler`
- `ffrt`
- `pulseaudio`
- `opensles`
- `napi`
- `libuv`
- `media_foundation`
- `device_manager`
- `bluetooth`
- `usb_manager`
- `power_manager`
- `os_account`
- `call_manager`

这意味着它既是“音频组件”，也是一个和系统服务高度耦合的平台部件。

## 10. 阅读源码的推荐入口

第一次接手这个仓，建议优先读这些文件：

- `README.md`
- `bundle.json`
- `config.gni`
- `test/BUILD.gn`
- `services/audio_policy/BUILD.gn`
- `services/audio_service/BUILD.gn`
- `services/audio_engine/BUILD.gn`
- `frameworks/js/napi/BUILD.gn`
- `frameworks/native/ohaudio/BUILD.gn`

如果你的任务是某个具体子域，也可以按下面的方式定位：

- 改策略/设备/路由：先看 `services/audio_policy`
- 改流处理/服务端执行：先看 `services/audio_service`
- 改处理图/重采样/节点：先看 `services/audio_engine`
- 改 Native API：先看 `frameworks/native`
- 改 JS 行为：先看 `frameworks/js/napi`

## 11. 适合新同学的理解方式

如果把整个仓压缩成一句话，可以这样理解：

> 这是 OpenHarmony 音频能力的系统级组件仓，负责把上层播放、录制、设备和音量等需求，通过接口层、策略层、服务层和引擎层，最终落到可执行的音频链路上。

如果再细分成几个关键词，就是：

- `frameworks`：接口入口
- `interfaces`：头文件边界
- `audio_policy`：策略与路由
- `audio_service`：流与服务执行
- `audio_engine`：底层处理图与引擎
- `test`：测试聚合与质量保障

## 12. 协作和改动时的注意事项

在这个仓里开发，最容易踩坑的不是“代码写错”，而是“层级判断错”或“漏看 feature gate / 路由链 / 测试聚合”。

建议遵循以下最小工作流：

1. 先确认问题属于哪一层。
2. 先读对应模块 `BUILD.gn`，再读关键目录和接口头。
3. 确认 feature flag 是否影响目标代码路径。
4. 改实现后补最近的单测或专项测试。
5. 至少做目标级编译验证。
6. 如果改的是策略链或路由链，不要只看一个 router。

另外，当前仓的路由相关测试文件已经存在未提交改动时，协作中应避免误回滚用户已有修改。

## 13. 总结

`multimedia/audio_framework` 不是单点音频库，而是一个覆盖接口、策略、服务、引擎和测试体系的完整平台组件。它的复杂性主要来自三件事：

- 分层多
- feature gate 多
- 与系统服务耦合深

理解这个仓的关键不是一次读完所有代码，而是先抓住模块边界、构建入口和测试入口，再围绕具体问题逐层深入。只要先判断清楚“改动属于哪一层、受哪些开关控制、应补哪类测试”，后续开发效率会高很多。
