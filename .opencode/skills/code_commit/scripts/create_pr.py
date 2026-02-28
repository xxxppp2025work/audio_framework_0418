from openharmony_pr import create_openharmony_pr

result = create_openharmony_pr(
    title='test: Add unit tests for AudioParameterValueCheck function',
    head='inspiration12138:check',
    base='master',
    body='''**IssueNo**:
https://gitcode.com/openharmony/multimedia_audio_framework/issues/11632


**Description**:
为 AudioParameterValueCheck 函数添加 7 个单元测试用例，覆盖以下场景：
- 测试有效参数值（不包含禁用关键词）
- 测试包含禁用关键词 'asr'
- 测试包含禁用关键词 'avcm'
- 测试包含禁用关键词 'ASR'
- 测试包含禁用关键词 'avmm'
- 测试空字符串
- 测试包含多个禁用关键词

所有测试用例遵循现有单元测试的格式规范。

**静态扫描截图**:
无（本次添加的是测试代码）

**通用规范自检：**
| 自检项                                                       | 自检结果  |
| ------------------------------------------------------------ | -------- |
| 成员变量命名，统一采用xxxx_                                      |NA|
| 换行优先使用4格缩进                                              |Y|
| *和&运算符统一跟随之后的变量                                      |NA|
| 避免使用未明确位宽的整型，选择使用int32_t, uint32_t等类型          |NA|
| 时间常量命名加后缀_MS, _US等，按照用途命名而非值                   |NA|

**安全编码自检：**
| 自检项                                                          | 自检结果 |
| -------------------------------------------------------------- | -------- |
| 外部传入的指针使用前是否判空                                              |NA|
| 外部传入数据，直接用于内存申请、数组长度、索引、循环条件前，必须进行合法性校验 |NA|
| 成员或局部变量，尤其是指针、资源描述符、bool变量必须赋初值                   |NA|
| 内存分配后必须判断是否成功                                                |NA|
| 禁止打印内存地址、文件路径、设备名、MAC地址等敏感信息，如有需要，使用private修饰  |NA|
| 有符号、无符号整数之间**运算、比较**，确保不会出现溢出、反转、除0            |NA|
| 有无符号不允许混合计算，必须提前进行强转                                   |NA|
| map\vector\list\set等对象存在多线程并发访问场景必须加锁                    |NA|

**进程安全自检：**
| 自检项                                                          | 自检结果 |
| -------------------------------------------------------------- | -------- |
| SA新增idl接口，需要根据功能控制可访问范围，通过权限、UID校验等方式校验       |NA|
| SA新增idl接口，必须同时新增fuzz用例，并进行fuzz测试                        |NA|
| 类反序列化结果用于内存申请、数组长度、循环条件前，必须进行合法性校验          |NA|

**XTS Result**:
NA

**TDD Result**:
NA（本次添加的就是单元测试）

**Fuzz Result**:
NA''',
    fork_path='https://gitcode.com/inspiration12138/multimedia_audio_framework',
    issue='11632',
    access_token='st7Rx2LUJERrsZ2KNopnhFYH'
)

print(result)
