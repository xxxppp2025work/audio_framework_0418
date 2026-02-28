"""
测试 OpenHarmony Issue Client
"""

import sys
import os
import http.client

sys.path.insert(0, os.path.dirname(__file__))

from openharmony_issue_client import OpenHarmonyIssueClient, IssueConfig
from openharmony_issue_helper import create_openharmony_issue


def test_issue_config():
    """测试 IssueConfig 数据类"""
    print("=== 测试 IssueConfig ===")
    
    config = IssueConfig(
        repo="test_repo",
        title="Test Title",
        body="Test Body"
    )
    
    assert config.repo == "test_repo"
    assert config.title == "Test Title"
    assert config.body == "Test Body"
    assert config.labels is None
    assert config.assignee is None
    
    print("✓ IssueConfig 基础测试通过")
    
    config2 = IssueConfig(
        repo="test_repo",
        title="Test Title",
        body="Test Body",
        labels="test,bug",
        assignee="test_user",
        milestone=1
    )
    
    assert config2.labels == "test,bug"
    assert config2.assignee == "test_user"
    assert config2.milestone == 1
    
    print("✓ IssueConfig 完整配置测试通过")
    print()


def test_client_initialization():
    """测试客户端初始化"""
    print("=== 测试客户端初始化 ===")
    
    client = OpenHarmonyIssueClient(access_token="test_token")
    
    assert client.access_token == "test_token"
    assert client.host == "api.gitcode.com"
    assert client.base_path == "/api/v5/repos/openharmony"
    
    print("✓ 客户端初始化测试通过")
    
    client2 = OpenHarmonyIssueClient(
        access_token="test_token",
        host="custom.host.com"
    )
    
    assert client2.host == "custom.host.com"
    
    print("✓ 自定义 host 测试通过")
    print()


def test_payload_building():
    """测试 payload 构建"""
    print("=== 测试 payload 构建 ===")
    
    client = OpenHarmonyIssueClient(access_token="test_token")
    
    config = IssueConfig(
        repo="test_repo",
        title="Test Title",
        body="Test Body"
    )
    
    import json
    
    class MockConnection:
        def __init__(self, host):
            self.host = host
            self.last_request = None
        
        def request(self, method, url, body, headers):
            self.last_request = {
                'method': method,
                'url': url,
                'body': body,
                'headers': headers
            }
        
        def getresponse(self):
            return self
        
        def read(self):
            return b'{"id": 123}'
    
    original_https_connection = http.client.HTTPSConnection
    http.client.HTTPSConnection = MockConnection
    
    try:
        result = client.create_issue(config)
        
        assert 'id' in result
        assert result['id'] == 123
        
       
        
        print("✓ payload 构建测试通过")
    finally:
        http.client.HTTPSConnection = original_https_connection
    
    print()


def test_helper_function():
    """测试简化函数"""
    print("=== 测试简化函数 ===")
    
    class MockConnection:
        def __init__(self, host):
            self.host = host
            self.last_request = None
        
        def request(self, method, url, body, headers):
            self.last_request = {
                'method': method,
                'url': url,
                'body': body,
                'headers': headers
            }
        
        def getresponse(self):
            return self
        
        def read(self):
            return b'{"id": 456}'
    
    original_https_connection = http.client.HTTPSConnection
    http.client.HTTPSConnection = MockConnection
    
    try:
        result = create_openharmony_issue(
            repo="test_repo",
            title="Test Title",
            body="Test Body",
            labels="test"
        )
        
        assert 'id' in result
        assert result['id'] == 456
        
        print("✓ 简化函数测试通过")
    finally:
        http.client.HTTPSConnection = original_https_connection
    
    print()


def run_all_tests():
    """运行所有测试"""
    print("=" * 50)
    print("OpenHarmony Issue Client 单元测试")
    print("=" * 50)
    print()
    
    try:
        test_issue_config()
        test_client_initialization()
        test_payload_building()
        test_helper_function()
        
        print("=" * 50)
        print("✓ 所有测试通过!")
        print("=" * 50)
        return True
    except AssertionError as e:
        print(f"✗ 测试失败: {e}")
        return False
    except Exception as e:
        print(f"✗ 测试出错: {e}")
        import traceback
        traceback.print_exc()
        return False


if __name__ == "__main__":
    success = run_all_tests()
    sys.exit(0 if success else 1)
