---
name: git_env_preparer
description: 代码编写前的Git环境准备工具，自动处理未提交修改、同步远端代码并创建新分支
version: 1.0.0
author: Assistant
tags:
  - git
  - environment
  - workflow
  - branch-management
language: zh-CN
---

# Git环境准备工具

## 1. Skill概述
这是一个在开始编写代码前自动准备Git环境的工作流工具。它能够智能处理当前工作区的未提交修改，同步远端最新代码，并根据需求自动创建语义化的新分支，确保开发者始终在一个干净、最新的代码基础上开始工作。

## 2. 核心功能
*   **工作区状态检查**：自动检测是否存在未提交的修改
*   **自动暂存提交**：安全保存当前工作进度，避免代码丢失
*   **分支切换**：自动切换到master分支，支持强制切换
*   **代码同步**：双向同步远端仓库，保持代码最新
*   **智能分支命名**：根据需求描述自动生成语义化的分支名称

## 3. 前置条件
*   当前目录必须是一个有效的Git仓库
*   需要有Git命令行工具
*   需要有远端仓库的读写权限（gitcode 和 origin）

## 4. 工作流程

### 步骤1：检查并暂存未提交的修改
**目标**：确保工作区干净，避免代码丢失

**执行逻辑**：
1. 使用 `git status` 检查工作区状态
2. 如果存在未提交的修改（包括修改、新增、删除的文件）：
   - 执行 `git add .` 暂存所有修改
   - 执行 `git commit -sm "暂存提交"` 创建提交
3. 如果工作区干净，则跳过此步骤

**示例命令**：
git status
git add .
git commit -sm “暂存提交”


### 步骤2：切换到master分支
**目标**：回到主分支，准备拉取最新代码

**执行逻辑**：
1. 执行 `git checkout master` 尝试切换
2. 如果切换失败（例如有冲突）：
   - 执行 `git checkout -f master` 强制切换
   - 注意：强制切换会丢弃未提交的修改

**示例命令**：
git checkout master
如果失败
git checkout -f master


### 步骤3：同步远端代码
**目标**：更新本地代码到最新版本，并同步到远端

**执行逻辑**：
1. 执行 `git pull gitcode master` 拉取远端最新代码
2. 执行 `git push origin master` 推送到origin远端
3. 如果出现冲突，需要人工介入解决

**示例命令**：
git pull gitcode master
git push origin master


### 步骤4：创建新分支
**目标**：根据需求创建语义化的新分支

**执行逻辑**：
1. 分析用户提供的代码需求描述
2. 提取核心关键词，生成一个简短的英文单词作为分支名
3. 执行 `git checkout -b <分支名>` 创建并切换到新分支

**分支命名规则**：
- 使用小写英文单词
- 长度控制在3-15个字符
- 使用连字符分隔多个单词（如：user-login）
- 常见分支名示例：
  - feature/xxx：新功能开发
  - fix/xxx：问题修复
  - refactor/xxx：代码重构

**示例命令**：
git checkout -b feature-auth


### 步骤5：完成准备
**目标**：确认环境准备完成

**输出信息**：
- 当前分支名称
- 最新提交信息
- 工作区状态

## 5. 使用示例

### 示例1：正常流程（无未提交修改）
**输入需求**：实现用户登录功能

**执行过程**：
步骤1：检查工作区状态
$ git status
On branch dev
nothing to commit, working tree clean

步骤2：切换到master分支
$ git checkout master
Switched to branch ‘master’

步骤3：同步远端代码
$ git pull gitcode master
From gitcode:xxx/project

branch master -> FETCH_HEAD
Already up to date.
$ git push origin master
Everything up-to-date
步骤4：创建新分支
$ git checkout -b feature-login
Switched to a new branch ‘feature-login’

步骤5：准备完成
✓ 当前分支：feature-login
✓ 工作区状态：干净
✓ 可以开始编写代码


### 示例2：有未提交修改的情况
**输入需求**：修复内存泄漏问题

**执行过程**：
步骤1：检查工作区状态
$ git status
On branch dev
Changes not staged for commit:
modified: src/main.cpp

步骤1.1：暂存修改
$ git add .
$ git commit -sm “暂存提交”
[dev abc123] 暂存提交
1 file changed, 5 insertions(+)

步骤2：切换到master分支
$ git checkout master
Switched to branch ‘master’

步骤3：同步远端代码
$ git pull gitcode master
$ git push origin master

步骤4：创建新分支
$ git checkout -b fix-memory
Switched to a new branch ‘fix-memory’

步骤5：准备完成
✓ 当前分支：fix-memory
✓ 工作区状态：干净
✓ 可以开始编写代码


### 示例3：分支切换冲突处理
**输入需求**：重构代码结构

**执行过程**：
步骤1：检查并暂存修改
$ git status
$ git add .
$ git commit -sm “暂存提交”

步骤2：切换到master分支
$ git checkout master
error: Your local changes to the following files would be overwritten by checkout

步骤2.1：强制切换
$ git checkout -f master
Switched to branch ‘master’

步骤3：同步远端代码
$ git pull gitcode master
$ git push origin master

步骤4：创建新分支
$ git checkout -b refactor-code
Switched to a new branch ‘refactor-code’

步骤5：准备完成


## 6. 错误处理

### 常见错误及解决方案

| 错误场景 | 原因分析 | 解决方案 |
|---------|---------|---------|
| git pull失败 | 网络问题或远端仓库不可达 | 检查网络连接，重试或使用代理 |
| 合并冲突 | 本地与远端代码冲突 | 人工介入解决冲突后重新执行 |
| 权限不足 | 没有远端仓库写权限 | 检查SSH密钥或账号权限配置 |
| 分支名已存在 | 新分支名与现有分支重复 | 使用不同的分支名或删除旧分支 |

## 7. 注意事项

1. **数据安全**：
   - 强制切换分支会丢失未提交的修改
   - 建议在执行前确认重要修改已备份

2. **分支命名**：
   - 避免使用特殊字符
   - 遵循团队分支命名规范

3. **远端同步**：
   - 确保 gitcode 和 origin 两个远端已正确配置
   - 建议在执行前确认网络稳定

4. **工作区保护**：
   - 步骤1的自动提交确保代码不丢失
   - 提交信息为"暂存提交"，便于后续识别

## 8. 配置要求

### 必需的Git配置
确保以下Git远端已正确配置：

git remote -v
gitcode https://gitcode.com/xxx/project.git (fetch)
gitcode https://gitcode.com/xxx/project.git (push)
origin https://github.com/xxx/project.git (fetch)
origin https://github.com/xxx/project.git (push)


### 推荐的Git配置
git config --global user.name “Your Name”
git config --global user.email “your.email@example.com”
git config --global commit.template .gitmessage


## 9. 完整命令序列

以下是完整的命令执行序列（可直接复制使用）：

步骤1：检查并暂存修改
git status
if [ -n “$(git status --porcelain)” ]; then
git add .
git commit -sm “暂存提交”
fi

步骤2：切换到master分支
git checkout master || git checkout -f master

步骤3：同步远端代码
git pull gitcode master
git push origin master

步骤4：创建新分支（分支名根据需求动态生成）
git checkout -b <branch-name>

步骤5：确认状态
git status
git log -1
echo “Git环境准备完成！”


## 10. 执行清单

在开始编写代码前，请确认以下步骤已完成：

- [ ] 步骤1：检查并暂存未提交的修改
- [ ] 步骤2：成功切换到master分支
- [ ] 步骤3：成功同步远端最新代码
- [ ] 步骤4：成功创建并切换到新分支
- [ ] 步骤5：工作区状态干净，准备就绪

**完成以上步骤后，即可开始编写代码！**
