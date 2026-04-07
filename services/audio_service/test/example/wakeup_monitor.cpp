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

#include "manager/hdi_adapter_manager.h"
#include "common/hdi_adapter_info.h"
#include "source/i_audio_source_callback.h"
#include "util/id_handler.h"
#include "audio_common_log.h"

using namespace OHOS::AudioStandard;

static volatile bool g_running = true;

class HdiWakeupMonitorCallback : public IAudioSourceCallback {
public:
    HdiWakeupMonitorCallback() = default;
    ~HdiWakeupMonitorCallback() override = default;

    void OnCaptureState(bool isActive) override
    {
        AUDIO_INFO_LOG("WakeupMonitor::OnCaptureState called, isActive=%d", isActive);
        if (isActive) {
            std::cout << "[WAKEUP SUCCESS] 小艺唤醒成功！(HDI层检测)" << std::endl;
        } else {
            std::cout << "[WAKEUP STATE] 唤醒状态: 未激活" << std::endl;
        }
    }

    void OnWakeupClose(void) override
    {
        AUDIO_INFO_LOG("WakeupMonitor::OnWakeupClose called");
        std::cout << "[WAKEUP CLOSE] 唤醒源关闭" << std::endl;
    }

    void OnCaptureSourceParamChange(const std::string &networkId, const AudioParamKey key,
        const std::string &condition, const std::string &value) override
    {
        AUDIO_INFO_LOG("Capture param changed: key=%d, value=%s", key, value.c_str());
    }

    void OnInputPipeChange(AudioPipeChangeType changeType,
        std::shared_ptr<AudioInputPipeInfo> &changedPipeInfo) override
    {
        AUDIO_INFO_LOG("Input pipe changed: type=%d", changeType);
    }
};

void SignalHandler(int signal)
{
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[INFO] 收到退出信号，正在停止监听..." << std::endl;
        g.g_running = false;
    }
}

int main(int argc, char *argv[])
{
    std::cout << "========================================" << std::endl;
    std::cout << "  小艺唤醒监听工具 (HDI层)" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "正在初始化 HDI 层监听..." << std::endl;

    IdHandler &idHandler = IdHandler::GetInstance();
    
    // 关键：使用原始指针而不是 shared_ptr，模仿 audio_server.cpp:2710
    HdiWakeupMonitorCallback *callback = new HdiWakeupMonitorCallback();
    
    if (callback == nullptr) {
        std::cerr << "[ERROR] 创建回调对象失败" << std::endl;
        return -1;
    }

    std::function<bool(uint32_t)> limitFunc = [&idHandler] (uint32_t id) -> bool {
        uint32_t type = idHandler.ParseType(id);
        std::string info = idHandler.ParseInfo(id);
        
        AUDIO_INFO_LOG("limitFunc checking id=%u, type=%d, info=%s", id, type, info.c_str());
        
        // 只接受 WAKEUP 类型且 info 为 "Built_in_wakeup" 的 ID
        if (type == HDI_ID_TYPE_WAKEUP && info == "Built_in_wakeup") {
            AUDIO_INFO_LOG("limitFunc accepting wakeup callback for id=%u", id);
            return true;
        }
        return false;
    };

    std::cout << "[INFO] 注册 HDI_CB_CAPTURE_WAKEUP 回调..." << std::endl;
;
    // 关键：使用原始指针，模仿 audio_server.cpp:2710
    // HdiAdapterManager::GetInstance().RegistSourceCallback(HDI_CB_CAPTURE_WAKEUP, this, limitFunc);
    HdiAdapterManager::GetInstance().RegistSourceCallback(HDI_CB_CAPTURE_WAKEUP, callback, limitFunc);

    std::cout << "[SUCCESS] HDI 层监听已启动" << std::endl;
    std::cout << "[INFO] 监听类型: HDI_CB_CAPTURE_WAKEUP" << std::endl;
    std::cout << "[INFO] 监听条件: HDI_ID_TYPE_WAKEUP && info == \"Built_in_wakeup\"" << std::endl;
    std::cout << "[INFO] 按 Ctrl+C 退出程序" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "[DEBUG] 等待唤醒事件...（需要实际触发唤醒才能看到回调）" << std::endl;
    std::cout << "[DEBUG] 请说\"小艺小艺\"来测试唤醒功能" << std::endl;
    std::cout << "========================================" << std::endl;

    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "[INFO] 监听已停止" << std::endl;
    
    // 清理
    delete callback;
    
    return 0;
}
