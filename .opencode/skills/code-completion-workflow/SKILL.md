---
name: code-completion-workflow
description: "Automated Git workflow for code completion with standardized commit messages, self-checklist, issue creation, and PR generation using GitCode MCP services. Use when Claude needs to commit completed code changes, push code to remote branch, create issues with proper tracking, generate pull requests linked to issues, and follow commit message template with Y/N/NA checklist for code standards"
---

# Code Completion Workflow

## Overview

Automate the complete Git workflow when code changes are complete, including standardized commits with self-checklists, issue tracking, and pull request generation using GitCode MCP services. This workflow follows the fork model where changes are pushed to your fork (origin) and then a PR is created from your fork to the upstream repository.

## Workflow

### Step 1: Review Code Changes

Check what files have been modified and ensure all changes are ready for commit.

```bash
git status
git diff
```

### Step 2: Fill Commit Template

Read the commit template from `commit_template.txt` in the skill directory and fill in the required fields:

- **IssueNo**: Issue number (leave empty if creating new issue)
- **Description**: Brief description of changes
- **静态扫描截图**: Static analysis screenshot reference
- **自检项**: Review each checklist item and mark as Y/N/NA
- **XTS Result**: XTS test results
- **TDD Result**: TDD test results
- **Fuzz Result**: Fuzz test results

The template file is located at: `.opencode/skills/code-completion-workflow/commit_template.txt`

**Important:** The template file is for local use only. It is listed in `.gitignore` and should NOT be committed to the repository. Only the filled content is used for the commit message.

### Step 3: Get Repository Information

Get the current repository information from git config:

```bash
git remote get-url origin
git remote get-url upstream
```

Parse the URLs to extract:
- **origin_owner** and **origin_repo** from origin URL (your fork)
- **upstream_owner** and **upstream_repo** from upstream URL (the original repository)

If upstream remote doesn't exist, create it first:
```bash
git remote add upstream <upstream-repo-url>
```

### Step 4: Create or Link Issue

If IssueNo is empty, create a new issue in the upstream repository using GitCode MCP:

```python
gitcode_create_issue(
    owner="<upstream-owner>",
    repo="<upstream-repo>",
    title="[Short Description]",
    body="[Detailed Description]"
)
```

Update IssueNo with the created issue number.

If IssueNo is provided, verify the issue exists using GitCode MCP:

```python
gitcode_get_issue(
    owner="<upstream-owner>",
    repo="<upstream-repo>",
    issue_number=<IssueNo>
)
```

### Step 5: Commit Changes

Stage all changes (except template file) and create commit with signature using the filled template:

```bash
# Stage changes (exclude template file from being committed)
git add .
git reset HEAD .opencode/skills/code-completion-workflow/commit_template.txt  # Exclude template

# Commit with template content
git commit -s -F <(cat .opencode/skills/code-completion-workflow/commit_template.txt)
```

The `-s` flag adds a "Signed-off-by" line at the end of the commit message, which is required for many open source projects.

**Important:** The template file itself should NOT be committed. Use `git reset HEAD` to exclude it from the staging area before committing.

### Step 6: Push to Remote

Push to the appropriate remote branch:

```bash
git push -u origin $(git branch --show-current)
```

If push fails, check branch naming and permissions.

### Step 7: Create Pull Request

Create PR from origin branch to upstream repository using GitCode MCP:

```python
gitcode_create_pull_request(
    owner="<upstream-owner>",
    repo="<upstream-repo>",
    title="[Issue#] [Short Description]",
    head="<origin-owner>:<current-branch>",
    base="<target-branch>",
    body="Closes #<IssueNo>"
)
```

Note:
- `owner` and `repo` should be the upstream repository (the original repository)
- `head` parameter should be in format `"<origin-owner>:<current-branch>"` to specify the branch from your fork
- `base` is the target branch in the upstream repository (usually "main" or "master")

### Step 8: Get Pull Request Details

After PR is created, get the PR details using GitCode MCP to retrieve bound issue and commit information:

```python
# Get PR details with issue and commit information
gitcode_get_pull_request(
    owner="<upstream-owner>",
    repo="<upstream-repo>",
    pull_number=<PR-number>
)
```

The response will include:
- **pull request details**: title, state, url, etc.
- **linked issues**: Issues referenced in the PR (via "Closes #<IssueNo>" in the body)
- **commit information**: Commits included in the PR with their hashes, messages, authors, and timestamps

### Step 9: Return PR URL and Details

Format and return the following information to the user:

```
Pull Request URL: <PR-URL>
PR Number: <PR-number>
Title: <PR-title>
State: <PR-state>
Target Branch: <base-branch>
Source Branch: <head-branch>

Linked Issue(s):
- Issue #<IssueNo>: <Issue-title>

Commit(s):
- <commit-hash>: <commit-message> (Author: <author>, Date: <date>)
```

## GitCode MCP Services

### Available Tools

**Repository Management:**
- `gitcode_list_repositories`: List user's repositories
- `gitcode_get_repository`: Get detailed repository information
- `gitcode_create_repository`: Create a new repository

**Branch Management:**
- `gitcode_list_branches`: List repository branches
- `gitcode_get_branch`: Get branch details
- `gitcode_create_branch`: Create a new branch

**Issue Management:**
- `gitcode_list_issues`: List repository issues
- `gitcode_get_issue`: Get issue details
- `gitcode_create_issue`: Create a new issue
- `gitcode_list_issue_comments`: List issue comments
- `gitcode_create_issue_comment`: Add comment to issue

**Pull Request Management:**
- `gitcode_list_pull_requests`: List repository pull requests
- `gitcode_get_pull_request`: Get PR details (includes linked issue and commit info)
- `gitcode_create_pull_request`: Create a new PR
- `gitcode_update_pull_request`: Update PR details
- `gitcode_merge_pull_request`: Merge a PR
- `gitcode_list_pull_request_comments`: List PR comments
- `gitcode_create_pull_request_comment`: Add comment to PR

**Search:**
- `gitcode_search_repositories`: Search repositories
- `gitcode_search_issues`: Search issues
- `gitcode_search_users`: Search users

## PR Response Format

When calling `gitcode_get_pull_request`, the response includes:

```json
{
  "number": 123,
  "title": "[Issue#45] Add new functionality",
  "state": "open",
  "url": "https://gitcode.example.com/owner/repo/pull/123",
  "html_url": "https://gitcode.example.com/owner/repo/pull/123",
  "head": {
    "ref": "feature/45-add-new-functionality",
    "sha": "abc123def456..."
  },
  "base": {
    "ref": "main",
    "sha": "def456ghi789..."
  },
  "body": "Closes #45",
  "commits": [
    {
      "sha": "abc123def456...",
      "message": "Add new functionality\n\n**IssueNo**: 45\n...",
      "author": {
        "name": "Author Name",
        "email": "author@example.com"
      },
      "date": "2026-02-07T10:00:00Z"
    }
  ],
  "merged": false,
  "mergeable": true
}
```

## Checklist Guidelines

When filling out the checklist:

- **Y**: Yes, the item was checked and passed
- **N**: No, the item was checked but did not pass (should fix before commit)
- **NA**: Not Applicable (item does not apply to current changes)

Review each item carefully before marking Y.

## Branch Naming

- Use descriptive branch names: `feature/issue-number-description`
- Example: `feature/123-add-new-functionality`
- Ensure branch names follow project conventions

## Example Complete Workflow

```python
# 1. Get repository info from git
origin_url = "https://gitcode.example.com/origin-user/repo.git"
upstream_url = "https://gitcode.example.com/upstream-org/repo.git"
origin_owner = "origin-user"
origin_repo = "repo"
upstream_owner = "upstream-org"
upstream_repo = "repo"

# 2. Create issue in upstream (if needed)
if not IssueNo:
    issue_response = gitcode_create_issue(
        owner=upstream_owner,
        repo=upstream_repo,
        title="Add new feature",
        body="Implement new feature functionality"
    )
    IssueNo = issue_response["number"]

# 3. Fill commit template
# Edit the template file with your information:
# .opencode/skills/code-completion-workflow/commit_template.txt
# Example filled content:
#
# **IssueNo**: 45
#
# **Description**:
# Implement new feature functionality
#
# **静态扫描截图**:
# [screenshot-reference]
#
# **通用规范自检：**
# | 自检项                                                       | 自检结果  |
# | ------------------------------------------------------------ | -------- |
# | 成员变量命名，统一采用xxxx_                                      |Y|
# | 换行优先使用4格缩进                                              |Y|
# | *和&运算符统一跟随之后的变量                                      |Y|
# | 避免使用未明确位宽的整型，选择使用int32_t, uint32_t等类型          |Y|
# | 时间常量命名加后缀_MS, _US等，按照用途命名而非值                   |NA|
#
# **安全编码自检：**
# | 自检项                                                          | 自检结果 |
# | -------------------------------------------------------------- | -------- |
# | 外部传入的指针使用前是否判空                                              |Y|
# | 外部传入数据，直接用于内存申请、数组长度、索引、循环条件前，必须进行合法性校验 |Y|
# | 成员或局部变量，尤其是指针、资源描述符、bool变量必须赋初值                   |Y|
# | 内存分配后必须判断是否成功                                                |Y|
# | 禁止打印内存地址、文件路径、设备名、MAC地址等敏感信息，如有需要，使用private修饰  |Y|
# | 有符号、无符号整数之间**运算、比较**，确保不会出现溢出、反转、除0            |Y|
# | 有无符号不允许混合计算，必须提前进行强转                                   |Y|
# | map\vector\list\set等对象存在多线程并发访问场景必须加锁                    |Y|
#
# **进程安全自检：**
# | 自检项                                                          | 自检结果 |
# | -------------------------------------------------------------- | -------- |
# | SA新增idl接口，需要根据功能控制可访问范围，通过权限、UID校验等方式校验       |NA|
# | SA新增idl接口，必须同时新增fuzz用例，并进行fuzz测试                        |NA|
# | 类反序列化结果用于内存申请、数组长度、循环条件前，必须进行合法性校验          |NA|
#
# **XTS Result**: PASSED
#
# **TDD Result**: PASSED
#
# **Fuzz Result**: PASSED

# 4. Stage and commit with signature using the template
git add .
git reset HEAD .opencode/skills/code-completion-workflow/commit_template.txt  # Exclude template from commit
git commit -s -F .opencode/skills/code-completion-workflow/commit_template.txt

# 5. Push to origin
git push -u origin $(git branch --show-current)

# 6. Create PR from origin to upstream
current_branch = "feature/45-add-new-feature"
pr_response = gitcode_create_pull_request(
    owner=upstream_owner,  # PR created in upstream repo
    repo=upstream_repo,
    title=f"#{IssueNo} Add new feature",
    head=f"{origin_owner}:{current_branch}",  # Branch from origin fork
    base="main",
    body=f"Closes #{IssueNo}"
)

# 7. Get PR details with linked issue and commits
pr_details = gitcode_get_pull_request(
    owner=upstream_owner,
    repo=upstream_repo,
    pull_number=pr_response["number"]
)

# 8. Return formatted response to user
```

## Resources

### commit_template.txt
Located in `.opencode/skills/code-completion-workflow/commit_template.txt`, contains the standard commit message template with all required fields and checklist items. Read this file when creating commits.

**Important:** The template file is listed in `.gitignore` and should NOT be committed to the repository. It's for local use only.

The template includes:
- Issue tracking fields (IssueNo, Description)
- Static analysis screenshot reference
- Code style checklist (通用规范自检)
- Security coding checklist (安全编码自检)
- Process safety checklist (进程安全自检)
- Test results (XTS Result, TDD Result, Fuzz Result)
