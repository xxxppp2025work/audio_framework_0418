# AGENTS.md

## 仓库定位

这是 OpenHarmony `multimedia/audio_framework` 组件仓，负责音频播放、录制、音量/设备管理、路由策略、音频服务端、音频引擎，以及多种上层 API 封装。

- 组件名: `@ohos/audio_framework`
- 子系统: `multimedia`
- 构建系统: `GN` + OpenHarmony `ohos.gni` 宏
- 主要语言: `C++`, `C`, `GN`
- 上层接口形态: Native C++, C API, JS NAPI, Taihe/ETS 绑定
- 测试形态: `ohos_unittest`, `ohos_js_unittest`, module test, fuzz test, benchmark

说明:
- 本仓库不是独立应用工程，更像 OpenHarmony 大源码树中的一个组件目录。
- 顶层没有独立 `CMakeLists.txt`；`CMake` 只出现在 `test/demo/audio_suite` 示例中。
- 常见构建/测试命令需要放在 OpenHarmony 完整源码树环境里执行；下面给出的 `hb/gn/ninja` 用法是基于仓内 `bundle.json`、`BUILD.gn` 和 OpenHarmony 约定整理的。

## 顶层目录速览

- `frameworks/`
  面向不同调用侧的框架层封装，含 `native/`、`js/napi/`、`taihe/`、`cj/`。
- `interfaces/`
  对外与内部头文件接口。`inner_api/native` 是服务和框架内部常用入口，`kits/c` 是 C API。
- `services/`
  服务端核心实现。包含 `audio_policy`、`audio_service`、`audio_engine`、`audio_suite`。
- `sa_profile/`
  SystemAbility 配置，例如音频服务、音频策略服务 profile。
- `test/`
  全仓测试聚合目录，含 unit/module/fuzz/benchmark 和 demo 资源。
- `plugins/`
  少量构建辅助配置。
- `bundle.json`
  OpenHarmony 组件描述、依赖、分组构建入口。
- `config.gni`
  特性开关总表。

按文件量粗看，当前代码主要集中在:
- `services/` 约 1276 个文件
- `frameworks/` 约 814 个文件
- `test/` 约 776 个文件
- `interfaces/` 约 102 个文件

## 技术栈与关键依赖

### 语言与构建

- `C++20` 已在部分核心库显式开启，例如 `services/audio_service/BUILD.gn`
- 构建宏大量使用:
  - `ohos_shared_library`
  - `audio_ohos_library`
  - `ohos_unittest`
  - `ohos_js_unittest`
  - `ohos_executable`
  - `group`

### 外部/系统依赖

从 `bundle.json` 与各 `BUILD.gn` 可见，核心依赖包括:

- `ipc`, `samgr`, `safwk`
- `hilog`, `hisysevent`, `hitrace`, `hiview`
- `eventhandler`, `ffrt`
- `pulseaudio`
- `opensles`
- `napi`, `libuv`
- `media_foundation`
- `device_manager`, `bluetooth`, `usb_manager`
- `power_manager`, `os_account`

### 特性开关

`config.gni` 是总开关入口。当前默认/常见状态里值得注意的有:

- 开启: `audio_framework_feature_dtmf_tone`
- 开启: `audio_framework_feature_opensl_es`
- 开启: `audio_framework_feature_distributed_audio`
- 开启: `audio_framework_feature_offline_effect`
- 开启: `audio_framework_feature_inner_capturer`
- 开启: `audio_framework_feature_low_latency`
- 开启: `audio_framework_feature_new_engine_flag`
- 开启: `audio_framework_feature_new_napi`
- 关闭: `audio_framework_feature_audiosuite_support`
- 关闭: `audio_framework_feature_multi_bus`
- 关闭: `audio_framework_feature_multi_zone`
- `speex_enable = false`

协作时要注意:
- 很多测试和源码会被 feature gate 控制，改代码前先确认目标是否受开关影响。
- `audio_suite` 代码存在，但默认构建是否进入产物取决于 `audio_framework_feature_audiosuite_support`。

## 模块边界

### 1. `services/audio_policy`

职责:
- 音频策略服务核心
- 设备管理、路由、会话、音量、打断、中断、焦点、策略解析
- 对当前你打开的 `router/` 目录来说，这里就是路由策略主战场

关键子域:
- `server/domain/router/`
  路由决策链，如 `default_router.cpp`、`public_priority_router.cpp`、`privacy_priority_router.cpp`、`user_select_router.cpp`
- `server/domain/device/`
  设备发现、状态、PnP、蓝牙、VA 等
- `server/domain/pipe/`
  pipe/offload/concurrency 等
- `server/domain/interrupt/`
  中断、standalone mode、电源状态监听
- `server/domain/volume/`
  音量与 adapter manager
- `server/infra/config/parser/`
  各类 XML/策略配置解析
- `client/`
  policy 侧 client/proxy/stub/service
- `test/`
  巨大的聚合单测入口

构建入口:
- 主分组: `services/audio_policy:audio_policy_packages`
- 大型单测聚合: `services/audio_policy/test:audio_policy_unittest_packages`
- 路由专项单测: `services/audio_policy/server/domain/router/test:audio_router_unittest_packages`

### 2. `services/audio_service`

职责:
- 音频服务端通用实现
- client/server 公共逻辑
- 音频流、buffer、dump、调度、process、server 端实现
- 与 `audio_policy`、`audio_engine` 一起组成音频服务核心

关键产物:
- `audio_common`
- `audio_client`
- `audio_policy_manager`
- `audio_engine_manager`
- `audio_service`

边界理解:
- `audio_policy` 更偏策略与路由
- `audio_service` 更偏流处理、客户端接入、服务端执行与通用设施

### 3. `services/audio_engine`

职责:
- HPAE/new engine 相关节点、buffer、plugin、monitor、manager
- 重采样、通道转换、各类 node 图执行

关键产物:
- `audio_engine_utils`
- `audio_engine_plugins`
- `audio_engine_node`
- `hpae_engine_manager`
- `audio_engine_monitor`

边界理解:
- 算法/节点/处理图重心在这里
- `audio_service` 会依赖它提供底层执行能力

### 4. `services/audio_suite`

职责:
- 音频编辑/特效/音频套件能力
- node、manager、pipeline、能力配置解析

注意:
- 代码完整，但默认是否构建取决于 `audio_framework_feature_audiosuite_support`
- `test/demo/audio_suite` 还带有 ArkTS/ETS 示例工程

### 5. `frameworks/native`

职责:
- Native C++/C 接口层封装
- 面向应用或其它系统模块的上层 API 实现

主要子模块:
- `audiocapturer`
- `audiorenderer`
- `audiopolicy`
- `ohaudio`
- `ohaudiosuite`
- `opensles`
- `audioutils`
- `audioeffect`
- `audioclock`
- `hdiadapter_new`

其中:
- `ohaudio` 是较明确的 C API/NDK 入口
- `audioutils` 是很多公共工具函数和解析能力的底座
- `audioadapter`/`hdiadapter_new` 负责更靠近底层适配的一层

### 6. `frameworks/js/napi`

职责:
- JS/ArkTS 对外 NAPI 包装层

关键产物:
- `frameworks/js/napi:audio`

子域:
- `audiomanager/`
- `audiorenderer/`
- `audiocapturer/`
- `audioloopback/`
- 回调桥接代码较多

### 7. `frameworks/taihe`

职责:
- Taihe/IDL/ETS 绑定层

线索:
- `frameworks/taihe/BUILD.gn` 引入了 ETS frontend 配置
- 存在 `idl/ohos.multimedia.audio.taihe`

### 8. `interfaces`

职责:
- 稳定的头文件边界

重点目录:
- `interfaces/inner_api/native/`
  内部 native API
- `interfaces/kits/c/`
  C 接口对外头文件

一般原则:
- 新增公开能力前，先判断该改动属于 inner API 还是 kits API
- 不要随意跨层直接 include 实现目录，优先复用这里的接口头

## 关键构建入口

### 来自 `bundle.json`

`bundle.json` 里的构建分组最值得记住:

- `fwk_group`
  - `//foundation/multimedia/audio_framework/frameworks/js/napi:audio`
  - `//foundation/multimedia/audio_framework/frameworks/cj:cj_multimedia_audio_ffi`
  - `//foundation/multimedia/audio_framework/frameworks/native/ohaudio:ohaudio`
  - `//foundation/multimedia/audio_framework/frameworks/native/ohaudiosuite:ohaudiosuite`
  - `//foundation/multimedia/audio_framework/frameworks/native/opensles:opensles`
  - `//foundation/multimedia/audio_framework/frameworks/taihe:audio_framework_taihe`
  - `//foundation/multimedia/audio_framework/services/audio_service:audio_sasdk`

- `service_group`
  - `//foundation/multimedia/audio_framework/sa_profile:audio_service_sa_profile`
  - `//foundation/multimedia/audio_framework/services/audio_service:audio_service_packages`
  - `//foundation/multimedia/audio_framework/services/audio_policy:audio_policy_packages`
  - `//foundation/multimedia/audio_framework/services/audio_suite:audio_suite_packages`
  - `//foundation/multimedia/audio_framework/frameworks/native/audioclock:audio_clock`

### 本仓测试聚合入口

- 全仓单测聚合: `test:audio_unit_test`
- 模块测试聚合: `test:audio_module_test`
- Fuzz 聚合: `test:audio_fuzz_test`
- Benchmark 聚合: `test:audio_benchmark_test`

常用专项:
- `services/audio_policy/test:audio_policy_unittest_packages`
- `services/audio_policy/server/domain/router/test:audio_router_unittest_packages`
- `services/audio_service/test/unittest:audio_service_unit_test`
- `services/audio_engine/test/unittest:audio_engine_unit_test`

## 启动、构建、测试命令

### 先说明边界

仓库内没有独立的一键脚本；以下命令分两类:

- 直接从仓库内文件可确认的目标名: 可靠
- `hb` / `gn` / `ninja` 的具体调用格式: 基于 OpenHarmony 常规工作流推断

### 在 OpenHarmony 全源码树中的推荐用法

如果当前仓库作为 `foundation/multimedia/audio_framework` 挂在完整源码树中，优先使用:

```bash
hb build --target audio_policy_packages
hb build --target audio_service_packages
hb build --target audio_unit_test
hb build --target audio_policy_unittest_packages
hb build --target audio_router_unittest_packages
hb build --target audio_fuzz_test
```

适用场景:
- 改服务代码后做组件级编译
- 只拉起当前组件测试目标

### 使用 GN/Ninja 的目标式构建

如果你已经有对应的 `out/<product>` 目录，也可以直接按目标编:

```bash
gn gen out/<product>
ninja -C out/<product> audio_policy_packages
ninja -C out/<product> audio_service_packages
ninja -C out/<product> audio_unit_test
ninja -C out/<product> audio_policy_unittest_packages
ninja -C out/<product> audio_router_unittest_packages
```

### 适合当前路由相关开发的最小命令集合

```bash
ninja -C out/<product> audio_policy_packages
ninja -C out/<product> audio_router_unittest_packages
```

如果只想覆盖 `audio_policy` 主单测聚合:

```bash
ninja -C out/<product> audio_policy_unittest_packages
```

### 运行测试

仓库里定义了大量 `ohos_unittest` / `ohos_js_unittest` 目标，但“运行命令”依赖设备侧测试框架与产物部署方式。仓库本身没有统一 `ctest`/`pytest` 风格入口。

通常做法是:

1. 在全量 OH 构建环境里先编出目标
2. 通过 OpenHarmony 测试框架或设备侧命令运行对应产物
3. 若只验证编译正确，可先做到目标级编译通过

当前仓库内可直接识别的测试组织方式:

- C++ 单测: `ohos_unittest`
- JS 单测: `ohos_js_unittest`
- 模块测试: `test/moduletest/audiopolicy`
- Fuzz: `test/fuzztest/**`
- Benchmark: `frameworks/native/*/test/benchmark`, `test:audio_benchmark_test`

## 关键文件导航

首次进入仓库时，优先看这些文件:

- `README.md`
  组件介绍与基础目录说明
- `bundle.json`
  组件依赖、构建分组、能力声明
- `config.gni`
  特性开关总表
- `test/BUILD.gn`
  全仓测试聚合入口
- `services/audio_policy/BUILD.gn`
  策略服务构建与依赖总表
- `services/audio_service/BUILD.gn`
  音频服务核心库与客户端总表
- `services/audio_engine/BUILD.gn`
  音频引擎节点/插件/管理器总表
- `frameworks/js/napi/BUILD.gn`
  JS NAPI 封装入口
- `frameworks/native/ohaudio/BUILD.gn`
  C API/NDK 入口

## 当前协作建议

### 修改前先判断你在哪一层

- 改策略/设备路由: 优先看 `services/audio_policy`
- 改流/服务端执行: 优先看 `services/audio_service`
- 改底层处理图/算法节点: 优先看 `services/audio_engine`
- 改应用侧 Native API: 优先看 `frameworks/native`
- 改 JS 对外行为: 优先看 `frameworks/js/napi`

### 对 `audio_policy/router` 的特别建议

当前路由逻辑分散在多个 router 与 router context 文件里，不建议只改单个 router 而不检查:

- `audio_router_center.cpp`
- `default_router.cpp`
- `public_priority_router.cpp`
- `privacy_priority_router.cpp`
- `stream_filter_router.cpp`
- `user_select_router.cpp`
- `pair_device_router.cpp`
- `audio_router_*strategy.cpp`

原因:
- 实际行为通常不是单点函数决定，而是路由链 + context + strategy 共同作用。

### 测试策略建议

- 改 parser/config 行为: 补对应 `server/infra/config/parser/test`
- 改 router 行为: 补 `server/domain/router/test` 与 `services/audio_policy/test`
- 改 device/pipe/session: 先找对应 `domain/*/test`
- 改 NAPI 行为: 查 `frameworks/js/napi/*/test/unittest`
- 改通用工具/底层组件: 查 `frameworks/native/*/test/unittest` 或 `services/audio_service/test/unittest`

## 当前仓库状态提醒

工作区不是干净的，当前已存在未提交修改:

- `services/audio_policy/server/domain/router/test/unittest/pair_device_router_unit_test/src/pair_device_router_unit_test.cpp`
- `services/audio_policy/server/domain/router/test/unittest/public_priority_router_unit_test/src/public_priority_router_unit_test.cpp`
- `services/audio_policy/test/unittest/audio_router_center_unit_test/src/default_router_unit_test.cpp`
- `services/audio_policy/test/unittest/privacy_priority_router_unit_test/src/privacy_priority_router_unit_test.cpp`
- `services/audio_policy/test/unittest/stream_filter_router_unit_test/src/stream_filter_router_unit_test.cpp`
- `services/audio_policy/test/unittest/user_select_router_unit_test/src/user_select_router_unit_test.cpp`

后续协作约定:
- 不要误回滚这些现有修改
- 如果新任务也涉及这些文件，先读清楚现状再叠加修改

## 建议的最小工作流

1. 看 `bundle.json`、目标模块 `BUILD.gn`、对应测试 `BUILD.gn`
2. 确认 feature flag 是否影响当前代码路径
3. 先改实现，再补最靠近的单测
4. 至少做目标级编译
5. 若涉及路由/策略链，补充跨 router 的回归检查

## 给后续 Agent 的一句话总结

这个仓库的核心不是单一播放器库，而是一整套 OpenHarmony 音频组件栈。做改动时先判断层级边界，再从对应 `BUILD.gn` 和测试聚合入口反推影响面，效率会高很多。
