/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include <iostream>
#include <memory>
#include <thread>
#include <chrono>
#include <csignal>

#include "audio_wakeup_client_manager.h"
#include "audio_stream_types.h"
#include "audio_stream_info_ext.h"
#include "audio_common_log.h"

using namespace OHOS::AudioStandard;

static volatile bool g_running = true;

class WakeupMonitorCallback : public WakeUpSourceCallback {
public:
    void OnCapturerState(bool isActive) override
    {
        if (isActive) {
            std::cout << "[WAKEUP SUCCESS] 小艺唤醒成功！流类型: STREAM_WAKEUP (" << STREAM_WAKEUP << ")" << std::endl;
            AUDIO_INFO_LOG("Wakeup detected: Stream type STREAM_WAKEUP (%d)", STREAM_WAKEUP);
        } else {
            std::cout << "[WAKEUP STATE] 唤醒状态: 未激活" << std::endl;
            AUDIO_INFO_LOG("Wakeup state: inactive");
        }
    }

    void OnWakeupClose() override
    {
        std::cout << "[WAKEUP CLOSE] 唤醒源关闭" << std::endl;
        AUDIO_INFO_LOG("Wakeup source closed");
    }
};

void SignalHandler(int signal)
{
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[INFO] 收到退出信号，正在停止监听..." << std::endl;
        g_running = false;
    }
}

int main(int argc, char *argv[])
{
    std::cout << "========================================" << std::endl;
    std::cout << "  小艺唤醒监听工具" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "正在初始化音频唤醒监听..." << std::endl;

    auto callback = std::make_shared<WakeupMonitorCallback>();
    if (callback == nullptr) {
        std::cerr << "[ERROR] 创建回调对象失败" << std::endl;
        return -1;
    }

    int32_t result = AudioWakeupClientManager::GetInstance().SetAudioCapturerSourceCallback(callback);
    if (result != 0) {
        std::cerr << "[ERROR] 注册唤醒回调失败，错误码: " << result << std::endl;
        return -1;
    }

    std::cout << "[SUCCESS] 唤醒监听已启动" << std::endl;
    std::cout << "[INFO] 监听流类型: STREAM_WAKEUP (" << STREAM_WAKEUP << ")" << std::endl;
    std::cout << "[INFO] 按 Ctrl+C 退出程序" << std::endl;
    std::cout << "========================================" << std::endl;

    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "[INFO] 监听已停止" << std::endl;
    return 0;
}
