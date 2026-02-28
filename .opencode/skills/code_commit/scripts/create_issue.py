from openharmony_issue_helper import create_openharmony_issue

result = create_openharmony_issue(
    repo='multimedia_audio_framework',
    title='[新需求]: Add unit tests for AudioParameterValueCheck function',
    body='''## 新需求提供了什么功能？

为 AudioParameterValueCheck 函数添加单元测试用例，确保该函数能够正确检测参数值中的禁用关键词（asr、avcm、ASR、avmm）。

## 该需求带来的价值、应用场景？

- 提高代码质量和可靠性
- 验证参数校验逻辑的正确性
- 防止包含禁用关键词的参数值被错误接受
- 支持单元测试框架的完整性测试''',
    labels='enhancement',
    access_token='st7Rx2LUJERrsZ2KNopnhFYH'
)

print(result)
