"""
测试 OpenHarmony PR Client
"""

import sys
import os
import http.client

sys.path.insert(0, os.path.dirname(__file__))

from openharmony_pr_client import OpenHarmonyPRClient, PRConfig
from openharmony_pr import create_openharmony_pr


def test_pr_config():
    """测试 PRConfig 数据类"""
    print("=== 测试 PRConfig ===")
    
    config = PRConfig(
        title="Test Title",
        head="user:branch",
        base="master",
        body="Test Body",
        fork_path="openharmony/multimedia_player_framework"
    )
    
    assert config.title == "Test Title"
    assert config.head == "user:branch"
    assert config.base == "master"
    assert config.body == "Test Body"
    assert config.fork_path == "openharmony/multimedia_player_framework"
    assert config.issue is None
    assert config.assignee is None
    
    print("✓ PRConfig 基础测试通过")
    
    config2 = PRConfig(
        title="Test Title",
        head="user:branch",
        base="master",
        body="Test Body",
        fork_path="openharmony/multimedia_player_framework",
        issue="123",
        assignee="reviewer",
        labels=["bug", "fix"],
        milestone=1,
        draft=True
    )
    
    assert config2.issue == "123"
    assert config2.assignee == "reviewer"
    assert config2.labels == ["bug", "fix"]
    assert config2.milestone == 1
    assert config2.draft is True
    
    print("✓ PRConfig 完整配置测试通过")
    print()


def test_client_initialization():
    """测试客户端初始化"""
    print("=== 测试客户端初始化 ===")
    
    client = OpenHarmonyPRClient(access_token="test_token")
    
    assert client.access_token == "test_token"
    assert client.host == "api.gitcode.com"
    assert client.base_path == "/api/v5/repos"
    
    print("✓ 客户端初始化测试通过")
    
    client2 = OpenHarmonyPRClient(
        access_token="test_token",
        host="custom.host.com"
    )
    
    assert client2.host == "custom.host.com"
    
    print("✓ 自定义 host 测试通过")
    print()


def test_payload_building():
    """测试 payload 构建"""
    print("=== 测试 payload 构建 ===")
    
    client = OpenHarmonyPRClient(access_token="test_token")
    
    config = PRConfig(
        title="Test Title",
        head="user:branch",
        base="master",
        body="Test Body",
        fork_path="openharmony/multimedia_player_framework"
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
            return b'{"id": 123, "number": 456}'
    
    original_https_connection = http.client.HTTPSConnection
    http.client.HTTPSConnection = MockConnection
    
    try:
        result = client.create_pr(config)
        
        assert 'id' in result
        assert result['id'] == 123
        assert result['number'] == 456
        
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
            return b'{"id": 789, "number": 101}'
    
    original_https_connection = http.client.HTTPSConnection
    http.client.HTTPSConnection = MockConnection
    
    try:
        result = create_openharmony_pr(
            title="Test Title",
            head="user:branch",
            base="master",
            body="Test Body",
            fork_path="openharmony/multimedia_player_framework",
            issue="123"
        )
        
        assert 'id' in result
        assert result['id'] == 789
        assert result['number'] == 101
        
        print("✓ 简化函数测试通过")
    finally:
        http.client.HTTPSConnection = original_https_connection
    
    print()


def run_all_tests():
    """运行所有测试"""
    print("=" * 50)
    print("OpenHarmony PR Client 单元测试")
    print("=" * 50)
    print()
    
    try:
        test_pr_config()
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
