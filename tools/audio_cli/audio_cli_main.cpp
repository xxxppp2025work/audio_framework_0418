#include <iostream>
#include <cstdlib>
#include <cstring>
#include "audio_sasdk.h"
#include "audio_system_manager.h"
#include "audio_volume_client_manager.h"
#include "audio_devices_client_manager.h"
#include "audio_device_info.h"
#include "audio_device_descriptor.h"
#include "audio_stream_types.h"

using namespace OHOS;
using namespace AudioStandard;

static const char* GetVolumeTypeName(AudioVolumeType type)
{
    switch (type) {
        case STREAM_VOICE_CALL: return "VOICE_CALL";
        case STREAM_RING: return "RING";
        case STREAM_MUSIC: return "MUSIC";
        case STREAM_ALARM: return "ALARM";
        case STREAM_ACCESSIBILITY: return "ACCESSIBILITY";
        case STREAM_NOTIFICATION: return "NOTIFICATION";
        case STREAM_BLUETOOTH_SCO: return "BLUETOOTH_SCO";
        case STREAM_ENFORCED_AUDIBLE: return "ENFORCED_AUDIBLE";
        case STREAM_DTMF: return "DTMF";
        case STREAM_WAKEUP: return "WAKEUP";
        case STREAM_VOICE_COMMUNICATION: return "VOICE_COMMUNICATION";
        case STREAM_VOICE_ASSISTANT: return "VOICE_ASSISTANT";
        case STREAM_ULTRASONIC: return "ULTRASONIC";
        default: return "UNKNOWN";
    }
}

static const char* GetDeviceFlagName(DeviceFlag flag)
{
    switch (flag) {
        case NONE_DEVICES_FLAG: return "NONE";
        case OUTPUT_DEVICES_FLAG: return "OUTPUT";
        case INPUT_DEVICES_FLAG: return "INPUT";
        case ALL_DEVICES_FLAG: return "ALL";
        case DISTRIBUTED_OUTPUT_DEVICES_FLAG: return "DISTRIBUTED_OUTPUT";
        case DISTRIBUTED_INPUT_DEVICES_FLAG: return "DISTRIBUTED_INPUT";
        case ALL_DISTRIBUTED_DEVICES_FLAG: return "ALL_DISTRIBUTED";
        case ALL_L_D_DEVICES_FLAG: return "ALL_L_D";
        default: return "UNKNOWN";
    }
}

static const char* GetDeviceTypeName(DeviceType type)
{
    switch (type) {
        case DEVICE_TYPE_NONE: return "NONE";
        case DEVICE_TYPE_INVALID: return "INVALID";
        case DEVICE_TYPE_EARPIECE: return "EARPIECE";
        case DEVICE_TYPE_SPEAKER: return "SPEAKER";
        case DEVICE_TYPE_WIRED_HEADSET: return "WIRED_HEADSET";
        case DEVICE_TYPE_WIRED_HEADPHONES: return "WIRED_HEADPHONES";
        case DEVICE_TYPE_BLUETOOTH_SCO: return "BLUETOOTH_SCO";
        case DEVICE_TYPE_BLUETOOTH_A2DP: return "BLUETOOTH_A2DP";
        case DEVICE_TYPE_BLUETOOTH_A2DP_IN: return "BLUETOOTH_A2DP_IN";
        case DEVICE_TYPE_MIC: return "MIC";
        case DEVICE_TYPE_WAKEUP: return "WAKEUP";
        case DEVICE_TYPE_USB_HEADSET: return "USB_HEADSET";
        case DEVICE_TYPE_DP: return "DP";
        case DEVICE_TYPE_REMOTE_CAST: return "REMOTE_CAST";
        case DEVICE_TYPE_USB_DEVICE: return "USB_DEVICE";
        case DEVICE_TYPE_ACCESSIBILITY: return "ACCESSIBILITY";
        case DEVICE_TYPE_REMOTE_DAUDIO: return "REMOTE_DAUDIO";
        case DEVICE_TYPE_HEARING_AID: return "HEARING_AID";
        case DEVICE_TYPE_HDMI: return "HDMI";
        case DEVICE_TYPE_LINE_DIGITAL: return "LINE_DIGITAL";
        case DEVICE_TYPE_NEARLINK: return "NEARLINK";
        case DEVICE_TYPE_NEARLINK_IN: return "NEARLINK_IN";
        case DEVICE_TYPE_BT_SPP: return "BT_SPP";
        case DEVICE_TYPE_NEARLINK_PORT: return "NEARLINK_PORT";
        case DEVICE_TYPE_FILE_SINK: return "FILE_SINK";
        case DEVICE_TYPE_FILE_SOURCE: return "FILE_SOURCE";
        case DEVICE_TYPE_EXTERN_CABLE: return "EXTERN_CABLE";
        case DEVICE_TYPE_SYSTEM_PRIVATE: return "SYSTEM_PRIVATE";
        case DEVICE_TYPE_DEFAULT: return "DEFAULT";
        case DEVICE_TYPE_USB_ARM_HEADSET: return "USB_ARM_HEADSET";
        default: return "UNKNOWN";
    }
}

static const char* GetDeviceRoleName(DeviceRole role)
{
    switch (role) {
        case DEVICE_ROLE_NONE: return "NONE";
        case INPUT_DEVICE: return "INPUT";
        case OUTPUT_DEVICE: return "OUTPUT";
        default: return "UNKNOWN";
    }
}

static int CmdIsStreamActive(int argc, char **argv)
{
    if (argc < 1 || argv == nullptr) {
        std::cerr << "Usage: is-stream-active <volumeType>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING" << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);
    AudioSaSdk *sdk = AudioSaSdk::GetInstance();
    if (sdk == nullptr) {
        std::cerr << "Failed to get AudioSaSdk instance" << std::endl;
        return 1;
    }

    bool isActive = sdk->IsStreamActive(static_cast<SaSdkAudioVolumeType>(volumeType));
    std::cout << (isActive ? "active" : "inactive") << std::endl;
    return 0;
}

static int CmdSetVolume(int argc, char **argv)
{
    if (argc < 2 || argv == nullptr) {
        std::cerr << "Usage: set-volume <volumeType> <volume> [uid]" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        std::cerr << "  volume: 0-15" << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);
    int volume = atoi(argv[1]);
    int uid = (argc > 2) ? atoi(argv[2]) : 0;

    AudioVolumeClientManager &manager = AudioVolumeClientManager::GetInstance();
    int32_t ret = manager.SetVolume(static_cast<AudioVolumeType>(volumeType), volume, uid);

    if (ret == 0) {
        std::cout << "Volume set successfully" << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to set volume, error: " << ret << std::endl;
        return 1;
    }
}

static int CmdGetVolume(int argc, char **argv)
{
    if (argc < 1 || argv == nullptr) {
        std::cerr << "Usage: get-volume <volumeType>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);

    AudioSystemManager *manager = AudioSystemManager::GetInstance();
    if (manager == nullptr) {
        std::cerr << "Failed to get AudioSystemManager instance" << std::endl;
        return 1;
    }

    int32_t volume = 0;
    int32_t ret = manager->GetVolume(static_cast<AudioVolumeType>(volumeType), volume);

    if (ret == 0) {
        std::cout << "volume=" << volume << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to get volume, error: " << ret << std::endl;
        return 1;
    }
}

static int CmdSetMute(int argc, char **argv)
{
    if (argc < 2 || argv == nullptr) {
        std::cerr << "Usage: set-mute <volumeType> <mute>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        std::cerr << "  mute: 0=unmute, 1=mute" << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);
    bool mute = (atoi(argv[1]) != 0);

    AudioSystemManager *manager = AudioSystemManager::GetInstance();
    if (manager == nullptr) {
        std::cerr << "Failed to get AudioSystemManager instance" << std::endl;
        return 1;
    }

    int32_t ret = manager->SetMute(static_cast<AudioVolumeType>(volumeType), mute);

    if (ret == 0) {
        std::cout << "Mute set successfully" << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to set mute, error: " << ret << std::endl;
        return 1;
    }
}

static int CmdGetMute(int argc, char **argv)
{
    if (argc < 1 || argv == nullptr) {
        std::cerr << "Usage: get-mute <volumeType>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);

    AudioSystemManager *manager = AudioSystemManager::GetInstance();
    if (manager == nullptr) {
        std::cerr << "Failed to get AudioSystemManager instance" << std::endl;
        return 1;
    }

    bool isMute = false;
    int32_t ret = manager->GetMute(static_cast<AudioVolumeType>(volumeType), isMute);

    if (ret == 0) {
        std::cout << "mute=" << (isMute ? "1" : "0") << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to get mute, error: " << ret << std::endl;
        return 1;
    }
}

static int CmdGetDevices(int argc, char **argv)
{
    if (argc < 1 || argv == nullptr) {
        std::cerr << "Usage: get-devices <deviceFlag>" << std::endl;
        std::cerr << "  deviceFlag: 0=NONE, 1=OUTPUT, 2=INPUT, 3=ALL, 4=DISTRIBUTED_OUTPUT, 8=DISTRIBUTED_INPUT, 12=ALL_DISTRIBUTED, 15=ALL_L_D" << std::endl;
        return 1;
    }

    int deviceFlag = atoi(argv[0]);

    AudioDevicesClientManager &manager = AudioDevicesClientManager::GetInstance();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices = 
        manager.GetDevices(static_cast<DeviceFlag>(deviceFlag));

    std::cout << "device_count=" << devices.size() << std::endl;
    for (size_t i = 0; i < devices.size(); i++) {
        auto dev = devices[i];
        if (dev != nullptr) {
            std::cout << "[" << i << "]" << std::endl;
            std::cout << "  device_id=" << dev->GetDeviceId() << std::endl;
            std::cout << "  device_type=" << GetDeviceTypeName(dev->deviceType_) << std::endl;
            std::cout << "  device_role=" << GetDeviceRoleName(dev->deviceRole_) << std::endl;
            std::cout << "  device_name=" << dev->GetName() << std::endl;
            std::cout << "  mac_address=" << dev->GetMacAddress() << std::endl;
        }
    }
    return 0;
}

static int CmdGetSelectedDeviceInfo(int argc, char **argv)
{
    if (argc < 3 || argv == nullptr) {
        std::cerr << "Usage: get-selected-device-info <uid> <pid> <streamType>" << std::endl;
        std::cerr << "  uid: user id" << std::endl;
        std::cerr << "  pid: process id" << std::endl;
        std::cerr << "  streamType: stream type" << std::endl;
        return 1;
    }

    int32_t uid = atoi(argv[0]);
    int32_t pid = atoi(argv[1]);
    AudioStreamType streamType = static_cast<AudioStreamType>(atoi(argv[2]));

    AudioDevicesClientManager &manager = AudioDevicesClientManager::GetInstance();
    std::string deviceInfo = manager.GetSelectedDeviceInfo(uid, pid, streamType);

    std::cout << "device_info=" << deviceInfo << std::endl;
    return 0;
}

static int CmdSetMaxVolume(int argc, char **argv)
{
    if (argc < 2 || argv == nullptr) {
        std::cerr << "Usage: set-max-volume <volumeType> <maxVolume>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        std::cerr << "  maxVolume: maximum volume level" << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);
    int maxVolume = atoi(argv[1]);

    AudioSystemManager *manager = AudioSystemManager::GetInstance();
    if (manager == nullptr) {
        std::cerr << "Failed to get AudioSystemManager instance" << std::endl;
        return 1;
    }

    int32_t ret = manager->SetMaxVolume(static_cast<AudioVolumeType>(volumeType), maxVolume);

    if (ret == 0) {
        std::cout << "Max volume set successfully" << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to set max volume, error: " << ret << std::endl;
        return 1;
    }
}

static int CmdGetMaxVolume(int argc, char **argv)
{
    if (argc < 1 || argv == nullptr) {
        std::cerr << "Usage: get-max-volume <volumeType>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);

    AudioSystemManager *manager = AudioSystemManager::GetInstance();
    if (manager == nullptr) {
        std::cerr << "Failed to get AudioSystemManager instance" << std::endl;
        return 1;
    }

    int32_t maxVolume = 0;
    int32_t ret = manager->GetMaxVolume(static_cast<AudioVolumeType>(volumeType), maxVolume);

    if (ret == 0) {
        std::cout << "max_volume=" << maxVolume << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to get max volume, error: " << ret << std::endl;
        return 1;
    }
}

static int CmdSetMinVolume(int argc, char **argv)
{
    if (argc < 2 || argv == nullptr) {
        std::cerr << "Usage: set-min-volume <volumeType> <minVolume>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        std::cerr << "  minVolume: minimum volume level" << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);
    int minVolume = atoi(argv[1]);

    AudioSystemManager *manager = AudioSystemManager::GetInstance();
    if (manager == nullptr) {
        std::cerr << "Failed to get AudioSystemManager instance" << std::endl;
        return 1;
    }

    int32_t ret = manager->SetMinVolume(static_cast<AudioVolumeType>(volumeType), minVolume);

    if (ret == 0) {
        std::cout << "Min volume set successfully" << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to set min volume, error: " << ret << std::endl;
        return 1;
    }
}

static int CmdGetMinVolume(int argc, char **argv)
{
    if (argc < 1 || argv == nullptr) {
        std::cerr << "Usage: get-min-volume <volumeType>" << std::endl;
        std::cerr << "  volumeType: 0=VOICE_CALL, 1=MUSIC, 2=RING, 3=ALARM, ..." << std::endl;
        return 1;
    }

    int volumeType = atoi(argv[0]);

    AudioSystemManager *manager = AudioSystemManager::GetInstance();
    if (manager == nullptr) {
        std::cerr << "Failed to get AudioSystemManager instance" << std::endl;
        return 1;
    }

    int32_t minVolume = 0;
    int32_t ret = manager->GetMinVolume(static_cast<AudioVolumeType>(volumeType), minVolume);

    if (ret == 0) {
        std::cout << "min_volume=" << minVolume << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to get min volume, error: " << ret << std::endl;
        return 1;
    }
}

struct Command {
    const char *name;
    int (*handler)(int argc, char **argv);
    const char *description;
};

static const Command kCommands[] = {
    { "is-stream-active", CmdIsStreamActive, "Check if stream is active" },
    { "set-volume", CmdSetVolume, "Set volume for volume type" },
    { "get-volume", CmdGetVolume, "Get volume for volume type" },
    { "set-mute", CmdSetMute, "Set mute state for volume type" },
    { "get-mute", CmdGetMute, "Get mute state for volume type" },
    { "set-max-volume", CmdSetMaxVolume, "Set max volume for volume type" },
    { "get-max-volume", CmdGetMaxVolume, "Get max volume for volume type" },
    { "set-min-volume", CmdSetMinVolume, "Set min volume for volume type" },
    { "get-min-volume", CmdGetMinVolume, "Get min volume for volume type" },
    { "get-devices", CmdGetDevices, "Get audio devices list" },
    { "get-selected-device-info", CmdGetSelectedDeviceInfo, "Get selected device info" },
};

static void PrintUsage()
{
    std::cout << "Usage: audio_cli <command> [args...]" << std::endl;
    std::cout << std::endl;
    std::cout << "Commands:" << std::endl;
    for (const auto &cmd : kCommands) {
        std::cout << "  " << cmd.name << " - " << cmd.description << std::endl;
    }
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        PrintUsage();
        return 1;
    }

    const char *cmd = argv[1];
    int cmdArgc = (argc > 2) ? argc - 2 : 0;
    char **cmdArgv = (argc > 2) ? &argv[2] : nullptr;

    for (const auto &c : kCommands) {
        if (strcmp(cmd, c.name) == 0) {
            return c.handler(cmdArgc, cmdArgv);
        }
    }

    std::cerr << "Unknown command: " << cmd << std::endl;
    PrintUsage();
    return 1;
}
