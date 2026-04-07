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
#include "audio_common_log.h"

using namespace OHOS::AudioStandard;

static volatile bool g_running = true;

class HdiWakeupMonitorCallback : public IAudioSourceCallback {
public:
    void OnCaptureState(bool isActive) override
    {
        if (isActive) {
            std::cout << "[WAKEUP SUCCESS] 小艺唤醒成功！(HDI层检测)" << std::endl;
            AUDIO_INFO_LOG("Wakeup detected via HDI: isActive=%d", isActive);
        } else {
            std::cout << "[WAKEUP STATE] 唤醒状态: 未激活" << std::endl;
            AUDIO_INFO_LOG("Wakeup state: inactive");
        }
    }

    void OnWakeupClose(void) override
    {
        std::cout << "[WAKEUP CLOSE] 唤醒源关闭" << std::endl;
        AUDIO_INFO_LOG("Wakeup source closed");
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
        g_running = false;
    }
}

int main(int argc, char *argv[])
{
    std::cout << "========================================" << std::endl;
    std::cout << "  小艺唤醒监听工具 (HDI层)" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "正在初始化 HDI 层监听..." << std::endl;

    auto callback = std::make_shared<HdiWakeupMonitorCallback>();
    if (callback == nullptr) {
        std::cerr << "[ERROR] 创建回调对象失败" << std::endl;
        return -1;
    }

    IdHandler &idHandler = IdHandler::GetInstance();

    std::function<bool(uint32_t)> limitFunc = [&idHandler] (uint32_t id) -> bool {
        uint32_t type = idHandler.ParseType(id);
        std::string info = idHandler.ParseInfo(id);
        
        AUDIO_INFO_LOG("Checking capture id: type=%d, info=%s", type, info.c_str());
        
        if (type == HDI_ID_TYPE_WAKEUP && info == "Built_in_wakeup") {
            AUDIO_INFO_LOG("Accepting wakeup callback for id=%u", id);
            return true;
        }
        return false;
    };

    std::function<std::shared_ptr<IAudioSourceCallback>(uint32_t)> callbackGenerator = 
        [callback](uint32_t captureId) -> std::shared_ptr<IAudioSourceCallback> {
            AUDIO_INFO_LOG("Generating callback for captureId=%u", captureId);
            return callback;
        };

    std::cout << "[INFO] 注册 HDI 层回调..." << std::endl;
    HdiAdapterManager::GetInstance().RegistSourceCallbackGenerator(
        HDI_CB_CAPTURE_WAKEUP, callbackGenerator, limitFunc);

    std::cout << "[SUCCESS] HDI 层监听已启动" << std::endl;
    std::cout << "[INFO] 监听类型: HDI_CB_CAPTURE_WAKEUP" << std::endl;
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



[OHOS ERROR] [NINJA] FAILED: multimedia/audio_framework/audio_stream_wakeup_test exe.unstripped/multimedia/audio_framework/audio_stream_wakeup_test
[OHOS ERROR] [NINJA] /usr/bin/env "../../../build/toolchain/gcc_link_wrapper.py" --output="multimedia/audio_framework/audio_stream_wakeup_test" --strip="../../../prebuilts/clang/ohos/linux-x86_64/llvm/bin/llvm-strip" --unstripped-file="./exe.unstripped/multimedia/audio_framework/audio_stream_wakeup_test" --clang-base-dir="/srv/workspace/DEV_adb14626c/code/prebuilts/clang/ohos"  --mini-debug -- ../../../prebuilts/clang/ohos/linux-x86_64/llvm/bin/clang++ -Wl,--pack-dyn-relocs=android+relr -Wl,--fatal-warnings -Wl,--build-id=md5 -fPIC -Wl,-z,noexecstack -Wl,-z,now -Wl,-z,relro -Wl,-z,defs -Wl,--as-needed -fuse-ld=lld -Wl,-z,max-page-size=4096 -Wl,--icf=all -Wl,--color-diagnostics -flto=thin -Wl,--thinlto-jobs=16 -Wl,--thinlto-cache-dir=thinlto-cache -Wl,--thinlto-cache-policy=cache_size_bytes=100g -Wl,--lto-O2 -Wl,--no-undefined -Wl,--exclude-libs=libunwind_llvm.a -Wl,--exclude-libs=libc++_static.a -Wl,--exclude-libs=libvpx_assembly_arm.a --target=aarch64-linux-ohos -Wl,--hash-style=gnu -march=armv8-a -mlse-tuned -Werror -Wl,--warn-shared-textrel -Wl,-O2 -Wl,--gc-sections -Wl,--gdb-index --sysroot=obj/third_party/musl -nostdlib -Lobj/third_party/musl/usr/lib/aarch64-linux-ohos -L../../../prebuilts/clang/ohos/linux-x86_64/llvm/lib/clang/15.0.4/lib/aarch64-linux-ohos -Wl,--warn-shared-textrel -Bdynamic -Wl,-z,nocopyreloc -pie -fsanitize-trap=all -ftrap-function=abort -flto -fsanitize=cfi -fsanitize-cfi-cross-dso -Wl,--version-script=../../../build/config/sanitizers/cfi.versionscript -fno-sanitize=cfi -fsanitize=cfi-vcall -fsanitize=cfi-icall -fcfi-trap-function=__cfi_fail_report -Wl,--script=../../../vendor/huawei/base/hiviewdfx/hilog/interfaces/native/innerkits/hilog.lds -o "./exe.unstripped/multimedia/audio_framework/audio_stream_wakeup_test" obj/third_party/musl/usr/lib/aarch64-linux-ohos/Scrt1.o obj/third_party/musl/usr/lib/aarch64-linux-ohos/crti.o -Wl,--start-group  @"multimedia/audio_framework/audio_stream_wakeup_test.rsp"  -lunwind ../../../prebuilts/clang/ohos/linux-x86_64/llvm/lib/clang/15.0.4/lib/aarch64-linux-ohos/libclang_rt.builtins.a -lc++ -lc ../../../prebuilts/clang/ohos/linux-x86_64/llvm/lib/aarch64-linux-ohos/libc++abi.a ../../../prebuilts/clang/ohos/linux-x86_64/llvm/lib/clang/15.0.4/lib/aarch64-linux-ohos/libclang_rt.gwp_asan.a -ldl -lm ../../../prebuilts/clang/ohos/linux-x86_64/llvm/lib/clang/15.0.4/lib/aarch64-linux-ohos/libclang_rt.ubsan_minimal.so -Wl,--end-group  obj/third_party/musl/usr/lib/aarch64-linux-ohos/crtn.o
[OHOS ERROR] [NINJA] ld.lld: error: undefined symbol: OHOS::AudioStandard::IdHandler::GetInstance()
[OHOS ERROR] [NINJA] >>> referenced by audio_stream_wakeup_test.cpp:85 (/srv/workspace/DEV_adb14626c/code/out/generic_generic_arm_64only/general_all_phone_standard/../../../foundation/multimedia/audio_framework/services/audio_service/test/example/audio_stream_wakeup_test.cpp:85)
[OHOS ERROR] [NINJA] >>>               lto.tmp:(main.cfi)
[OHOS ERROR] [NINJA]
[OHOS ERROR] [NINJA] ld.lld: error: undefined symbol: OHOS::AudioStandard::HdiAdapterManager::GetInstance()
[OHOS ERROR] [NINJA] >>> referenced by audio_stream_wakeup_test.cpp:107 (/srv/workspace/DEV_adb14626c/code/out/generic_generic_arm_64only/general_all_phone_standard/../../../foundation/multimedia/audio_framework/services/audio_service/test/example/audio_stream_wakeup_test.cpp:107)
[OHOS ERROR] [NINJA] >>>               lto.tmp:(main.cfi)
[OHOS ERROR] [NINJA]
[OHOS ERROR] [NINJA] ld.lld: error: undefined symbol: OHOS::AudioStandard::HdiAdapterManager::RegistSourceCallbackGenerator(HdiAdapterCallbackType, std::__h::function<std::__h::shared_ptr<OHOS::AudioStandard::IAudioSourceCallback> (unsigned int)>, std::__h::function<bool (unsigned int)> const&)
[OHOS ERROR] [NINJA] >>> referenced by audio_stream_wakeup_test.cpp:107 (/srv/workspace/DEV_adb14626c/code/out/generic_generic_arm_64only/general_all_phone_standard/../../../foundation/multimedia/audio_framework/services/audio_service/test/example/audio_stream_wakeup_test.cpp:107)
[OHOS ERROR] [NINJA] >>>               lto.tmp:(main.cfi)
[OHOS ERROR] [NINJA]
[OHOS ERROR] [NINJA] ld.lld: error: undefined symbol: OHOS::AudioStandard::IdHandler::ParseType(unsigned int)
[OHOS ERROR] [NINJA] >>> referenced by audio_stream_wakeup_test.cpp:88 (/srv/workspace/DEV_adb14626c/code/out/generic_generic_arm_64only/general_all_phone_standard/../../../foundation/multimedia/audio_framework/services/audio_service/test/example/audio_stream_wakeup_test.cpp:88)
[OHOS ERROR] [NINJA] >>>               lto.tmp:(std::__h::__function::__func<main::$_0, std::__h::allocator<main::$_0>, bool (unsigned int)>::operator()(unsigned int&&))
[OHOS ERROR] [NINJA]
[OHOS ERROR] [NINJA] ld.lld: error: undefined symbol: OHOS::AudioStandard::IdHandler::ParseInfo(unsigned int)
[OHOS ERROR] [NINJA] >>> referenced by audio_stream_wakeup_test.cpp:89 (/srv/workspace/DEV_adb14626c/code/out/generic_generic_arm_64only/general_all_phone_standard/../../../foundation/multimedia/audio_framework/services/audio_service/test/example/audio_stream_wakeup_test.cpp:89)
[OHOS ERROR] [NINJA] >>>               lto.tmp:(std::__h::__function::__func<main::$_0, std::__h::allocator<main::$_0>, bool (unsigned int)>::operator()(unsigned int&&))
[OHOS ERROR] [NINJA] clang-15: error: linker command failed with exit code 1 (use -v to see invocation)