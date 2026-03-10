# Audio Tool - Command Line Tool for Audio Management

## Overview

Audio Tool is a command-line utility for managing audio settings on OpenHarmony. It provides convenient access to audio system management features including volume control, device management, mute settings, and more.

## Features

- **Volume Management**: Get, set, and query volume levels for different stream types
- **Mute Management**: Get and set mute states for audio streams
- **Device Management**: List audio devices and query active devices
- **Microphone Management**: Control microphone mute state
- **Ringer Mode Management**: Get and set ringer mode
- **Audio Parameter Management**: Get and set audio parameters

## Usage

### Help

```bash
audio_tool help
```

### Volume Commands

#### Get Volume Level

```bash
audio_tool volume get --type <volume_type>
```

**Volume Types**: MUSIC, RING, SYSTEM, VOICE_CALL, ALARM, NOTIFICATION, BLUETOOTH_SCO, VOICE_COMMUNICATION, ACCESSIBILITY, ULTRASONIC

**Example**:
```bash
audio_tool volume get --type MUSIC
```

#### Set Volume Level

```bash
audio_tool volume set --type <volume_type> --level <level>
```

**Example**:
```bash
audio_tool volume set --type MUSIC --level 10
```

#### Get Max Volume

```bash
audio_tool volume max --type <volume_type>
```

**Example**:
```bash
audio_tool volume max --type MUSIC
```

#### Get Min Volume

```bash
audio_tool volume min --type <volume_type>
```

**Example**:
```bash
audio_tool volume min --type MUSIC
```

### Mute Commands

#### Get Mute State

```bash
audio_tool mute get --type <volume_type>
```

**Example**:
```bash
audio_tool mute get --type MUSIC
```

#### Set Mute State

```bash
audio_tool mute set --type <volume_type> --mute <true|false>
```

**Example**:
```bash
audio_tool mute set --type MUSIC --mute true
```

### Device Commands

#### List Devices

```bash
audio_tool device list [--flag <device_flag>]
```

**Device Flags**: OUTPUT_DEVICES, INPUT_DEVICES, ALL_DEVICES, COMMUNICATION_DEVICES

**Example**:
```bash
audio_tool device list --flag OUTPUT_DEVICES
```

#### Get Active Devices

```bash
audio_tool device active
```

**Example**:
```bash
audio_tool device active
```

### Microphone Commands

#### Set Microphone Mute

```bash
audio_tool mic mute --mute <true|false>
```

**Example**:
```bash
audio_tool mic mute --mute true
```

#### Get Microphone Status

```bash
audio_tool mic status
```

**Example**:
```bash
audio_tool mic status
```

### Ringer Mode Commands

#### Get Ringer Mode

```bash
audio_tool ringer get
```

**Example**:
```bash
audio_tool ringer get
```

#### Set Ringer Mode

```bash
audio_tool ringer set --mode <ringer_mode>
```

**Ringer Modes**: SILENT, VIBRATE, NORMAL

**Example**:
```bash
audio_tool ringer set --mode SILENT
```

### Audio Parameter Commands

#### Get Audio Parameter

```bash
audio_tool param get --key <parameter_key>
```

**Example**:
```bash
audio_tool param get --key param_key
```

#### Set Audio Parameter

```bash
audio_tool param set --key <parameter_key> --value <parameter_value>
```

**Example**:
```bash
audio_tool param set --key param_key --value param_value
```

## Building

To build the audio_tool:

```bash
./build.sh --product-name <product> --build-target audio_tool
```

## Implementation Details

The tool is implemented following the aarchitecture pattern used in file_tool:

- **Main Entry**: `main.cpp` - Parses command line arguments and dispatches to appropriate handlers
- **Command Framework**: `tools_op.cpp` - Provides command registration and execution framework
- **Command Handlers**: Separate files for each command category (volume, mute, device, mic, ringer, param)
- **Header**: `audio_tool.h` - Common definitions and declarations

## Dependencies

- AudioSystemManager from audio_framework
- Standard C++ libraries
- hilog for logging

## Error Handling

Commands return 0 on success and -1 on failure. Error messages are printed to stderr.

## Notes

- Some commands may require appropriate permissions
- Volume levels are typically in the range 0-15
- Device enumeration may vary depending on connected hardware
