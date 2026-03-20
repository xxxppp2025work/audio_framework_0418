# AGENTS.md - 多媒体音频框架编码规范

## 项目概述
本项目是华为鸿蒙系统的多媒体音频框架，采用C++实现，遵循Apache 2.0许可证。

## 编码规范

### 1. 文件头注释
所有源文件必须包含以下Apache 2.0许可证头：

```cpp
/*
 * Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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

### 2. 命名规范

#### 2.1 类命名
- 使用大驼峰命名法（PascalCase）
- 示例：`AudioNode`, `AudioSuiteRingBuffer`, `AudioSuiteLibraryManager`

#### 2.2 方法命名
- 使用大驼峰命名法（PascalCase）
- 示例：`PushData()`, `GetData()`, `GetRestSpace()`, `Init()`, `DeInit()`

#### 2.3 变量命名
- 使用小驼峰命名法（camelCase）
- 成员变量以下划线结尾
- 示例：`audioNodeInfo_`, `outputData_`, `preNodes_`, `nodeType`, `nodeId`

#### 2.4 常量命名
- 使用全大写下划线分隔
- 示例：`MAX_CACHE`, `PREFIX`, `MIN_START_NODE_ID`, `LOG_TAG`

#### 2.5 命名空间
- 使用三级命名空间：`OHOS::AudioStandard::AudioSuite`
- 文件末尾使用注释结束命名空间：
```cpp
}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS
```

### 3. 代码格式

#### 3.1 缩进
- 使用4个空格缩进
- 不使用制表符（Tab）

#### 3.2 大括号风格
- 采用K&R风格：左大括号在同一行
```cpp
int32_t AudioNode::Init()
{
    return SUCCESS;
}
```

#### 3.3 函数声明
- 返回类型在单独一行
```cpp
virtual int32_t Init();
virtual int32_t DoProcess(uint32_t needDataLength) = 0;
```

### 4. 注释规范

#### 4.1 文件注释
- 每个文件开头必须包含许可证头
- 必要时添加文件功能说明

#### 4.2 类注释
- 类定义前添加功能说明注释

#### 4.3 方法注释
- 复杂方法前添加注释说明功能
- 关键逻辑添加行内注释
```cpp
// Connection management methods
void AudioNode::AddNextNode(const std::shared_ptr<AudioNode>& node)
{
    // ...
}
```

### 5. 错误处理

#### 5.1 返回值
- 使用`int32_t`作为函数返回类型
- 使用预定义的错误码：`SUCCESS`, `ERROR`, `ERR_INVALID_PARAM`, `ERR_INVALID_OPERATION`

#### 5.2 错误检查
- 使用`CHECK_AND_RETURN_RET_LOG`宏进行参数和状态检查
```cpp
CHECK_AND_RETURN_RET_LOG(data != nullptr, {}, "outputData is nullptr.");
CHECK_AND_RETURN_RET_LOG(outputData_.size() == formatConverters_.size(), {},
    "outputData size (%zu) != formatConverters size (%zu)", 
    outputData_.size(), formatConverters_.size());
```

#### 5.3 空指针检查
- 在使用指针前进行空指针检查
```cpp
if (!node) {
    return;
}
```

### 6. 日志规范

#### 6.1 日志宏
- 使用以下日志宏：
  - `AUDIO_ERR_LOG`：错误日志
  - `AUDIO_WARNING_LOG`：警告日志
  - `AUDIO_INFO_LOG`：信息日志
  - `AUDIO_DEBUG_LOG`：调试日志

#### 6.2 日志格式
- 使用鸿蒙系统日志格式化占位符：
  - `%{public}d`：整数
  - `%{public}u`：无符号整数
  - `%{public}s`：字符串
  - `%{private}s`：敏感字符串
  - `%{public}zu`：size_t类型
```cpp
AUDIO_ERR_LOG("WriteOutputData failed, data is nullptr");
AUDIO_ERR_LOG("AudioSuiteRingBuffer::PushData err:%{public}d, capacity_:%{public}u,"
    "tail_:%{public}u, size:%{public}u", err, capacity_, tail_, size);
```

#### 6.3 LOG_TAG定义
- 每个源文件定义LOG_TAG
```cpp
#ifndef LOG_TAG
#define LOG_TAG "AudioSuiteNode"
#endif
```

### 7. 内存管理

#### 7.1 智能指针
- 优先使用智能指针管理对象生命周期
- 使用`std::shared_ptr`管理共享对象
- 使用`std::unique_ptr`管理独占对象
- 使用`std::weak_ptr`避免循环引用
```cpp
std::vector<std::weak_ptr<AudioNode>> preNodes_;
std::vector<std::unique_ptr<AudioSuiteFormatConversion>> formatConverters_;
```

#### 7.2 enable_shared_from_this
- 需要返回自身shared_ptr的类继承`std::enable_shared_from_this`
```cpp
class AudioNode : public std::enable_shared_from_this<AudioNode> {
    std::shared_ptr<AudioNode> GetSharedInstance()
    {
        return shared_from_this();
    }
};
```

### 8. 线程安全

#### 8.1 互斥锁
- 使用`std::mutex`保护共享资源
- 使用`std::lock_guard`自动管理锁的生命周期
```cpp
inline static std::mutex nodeIdCounterMutex_;

uint32_t AudioNode::GenerateAudioNodeId()
{
    std::lock_guard<std::mutex> lock(nodeIdCounterMutex_);
    // ...
}
```

### 9. 常量和枚举

#### 9.1 constexpr常量
- 使用`constexpr`定义编译期常量
```cpp
static constexpr uint32_t MIN_START_NODE_ID = 100;
static constexpr uint32_t MAX_CACHE = std::numeric_limits<uint32_t>::max() - 1;
```

#### 9.2 静态成员
- 使用`inline static`定义静态成员变量（C++17特性）
```cpp
inline static std::mutex nodeIdCounterMutex_;
inline static uint32_t nodeIdCounter_ = MIN_START_NODE_ID;
```

### 10. 结构体和类设计

#### 10.1 访问修饰符顺序
- `public`
- `protected`
- `private`

#### 10.2 虚函数
- 使用`virtual`关键字声明虚函数
- 纯虚函数使用`= 0`
- 析构函数声明为虚函数
```cpp
virtual ~AudioNode()
{
    outputData_.clear();
    preNodeResult_.clear();
}
virtual int32_t DoProcess(uint32_t needDataLength) = 0;
```

### 11. 包含头文件

#### 11.1 包含顺序
1. 自身头文件（如果有）
2. 系统头文件
3. 项目内部头文件
```cpp
#include "audio_suite_node.h"
#include "audio_suite_log.h"
#include <algorithm>
```

#### 11.2 头文件保护
- 使用`#ifndef`宏定义防止重复包含
```cpp
#ifndef AUDIO_NODE_H
#define AUDIO_NODE_H
// ...
#endif
```

### 12. 代码组织

#### 12.1 目录结构
```
services/
├── audio_suite/
│   ├── client/
│   │   ├── node/
│   │   │   ├── include/  # 头文件
│   │   │   └── src/      # 源文件
│   │   └── utils/
│   │       ├── include/
│   │       └── src/
│   └── test/
│       └── unittest/
```

#### 12.2 文件命名
- 头文件：小写+下划线，`.h`扩展名
- 源文件：小写+下划线，`.cpp`扩展名
- 示例：`audio_suite_node.h`, `audio_suite_node.cpp`

### 13. 测试规范

#### 13.1 测试文件命名
- 单元测试文件：`<类名>_test.cpp`
- 示例：`audio_suite_node_test.cpp`

#### 13.2 测试断言
- 使用鸿蒙测试框架的断言宏
- 测试文件包含必要的资源文件

### 14. 性能考虑

#### 14.1 性能日志
- 使用性能日志宏记录关键操作耗时
```cpp
#include "audio_suite_perf.h"
```

#### 14.2 内存拷贝
- 使用安全的内存拷贝函数`memcpy_s`
- 检查返回值
```cpp
errno_t err = memcpy_s(buffer_.data() + tail_, capacity_ - tail_, byteData, firstChunk);
if (err != 0) {
    AUDIO_ERR_LOG("memcpy_s failed");
    return ERR_INVALID_OPERATION;
}
```

### 15. 代码审查要点

- [ ] 文件头许可证完整
- [ ] 命名符合规范
- [ ] 错误处理完善
- [ ] 日志使用正确格式
- [ ] 智能指针使用恰当
- [ ] 线程安全考虑
- [ ] 内存泄漏风险检查
- [ ] 代码格式统一
- [ ] 注释清晰准确

## 常用工具和命令

### 构建命令
```bash
# 编译项目
./build.sh --product-name <product> --build-target audio_framework

# 运行测试
./build.sh --product-name <product> --test-target audio_framework_test
```

### 代码检查
```bash
# 静态代码分析
cppcheck --enable=all services/

# 代码格式检查
clang-format -style=file -output-replacements-xml <file>
```

## 联系方式
如有编码规范相关问题，请联系项目维护者或查看CODEOWNERS文件。
