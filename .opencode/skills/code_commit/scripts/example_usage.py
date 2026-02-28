"""
OpenHarmony Issue Client 使用示例
"""

import sys
import os

sys.path.insert(0, os.path.dirname(__file__))

from openharmony_issue_client import OpenHarmonyIssueClient, IssueConfig
from openharmony_issue_helper import create_openharmony_issue


def example_1_basic_usage():
    """示例1: 基础使用 - 使用简化函数"""
    print("=== 示例1: 基础使用 ===")
    
    result = create_openharmony_issue(
        repo="multimedia_player_framework",
        title="Test: Basic issue creation",
        body="This is a test issue created using the helper function.",
        labels="test"
    )
    
    print(f"Result: {result}")
    print()


def example_2_client_usage():
    """示例2: 使用客户端类"""
    print("=== 示例2: 使用客户端类 ===")
    
    client = OpenHarmonyIssueClient(access_token="Dae_RxmjESxuQ4YtcqR5_n9d")
    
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
    print(f"Result: {result}")
    print()


def example_3_full_config():
    """示例3: 完整配置"""
    print("=== 示例3: 完整配置 ===")
    
    client = OpenHarmonyIssueClient(access_token="Dae_RxmjESxuQ4YtcqR5_n9d")
    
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
        assignee="developer_name",
        milestone=1,
        issue_type="bug",
        issue_severity="high"
    )
    
    result = client.create_issue(config)
    print(f"Result: {result}")
    print()


def example_4_custom_fields():
    """示例4: 使用自定义字段"""
    print("=== 示例4: 使用自定义字段 ===")
    
    client = OpenHarmonyIssueClient(access_token="Dae_RxmjESxuQ4YtcqR5_n9d")
    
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
    print(f"Result: {result}")
    print()


if __name__ == "__main__":
    print("OpenHarmony Issue Client 使用示例\n")
    print("注意: 这些示例会实际创建 Issue，请谨慎运行\n")
    
    choice = input("选择要运行的示例 (1-4, 或按 Enter 跳过): ")
    
    if choice == "1":
        example_1_basic_usage()
    elif choice == "2":
        example_2_client_usage()
    elif choice == "3":
        example_3_full_config()
    elif choice == "4":
        example_4_custom_fields()
    else:
        print("跳过示例运行")
