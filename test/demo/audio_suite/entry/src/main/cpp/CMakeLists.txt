# the minimum version of CMake.
cmake_minimum_required(VERSION 3.5.0)
project(Audio)

set(NATIVERENDER_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR})

include_directories(${NATIVERENDER_ROOT_PATH}
                    ${NATIVERENDER_ROOT_PATH}/include)

add_library(entry SHARED
    AudioEdit.cpp
    NodeManager.cpp
    callback/RegisterCallback.cpp
    audioSuiteError/AudioSuiteError.cpp
    audioEffectNode/Equalizer.cpp
    audioEffectNode/EffectNode.cpp
    audioEffectNode/Input.cpp
    audioEffectNode/Output.cpp
    audioEffectNode/VoiceBeautifier.cpp
    audioEffectNode/NoiseReduction.cpp
    audioEffectNode/EnvEffect.cpp
    audioEffectNode/AissEffect.cpp
    audioEffectNode/SoundField.cpp
    audioEffectNode/SoundSpeedTone.cpp
    audioEffectNode/VoiceChange.cpp
    audioEffectNode/SpaceRender.cpp
    # Recording module
    audioRecord/AudioRecord.cpp
    audioRecord/AudioRecord.h
    # Timeline module
    timeline/Timeline.cpp
    timeline/Timeline.h
    timeline/Timeline_napi.cpp
    timeline/Timeline_napi.h
    # NAPI Callback Registration
    callback/RegisterCallbackNapi.cpp
    callback/RegisterCallbackNapi.h
    # Multi-pipeline editing module
    multiPipelineEdit/MultiPipelineEdit.cpp
    multiPipelineEdit/PipelineManager.cpp
    # utils
    utils/Utils.cpp
    utils/Utils.h
    # Real-time playback
    realTimePlay/RealTimePlaying.cpp
)
target_link_libraries(entry PUBLIC
    libace_napi.z.so
    libohaudio.so
    libhilog_ndk.z.so
    libnative_media_codecbase.so
    libohfileuri.so
    libohaudiosuite.so
    libnative_media_avdemuxer.so
    libnative_media_avsource.so
    libnative_media_core.so
)