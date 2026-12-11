# Android platform layer. Included from the top-level build when
# OBS_MOBILE_ANDROID=ON and libobs is available for the NDK toolchain.
#
# The JNI entry points must live in a shared object: Kotlin loads it with
# System.loadLibrary("obsphone"), so this target is SHARED and named to match.

add_library(obsphone SHARED
    capture-camera.c
    audio-mic.c
    jni-bridge.cpp)

set_target_properties(obsphone PROPERTIES
    OUTPUT_NAME obsphone
    POSITION_INDEPENDENT_CODE ON)

target_include_directories(obsphone PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(obsphone PRIVATE
    mobile_core
    mobile_gfx
    mobile_media
    mobile_pattern
    android
    log
    mediandk
    aaudio)

target_compile_options(obsphone PRIVATE -Wall -Wextra)

# libobs itself comes from mobile_core's PUBLIC link; keep the run-time search
# path explicit so the packaged .so finds libobs.so at load time.
if(LIBOBS_LIBRARY_DIRS)
    set_target_properties(obsphone PROPERTIES
        BUILD_RPATH "${LIBOBS_LIBRARY_DIRS}")
endif()
