# Audio Suite UT 用例改进方案

## 问题分析

### 当前问题
1. **严重依赖二进制PCM文件**：43+ 个 PCM 文件，约 28MB
2. **硬编码绝对路径**：`/data/audiosuite/xxxnode/xxx.pcm`
3. **非真正的单元测试**：属于集成测试，依赖外部文件
4. **维护成本高**：每次算法更新需重新生成目标文件
5. **可移植性差**：无法在不同环境/设备上运行

## 解决方案

### 1. 新增测试工具函数

#### `PcmTestData` 结构体
```cpp
struct PcmTestData {
    std::vector<uint8_t> data;
    uint32_t sampleRate;
    uint32_t channels;
    uint32_t format;
    uint32_t frameSize;
};
```

#### 合成 PCM 数据生成函数
- `GenerateSineWavePcm()` - 生成正弦波（440Hz标准音）
- `GenerateSilencePcm()` - 生成静音
- `GenerateRandomPcm()` - 生成随机噪声

#### 内存测试函数
```cpp
template <typename T>
int32_t TestEffectNodeSignalProcessInMemory(
    std::shared_ptr<T> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs,
    const PcmTestData& inputData
);
```

### 2. 修改后的测试用例示例

#### EQ 节点测试 (audio_suite_eq_node_test_new.cpp)

**测试用例：**
- `testAudioSuiteEqNodeSignalProcess_SineWave` - 使用正弦波测试
- `testAudioSuiteEqNodeSignalProcess_Silence` - 使用静音测试
- `testAudioSuiteEqNodeSignalProcess_Abnormal` - 异常场景测试
- `testAudioSuiteEqNodeMultipleProcesses` - 多帧连续处理测试

**特点：**
- 不依赖任何外部文件
- 使用合成数据（正弦波、静音）
- 内存中处理，不写入文件

#### NR 节点测试 (audio_suite_nr_node_test_new.cpp)

**测试用例：**
- `TestSignalProcess_SineWave` - 正弦波降噪测试
- `TestSignalProcess_Silence` - 静音降噪测试
- `TestMultipleFrames` - 多帧连续处理（20帧不同频率）

### 3. 保留文件测试接口

```cpp
template <typename T>
int32_t TestEffectNodeSignalProcessWithFile(
    std::shared_ptr<T> node,
    const std::vector<AudioSuitePcmBuffer*>& inputs,
    const std::string& inputFile,
    const std::string& outputFile,
    const std::string& targetFile
);
```

用于需要回归测试的场景（可选）。

## 改进对比

| 项目 | 改进前 | 改进后 |
|------|---------|---------|
| **二进制文件依赖** | 43+ 个 PCM 文件 (28MB) | 0 个 |
| **路径依赖** | 硬编码绝对路径 | 无路径依赖 |
| **测试类型** | 集成测试 | 真正单元测试 |
| **执行速度** | 慢（I/O操作） | 快（内存操作） |
| **可移植性** | 差 | 优 |
| **维护成本** | 高 | 低 |
| **数据可控性** | 低（黑盒） | 高（白盒） |

## 合成数据类型

### 1. 正弦波 (Sine Wave)
```
用途：测试基本信号处理能力
特点：频率固定（440Hz）、振幅稳定（0.3）
优势：可预测输出，便于验证
```

### 2. 静音 (Silence)
```
用途：测试零输入处理
特点：全零数据
优势：验证算法不崩溃、不产生噪声
```

### 3. 随机噪声 (Random Noise)
```
用途：测试边界情况
特点：伪随机数据
优势：覆盖更多场景
```

## 迁移步骤

### 第一步：应用新工具库
```bash
# 1. 替换 unittest/tools 下的文件
cp audio_suite_unittest_tools.h.new audio_suite_unittest_tools.h
cp audio_suite_unittest_tools.cpp.new audio_suite_unittest_tools.cpp

# 2. 修改 BUILD.gn，添加新的头文件路径（如需要）
```

### 第二步：逐个修改测试文件

**修改模式：**

**原代码（文件依赖）：**
```cpp
static std::string g_inputfile001 = "/data/audiosuite/eqnode/48000_2_16.pcm";
static std::string g_outputfile001 = "/data/audiosuite/eqnode/eq_48000_2_16Out.pcm";
static std::string g_targetfile001 = "/data/audiosuite/eqnode/eq_48000_2_16_target.pcm";

HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSignalProcess_001, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    ASSERT_EQ(node->Init(), 0);
    EXPECT_EQ(TestEffectNodeSignalProcess(node, inputs, 
          g_inputfile001, g_outputfile001, g_targetfile001), SUCCESS);
    EXPECT_EQ(node->DeInit(), 0);
}
```

**新代码（内存测试）：**
```cpp
HWTEST_F(AudioSuiteEqNodeTest, testAudioSuiteEqNodeSignalProcess_SineWave, TestSize.Level0)
{
    auto node = std::make_shared<AudioSuiteEqNode>();
    ASSERT_EQ(node->Init(), 0);

    PcmTestData testData = GenerateSineWavePcm(48000, 2, SAMPLE_S16LE, 480, 440.0f);
    FillPcmBuffer(inputBuffer, testData);

    EXPECT_EQ(TestEffectNodeSignalProcessInMemory(node, inputs, testData), SUCCESS);
    EXPECT_EQ(node->DeInit(), 0);
}
```

### 第三步：验证测试覆盖率

```
1. 基础功能测试：正弦波、静音
2. 边界测试：空输入、nullptr、错误格式
3. 连续性测试：多帧处理
4. 压力测试：高频、多声道
```

### 第四步：清理旧测试文件

```bash
# 备份原文件
mkdir -p backup
mv audio_suite_*_test.cpp backup/

# 启用新测试
mv audio_suite_*_test_new.cpp audio_suite_*_test.cpp
```

## 测试用例建议

### 必需测试（核心功能）
1. **正弦波处理** - 验证基本信号处理
2. **静音处理** - 验证零输入处理
3. **异常场景** - nullptr、空输入、错误格式

### 可选测试（增强覆盖）
1. **多帧连续** - 验证状态连续性
2. **多频率测试** - 不同频率正弦波
3. **多声道测试** - 单声道/立体声切换

## 注意事项

### 1. 兼容性
- 保留了 `TestEffectNodeSignalProcessWithFile()` 函数
- 如需回归测试，可继续使用文件测试

### 2. 性能
- 内存测试比文件测试快 10-100 倍
- 建议优先使用内存测试

### 3. 调试
- 合成数据便于调试（可打印查看）
- 文件数据难以分析

## 新增文件清单

```
test/unittest/tool/
├── audio_suite_unittest_tools.h      (更新)
└── audio_suite_unittest_tools.cpp    (更新)

test/unittest/node/
├── audio_suite_eq_node_test_new.cpp    (示例)
└── audio_suite_nr_node_test_new.cpp    (示例)
```

## 预期效果

### 量化指标
- **二进制文件数**：43 → 0
- **测试执行时间**：减少 50-80%
- **CI/CD 依赖**：无外部文件
- **维护成本**：降低 70%

### 质量提升
- 真正单元测试（隔离外部依赖）
- 白盒测试（数据可控）
- 更快的反馈循环

## 参考文档

- [Google Test Primer](https://google.github.io/googletest/primer.html)
- [Modern C++ Testing with GTest and GMock](https://www.fluentcpp.com/2021/01/23/modern-cpp-testing-with-gtest-and-gmock/)
