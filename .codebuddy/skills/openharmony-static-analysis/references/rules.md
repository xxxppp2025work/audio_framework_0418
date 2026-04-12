# OpenHarmony 静态分析规则详细参考

## 1. G.CNS.02 — 禁止使用魔法数字

### 规则描述
代码中不得出现未经命名的字面常量（魔法数字）。所有有含义的数字常量必须定义为 `constexpr` 或 `const` 命名常量。

### 常见违规模式
```cpp
// ❌ 错误
if (argc == 2) { ... }
int32_t fd = -1;
uint8_t mode = data[0] % 7;
data[3 % size];
constexpr int32_t rate = 48000;
```

### 正确写法
```cpp
// ✅ 正确
constexpr size_t ARG_COUNT_TWO = 2;
if (argc == ARG_COUNT_TWO) { ... }

constexpr int32_t FUZZ_FD_INVALID = -1;
int32_t fd = FUZZ_FD_INVALID;

constexpr uint8_t FUZZ_MODE_COUNT = 7;
uint8_t mode = data[0] % FUZZ_MODE_COUNT;

constexpr size_t FUZZ_MIN_DATA_SIZE = sizeof(uint32_t);
data[FUZZ_MIN_DATA_SIZE - 1 % size];

constexpr int32_t FUZZ_DEFAULT_SAMPLING_RATE = 48000;
constexpr int32_t TEST_SAMPLING_RATE = 48000;
```

### 命名常量规范
- 常量名使用 `UPPER_SNAKE_CASE` 风格
- Fuzzer 测试常量前缀 `FUZZ_`（如 `FUZZ_MODE_PRINT_APP`、`FUZZ_FD_INVALID`）
- 单元测试常量前缀 `TEST_`（如 `TEST_SAMPLING_RATE`、`TEST_BUFFER_SIZE`）
- NAPI 回调参数计数常量前缀 `ARG_COUNT_`（如 `ARG_COUNT_TWO`）
- 功能码常量使用语义化命名（如 `CODE_CREATE_RENDERER`）
- 匿名命名空间中定义 `constexpr` 常量

### 豁免情况
- `0`、`1` 用于简单索引/循环不视为魔法数字
- `STDOUT_FILENO` 等系统定义宏不算魔法数字
- 已有系统/库定义的常量应优先使用（如 `SUCCESS`、`AUDIO_FLAG_NORMAL`）

---

## 2. G.NAM.03 — 使用统一的命名风格

### 规则描述
函数、变量、类型等必须遵循统一的命名规范。C++ 使用 CamelCase，C API 使用 `OH_Module_` 前缀 + PascalCase。

### 常见违规模式
```cpp
// ❌ 错误：C API 函数命名不一致
OH_AudioSuite_Result OH_AudioSuite_ShowInfo(...);  // 缺少 Engine 模块前缀
```

### 正确写法
```cpp
// ✅ 正确：与其他同模块函数命名一致
OH_AudioSuite_Result OH_AudioSuiteEngine_ShowInfo(...);
// 同模块其他函数：OH_AudioSuiteEngine_Create, OH_AudioSuiteEngine_Destroy
```

### 命名规范速查
| 类别 | 风格 | 示例 |
|------|------|------|
| C API 函数 | `OH_模块_VerbNoun` | `OH_AudioSuiteEngine_Create` |
| C++ 类/函数 | PascalCase / CamelCase | `ParseRendererOptions` |
| 常量 | UPPER_SNAKE_CASE | `FUZZ_DEFAULT_SAMPLING_RATE` |
| 成员变量 | 小写+下划线后缀 | `renderers_`、`capturers_` |
| 枚举值 | UPPER_SNAKE_CASE | `STREAM_USAGE_MUSIC` |

---

## 3. G.FMT.05 — 行宽不超过 120 字符

### 规则描述
每行代码宽度不得超过 120 字符。超长行必须拆分。

### 常见违规模式
```cpp
// ❌ 错误：超长行
std::cout << "    -usage: media(1)|voice_communication(2)|voice_assistant(3)|alarm(4)|voice_message(5)|ringtone(6)|notification(7)|accessibility(8)|system(9)|movie(10)|game(11)|audiobook(12)|navigation(13)|dtmf(14)|enforced_tone(15)|ultrasonic(16)|video_communication(17)" << std::endl;
```

### 正确写法
```cpp
// ✅ 正确：在合适的运算符处断行
std::cout << "    -usage: media(1)|voice_communication(2)|voice_assistant(3)|"
          << "alarm(4)|voice_message(5)|" << std::endl;
std::cout << "            ringtone(6)|notification(7)|assistive(8)|system(9)|movie(10)|game(11)|"
          << std::endl;
```

### 断行规范
- 字符串输出在 `<<` 运算符后断行
- 函数参数在逗号后断行，后续行缩进对齐
- 长表达式在低优先级运算符后断行

---

## 4. G.FMT.17 — 空行规范

### 规则描述
禁止连续空行、函数/类定义前后空行数量不当。

### 常见违规模式
```cpp
// ❌ 错误：连续空行
class AudioLoopback {
};


virtual ~AudioLoopback() {}

// ❌ 错误：访问限定符后多余空行
private:

    bool isRunning_;
```

### 正确写法
```cpp
// ✅ 正确：单空行分隔
class AudioLoopback {
};

virtual ~AudioLoopback() {}

// ✅ 正确：访问限定符后无多余空行
private:
    bool isRunning_;
```

### 空行规范
- 类/结构体定义前后各一个空行
- 函数定义之间一个空行
- 禁止连续两个以上空行
- `public:`/`private:`/`protected:` 后不加空行
- 右花括号 `}` 后不紧接空行再跟函数定义

---

## 5. G.FUD.05 — 函数体不超过 50 行

### 规则描述
单个函数体（不含签名和注释）不应超过 50 行。超长函数必须拆分为子函数。

### 常见违规模式
- `Marshalling()` 方法 63 行
- `Unmarshalling()` 方法 84 行
- `HandleCodeCommand()` 方法 96 行
- `HandleDebugCommand()` 方法 63 行
- Fuzzer 函数 50+ 行

### 拆分策略

**策略 1：按逻辑段落提取子函数**
```cpp
// ❌ 原始：84 行 Unmarshalling
bool AudioDebugInfo::Unmarshalling(Parcel &parcel) {
    // 读 stream params (10行)
    // 读 pipe info (10行)
    // 读 device info (20行)
    // 读 volume info (10行)
    // 读 capturer info (20行)
    // 错误处理 (14行)
}

// ✅ 拆分后
bool AudioDebugInfo::Unmarshalling(Parcel &parcel) {
    auto info = new AudioDebugInfo();
    if (!UnmarshallingStreamParams(parcel, *info) ||
        !UnmarshallingPipeInfo(parcel, *info) ||
        !UnmarshallingDeviceInfo(parcel, *info) ||
        !UnmarshallingVolumeInfo(parcel, *info) ||
        !UnmarshallingCapturerInfo(parcel, *info)) {
        delete info;
        return false;
    }
    // ...
}
```

**策略 2：按 switch case 提取子函数**
```cpp
// ❌ 原始：96 行 HandleCodeCommand 含多个 case 分支
bool AudioDebugMonitor::HandleCodeCommand(...) {
    switch (codeNum) {
        case 1: { /* 15行 */ }
        case 2: { /* 15行 */ }
        case 4: { /* 20行 */ }  // random renderer debug
        case 6: { /* 20行 */ }  // random capturer debug
        ...
    }
}

// ✅ 拆分后：主函数 + 辅助函数
bool AudioDebugMonitor::HandleCodeCommand(...) {
    switch (codeNum) {
        case CODE_CREATE_RENDERER: return CreateRenderer(emptyOpts);
        case CODE_CREATE_CAPTURER: return CreateCapturer(emptyOpts);
        case CODE_RANDOM_RENDERER_DEBUG: return HandleCodeRandomRendererDebug();
        case CODE_RANDOM_CAPTURER_DEBUG: return HandleCodeRandomCapturerDebug();
        ...
    }
}
```

**策略 3：参数解析与业务逻辑分离**
```cpp
// ❌ 原始：CreateRenderer 包含选项解析 + 创建逻辑
bool CreateRenderer(const std::map<std::string, std::string> &options) {
    // 解析选项 (30行)
    // 创建 renderer (20行)
}

// ✅ 拆分后
bool ParseRendererOptions(const std::map<std::string, std::string> &options,
    AudioRendererOptions &rendererOptions);  // 解析选项
bool CreateRenderer(const std::map<std::string, std::string> &options) {
    AudioRendererOptions rendererOptions = {...};
    if (!ParseRendererOptions(options, rendererOptions)) return false;
    // 创建逻辑 (20行)
}
```

### 圈复杂度要求
- 函数圈复杂度不超过 20
- switch 分支数过多时提取子函数
- 嵌套 if-else 超过 3 层时考虑提取

---

## 6. G.EXP.22 — 除零风险

### 规则描述
除法和取模运算前必须验证除数不为零。

### 常见违规模式
```cpp
// ❌ 错误：size 可能为 0
data[3 % size]
```

### 正确写法
```cpp
// ✅ 正确：先验证最小数据大小
constexpr size_t FUZZ_MIN_DATA_SIZE = sizeof(uint32_t);
if (data == nullptr || size < FUZZ_MIN_DATA_SIZE) {
    return;
}
// 此时 size >= 4，3 % size 安全
uint32_t fuzzKey = static_cast<uint32_t>(data[0]) |
    (static_cast<uint32_t>(data[3 % size]) << 24);
```

---

## 7. WordsTool.5 — 无障碍术语规范

### 规则描述
代码和文档中避免使用 "accessibility" 一词，替换为 "assistive" 以消除歧义。

### 常见违规模式
```cpp
// ❌ 错误
"STREAM_ACCESSIBILITY"
"STREAM_USAGE_ACCESSIBILITY"
"accessibility(8)"
```

### 正确写法
```cpp
// ✅ 正确
"STREAM_ASSISTIVE"
"STREAM_USAGE_ASSISTIVE"
"assistive(8)"
```

### 注意
- 仅修改用户可见的字符串输出和调试信息
- **不修改**枚举定义名称（如 `STREAM_USAGE_ACCESSIBILITY` 是 SDK 公共 API 枚举值，不可更改）
- **不修改**类型名（如 `STREAM_ACCESSIBILITY` 枚举值保持不变）

---

## 8. WordsTool.100 — 华为品牌词规范

### 规则描述
开源代码中避免使用华为品牌名称。版权声明中的 "Huawei Device Co., Ltd." 豁免。

### 处理方式
- 版权头 `Copyright (c) 2026 Huawei Device Co., Ltd.` 为豁免项
- 代码注释和文档中避免出现 "Huawei" 品牌
- 项目配置文件如 `project.xml` 中的品牌引用由专项处理

---

## 9. DCO (Developer Certificate of Origin) 签核规范

### 规则描述
每个 Git 提交必须包含 `Signed-off-by` 行，证明提交者有权提交该代码。

### 提交格式
```
<提交标题>

<提交描述>

Co-Authored-By: Agent <Agent@GLM-5.1>
Signed-off-by: JvgangBot <bot@beinto.cn>
```

### 注意事项
- `git commit` 必须添加 `-s` 参数或手动添加 `Signed-off-by` 行
- AI 辅助生成的代码需添加 `Co-Authored-By` 标注
- 签名邮箱必须与 Git 配置的 `user.email` 一致

---

## 10. try-catch 使用规范

### 规则描述
OpenHarmony 项目中限制使用 C++ 异常（try-catch），优先使用返回值和错误码进行错误处理。

### 常见违规模式
```cpp
// ❌ 错误：使用 try-catch 处理数值解析
bool ParseUInt32(const std::string &value, uint32_t &result) {
    try {
        const uint64_t temp = std::stoull(value);
        if (temp > std::numeric_limits<uint32_t>::max()) return false;
        result = static_cast<uint32_t>(temp);
        return true;
    } catch (...) {
        return false;
    }
}
```

### 正确写法
```cpp
// ✅ 正确：手动字符验证 + 溢出检查
bool ParseUInt32(const std::string &value, uint32_t &result) {
    if (value.empty()) return false;
    uint64_t temp = 0;
    for (size_t i = 0; i < value.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(value[i]))) return false;
        if (temp > (std::numeric_limits<uint64_t>::max() -
            static_cast<uint64_t>(value[i] - '0')) / 10) return false;
        temp = temp * 10 + static_cast<uint64_t>(value[i] - '0');
    }
    if (temp > std::numeric_limits<uint32_t>::max()) return false;
    result = static_cast<uint32_t>(temp);
    return true;
}
```

### 替代方案
- `std::stoi` / `std::stoull` → 手动逐字符解析 + `isdigit` + 溢出检查
- `std::stoi` 负数支持：手动处理 `-` 前缀 + 无符号解析 + 范围检查
- 其他异常场景：使用返回值（`bool`/`int32_t` 错误码）代替抛出异常

---

## 11. GN 构建配置依赖规范

### 规则描述
BUILD.gn 中的 `include_dirs`、`deps`、`external_deps` 必须与代码实际依赖匹配，不多不少。

### 常见违规
- `include_dirs` 包含代码未引用的目录（多余依赖）
- 代码 `#include` 了头文件但对应目录未在 `include_dirs` 中（缺失依赖）
- `deps` 缺失导致链接失败

### 检查方法
1. 提取源文件中所有 `#include "..."` 的自定义头文件
2. 确认每个头文件所在目录是否在 `include_dirs` 中
3. 确认 `include_dirs` 中每个目录是否有对应 `#include`
4. 确认 `deps` 中的库是否为代码使用的符号所在库
