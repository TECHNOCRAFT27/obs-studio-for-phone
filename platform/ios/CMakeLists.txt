# iOS platform layer. Only configured when OBS_MOBILE_IOS=ON on an Apple
# platform (macOS host with Xcode). The libobs iOS build itself (platform
# layer without X11/AppKit) is not yet wired — see docs/phase-3.md — so this
# file builds our sources as a static library to link once a libobs target
# exists, and is a no-op everywhere else.

if(NOT APPLE)
    return()
endif()

add_library(mobile_ios STATIC
    capture-ios.mm
    encoder-videotoolbox.mm
    ios-bridge.mm)

target_include_directories(mobile_ios PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../common)

target_compile_options(mobile_ios PRIVATE -fobjc-arc)

find_library(AVFOUNDATION_FRAMEWORK AVFoundation REQUIRED)
find_library(AUDIOTOOLBOX_FRAMEWORK AudioToolbox REQUIRED)
find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
find_library(COREVIDEO_FRAMEWORK CoreVideo REQUIRED)
find_library(VIDEOTOOLBOX_FRAMEWORK VideoToolbox REQUIRED)

target_link_libraries(mobile_ios PRIVATE
    mobile_core
    mobile_media
    ${AVFOUNDATION_FRAMEWORK}
    ${AUDIOTOOLBOX_FRAMEWORK}
    ${COREFOUNDATION_FRAMEWORK}
    ${COREVIDEO_FRAMEWORK}
    ${VIDEOTOOLBOX_FRAMEWORK})

message(STATUS "iOS: mobile_ios sources enabled (libobs iOS build pending, "
               "see docs/phase-3.md)")
