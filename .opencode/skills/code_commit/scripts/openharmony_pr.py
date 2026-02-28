import http.client
import json
from typing import Optional, Dict, Any, List


def create_openharmony_pr(
    title: str,
    head: str,
    base: str,
    body: str,
    fork_path: str,
    issue: Optional[str] = None,
    access_token: str = "",
    host: str = "api.gitcode.com"
) -> Dict:
    """
    创建 OpenHarmony Pull Request
    
    Args:
        title: PR 标题
        head: 源分支（格式：username:branch）
        base: 目标分支
        body: PR 内容
        fork_path: 仓库路径（格式：owner/repo）
        issue: 关联的 Issue ID
        access_token: 访问令牌
        host: API 主机地址
    
    Returns:
        响应数据字典
    
    Example:
        result = create_openharmony_pr(
            title="Fix: Memory leak in audio player",
            head="username:fix-memory-leak",
            base="master",
            body="## Description\nFix memory leak in audio player destructor.",
            fork_path="openharmony/multimedia_player_framework",
            issue="123"
        )
    """
    conn = http.client.HTTPSConnection(host)
    
    payload: Dict[str, Any] = {
        "title": title,
        "head": head,
        "base": base,
        "body": body,
    }
    
    if issue:
        payload["issue"] = issue
    
    headers = {
        'Content-Type': 'application/json',
        'Accept': 'application/json'
    }
    
    url = f"/api/v5/repos/{fork_path}/pulls?access_token={access_token}"
    conn.request("POST", url, json.dumps(payload), headers)
    
    res = conn.getresponse()
    data = res.read()
    
    return json.loads(data.decode("utf-8"))
