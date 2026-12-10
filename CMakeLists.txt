cmake_minimum_required(VERSION 3.25)

project(obs-studio-for-phone
    VERSION 0.2.0
    DESCRIPTION "Native mobile streaming studio built on libobs"
    LANGUAGES C CXX)

include(cmake/options.cmake)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

find_package(PkgConfig REQUIRED)

if(OBS_MOBILE_HOST OR OBS_MOBILE_TESTS)
    pkg_check_modules(EGL REQUIRED IMPORTED_TARGET egl)
    pkg_check_modules(GLESv2 REQUIRED IMPORTED_TARGET glesv2)
endif()

# ---------------------------------------------------------------------------
# Shared, dependency-free test pattern (also used by the fake camera source)
# ---------------------------------------------------------------------------
add_library(mobile_pattern STATIC platform/common/test-pattern.c)
target_include_directories(mobile_pattern PUBLIC platform/common)
target_compile_options(mobile_pattern PRIVATE -Wall -Wextra)

# ---------------------------------------------------------------------------
# Offscreen EGL/GLES3 preview harness
# ---------------------------------------------------------------------------
if(OBS_MOBILE_HOST AND NOT OBS_MOBILE_ANDROID AND NOT OBS_MOBILE_IOS)
    add_executable(mobile-egl-preview tools/egl-preview/main.c)
    target_link_libraries(mobile-egl-preview PRIVATE
        mobile_pattern PkgConfig::EGL PkgConfig::GLESv2 m)
    target_compile_options(mobile-egl-preview PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# libobs-backed targets (host build uses the system libobs 33.x)
# ---------------------------------------------------------------------------
pkg_check_modules(LIBOBS libobs)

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
    message(WARNING
        "libobs was not found via pkg-config. Building only the EGL preview and "
        "pattern tests. Install libobs-dev / obs-studio to build the mobile core.")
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
    # Phase 1 adds the JNI bridge and Gradle project here.
endif()

if(OBS_MOBILE_IOS)
    message(STATUS "iOS build: sysroot ${CMAKE_OSX_SYSROOT}, "
                   "arch ${CMAKE_OSX_ARCHITECTURES}")
    # Phase 3 adds the ObjC++ bridge and SwiftUI project here.
endif()
