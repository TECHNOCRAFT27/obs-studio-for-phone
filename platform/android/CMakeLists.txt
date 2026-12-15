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

option(OBS_RTMPS_TEST_INSECURE
    "TEST-ONLY: relax RTMPS cert verification for local self-signed servers. OFF by default; never ship ON."
    OFF)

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
    # OBS's obs-outputs plugin sources from the pinned checkout: standalone
    # MP4/FLV muxers plus the RTMP output on vendored librtmp (CRYPTO +
    # USE_MBEDTLS: RTMP and RTMPS; see the defines below). Registered by
    # core/module-registry.c instead of obs_module_load.
    set(OBS_OUTPUTS_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/plugins/obs-outputs")

    target_sources(obsphone PRIVATE
        capture-camera.c
        capture-screen.c
        capture-image.c
        capture-video.c
        audio-mic.c
        encoder-mediacodec.c
        rtmp-service.c
        module-text.c
        # Packet parsers the muxers use; libobs-android doesn't build these.
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/libobs/obs-hevc.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/libobs/obs-av1.c"
        "${OBS_OUTPUTS_DIR}/mp4-output.c"
        "${OBS_OUTPUTS_DIR}/mp4-mux.c"
        "${OBS_OUTPUTS_DIR}/flv-output.c"
        "${OBS_OUTPUTS_DIR}/flv-mux.c"
        "${OBS_OUTPUTS_DIR}/rtmp-stream.c"
        "${OBS_OUTPUTS_DIR}/rtmp-av1.c"
        "${OBS_OUTPUTS_DIR}/rtmp-hevc.c"
        "${OBS_OUTPUTS_DIR}/null-output.c"
        "${OBS_OUTPUTS_DIR}/net-if.c"
        "${OBS_OUTPUTS_DIR}/librtmp/rtmp.c"
        "${OBS_OUTPUTS_DIR}/librtmp/amf.c"
        "${OBS_OUTPUTS_DIR}/librtmp/hashswf.c"
        "${OBS_OUTPUTS_DIR}/librtmp/log.c"
        "${OBS_OUTPUTS_DIR}/librtmp/md5.c"
        "${OBS_OUTPUTS_DIR}/librtmp/parseurl.c"
        "${OBS_OUTPUTS_DIR}/librtmp/cencode.c"
        # Shared helpers mp4-output.c pulls in (chapter markers / path opts).
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/shared/bpm/bpm.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/shared/opts-parser/opts-parser.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/shared/happy-eyeballs/happy-eyeballs.c"
        # libcaption, needed by bpm's MPEG parsing.
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/caption.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/cea708.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/eia608.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/eia608_charmap.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/eia608_from_utf8.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/mpeg.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/scc.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/srt.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/utf8.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/xds.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/src/vtt.c")

    target_include_directories(obsphone PRIVATE
        "${OBS_OUTPUTS_DIR}"
        "${OBS_OUTPUTS_DIR}/librtmp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/shared/bpm"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/shared/opts-parser"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/shared/happy-eyeballs"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio/deps/libcaption/caption"
        "${OBS_ANDROID_DEPS_DIR}/include")

    target_link_libraries(obsphone PRIVATE
        mobile_core
        mobile_sources
        mediandk
        aaudio
        "${OBS_ANDROID_DEPS_DIR}/lib/libjansson.a"
        # swscale (+ its avutil dependency) for capture-image.c's ARGB->NV12
        # conversion; linked statically so sws_* resolve inside obsphone.
        "${OBS_ANDROID_DEPS_DIR}/lib/libswscale.a"
        "${OBS_ANDROID_DEPS_DIR}/lib/libavutil.a"
        "${OBS_ANDROID_DEPS_DIR}/lib/libmbedtls.a"
        "${OBS_ANDROID_DEPS_DIR}/lib/libmbedx509.a"
        "${OBS_ANDROID_DEPS_DIR}/lib/libmbedcrypto.a")

    # 16 KB page-size alignment for Play targetSdk 35+.
    target_link_options(obsphone PRIVATE "LINKER:-z,max-page-size=16384")

    target_compile_definitions(obsphone PRIVATE OBS_MOBILE_WITH_LIBOBS=1)
    # RTMPS on: vendored librtmp with mbedTLS (tools/android-deps/build-mbedtls.sh;
    # dual-licensed, we elect GPL-2.0-or-later — NOTICE.md §7). The Android CA
    # store patch is applied to the pinned submodule at configure time.
    target_compile_definitions(obsphone PRIVATE CRYPTO=1 USE_MBEDTLS=1)
    # TEST-ONLY RTMPS switch (OBS_RTMPS_TEST_INSECURE via
    # -PobsRtmpsTestInsecure=true): defines the macro librtmp's
    # test-insecure patch guards on. Undefined (default) otherwise, so
    # normal builds keep verify-required behaviour.
    if(OBS_RTMPS_TEST_INSECURE)
        target_compile_definitions(obsphone PRIVATE OBS_RTMPS_TEST_INSECURE=1)
        message(WARNING
            "Android: OBS_RTMPS_TEST_INSECURE=ON — TEST-ONLY build, RTMPS "
            "certificate verification relaxed. Do not ship this build.")
    else()
        message(STATUS "Android: OBS_RTMPS_TEST_INSECURE=OFF (default)")
    endif()
    find_program(GIT_EXECUTABLE git)
    if(NOT GIT_EXECUTABLE)
        message(FATAL_ERROR "librtmp: git is required to apply the librtmp patches")
    endif()
    # Both patches always apply (three-state: apply, already-applied, or
    # fail loudly). The test-insecure patch is inert unless the macro
    # above is defined, so it is safe to apply unconditionally.
    set(_rtmp_patches
        "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/libobs-android/patches/librtmp-android-cacerts.patch"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/libobs-android/patches/librtmp-test-insecure.patch")
    set(_obs_submodule "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio")
    foreach(_rtmp_patch IN LISTS _rtmp_patches)
        get_filename_component(_rtmp_patch_name "${_rtmp_patch}" NAME)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" -C "${_obs_submodule}" apply --check "${_rtmp_patch}"
            RESULT_VARIABLE _rtmp_patch_check
            OUTPUT_QUIET ERROR_QUIET)
        if(_rtmp_patch_check EQUAL 0)
            execute_process(
                COMMAND "${GIT_EXECUTABLE}" -C "${_obs_submodule}" apply "${_rtmp_patch}"
                RESULT_VARIABLE _rtmp_patch_apply
                OUTPUT_QUIET ERROR_QUIET)
            if(NOT _rtmp_patch_apply EQUAL 0)
                message(FATAL_ERROR "librtmp: ${_rtmp_patch_name} FAILED to apply (rc=${_rtmp_patch_apply})")
            endif()
            message(STATUS "librtmp: ${_rtmp_patch_name} applied")
        else()
            # Already applied? (reverse-check) — otherwise fail loudly, never silently.
            execute_process(
                COMMAND "${GIT_EXECUTABLE}" -C "${_obs_submodule}" apply --reverse --check "${_rtmp_patch}"
                RESULT_VARIABLE _rtmp_patch_reverse
                OUTPUT_QUIET ERROR_QUIET)
            if(NOT _rtmp_patch_reverse EQUAL 0)
                message(FATAL_ERROR
                    "librtmp: ${_rtmp_patch_name} neither applies nor is already applied. "
                    "Check the obs-studio submodule state (expected pin f2aa9ce) and "
                    "patch tools/libobs-android/patches/${_rtmp_patch_name}.")
            endif()
            message(STATUS "librtmp: ${_rtmp_patch_name} already applied")
        endif()
    endforeach()
    foreach(_mbedtls_lib libmbedtls.a libmbedx509.a libmbedcrypto.a)
        if(NOT EXISTS "${OBS_ANDROID_DEPS_DIR}/lib/${_mbedtls_lib}")
            message(FATAL_ERROR
                "Missing ${OBS_ANDROID_DEPS_DIR}/lib/${_mbedtls_lib}. "
                "Run tools/android-deps/build-mbedtls.sh ${ANDROID_ABI} first.")
        endif()
    endforeach()
    # RTMP/FLV HEVC carriage in obs-outputs (rtmp-hevc.c is compiled above).
    target_compile_definitions(obsphone PRIVATE ENABLE_HEVC=1)
    message(STATUS "Android: full engine build (libobs found)")
    # No BUILD_RPATH: libobs carries SONAME "libobs.so" (see
    # tools/libobs-android), so DT_NEEDED resolves in the APK's lib dir.
    # An rpath here would only bake build-machine paths into the ELF.
else()
    # Preview-only: no obs headers or symbols anywhere in this binary.
    target_compile_definitions(obsphone PRIVATE OBS_MOBILE_WITH_LIBOBS=0)
    message(STATUS
        "Android: preview-only build (no libobs for this ABI). The app shows "
        "the EGL/GLES test pattern; Camera2, AAudio and the engine need "
        "libobs built for Android.")
endif()
