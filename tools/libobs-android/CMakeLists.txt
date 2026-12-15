# Android build of libobs.
#
# libobs/CMakeLists.txt expects its parent (obs-studio/CMakeLists.txt) to have
# set up the platform helpers and version metadata, and it has no Android
# platform branch. This wrapper supplies that context and adds the POSIX/Android
# platform layer the same way cmake/os-linux.cmake does, minus X11, XCB, dbus and
# udev (which have no place on a phone).
#
# Included from the top-level build when OBS_MOBILE_ANDROID=ON. Requires:
#   - the NDK toolchain (CMAKE_TOOLCHAIN_FILE=cmake/android.toolchain.cmake)
#   - arm64-v8a FFmpeg 8.x (LGPL, avformat/avcodec/avutil/swscale/swresample)
#   - arm64-v8a jansson, both under OBS_ANDROID_DEPS_DIR
#
#   cmake -S . -B build-android \
#     -DCMAKE_TOOLCHAIN_FILE=cmake/android.toolchain.cmake \
#     -DOBS_MOBILE_ANDROID=ON \
#     -DOBS_ANDROID_DEPS_DIR=/path/to/arm64-v8a/prefix

if(NOT ANDROID)
  message(FATAL_ERROR "tools/libobs-android is only for Android builds")
endif()

set(OBS_SOURCE_DIR "${CMAKE_SOURCE_DIR}/third_party/obs-studio"
    CACHE PATH "obs-studio checkout to build libobs from")
get_filename_component(OBS_SOURCE_DIR "${OBS_SOURCE_DIR}" ABSOLUTE)

if(NOT EXISTS "${OBS_SOURCE_DIR}/libobs/CMakeLists.txt")
  message(FATAL_ERROR
    "OBS_SOURCE_DIR does not look like an obs-studio checkout: ${OBS_SOURCE_DIR}\n"
    "Run: git submodule update --init --depth 1 third_party/obs-studio")
endif()

if(NOT OBS_ANDROID_DEPS_DIR)
  set(OBS_ANDROID_DEPS_DIR "${CMAKE_SOURCE_DIR}/third_party/android-deps/${ANDROID_ABI}"
      CACHE PATH "Prefix with the Android FFmpeg/jansson build for this ABI")
endif()
get_filename_component(OBS_ANDROID_DEPS_DIR "${OBS_ANDROID_DEPS_DIR}" ABSOLUTE)
if(NOT EXISTS "${OBS_ANDROID_DEPS_DIR}/include/jansson.h")
  message(FATAL_ERROR
    "OBS_ANDROID_DEPS_DIR does not contain the Android dependency prefix: "
    "${OBS_ANDROID_DEPS_DIR}\n"
    "Build FFmpeg 8.x and jansson for ${ANDROID_ABI} and point "
    "OBS_ANDROID_DEPS_DIR at the install prefix.")
endif()
message(STATUS "Android libobs deps: ${OBS_ANDROID_DEPS_DIR}")

list(APPEND CMAKE_MODULE_PATH
  "${OBS_SOURCE_DIR}/cmake/common"
  "${OBS_SOURCE_DIR}/cmake/finders")

# The NDK toolchain restricts find_* to the sysroot. Append the dependency
# prefix as another find root so find_library/find_path see the arm64 FFmpeg and
# jansson without also sniffing the host's /usr/lib.
list(APPEND CMAKE_FIND_ROOT_PATH "${OBS_ANDROID_DEPS_DIR}")

# Version metadata libobs embeds in obsversion.c. Keep in sync with the
# .gitmodules pin (33.0.3).
set(OBS_VERSION "33.0.3")
set(OBS_VERSION_CANONICAL "33.0.3")
set(OBS_VERSION_MAJOR 33)
set(OBS_VERSION_MINOR 0)
set(OBS_VERSION_PATCH 3)
set(OBS_BUILD_NUMBER 0)

# Destinations the helpers expect the parent to have set; install() is not used.
set(OBS_OUTPUT_DIR "${CMAKE_BINARY_DIR}")
set(OBS_LIBRARY_DESTINATION lib)
set(OBS_PLUGIN_DESTINATION lib/obs-plugins)
set(OBS_EXECUTABLE_DESTINATION bin)
set(OBS_DATA_DESTINATION share/obs)
set(OBS_INCLUDE_DESTINATION include)
set(OBS_SCRIPT_PLUGIN_DESTINATION lib/obs-scripting)
set(OBS_SOVERSION "${OBS_VERSION_MAJOR}")
set(OBS_EXECUTABLE_RPATH "")
set(OBS_LIBRARY_RPATH "")
set(OBS_MODULE_RPATH "")

# Only the common helpers: cmake/linux/helpers.cmake adds desktop install and
# post-build copy rules (../lib/obs-plugins, .so.0 legacy symlinks) that make no
# sense inside an APK.
include(helpers_common)

# libobs calls this for its own target. The desktop implementations add
# VERSION/SOVERSION plus install rules and post-build copies into an
# OBS_OUTPUT_DIR layout. None of that applies to a library that is packaged
# straight into an APK: Android wants a plain libobs.so with no SONAME, so the
# version properties are dropped and everything else is applied as-is.
function(set_target_properties_obs target)
  cmake_parse_arguments(PARSE_ARGV 0 _stpo "" "" PROPERTIES)
  while(_stpo_PROPERTIES)
    list(POP_FRONT _stpo_PROPERTIES key value)
    if(NOT key STREQUAL "VERSION" AND NOT key STREQUAL "SOVERSION")
      set_property(TARGET ${target} PROPERTY ${key} "${value}")
    endif()
  endwhile()
endfunction()

# Android is a POSIX platform, but it is not desktop Linux: no X11/XCB/dbus.
if(NOT SIMDe_INCLUDE_DIR)
  set(SIMDe_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/third_party/simde" CACHE PATH "")
endif()
if(NOT Uthash_INCLUDE_DIR)
  set(Uthash_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/third_party/uthash/src" CACHE PATH "")
endif()

# Build the caption library once, here (libobs looks for it relative to
# CMAKE_SOURCE_DIR, which is the app repo, not obs-studio).
if(NOT TARGET OBS::caption)
  add_subdirectory("${OBS_SOURCE_DIR}/deps/libcaption"
                   "${CMAKE_BINARY_DIR}/deps/libcaption")
endif()

add_subdirectory("${OBS_SOURCE_DIR}/libobs" libobs)

# libobs expects its parent to list core modules and generates
# obs-core-modules.c into the libobs build dir, so this must come after
# add_subdirectory(libobs). The mobile app registers its sources statically
# instead of scanning for plugins, so the list stays empty.
set(OBS_MODULES_ENABLED "")
set_obs_core_modules()

# The POSIX platform layer. obs-android.c replaces obs-nix.c: there is no
# desktop, so hotkeys are inert and data files come from obs_add_data_path()
# (the app extracts the effect files from its assets).
target_sources(libobs PRIVATE
  "${OBS_SOURCE_DIR}/libobs/util/platform-nix.c"
  "${OBS_SOURCE_DIR}/libobs/util/threading-posix.c"
  "${OBS_SOURCE_DIR}/libobs/util/threading-posix.h"
  "${OBS_SOURCE_DIR}/libobs/util/pipe-posix.c"
  "${OBS_SOURCE_DIR}/libobs/audio-monitoring/null/null-audio-monitoring.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/obs-android.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/compat/uuid.c")

target_include_directories(libobs PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/compat")

target_compile_definitions(libobs PRIVATE
  OBS_INSTALL_PREFIX=""
  $<$<COMPILE_LANG_AND_ID:C,Clang>:_GNU_SOURCE>)

target_link_libraries(libobs PRIVATE
  android
  log
  ${CMAKE_DL_LIBS}
  m)

# Android ships libraries as plain lib<name>.so inside the APK. A SOVERSION
# would produce libobs.so.33, which the package step does not accept — but
# the SONAME must still be exactly "libobs.so". With NO_SONAME the linker
# records the *path* it was handed in dependents' DT_NEEDED (an absolute
# build-machine path), and the on-device loader then looks for the library
# at that path instead of in the APK. That was the v0.4.0-rc.1 startup crash.
set_target_properties(libobs PROPERTIES
  OUTPUT_NAME obs
  VERSION ""
  SOVERSION ""
  SONAME "libobs.so")

# 16 KB page-size alignment: required for Play uploads targeting SDK 35+.
target_link_options(libobs PRIVATE "LINKER:-z,max-page-size=16384")

# libobs-gles is dlopen()ed by libobs; build it next to it for the APK.
# Same SONAME rule: it must match the packaged file name exactly.
add_subdirectory("${CMAKE_SOURCE_DIR}/graphics/obs-gles" obs-gles)
set_target_properties(obs-gles PROPERTIES SONAME "libobs-gles.so")
target_link_options(obs-gles PRIVATE "LINKER:-z,max-page-size=16384")
