/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <cstdio>
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <cstring>
#include <vector>
#include "audio_service_log.h"

using namespace std;

namespace OHOS {
namespace AudioStandard {

enum AudioWakeupStageCode {
    STAGE_HAL_START  = 0x0000,
    STAGE_HAL_END    = 0x00FF,
    STAGE_FWK_START  = 0x0100,
    STAGE_FWK_END    = 0x01FF,
    STAGE_HAP_START  = 0x0200,
    STAGE_HAP_END    = 0x02FF,
};

enum AudioWakeupErrorCode {
    WAKEUP_TRACK_FWK_NO_ERROR = 0x1000,
    WAKEUP_TRACK_FWK_CREATE_ERROR,
    WAKEUP_TRACK_FWK_START_ERROR
};

enum AudioWakeupResult {
    WAKEUP_RESULT_DEFAULT,
    WAKEUP_RESULT_SUCC,
    WAKEUP_RESULT_FAIL
};

struct AudioWakeupTrackInfo {
    enum AudioWakeupStageCode stage;
    enum AudioWakeupResult result;
    enum AudioWakeupErrorCode errCode;
};

constexpr const char* WAKEUP_TRACK_DEVICE_PATH = "/dev/audio_wakeup_track";
constexpr int32_t IOCTL_CMD = 0x1001;

class WakeupTrackTest {
public:
    WakeupTrackTest() : fd_(-1) {}
    ~WakeupTrackTest() { CloseDevice(); }

    bool OpenDevice();
    void CloseDevice();
    int32_t WriteTrackInfo(const AudioWakeupTrackInfo& info);
    int32_t RunTest();

private:
    int32_t fd_;
};

bool WakeupTrackTest::OpenDevice()
{
    fd_ = open(WAKEUP_TRACK_DEVICE_PATH, O_RDWR);
    if (fd_ < 0) {
        AUDIO_ERR_LOG("打开设备失败: %{public}s, fd: %{public}d, errno: %{public}d",
            WAKEUP_TRACK_DEVICE_PATH, fd_, errno);
        return false;
    }
    AUDIO_INFO_LOG("设备打开成功: %{public}s, fd: %{public}d",
        WAKEUP_TRACK_DEVICE_PATH, fd_);
    return true;
}

void WakeupTrackTest::CloseDevice()
{
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
        AUDIO_INFO_LOG("设备关闭成功.");
    }
}

int32_t WakeupTrackTest::WriteTrackInfo(const AudioWakeupTrackInfo& info)
{
    if (fd_ < 0) {
        AUDIO_ERR_LOG("设备未打开.");
        return -1;
    }

    int32_t ret = ioctl(fd_, IOCTL_CMD, &info);
    if (ret < 0) {
        AUDIO_ERR_LOG("ioctl失败, ret: %{public}d, errno: %{public}d, stage: 0x%{public}04X",
            ret, errno, info.stage);
        return ret;
    }

    AUDIO_INFO_LOG("ioctl成功, stage: 0x%{public}04X, result: %{public}d, errCode: 0x%{public}04X",
        info.stage, info.result, info.errCode);
    return 0;
}

int32_t WakeupTrackTest::RunTest()
{
    AUDIO_INFO_LOG("唤醒追踪测试开始.");

    if (!OpenDevice()) {
        AUDIO_ERR_LOG("打开设备失败,退出测试.");
        return -1;
    }

    std::vector<AudioWakeupStageCode> stages = {
        STAGE_HAL_START,
        STAGE_HAL_END,
        STAGE_FWK_START,
        STAGE_FWK_END,
        STAGE_HAP_START,
        STAGE_HAP_END,
    };

    int32_t failedCount = 0;
    for (auto stage : stages) {
        AudioWakeupTrackInfo info;
        info.stage = stage;
        info.result = WAKEUP_RESULT_FAIL;
        info.errCode = WAKEUP_TRACK_FWK_NO_ERROR;

        cout << "写入追踪信息: stage=0x" << hex << stage << dec
             << ", result=" << info.result
             << ", errCode=0x" << hex << info.errCode << dec << endl;

        int32_t ret = WriteTrackInfo(info);
        if (ret != 0) {
            AUDIO_ERR_LOG("写入追踪信息失败, stage: 0x%{public}04X", stage);
            failedCount++;
        }
    }

    CloseDevice();

    AUDIO_INFO_LOG("唤醒追踪测试结束. 总阶段数: %{public}zu, 失败数: %{public}d",
        stages.size(), failedCount);

    if (failedCount > 0) {
        cout << "测试完成,有 " << failedCount << " 个失败." << endl;
        return -1;
    }

    cout << "测试完成成功." << endl;
    return 0;
}

void PrintUsage()
{
    cout << "音频唤醒追踪测试" << endl;
    cout << "================================使用说明======================================" << endl;
    cout << "  本测试将唤醒追踪信息写入 /dev/audio_wakeup_track 设备" << endl;
    cout << "  通过 ioctl 传入 AudioWakeupTrackInfo 结构体" << endl;
    cout << endl;
    cout << "  测试阶段:" << endl;
    cout << "    STAGE_HAL_START  (0x0000) - HAL阶段开始" << endl;
    cout << "    STAGE_HAL_END    (0x00FF) - HAL阶段结束" << endl;
    cout << "    STAGE_FWK_START  (0x0100) - 框架阶段开始" << endl;
    cout << "    STAGE_FWK_END    (0x01FF) - 框架阶段结束" << endl;
    cout << "    STAGE_HAP_START  (0x0200) - HAP阶段开始" << endl;
    cout << "    STAGE_HAP_END    (0x02FF) - HAP阶段结束" << endl;
    cout << endl;
    cout << "  每个阶段发送参数:" << endl;
    cout << "    result  = WAKEUP_RESULT_FAIL (0) - 结果为失败" << endl;
    cout << "    errCode = WAKEUP_TRACK_FWK_NO_ERROR (0x1000) - 无错误" << endl;
    cout << endl;
    cout << "  操作选项:" << endl;
    cout << "    1: 运行测试" << endl;
    cout << "    2: 退出" << endl;
    cout << " 请输入您的选择: " << endl;
}

int32_t GetUserInput()
{
    int32_t res = -1;
    size_t count = 3;
    cout << ">>";
    cin >> res;
    while (cin.fail() && count-- > 0) {
        cin.clear();
        cin.ignore();
        cout << "输入无效,请输入数字!" << endl;
        cout << ">>";
        cin >> res;
    }
    return res;
}

void Loop(std::shared_ptr<WakeupTrackTest> test)
{
    bool isRunning = true;
    while (isRunning) {
        PrintUsage();
        int32_t choice = GetUserInput();
        switch (choice) {
            case 1:
                test->RunTest();
                break;
            case 2:
                isRunning = false;
                cout << "退出测试..." << endl;
                break;
            default:
                cout << "输入无效: " << choice << endl;
                break;
        }
    }
}

} // namespace AudioStandard
} // namespace OHOS

using namespace OHOS::AudioStandard;

int main(int argc, char* argv[])
{
    cout << "[音频唤醒追踪测试程序]" << endl << endl;
    AUDIO_INFO_LOG("音频唤醒追踪测试开始.");

    std::shared_ptr<WakeupTrackTest> test = std::make_shared<WakeupTrackTest>();
    Loop(test);

    AUDIO_INFO_LOG("音频唤醒追踪测试结束.");
    return 0;
}


@echo off
chcp 65001 >nul
setlocal

set EXECUTABLE_NAME=audio_wakeup_track_test
set LOCAL_PATH=%EXECUTABLE_NAME%
set DEVICE_PATH=/data/local/tmp/%EXECUTABLE_NAME%

echo ========================================
echo 音频唤醒追踪测试脚本
echo ========================================

echo [1] 检查设备连接...
hdc list targets | findstr "device" >nul
if errorlevel 1 (
    echo 未检测到设备,请确保手机已连接并开启USB调试
    pause
    exit /b 1
)
echo 设备已连接

echo [2] 推送可执行文件到设备...
hdc file send %LOCAL_PATH% %DEVICE_PATH%
if errorlevel 1 (
    echo 推送失败
    pause
    exit /b 1
)
echo 推送成功

echo [3] 设置执行权限...
hdc shell chmod 755 %DEVICE_PATH%
echo 权限设置完成

echo [4] 执行测试...
echo ----------------------------------------
hdc shell %DEVICE_PATH%
echo ----------------------------------------

echo [5] 清理设备上的测试文件...
hdc shell rm %DEVICE_PATH%
echo 清理完成

echo ========================================
echo 测试完成
echo ========================================
pause