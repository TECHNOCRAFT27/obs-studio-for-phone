cmake_minimum_required(VERSION 3.25)

project(obs-studio-for-phone
    VERSION 0.4.0
    DESCRIPTION "Native mobile streaming studio built on libobs"
    LANGUAGES C CXX)

include(cmake/options.cmake)

# module-registry.c tests this as a preprocessor macro; without the
# definition the fake camera silently never registers (milestone 4's Android
# attach would have failed on device for exactly that reason).
if(OBS_MOBILE_FAKE_SOURCES)
    add_compile_definitions(OBS_MOBILE_FAKE_SOURCES=1)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

# The NDK has no pkg-config: EGL/GLES and every other dependency come from the
# toolchain sysroot, and libobs for Android is a Phase 2 input. Everything that
# pkg-config finds is therefore host-only.
if(NOT ANDROID)
    find_package(PkgConfig REQUIRED)

    if(OBS_MOBILE_HOST OR OBS_MOBILE_TESTS)
        pkg_check_modules(EGL REQUIRED IMPORTED_TARGET egl)
        pkg_check_modules(GLESv2 REQUIRED IMPORTED_TARGET glesv2)
    endif()
endif()

# ---------------------------------------------------------------------------
# Shared, dependency-free test pattern (also used by the fake camera source)
# ---------------------------------------------------------------------------
add_library(mobile_pattern STATIC platform/common/test-pattern.c)
target_include_directories(mobile_pattern PUBLIC platform/common)
target_compile_options(mobile_pattern PRIVATE -Wall -Wextra)

# ---------------------------------------------------------------------------
# YUV format conversion (Camera2 YUV_420_888 -> NV12). Pure C, host-tested;
# the Android capture source is the only caller on device.
# ---------------------------------------------------------------------------
add_library(mobile_media STATIC platform/common/yuv.c)
target_include_directories(mobile_media PUBLIC platform/common)
target_compile_options(mobile_media PRIVATE -Wall -Wextra)

# ---------------------------------------------------------------------------
# gfx: EGL context + GLES3 NV12 renderer + GLSL ES translation.
# iOS uses Metal, so this target is not built there (Phase 3).
# ---------------------------------------------------------------------------
if(NOT OBS_MOBILE_IOS)
    add_library(mobile_gfx STATIC
        gfx/egl-context.c
        gfx/gles-renderer.c
        gfx/gles-shader.c
        core/mobile-display.c)
    target_include_directories(mobile_gfx PUBLIC gfx core)
    target_compile_options(mobile_gfx PRIVATE -Wall -Wextra)

    if(ANDROID)
        # The NDK ships EGL and GLES3; no pkg-config on device builds.
        target_link_libraries(mobile_gfx PUBLIC EGL GLESv3)
    else()
        target_link_libraries(mobile_gfx PUBLIC
            PkgConfig::EGL PkgConfig::GLESv2 m)
    endif()
endif()

# ---------------------------------------------------------------------------
# Offscreen EGL/GLES3 preview harness
# ---------------------------------------------------------------------------
if(OBS_MOBILE_HOST AND NOT OBS_MOBILE_ANDROID AND NOT OBS_MOBILE_IOS)
    add_executable(mobile-egl-preview tools/egl-preview/main.c)
    target_link_libraries(mobile-egl-preview PRIVATE
        mobile_gfx mobile_pattern)
    target_compile_options(mobile-egl-preview PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# libobs-backed targets (host build uses the system libobs 33.x)
# ---------------------------------------------------------------------------
if(NOT ANDROID)
    pkg_check_modules(LIBOBS libobs)
endif()

if(LIBOBS_FOUND)
    # Arch ships the headers in /usr/include/obs but its libobs.pc advertises
    # -I/usr/include, so resolve the directory that actually contains obs.h.
    find_path(LIBOBS_OBS_INCLUDE_DIR obs.h
        PATHS ${LIBOBS_INCLUDE_DIRS} ${LIBOBS_INCLUDE_DIRS}/obs)

    function(mobile_link_libobs target)
        target_include_directories(${target} PUBLIC
            ${LIBOBS_OBS_INCLUDE_DIR} ${LIBOBS_INCLUDE_DIRS})
        # libobs public headers pull in SIMDe on non-MSVC toolchains.
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/simde/simde")
            target_include_directories(${target} PUBLIC
                "${CMAKE_CURRENT_SOURCE_DIR}/third_party/simde")
        else()
            find_path(SIMDE_INCLUDE_DIR simde/x86/sse2.h)
            if(SIMDE_INCLUDE_DIR)
                target_include_directories(${target} PUBLIC
                    ${SIMDE_INCLUDE_DIR})
            else()
                message(WARNING
                    "SIMDe headers not found. Install libsimde-dev or run "
                    "`git submodule update --init third_party/simde`.")
            endif()
        endif()
        target_link_directories(${target} PUBLIC ${LIBOBS_LIBRARY_DIRS})
        target_link_libraries(${target} PUBLIC ${LIBOBS_LIBRARIES})
    endfunction()

    add_library(mobile_core STATIC
        core/mobile-context.c
        core/module-registry.c)
    target_include_directories(mobile_core PUBLIC core)
    mobile_link_libobs(mobile_core)
    target_compile_options(mobile_core PRIVATE -Wall -Wextra)

    add_library(mobile_sources STATIC platform/host/fake-camera.c)
    mobile_link_libobs(mobile_sources)
    target_link_libraries(mobile_sources PUBLIC mobile_pattern)
    target_include_directories(mobile_sources PUBLIC platform/host)
    target_compile_options(mobile_sources PRIVATE -Wall -Wextra)

    add_library(mobile INTERFACE)
    target_link_libraries(mobile INTERFACE mobile_core mobile_sources)
else()
    # Expected on Android: libobs for the NDK ABI is a Phase 2 input, so the
    # warning would only be noise there.
    if(NOT ANDROID)
        message(WARNING
            "libobs was not found via pkg-config. Building only the EGL preview and "
            "pattern tests. Install libobs-dev / obs-studio to build the mobile core.")
    endif()
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(OBS_MOBILE_TESTS)
    enable_testing()

    add_executable(mobile-pattern-test tests/host/test_pattern.c)
    target_link_libraries(mobile-pattern-test PRIVATE mobile_pattern)
    target_compile_options(mobile-pattern-test PRIVATE -Wall -Wextra)
    add_test(NAME pattern_golden COMMAND mobile-pattern-test)

    add_executable(mobile-yuv-test tests/host/yuv.c)
    target_link_libraries(mobile-yuv-test PRIVATE mobile_media)
    target_compile_options(mobile-yuv-test PRIVATE -Wall -Wextra)
    add_test(NAME yuv_convert COMMAND mobile-yuv-test)

    if(TARGET mobile_gfx)
        add_executable(mobile-gles-shader-test tests/host/gles_shader.c)
        target_link_libraries(mobile-gles-shader-test PRIVATE mobile_gfx)
        target_compile_options(mobile-gles-shader-test PRIVATE -Wall -Wextra)
        add_test(NAME gles_shader COMMAND mobile-gles-shader-test)
        set_tests_properties(gles_shader PROPERTIES SKIP_RETURN_CODE 77)

        add_executable(mobile-renderer-test tests/host/renderer_golden.c)
        target_link_libraries(mobile-renderer-test PRIVATE
            mobile_gfx mobile_pattern)
        target_compile_options(mobile-renderer-test PRIVATE -Wall -Wextra)
        add_test(NAME renderer_golden COMMAND mobile-renderer-test)
        set_tests_properties(renderer_golden PROPERTIES SKIP_RETURN_CODE 77)

        add_executable(mobile-display-test tests/host/display_pipeline.c)
        target_link_libraries(mobile-display-test PRIVATE
            mobile_gfx mobile_pattern)
        target_compile_options(mobile-display-test PRIVATE -Wall -Wextra)
        add_test(NAME display_pipeline COMMAND mobile-display-test)
        set_tests_properties(display_pipeline PROPERTIES
            SKIP_RETURN_CODE 77)
    endif()

    if(TARGET mobile-egl-preview)
        add_test(NAME egl_preview COMMAND mobile-egl-preview --frames 2 --quiet)
        set_tests_properties(egl_preview PROPERTIES SKIP_RETURN_CODE 77)
    endif()

    if(LIBOBS_FOUND)
        add_executable(mobile-source-registration-test
            tests/host/source_registration.c)
        target_link_libraries(mobile-source-registration-test PRIVATE
            mobile_sources)
        target_compile_options(mobile-source-registration-test PRIVATE
            -Wall -Wextra)
        add_test(NAME source_registration
            COMMAND mobile-source-registration-test)
    endif()
endif()

# ---------------------------------------------------------------------------
# Platform guidance
# ---------------------------------------------------------------------------
if(OBS_MOBILE_ANDROID)
    message(STATUS "Android build: NDK ${ANDROID_NDK}, ABI ${ANDROID_ABI}, "
                   "API ${ANDROID_PLATFORM}")

    # Phase 2: libobs is built from the vendored checkout for this ABI. The
    # dependency prefix (FFmpeg 8.x + jansson) defaults to an untracked local
    # build; without it the app still builds in preview-only mode.
    if(NOT OBS_ANDROID_DEPS_DIR)
        set(_obs_android_deps_default
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/android-deps/${ANDROID_ABI}")
        if(EXISTS "${_obs_android_deps_default}/include/jansson.h")
            set(OBS_ANDROID_DEPS_DIR "${_obs_android_deps_default}")
        endif()
    endif()

    # Real-deps gate: an ABI prefix whose FFmpeg archives are stubs (the
    # x86_64 placeholder .a files are 8 bytes each) must not flip the build
    # into engine mode and fail at link time. A real libavformat.a is
    # megabytes (arm64: ~2.4MB); stubs are tiny by construction, so size
    # is the marker. Engine stays ON only for a real prefix.
    set(_obs_engine_ffmpeg_real OFF)
    if(OBS_ANDROID_DEPS_DIR AND EXISTS
       "${OBS_ANDROID_DEPS_DIR}/lib/libavformat.a")
        file(SIZE "${OBS_ANDROID_DEPS_DIR}/lib/libavformat.a"
             _obs_avformat_size)
        if(_obs_avformat_size GREATER 1048576)
            set(_obs_engine_ffmpeg_real ON)
        endif()
    endif()

    if(_obs_engine_ffmpeg_real AND EXISTS
       "${CMAKE_CURRENT_SOURCE_DIR}/third_party/obs-studio/libobs/CMakeLists.txt")
        add_subdirectory(tools/libobs-android)
        set(OBS_ANDROID_ENGINE ON)

        # The mobile core and the deterministic test-pattern source, now
        # against the Android libobs target (the host path uses pkg-config).
        add_library(mobile_core STATIC
            core/mobile-context.c
            core/module-registry.c)
        target_include_directories(mobile_core PUBLIC core)
        # mobile-context.c asks the Android camera source for its window.
        target_include_directories(mobile_core PRIVATE platform/android)
        target_link_libraries(mobile_core PUBLIC libobs)
        target_compile_options(mobile_core PRIVATE -Wall -Wextra)

        add_library(mobile_sources STATIC platform/host/fake-camera.c)
        target_link_libraries(mobile_sources PUBLIC libobs mobile_pattern)
        target_include_directories(mobile_sources PUBLIC platform/host)
        target_compile_options(mobile_sources PRIVATE -Wall -Wextra)

        add_library(mobile INTERFACE)
        target_link_libraries(mobile INTERFACE mobile_core mobile_sources)

        message(STATUS "Android: libobs engine enabled "
                       "(deps: ${OBS_ANDROID_DEPS_DIR})")
    else()
        message(STATUS
            "Android: real libobs deps not found at "
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/android-deps/${ANDROID_ABI} "
            "(missing, or FFmpeg libavformat.a is a <1MB stub); "
            "building the preview-only APK. Set OBS_ANDROID_DEPS_DIR to a "
            "prefix with real FFmpeg/jansson libs to build the engine.")
    endif()

    add_subdirectory(platform/android)
endif()

if(OBS_MOBILE_IOS)
    message(STATUS "iOS build: sysroot ${CMAKE_OSX_SYSROOT}, "
                   "arch ${CMAKE_OSX_ARCHITECTURES}")
    # Phase 3: capture/encoder/bridge sources exist; the libobs iOS build
    # and the graphics backend decision are documented in docs/phase-3.md.
    if(TARGET mobile_core)
        add_subdirectory(platform/ios)
    else()
        message(STATUS "iOS: libobs target not yet available; "
                       "platform/ios sources are staged but not built")
    endif()
endif()
