# OpenHarmony Issue & PR Client

用于创建 OpenHarmony 仓库 Issue 和 Pull Request 的 Python 客户端库。

## 文件说明

### Issue 相关
- `openharmony_issue_client.py` - Issue 客户端类封装（推荐）
- `openharmony_issue_elper.py` - Issue 简化函数接口
- `openharmony_issure.py` - 原始 Issue 脚本（保留兼容）

### PR 相关
- `openharmony_pr_client.py` - PR 客户端类封装（推荐）
- `openharmony_pr.py` - PR 简化函数接口（已优化）

### 示例和测试
- `example_usage.py` - Issue 使用示例
- `example_pr_usage.py` - PR 使用示例
- `test_issue_client.py` - Issue 单元测试
- `test_pr_client.py` - PR 单元测试

## 快速开始

### 方式 1: 使用简化函数（最简单）

```python
from openharmony_issue_helper import create_openharmony_issue

result = create_openharmony_issue(
    repo="multimedia_player_framework",
    title="Fix: Memory leak in audio player",
    body="## Problem\n\nMemory leak detected in audio player destructor.",
    labels="bug,fix"
)

print(f"Issue created: {result.get('id')}")
```

### 方式 2: 使用客户端类（更灵活）

```python
from openharmony_issue_client import OpenHarmonyIssueClient, IssueConfig

client = OpenHarmonyIssueClient(access_token="your_token")

config = IssueConfig(
    repo="multimedia_player_framework",
    title="Refactor: Optimize SystemSoundManager",
    body="## Summary\n- Introduce RAII pattern\n- Split large file into modules",
    labels="refactor,enhancement"
)

result = client.create_issue(config)
print(f"Issue created: {result.get('id')}")
```

## API 参考

### IssueConfig

Issue 配置数据类。

**必需参数:**
- `repo` (str): 仓库名称
- `title` (str): Issue 标题
- `body` (str): Issue 内容

**可选参数:**
- `labels` (str): Issue 标签，逗号分隔
- `assignee` (str): 指派给的用户
- `milestone` (int): 里程碑 ID
- `security_hole` (str): 安全漏洞信息
- `template_path` (str): 模板路径
- `issue_type` (str): Issue 类型
- `issue_severity` (str): Issue 严重程度
- `custom_fields` (List[Dict]): 自定义字段列表

### OpenHarmonyIssueClient

OpenHarmony Issue 客户端类。

**构造函数:**
```python
OpenHarmonyIssueClient(access_token: str, host: str = "api.gitcode.com")
```

**方法:**
```python
create_issue(config: IssueConfig) -> Dict
```

创建 Issue 并返回响应数据。

### create_openharmony_issue

创建 Issue 的简化函数。

```python
create_openharmony_issue(
    repo: str,
    title: str,
    body: str,
    labels: Optional[str] = None,
    access_token: str = "Dae_R_RxmjESxuQ4YtcqR5_n9d",
    host: str = "api.gitcode.com"
) -> Dict
```

## 使用示例

### 示例 1: 创建 Bug Issue

```python
from openharmony_issue_client import OpenHarmonyIssueClient, IssueConfig

client = OpenHarmonyIssueClient(access_token="your_token")

config = IssueConfig(
    repo="multimedia_player_framework",
    title="Fix: Memory leak in audio player",
    body="""## Problem
Memory leak detected in audio player destructor.

## Solution
- Use RAII pattern for resource management
- Ensure all resources are properly released

## Impact
This fix will prevent memory leaks in the audio player component.""",
    labels="bug,fix,critical",
    issue_type="bug",
    issue_severity="high"
)

result = client.create_issue(config)
```

### 示例 2: 创建重构 Issue

```python
from openharmony_issue_client import OpenHarmonyIssueClient, IssueConfig

client = OpenHarmonyIssueClient(access_token="your_token")

config = IssueConfig(
    repo="multimedia_player_framework",
    title="Refactor: Optimize SystemSoundManager",
    body="""## Summary
- Introduce RAII pattern
- Split large file into modules
- Improve code maintainability

## Details
This refactoring will improve the overall code quality and make it easier to maintain.""",
    labels="refactor,enhancement"
)

result = client.create_issue(config)
```

### 示例 3: 使用自定义字段

```python
from openharmony_issue_client import OpenHarmonyIssueClient, IssueConfig

client = OpenHarmonyIssueClient(access_token="your_token")

config = IssueConfig(
    repo="multimedia_player_framework",
    title="Feature: Add new audio format support",
    body="## Description\nAdd support for new audio format.",
    labels="feature,enhancement",
    custom_fields=[
        {
            "field_name": "priority",
            "field_values": ["high"]
        },
        {
            "field_name": "component",
            "field_values": ["audio_player"]
        }
    ]
)

result = client.create_issue(config)
```

## 在 Skill 中调用

### 创建重构 Issue 的辅助函数

```python
def create_refactor_issue(summary: str, details: str):
    from openharmony_issue_helper import create_openharmony_issue
    
    return create_openharmony_issue(
        repo="multimedia_player_framework",
        title=f"Refactor: {summary}",
        body=f"## Summary\n{summary}\n\n## Details\n{details}",
        labels="refactor"
    )
```

### 创建 Bug Issue 的辅助函数

```python
def create_bug_issue(title: str, problem: str, solution: str):
    from openharmony_issue_client import OpenHarmonyIssueClient, IssueConfig
    
    client = OpenHarmonyIssueClient(access_token="your_token")
    
    config = IssueConfig(
        repo="multimedia_player_framework",
        title=f"Fix: {title}",
        body=f"""## Problem\n{problem}\n\n## Solution\n{solution}""",
        labels="bug,fix",
        issue_type="bug"
    )
    
    return client.create_issue(config)
```

## 运行示例

```bash
cd .opencode/skills/code_commit/scripts
python example_usage.py
```

## Pull Request 使用

### 方式 1: 使用简化函数（最简单）

```python
from openharmony_pr import create_openharmony_pr

result = create_openharmony_pr(
    title="Fix: Memory leak in audio player",
    head="username:fix-memory-leak",
    base="master",
    body="## Description\nFix memory leak in audio player destructor.",
    fork_path="openharmony/multimedia_player_framework",
    issue="123"
)

print(f"PR created: {result.get('number')}")
```

### 方式 2: 使用客户端类（更灵活）

```python
from openharmony_pr_client import OpenHarmonyPRClient, PRConfig

client = OpenHarmonyPRClient(access_token="your_token")

config = PRConfig(
    title="Refactor: Optimize SystemSoundManager",
    head="username:refactor-system-sound-manager",
    base="master",
    body="## Summary\n- Introduce RAII pattern\n- Split large file into modules",
    fork_path="openharmony/multimedia_player_framework",
    issue="123",
    labels=["refactor", "enhancement"]
)

result = client.create_pr(config)
print(f"PR created: {result.get('number')}")
```

### PRConfig 参数说明

**必需参数:**
- `title` (str): PR 标题
- `head` (str): 源分支（格式：username:branch）
- `base` (str): 目标分支
- `body` (str): PR 内容
- `fork_path` (str): 仓库路径（格式：owner/repo）

**可选参数:**
- `issue` (str): 关联的 Issue ID
- `assignee` (str): 指派给的用户
- `labels` (List[str]): PR 标签列表
- `milestone` (int): 里程碑 ID
- `draft` (bool): 是否为 Draft PR

### PR 使用示例

#### 示例 1: 创建基础 PR

```python
from openharmony_pr import create_openharmony_pr

result = create_openharmony_pr(
    title="Fix: Memory leak in audio player",
    head="my_username:fix-memory-leak",
    base="master",
    body="""## Problem
Memory leak detected in audio player destructor.

## Solution
- Use RAII pattern for resource management
- Ensure all resources are properly released""",
    fork_path="openharmony/multimedia_player_framework"
)
```

#### 示例 2: 创建关联 Issue 的 PR

```python
from openharmony_pr_client import OpenHarmonyPRClient, PRConfig

client = OpenHarmonyPRClient(access_token="your_token)

config = PRConfig(
    title="Fix: Resolve null pointer issue",
    head="my_username:fix-null-pointer",
    base="master",
    body="## Description\nThis PR fixes the null pointer issue reported in #123.",
    fork_path="openharmony/multimedia_player_framework",
    issue="123"
)

result = client.create_pr(config)
```

#### 示例 3: 创建 Draft PR

```python
from openharmony_pr_client import OpenHarmonyPRClient, PRConfig

client = OpenHarmonyPRClient(access_token="your_token")

config = PRConfig(
    title="Feature: Add new audio format support",
    head="my_username:feature-new-format",
    base="master",
    body="## Description\nAdd support for new audio format.\n\n## Work in Progress\nThis PR is still under development.",
    fork_path="openharmony/multimedia_player_framework",
    draft=True
)

result = client.create_pr(config)
```

## 注意事项

1. **Access Token**: 请妥善保管 access_token，不要提交到代码仓库
2. **环境变量**: 建议从环境变量读取 access_token
3. **错误处理**: 实际使用时应添加适当的错误处理
4. **测试**: 在生产环境使用前，建议先在测试仓库验证
5. **PR 格式**: `head` 参数格式为 `username:branch`，表示从用户的 fork 分支创建 PR

## 依赖

- Python 3.6+
- http.client (标准库)
- json (标准库)
- typing (标准库)
- dataclasses (标准库，Python 3.7+)
