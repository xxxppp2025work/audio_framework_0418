import http.client
import json
from typing import Optional, Dict, Any, List
from dataclasses import dataclass


@dataclass
class PRConfig:
    """Pull Request 配置类"""
    title: str
    head: str
    base: str
    body: str
    fork_path: str
    issue: Optional[str] = None
    assignee: Optional[str] = None
    labels: Optional[List[str]] = None
    milestone: Optional[int] = None
    draft: Optional[bool] = None


class OpenHarmonyPRClient:
    """OpenHarmony Pull Request 客户端"""
    
    def __init__(self, access_token: str, host: str = "api.gitcode.com"):
        self.access_token = access_token
        self.host = host
        self.base_path = "/api/v5/repos"
    
    def create_pr(self, config: PRConfig) -> Dict:
        """创建 Pull Request"""
        conn = http.client.HTTPSConnection(self.host)
        
        payload: Dict[str, Any] = {
            "title": config.title,
            "head": config.head,
            "base": config.base,
            "body": config.body,
        }
        
        if config.issue:
            payload["issue"] = config.issue
        if config.assignee:
            payload["assignee"] = config.assignee
        if config.labels:
            payload["labels"] = config.labels
        if config.milestone:
            payload["milestone"] = config.milestone
        if config.draft is not None:
            payload["draft"] = config.draft
        
        headers = {
            'Content-Type': 'application/json',
            'Accept': 'application/json'
        }
        
        url = f"{self.base_path}/{config.fork_path}/pulls?access_token={self.access_token}"
        conn.request("POST", url, json.dumps(payload), headers)
        
        res = conn.getresponse()
        data = res.read()
        
        return json.loads(data.decode("utf-8"))
