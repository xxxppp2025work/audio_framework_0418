# 修复 code-completion-workflow 中的 PR 提交流程问题

## 问题描述

原始的 `code-completion-workflow` 在创建 Pull Request 时存在逻辑错误：

- 直接向 origin（用户的 fork）创建 PR
- 应该从 origin 的特定分支向 upstream（原始仓库）创建 PR

## 修复内容

### 1. 更新 Step 3 - 获取仓库信息

- 添加获取 upstream 仓库信息的步骤
- 区分 origin（用户的 fork）和 upstream（原始仓库）
- 如果 upstream remote 不存在，需要先创建

### 2. 更新 Step 4 - 创建或链接 Issue

- 创建和验证 issue 时使用 upstream 仓库而非 origin

### 3. 更新 Step 7 - 创建 Pull Request

关键修改：
- `owner` 和 `repo` 使用 upstream 仓库信息
- `head` 参数改为 `"<origin-owner>:<current-branch>"` 格式
- 这样 PR 会从 origin 分支向 upstream 仓库提交

### 4. 更新 Step 8 - 获取 Pull Request 详情

- 获取 PR 详情时使用 upstream 仓库信息

### 5. 更新示例工作流

完整展示正确的 fork 工作流：
1. 代码推送到 origin
2. PR 从 origin 分支提交到 upstream 仓库

## 影响范围

文件：`.opencode/skills/code-completion-workflow/SKILL.md`

## 测试建议

使用修复后的 workflow 创建 PR 时，应该：
1. 成功推送到 origin 分支
2. 在 upstream 仓库中创建 PR
3. PR 的源分支显示为 `origin-owner:branch-name`
4. PR 的目标仓库为 upstream 仓库
