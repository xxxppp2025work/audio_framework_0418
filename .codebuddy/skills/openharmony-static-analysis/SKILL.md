---
name: openharmony-static-analysis
description: >
  OpenHarmony 静态分析规则检查与代码检视 skill。当用户要求处理 OpenHarmony/CODEOWNERS 静态编译扫描告警、
  代码静态检视、或编写新代码时预防静态分析违规时使用此 skill。涵盖 G.CNS.02（魔法数字）、
  G.NAM.03（命名风格）、G.FMT.05（行宽）、G.FMT.17（空行）、G.FUD.05（函数大小）、
  G.EXP.22（除零风险）、WordsTool.5（术语规范）、WordsTool.100（品牌词）、
  DCO 签核、try-catch 限制、GN 构建依赖等规则。
---

# OpenHarmony 静态分析规则 Skill

## 用途

指导代码编写和检视时遵循 OpenHarmony 静态分析规则，避免常见的扫描告警。适用于：
- 处理 CI/CD 静态分析扫描失败
- 编写新代码时主动预防违规
- 代码检视时静态检查

## 使用方式

1. **编写代码时**：按以下核心规则清单自检，详见 `references/rules.md`
2. **处理扫描告警时**：根据告警规则 ID 查阅对应规则，按整改方案修复
3. **代码检视时**：逐项检查规则清单中的条目

## 核心规则速查清单

### 编码规范
- [ ] **G.CNS.02** 无魔法数字 → 使用 `constexpr` 命名常量（`FUZZ_`/`TEST_`/`ARG_COUNT_` 前缀）
- [ ] **G.NAM.03** 命名统一 → C API: `OH_模块_VerbNoun`；C++: PascalCase/CamelCase；常量: UPPER_SNAKE_CASE
- [ ] **G.EXP.22** 无除零风险 → 除法/取模前验证除数非零

### 格式规范
- [ ] **G.FMT.05** 行宽 ≤ 120 字符 → 在 `<<`、逗号、低优先级运算符后断行
- [ ] **G.FMT.17** 空行规范 → 禁止连续空行，`public:`/`private:` 后无空行

### 函数规范
- [ ] **G.FUD.05** 函数体 ≤ 50 行，圈复杂度 ≤ 20 → 拆分策略：按逻辑段落/switch case/参数解析分离

### 术语与品牌
- [ ] **WordsTool.5** "accessibility" → "assistive"（仅字符串，不修改枚举定义）
- [ ] **WordsTool.100** 避免 "Huawei" 品牌词（版权头豁免）

### 异常与错误处理
- [ ] **try-catch 限制** → 用手动字符验证 + 溢出检查替代 `std::stoi`/`std::stoull`
- [ ] **错误码优先** → 使用 `bool`/`int32_t` 返回值代替异常

### 提交规范
- [ ] **DCO** → 每个提交含 `Signed-off-by: Name <email>`，AI 辅助代码加 `Co-Authored-By`

### 构建配置
- [ ] **GN 依赖匹配** → `include_dirs`/`deps`/`external_deps` 与代码实际依赖一一对应

## 详细规则参考

所有规则的详细说明、违规示例、正确写法、拆分策略见 `references/rules.md`。
在处理具体告警时，加载该文件获取完整的整改方案。
