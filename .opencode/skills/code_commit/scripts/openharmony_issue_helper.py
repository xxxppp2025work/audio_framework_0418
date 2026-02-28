from typing import Optional, Dict, Any
import http.client
import json


def create_openharmony_issue(
    repo: str,
    title: str,
    body: str,
    labels: Optional[str] = None,
    access_token: str = "",
    host: str = "api.gitcode.com"
) -> Dict:
    """
    创建 OpenHarmony Issue
    
    Args:
        repo: 仓库名称
        title: Issue 标题
        body: Issue 内容
        labels: Issue 标签
        access_token: 访问令牌
        host: API 主机地址
    
    Returns:
        响应数据字典
    """
    conn = http.client.HTTPSConnection(host)
    
    payload: Dict[str, Any] = {
        "repo": repo,
        "title": title,
        "body": body,
    }
    
    if labels:
        payload["labels"] = labels
    
    headers = {
        'Content-Type': 'application/json',
        'Accept': 'application/json'
    }
    
    url = f"/api/v5/repos/openharmony/issues?access_token={access_token}"
    conn.request("POST", url, json.dumps(payload), headers)
    
    res = conn.getresponse()
    data = res.read()
    
    return json.loads(data.decode("utf-8"))
