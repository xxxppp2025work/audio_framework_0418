# AudioDebugManager Developer Guide

## Integration
1. Register object after create.
2. Unregister object before release.
3. Use show APIs for runtime snapshot output.

## Testing Assets
- CLI tool: `test/unittest/audiodebugclient.cpp`
- Native UT: `test/unittest/audio_debug_manager_unit_test.cpp`
- OHAudio UT: `frameworks/native/ohaudio/test/unittest/oh_audio_debug_manager_test`
- Fuzzer: `test/fuzztest/audiodebugmanager_fuzzer`

## Notes
- `fd < 0` means hilog output.
- Internal registries are protected by mutex.
- Debug show path should keep low overhead and avoid long lock holding.
