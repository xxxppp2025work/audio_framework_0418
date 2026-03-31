# AudioDebugManager API Reference

## C++
- `AudioDebugManager::GetInstance()`
- `ShowAppAudioDebugInfo(int32_t fd)`
- `ShowAllAudioRenderersDebugInfo(int32_t fd)`
- `ShowAllAudioCapturersDebugInfo(int32_t fd)`
- `ShowAllAudioLoopbacksDebugInfo(int32_t fd)`

## ArkTS (@ohos.multimedia.audio)
- `audio.getAudioDebugManager()`
- `audio.getAudioDebugManager().showAudioDebugInfo(fd?: number): boolean`

## OHAudio C API
- `OH_AudioManager_GetAudioDebugManager(OH_AudioDebugManager **debugManager)`
- `OH_AudioDebugManager_Show(OH_AudioDebugManager *debugManager, int32_t fd)`
