---
name: code_commit
description: 自动创建gitcode仓库的PR，当接收到相关指令如：创建一个PR，或者当前修改没有提交进行第一次提交时，询问用户是否进行创建
---

# 注意事项
- 非必要不创建，除非用户同意创建否则不创建PR
- 遵循创建流程，先创建ISSURE然后将ISSUE绑定到PR之中

## References
脚本位于 `scripts/`

# 创建流程

## Step1.创建ISSUE

## 参数配置
1. access_token为 `assets/config.json`中的 "token"
2. repo地址为 `assets/config.json`中的 "repo"
3. title需要根据当此任务以及修改确认
4. body根据指定的labels选择`assets/ISSUE_TEMPLATE`中的指定模板，必须选择模板，不能自己生成，body中的内容需要进行填充，模板中的版本选择master
5. labels需要和模板匹配
6. 除非有特殊声明，否则默认选择feature-request.yaml作为模板。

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
- `body` (str): Issue 内容,Issue内容参考 `assets/ISSUE_TEMPLATE`,模板需要与`labels`匹配
- `labels` (str): Issue 标签，逗号分隔，默认为"Bug"

**可选参数:**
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

### 示例 2: 使用自定义字段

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

### 创建需求 Issue 的辅助函数

```python
def create_refactor_issue(summary: str, details: str):
    from openharmony_issue_helper import create_openharmony_issue
    
    return create_openharmony_issue(
        repo="multimedia_player_framework",
        title=f"Feature: {summary}",
        body=f"## Summary\n{summary}\n\n## Details\n{details}",
        labels="feature"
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

### 保存返回的ISSUE的URL和NUMBER

成功创建ISSUE后会返回如下字符串
```
{"id":3776200,"html_url":"https://gitcode.com/openharmony/multimedia_player_framework/issues/5619","number":"5619","state":"open","title":"test123","body":"shdi","user":{"avatar_url":"https://cdn-img.gitcode.com/ac/ca/ac42000127158c04ad8a2ab132565f72af83506f1522ed648bc90d8ee822ac70.jpg","html_url":"https://gitcode.com/suger_yeezy","id":"672e109e68f60c72a6d5c891","login":"suger_yeezy","name":"xxx"},"created_at":"2026-02-25T16:17:49+08:00","updated_at":"2026-02-25T16:17:49+08:00","finished_at":"","issue_state":"待办的","priority":0,"issue_type":"任务","issue_state_detail":{"title":"待办的","serial":0,"id":877565},"issue_type_detail":{"title":"任务","id":251717,"is_system":false},"issue_priority_detail":{"title":"无优先级","id":6}}
```
需要保存其中的"html_url"和"number"后续进行使用

## 运行示例

```bash
cd .opencode/skills/code_commit/scripts
python example_usage.py
```

## 依赖

- Python 3.6+
- http.client (标准库)
- json (标准库)
- typing (标准库)
- dataclasses (标准库，Python 3.7+)

## Step2.创建PR

## 参数配置
1. access_token为 `assets/config.json`中的 "token"
2. title需要根据当此任务以及修改确认
3. head中的username为 `assets/config.json`中的 "username"，分支为当前提交分支
4. body查看agent cpp_reviewer中是否存在final.txt。
    如果存在，则将其内容作为body，不再需要更新其中的自检结果
    如果不存在，则选择`assets/PR_TEMPLATE/PULL_REQUEST_TEMPLATE.zh-CN.md`并根据内容将模板中的自检结果更新。**通用规范自检：**字段必须根据本次修改进行填写自检结果，|Y/N/NA|必须选择其中一个进行填写
无论走上述的哪一个分支，其中body的**IssueNo**字段应该填写创建ISSUE中返回的ISSUE url.
5. fork_path为`assets/config.json`中的"fork_path"
6. base一般为"master"

### 方式 1: 使用简化函数（最简单）

```python
from openharmony_pr import create_openharmony_pr

result = create_openharmony_pr(
    title = "Fix: Memory leak in audio player",
    head = "username:fix-memory-leak",
    base = "master",
    body = "## Description\nFix memory leak in audio player destructor.",
    fork_path = "openharmony/multimedia_player_framework",
    issue = "123"，
    ccess_token = "your_token"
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
