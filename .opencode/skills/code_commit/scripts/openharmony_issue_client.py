import http.client
import json
from typing import Optional, List, Dict, Any, Union
from dataclasses import dataclass


@dataclass
class IssueConfig:
    """Issue 配置类"""
    repo: str
    title: str
    body: str
    labels: Optional[str] = None
    assignee: Optional[str] = None
    milestone: Optional[int] = None
    security_hole: Optional[str] = None
    template_path: Optional[str] = None
    issue_type: Optional[str] = None
    issue_severity: Optional[str] = None
    custom_fields: Optional[List[Dict]] = None


class OpenHarmonyIssueClient:
    """OpenHarmony Issue 客户端"""
    
    def __init__(self, access_token: str, host: str = "api.gitcode.com"):
        self.access_token = access_token
        self.host = host
        self.base_path = "/api/v5/repos/openharmony"
    
    def create_issue(self, config: IssueConfig) -> Dict:
        """创建 Issue"""
        conn = http.client.HTTPSConnection(self.host)
        
        payload: Dict[str, Any] = {
            "repo": config.repo,
            "title": config.title,
            "body": config.body,
        }
        
        if config.labels:
            payload["labels"] = config.labels
        if config.assignee:
            payload["assignee"] = config.assignee
        if config.milestone:
            payload["milestone"] = config.milestone
        if config.security_hole:
            payload["security_hole"] = config.security_hole
        if config.template_path:
            payload["template_path"] = config.template_path
        if config.issue_type:
            payload["issue_type"] = config.issue_type
        if config.issue_severity:
            payload["issue_severity"] = config.issue_severity
        if config.custom_fields:
            payload["custom_fields"] = config.custom_fields
        
        headers = {
            'Content-Type': 'application/json',
            'Accept': 'application/json'
        }
        
        url = f"{self.base_path}/issues?access_token={self.access_token}"
        conn.request("POST", url, json.dumps(payload), headers)
        
        res = conn.getresponse()
        data = res.read()
        
        return json.loads(data.decode("utf-8"))
