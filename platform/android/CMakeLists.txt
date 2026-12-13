# Android platform layer. Included from the top-level build when
# OBS_MOBILE_ANDROID=ON.
#
# The JNI entry points must live in a shared object: Kotlin loads it with
# System.loadLibrary("obsphone"), so the output is SHARED and named to match.
#
# Two configurations:
#   - libobs for the NDK ABI is available -> full engine build with Camera2,
#     AAudio and the JNI lifecycle;
#   - libobs is not available -> preview-only build that still attaches a
#     surface and renders the NV12 test pattern through EGL/GLES. This is what
#     the Phase 1 device check uses before libobs-gles exists.

add_library(obsphone SHARED jni-bridge.cpp)

set_target_properties(obsphone PROPERTIES
    OUTPUT_NAME obsphone
    POSITION_INDEPENDENT_CODE ON)

target_include_directories(obsphone PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(obsphone PRIVATE
    mobile_gfx
    mobile_media
    mobile_pattern
    # ANativeWindow_* (surface attach) lives in libandroid.so, so even the
    # preview-only build needs it.
    android
    log)

target_compile_definitions(obsphone PRIVATE
    OBS_PHONE_VERSION="${PROJECT_VERSION}")

target_compile_options(obsphone PRIVATE -Wall -Wextra)

if(TARGET mobile_core)
    target_sources(obsphone PRIVATE
        capture-camera.c
        audio-mic.c)

    target_link_libraries(obsphone PRIVATE
        mobile_core
        mobile_sources
        mediandk
        aaudio)

    target_compile_definitions(obsphone PRIVATE OBS_MOBILE_WITH_LIBOBS=1)
    message(STATUS "Android: full engine build (libobs found)")

    if(LIBOBS_LIBRARY_DIRS)
        set_target_properties(obsphone PROPERTIES
            BUILD_RPATH "${LIBOBS_LIBRARY_DIRS}")
    endif()
else()
    # Preview-only: no obs headers or symbols anywhere in this binary.
    target_compile_definitions(obsphone PRIVATE OBS_MOBILE_WITH_LIBOBS=0)
    message(STATUS
        "Android: preview-only build (no libobs for this ABI). The app shows "
        "the EGL/GLES test pattern; Camera2, AAudio and the engine need "
        "libobs built for Android.")
endif()
