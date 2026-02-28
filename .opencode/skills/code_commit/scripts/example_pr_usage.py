"""
OpenHarmony PR Client 使用示例
"""

import sys
import os

sys.path.insert(0, os.path.dirname(__file__))

from openharmony_pr_client import OpenHarmonyPRClient, PRConfig
from openharmony_pr import create_openharmony_pr


def example_1_basic_usage():
    """示例1: 基础使用 - 使用简化函数"""
    print("=== 示例1: 基础使用 ===")
    
    result = create_openharmony_pr(
        title="Test: Basic PR creation",
        head="test_user:test-branch",
        base="master",
        body="This is a test PR created using helper function.",
        fork_path="openharmony/multimedia_player_framework"
    )
    
    print(f"Result: {result}")
    print()


def example_2_client_usage():
    """示例2: 使用客户端类"""
    print("=== 示例2: 使用客户端类 ===")
    
    client = OpenHarmonyPRClient(access_token="Dae_RxmjESxuQ4YtcqR5_n9d")
    
    config = PRConfig(
        title="Refactor: Optimize SystemSoundManager",
        head="my_username:refactor-system-sound-manager",
        base="master",
        body="""## Summary
- Introduce RAII pattern
- Split large file into modules
- Improve code maintainability

## Details
This refactoring will improve the overall code quality and make it easier to maintain.

## Testing
- Unit tests pass
- Integration tests pass
- Manual testing completed""",
        fork_path="openharmony/multimedia_player_framework",
        issue="5619"
    )
    
    result = client.create_pr(config)
    print(f"Result: {result}")
    print()


def example_3_full_config():
    """示例3: 完整配置"""
    print("=== 示例3: 完整配置 ===")
    
    client = OpenHarmonyPRClient(access_token="Dae_RxmjESxuQ4YtcqR5_n9d")
    
    config = PRConfig(
        title="Fix: Memory leak in audio player",
        head="my_username:fix-memory-leak",
        base="master",
        body="""## Problem
Memory leak detected in audio player destructor.

## Solution
- Use RAII pattern for resource management
- Ensure all resources are properly released

## Impact
This fix will prevent memory leaks in the audio player component.

## Testing
- Added unit tests for resource cleanup
- Verified with valgrind: no memory leaks
- Manual testing with multiple audio files""",
        fork_path="openharmony/multimedia_player_framework",
        issue="5620",
        assignee="reviewer_username",
        labels=["bug", "fix", "critical"],
        milestone=1
    )
    
    result = client.create_pr(config)
    print(f"Result: {result}")
    print()


def example_4_draft_pr():
    """示例4: 创建 Draft PR"""
    print("=== 示例4: 创建 Draft PR ===")
    
    client = OpenHarmonyPRClient(access_token="Dae_RxmjESxuQ4YtcqR5_n9d")
    
    config = PRConfig(
        title="Feature: Add new audio format support",
        head="my_username:feature-new-format",
        base="master",
        body="## Description\nAdd support for new audio format.\n\n## Work in Progress\nThis PR is still under development.",
        fork_path="openharmony/multimedia_player_framework",
        draft=True
    )
    
    result = client.create_pr(config)
    print(f"Result: {result}")
    print()


def example_5_with_labels():
    """示例5: 使用标签"""
    print("=== 示例5: 使用标签 ===")
    
    client = OpenHarmonyPRClient(access_token="Dae_RxmjESxuQ4YtcqR5_n9d")
    
    config = PRConfig(
        title="Refactor: Improve code structure",
        head="my_username:refactor-code-structure",
        base="master",
        body="## Summary\nImprove overall code structure and maintainability.",
        fork_path="openharmony/multimedia_player_framework",
        labels=["refactor", "enhancement", "code-quality"]
    )
    
    result = client.create_pr(config)
    print(f"Result: {result}")
    print()


if __name__ == "__main__":
    print("OpenHarmony PR Client 使用示例\n")
    print("注意: 这些示例会实际创建 PR，请谨慎运行\n")
    
    choice = input("选择要运行的示例 (1-5, 或按 Enter 跳过): ")
    
    if choice == "1":
        example_1_basic_usage()
    elif choice == "2":
        example_2_client_usage()
    elif choice == "3":
        example_3_full_config()
    elif choice == "4":
        example_4_draft_pr()
    elif choice == "5":
        example_5_with_labels()
    else:
        print("跳过示例运行")
