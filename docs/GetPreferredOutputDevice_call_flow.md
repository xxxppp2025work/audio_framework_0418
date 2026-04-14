# GetPreferredOutputDeviceDescInner/GetPreferredOutputDeviceDescriptors 调用流程文档

## 一、函数概述

| 函数名 | 所属类 | 文件位置 | 作用 |
|--------|--------|----------|------|
| `GetPreferredOutputDeviceDescriptors` | AudioPolicyManager | client端 | 对外暴露的客户端接口 |
| `GetPreferredOutputDeviceDescriptors` | AudioPolicyServer | server端 | IAudioPolicy接口实现，IPC入口 |
| `GetPreferredOutputDeviceDescriptors` | AudioDeviceLock | server端 | 加锁访问，内部获取callingUid |
| `GetPreferredOutputDeviceDescriptors` | AudioCoreService::EventEntry | server端 | 事件入口，加锁访问 |
| `GetPreferredOutputDeviceDescInner` | AudioDeviceCommon | server端 | 核心实现，路由选择 |
| `GetPreferredOutputDeviceDescInner` | AudioCoreService | server端 | 核心实现，路由选择 |
| `GetPreferredOutputDeviceDescInner` | AudioPolicyService | server端 | 内部服务接口 |

## 二、主要调用路径

### 路径1: 客户端IPC调用链（标准对外接口）

```
客户端应用
    ↓
AudioPolicyManager::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/client/service/src/audio_policy_manager_device.cpp:196
    │ 参数: (rendererInfo, forceNoBTPermission)
    ↓
AudioPolicyProxy::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/client/service/src/audio_policy_manager_device.cpp:207
    │ 说明: IPC代理调用
    ↓ [IPC跨进程]
AudioPolicyServer::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2173
    │ 参数: (rendererInfo, forceNoBTPermission, deviceDescs)
    │ 说明: IAudioPolicy接口实现，权限检查
    ↓
AudioDeviceLock::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/server/domain/device/src/audio_device_lock.cpp:48
    │ 参数: (rendererInfo, networkId)
    │ 说明: 加读锁，获取callingUid
    ↓
AudioDeviceCommon::GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/domain/device/src/audio_device_common.cpp:187
    │ 参数: (rendererInfo, networkId, uid, streamId)
    │ 说明: 核心实现，调用路由中心
    ↓
AudioRouterCenter::FetchOutputDevices
    │ 位置: 路由中心
    │ 说明: 根据streamUsage和uid选择输出设备
```

### 路径2: AudioSession激活调用链

```
AudioSession::Activate
    │ 位置: services/audio_policy/server/domain/session/src/audio_session.cpp:181
    │ 说明: AudioSession激活时获取首选输出设备
    ↓
AudioDeviceCommon::GetInstance().GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/domain/session/src/audio_session.cpp:191
    │ 参数: (rendererInfo, LOCAL_NETWORK_ID)
    │ 说明: 单例直接调用，无uid参数
    ↓
AudioRouterCenter::FetchOutputDevices
```

### 路径3: 设备状态更新调用链

```
AudioDeviceStatus::OnDeviceStatusUpdated
    │ 位置: services/audio_policy/server/domain/device/src/audio_device_status.cpp:112
    │ 说明: 设备连接/断开状态更新
    ↓
AudioDeviceCommon::GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/domain/device/src/audio_device_status.cpp:149
    │ 参数: (rendererInfo) - STREAM_USAGE_VOICE_COMMUNICATION
    │ 说明: 获取蓝牙SCO首选设备用于HFP设置
    ↓
Bluetooth::AudioHfpManager::SetActiveHfpDevice
```

```
AudioDeviceStatus::CheckAndActiveHfpDevice
    │ 位置: services/audio_policy/server/domain/device/src/audio_device_status.cpp:1417
    │ 说明: 检查并激活HFP设备
    ↓
AudioDeviceCommon::GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/domain/device/src/audio_device_status.cpp:1423
    │ 参数: (rendererInfo) - STREAM_USAGE_VOICE_COMMUNICATION
```

### 路径4: AudioCoreService::EventEntry调用链

```
AudioPolicyServerHandler::HandleAudioSessionDeviceChangeEvent
    │ 位置: services/audio_policy/server/infra/async_action_handler/src/audio_policy_server_handler.cpp:1445
    │ 说明: 处理AudioSession设备变化事件
    ↓
AudioCoreService::EventEntry::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/server/service/service_main/src/audio_core_service_entry.cpp:364
    │ 参数: (rendererInfo, uid, networkId)
    │ 说明: 加锁调用coreService_
    ↓
AudioCoreService::GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/service/service_main/src/audio_core_service.cpp:1328
    │ 参数: (rendererInfo, uid, networkId)
    ↓
AudioRouterCenter::FetchOutputDevices
```

### 路径5: AudioPolicyService内部调用链

```
AudioPolicyServerHandler::HandlePreferredOutputDeviceUpdated
    │ 位置: services/audio_policy/server/infra/async_action_handler/src/audio_policy_server_handler.cpp:1381
    │ 说明: 处理首选输出设备更新事件，回调通知客户端
    ↓
AudioPolicyService::GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_service.cpp:262
    │ 参数: (rendererInfo, networkId, uid)
    ↓
AudioDeviceCommon::GetPreferredOutputDeviceDescInner
```

```
AudioPolicyService::GetProcessDeviceInfo
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_service.cpp:564
    │ 说明: 获取进程设备信息（VoIP场景）
    ↓
AudioDeviceLock::GetPreferredOutputDeviceDescriptors 或
AudioDeviceCommon::GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_service.cpp:575-576
    │ 参数: (rendererInfo, LOCAL_NETWORK_ID)
    │ 说明: 根据lockFlag决定调用路径
```

```
AudioPolicyService::GetOutputDevice
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_service.cpp:274
    │ 参数: (audioRendererFilter)
    ↓
AudioDeviceCommon::GetPreferredOutputDeviceDescInner
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_service.cpp:277
    │ 参数: (rendererInfo, LOCAL_NETWORK_ID, uid, streamId)
```

### 路径6: AudioPolicyServer::GetOutputDevice调用链

```
客户端应用
    ↓
AudioPolicyManager::GetOutputDevice
    │ 位置: services/audio_service/client/src/audio_devices_client_manager.cpp:210
    ↓
AudioPolicyServer::GetOutputDevice
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2119
    ↓
AudioPolicyService::GetOutputDevice
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_service.cpp:274
    ↓
AudioDeviceCommon::GetPreferredOutputDeviceDescInner
```

### 路径7: 能力查询调用链

```
AudioPolicyServer::IsFastPlaybackSupported
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2285
    ↓ (内部调用)
AudioPolicyServer::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2290
    ↓ (继续路径1)
```

```
AudioPolicyServer::IsMultichannelPlaybackSupported
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2307
    ↓ (内部调用)
AudioPolicyServer::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2313
```

```
AudioPolicyServer::IsDirectPlaybackSupported
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2319
    ↓ (内部调用)
AudioPolicyServer::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2325
```

```
AudioPolicyServer::IsOffloadPlaybackSupported
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2331
    ↓ (内部调用)
AudioPolicyServer::GetPreferredOutputDeviceDescriptors
    │ 位置: services/audio_policy/server/service/service_main/src/audio_policy_server.cpp:2337
```

## 三、参数传递对比

| 层级 | 函数 | rendererInfo | networkId | uid | streamId | 其他参数 |
|------|------|--------------|-----------|-----|----------|----------|
| 客户端 | AudioPolicyManager::GetPreferredOutputDeviceDescriptors | ✓ | - | - | - | forceNoBTPermission |
| 服务端入口 | AudioPolicyServer::GetPreferredOutputDeviceDescriptors | ✓ | - | - | - | forceNoBTPermission, deviceDescs |
| DeviceLock | AudioDeviceLock::GetPreferredOutputDeviceDescriptors | ✓ | ✓(默认LOCAL) | 内部获取 | - | - |
| EventEntry | AudioCoreService::EventEntry::GetPreferredOutputDeviceDescriptors | ✓ | ✓(默认LOCAL) | ✓ | - | - |
| CoreService | AudioCoreService::GetPreferredOutputDeviceDescInner | ✓ | ✓ | ✓ | - | - |
| DeviceCommon | AudioDeviceCommon::GetPreferredOutputDeviceDescInner | ✓ | ✓ | ✓(默认-1) | ✓(默认INVALID) | - |
| PolicyService | AudioPolicyService::GetPreferredOutputDeviceDescInner | ✓ | ✓(默认LOCAL) | ✓(默认-1) | - | - |

## 四、各文件位置汇总

| 类 | 文件路径 |
|----|----------|
| AudioPolicyManager | services/audio_policy/client/service/src/audio_policy_manager_device.cpp |
| AudioPolicyProxy | services/audio_policy/client/service/src/audio_policy_manager_device.cpp |
| AudioPolicyServer | services/audio_policy/server/service/service_main/src/audio_policy_server.cpp |
| AudioDeviceLock | services/audio_policy/server/domain/device/src/audio_device_lock.cpp |
| AudioDeviceCommon | services/audio_policy/server/domain/device/src/audio_device_common.cpp |
| AudioCoreService | services/audio_policy/server/service/service_main/src/audio_core_service.cpp |
| AudioCoreService::EventEntry | services/audio_policy/server/service/service_main/src/audio_core_service_entry.cpp |
| AudioPolicyService | services/audio_policy/server/service/service_main/src/audio_policy_service.cpp |
| AudioPolicyServerHandler | services/audio_policy/server/infra/async_action_handler/src/audio_policy_server_handler.cpp |
| AudioSession | services/audio_policy/server/domain/session/src/audio_session.cpp |
| AudioDeviceStatus | services/audio_policy/server/domain/device/src/audio_device_status.cpp |
| AudioRouterCenter | services/audio_policy/server/domain/router_center/ |

## 五、调用场景说明

| 场景 | 入口函数 | 说明 |
|------|----------|------|
| 应用获取首选输出设备 | AudioPolicyManager::GetPreferredOutputDeviceDescriptors | 标准IPC调用 |
| 应用通过Filter获取设备 | AudioPolicyManager::GetOutputDevice | 带uid和streamId的查询 |
| AudioSession激活 | AudioSession::Activate | session创建时获取默认设备 |
| 设备状态变化 | AudioDeviceStatus::OnDeviceStatusUpdated | 设备连接时查询首选设备 |
| 首选设备更新回调 | HandlePreferredOutputDeviceUpdated | 通知客户端设备变化 |
| AudioSession设备变化 | HandleAudioSessionDeviceChangeEvent | session设备变化通知 |
| VoIP设备获取 | GetProcessDeviceInfo | VoIP场景获取设备信息 |
| 播放能力查询 | IsFastPlaybackSupported等 | 查询设备是否支持特定能力 |