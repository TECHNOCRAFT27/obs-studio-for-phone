# Build options shared by all platforms.

option(OBS_MOBILE_ANDROID "Build the Android target (requires the NDK toolchain)"
       OFF)
option(OBS_MOBILE_IOS "Build the iOS target (requires macOS + Xcode)" OFF)
option(OBS_MOBILE_HOST "Build host tools and the offscreen EGL preview" ON)
option(OBS_MOBILE_TESTS "Build host tests" ON)
option(OBS_MOBILE_FAKE_SOURCES
       "Register deterministic fake capture sources (test patterns)" ON)

set(OBS_MOBILE_GRAPHICS "gles" CACHE STRING
    "Graphics backend: gles (Android/host) or metal (iOS)")
set_property(CACHE OBS_MOBILE_GRAPHICS PROPERTY STRINGS gles metal)

if(OBS_MOBILE_ANDROID AND OBS_MOBILE_IOS)
    message(FATAL_ERROR "Configure Android and iOS in separate build trees.")
endif()

if(OBS_MOBILE_ANDROID AND NOT ANDROID)
    message(FATAL_ERROR
        "OBS_MOBILE_ANDROID=ON requires the NDK toolchain. Reconfigure with:\n"
        "  cmake -S . -B build-android \\\n"
        "    -DCMAKE_TOOLCHAIN_FILE=cmake/android.toolchain.cmake \\\n"
        "    -DOBS_MOBILE_ANDROID=ON")
endif()

if(OBS_MOBILE_IOS AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    message(FATAL_ERROR
        "OBS_MOBILE_IOS=ON requires the iOS toolchain. Reconfigure with:\n"
        "  cmake -S . -B build-ios \\\n"
        "    -DCMAKE_TOOLCHAIN_FILE=cmake/ios.toolchain.cmake \\\n"
        "    -DOBS_MOBILE_IOS=ON")
endif()

if(NOT OBS_MOBILE_GRAPHICS MATCHES "^(gles|metal)$")
    message(FATAL_ERROR
        "OBS_MOBILE_GRAPHICS must be 'gles' or 'metal', got "
        "'${OBS_MOBILE_GRAPHICS}'.")
endif()
