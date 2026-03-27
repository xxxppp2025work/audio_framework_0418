# OpenHarmony Audio Framework - Agent 指南

## 构建和测试命令

### 构建系统
- 使用 GN (Generate Ninja) 构建系统
- 主配置文件：`config.gni`
- 组件定义：`bundle.json`

### 测试命令
```bash
# 运行所有单元测试
./build.sh --product-name <product> --build-target audio_unit_test

# 运行所有模块测试
./build.sh --product-name <product> --build-target audio_module_test

# 运行所有模糊测试
./build.sh --product-name <product> --build-target audio_fuzz_test

# 运行基准测试
./build.sh --product-name <product> --build-target audio_benchmark_test

# 运行单个单元测试（示例）
./build.sh --product-name <product> --build-target volume_tools_unit_test
./build.sh --product-name <product> --build-target audio_renderer_unit_test
./build.sh --product-name <product> --build-target audio_capturer_unit_test

# 运行单个测试套件
./build.sh --product-name <product> --build-target audio_service_unit_test
./build.sh --product-name <product> --build-target audio_policy_unittest_packages
```

### 测试目标位置
- 单元测试：`test/BUILD.gn` 中的 `audio_unit_test` 组
- 模块测试：`test/BUILD.gn` 中的 `audio_module_test` 组
- 模糊测试：`test/BUILD.gn` 中的 `audio_fuzz_test` 组
- 基准测试：`test/BUILD.gn` 中的 `audio_benchmark_test` 组

## 代码风格指南

### 文件头和许可证
所有源文件必须包含 Apache 2.0 许可证头：
```cpp
/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
```

### 命名约定
- **类名**：PascalCase（如 `VolumeTools`, `AudioRenderer`）
- **方法名**：PascalCase（如 `GetVolDb`, `IsVolumeValid`, `Process`）
- **成员变量**：camelCase 或 snake_case（如 `volStart`, `dataLength`）
- **常量**：UPPER_SNAKE_CASE（如 `INT32_VOLUME_MIN`, `MAX_FRAME_SIZE`）
- **枚举值**：UPPER_SNAKE_CASE 或 PascalCase（如 `SAMPLE_S16LE`, `STREAM_MUSIC`）
- **文件名**：snake_case（如 `volume_tools.cpp`, `audio_renderer.h`）

### 命名空间
- 使用命名空间 `OHOS::AudioStandard`
- 在文件末尾关闭命名空间：
```cpp
} // namespace AudioStandard
} // namespace OHOS
```

### 导入顺序
1. 系统头文件（如 `<cmath>`, `<vector>`）
2. 项目头文件（如 `"volume_tools.h"`, `"audio_errors.h"`）
3. 按字母顺序排列

### 类型系统
- 使用 `int32_t`, `uint32_t`, `int64_t` 等固定宽度类型
- 使用 `size_t` 表示大小和索引
- 使用 `bool` 表示布尔值
- 使用 `float` 和 `double` 表示浮点数
- 使用枚举类型定义音频格式、采样率等

### 错误处理
- 返回 `int32_t` 表示操作结果（`SUCCESS` 或错误码）
- 使用 `ERR_INVALID_PARAM`, `ERR_ILLEGAL_STATE` 等预定义错误码
- 使用 `CHECK_AND_RETURN_LOG` 宏进行参数检查：
```cpp
CHECK_AND_RETURN_LOG(condition, "error message");
```
- 使用 `AUDIO_ERR_LOG`, `AUDIO_DEBUG_LOG`, `AUDIO_INFO_LOG` 进行日志记录

### 格式化
- 使用 4 空格缩进
- 使用大括号 `{}` 包裹所有代码块
- 在类定义中使用 `public:`, `private:`, `protected:`:` 标签
- 在 `switch` 语句中使用 `break`

### 注释
- 使用 `//` 进行单行注释
- 使用 `/* */` 进行多行注释
- 在复杂逻辑前添加注释说明
- 在公开接口前添加功能说明注释

### 内存管理
- 使用智能指针（`std::unique_ptr`, `std::shared_ptr`）管理资源
- 避免使用裸指针和手动内存管理
- 使用 `std::vector`, `std::string` 等标准容器

### 性能考虑
- 音频处理函数应避免动态内存分配
- 使用 `constexpr` 定义编译时常量
- 使用 `inline` 优化小型函数
- 使用 `static` 修饰工具类方法

### 日志记录
- 使用 `AUDIO_ERR_LOG` 记录错误信息
- 使用 `AUDIO_WARN_LOG` 记录警告信息
- 使用 `AUDIO_INFO_LOG` 记录一般信息
- 使用 `AUDIO_DEBUG_LOG` 记录调试信息
- 使用 `%{public}d`, `%{public}zu` 等格式化输出参数

### 特定模式
- 工具类使用静态方法（如 `VolumeTools::`）
- 使用 `Trace` 类进行性能追踪
- 使用 `RingBufferWrapper` 处理环形缓冲区
- 使用 `BufferDesc` 描述音频缓冲区

### 特性标志
- 使用 `config.gni` 中定义的特性标志控制功能
- 示例：`audio_framework_feature_low_latency`, `audio_framework_feature_audiosuite_support`
- 在 `BUILD.gn` 中使用条件编译

### 项目结构
- `frameworks/`：框架实现代码
  - `native/`：C++ 原生实现
  - `js/napi/`：JavaScript NAPI 接口
- `services/`：服务实现代码
  - `audio_service/`：音频服务
  - `audio_policy/`：音频策略服务
  - `audio_engine/`：音频引擎
  - `audio_suite/`：音频套件
- `interfaces/`：接口定义
  - `inner_api/`：内部 API
  - `kits/`：外部 API
- `test/`：测试代码
  - `unittest/`：单元测试
  - `moduletest/`：模块测试
  - `fuzztest/`：模糊测试
  - `benchmark/`：基准测试
- `plugins/`：插件代码
- `sa_profile/`：服务配置文件

### 最佳实践
- 在音频处理函数中验证参数有效性
- 使用边界检查防止缓冲区溢出
- 处理所有可能的错误情况
- 保持函数职责单一
- 避免在音频处理路径中使用阻塞操作
- 使用适当的采样率和格式转换