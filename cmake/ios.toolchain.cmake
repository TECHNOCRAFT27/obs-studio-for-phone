# iOS toolchain wrapper (Phase 3).
#
#   cmake -S . -B build-ios \
#     -DCMAKE_TOOLCHAIN_FILE=cmake/ios.toolchain.cmake \
#     -DOBS_MOBILE_IOS=ON
#
# Must run on macOS with Xcode installed.

if(NOT APPLE)
    message(FATAL_ERROR "iOS builds require macOS with Xcode installed.")
endif()

set(CMAKE_SYSTEM_NAME iOS)
set(CMAKE_SYSTEM_VERSION 16.0)
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "iOS architecture")
set(CMAKE_OSX_DEPLOYMENT_TARGET "16.0" CACHE STRING "Minimum iOS version")

if(NOT DEFINED CMAKE_OSX_SYSROOT)
    set(CMAKE_OSX_SYSROOT "iphoneos" CACHE STRING "iOS SDK")
endif()

# Phase 3 uses static libraries, not embedded frameworks or dylibs.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
