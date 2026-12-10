# Android NDK toolchain wrapper.
#
#   cmake -S . -B build-android \
#     -DCMAKE_TOOLCHAIN_FILE=cmake/android.toolchain.cmake \
#     -DOBS_MOBILE_ANDROID=ON \
#     -DANDROID_NDK=/path/to/ndk
#
# Requires NDK r27 or newer (16 KB page-size support for Android 15+).

if(NOT DEFINED ANDROID_NDK)
    if(DEFINED ENV{ANDROID_NDK_HOME})
        set(ANDROID_NDK "$ENV{ANDROID_NDK_HOME}")
    elseif(DEFINED ENV{ANDROID_NDK_ROOT})
        set(ANDROID_NDK "$ENV{ANDROID_NDK_ROOT}")
    else()
        message(FATAL_ERROR
            "Set ANDROID_NDK, ANDROID_NDK_HOME or ANDROID_NDK_ROOT to an "
            "Android NDK r27+ installation.")
    endif()
endif()

set(ANDROID_ABI "arm64-v8a" CACHE STRING "Target ABI (arm64-v8a for v1)")
set(ANDROID_PLATFORM "android-29" CACHE STRING "Minimum API level")
set(ANDROID_STL "c++_static" CACHE STRING "C++ runtime for libobs and skia-free code")
set(ANDROID_ARM_NEON ON CACHE BOOL "")
# Android 15+ devices can use 16 KB pages; the NDK must align shared libs.
set(ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES ON CACHE BOOL "")

include("${ANDROID_NDK}/build/cmake/android.toolchain.cmake")

set(CMAKE_ANDROID_API ${ANDROID_PLATFORM})
