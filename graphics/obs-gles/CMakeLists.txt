# libobs-gles: the OpenGL ES 3 graphics backend for libobs on mobile.
#
# It is a loadable module, not a library anything links against: libobs calls
# os_dlopen() on it and resolves the exports in <graphics/device-exports.h>.
# That is why it takes only libobs' public headers and never libobs itself.
#
# Host builds (used by tests/libobs-gles) find EGL/GLES through pkg-config.
# The Android build gets EGL and GLESv3 from the NDK sysroot, so it links them
# by bare name and is driven by platform/android/CMakeLists.txt.

cmake_minimum_required(VERSION 3.20)

set(OBS_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio"
    CACHE PATH "obs-studio checkout providing libobs headers")

add_library(obs-gles SHARED
  gles-device.c
  gles-device.h
  gles-texture.c
  gles-shader.c
  gles-shaderparser.c
  gles-shaderparser.h
  gles-unsupported.c)

target_include_directories(obs-gles PRIVATE "${OBS_SOURCE_DIR}/libobs")

# libobs' matrix/vec headers pull in SIMDe for portable SSE; the backend only
# needs the headers, and they are vendored in third_party/simde.
if(SIMDe_INCLUDE_DIR)
  target_include_directories(obs-gles PRIVATE "${SIMDe_INCLUDE_DIR}")
endif()

# The exports in device-exports.h are plain C symbols; nothing may be hidden or
# mangled. libobs looks them up by name at runtime.
set_target_properties(obs-gles PROPERTIES
  C_VISIBILITY_PRESET default
  POSITION_INDEPENDENT_CODE ON
  OUTPUT_NAME "obs-gles")

if(ANDROID)
  # The backend is dlopen()ed by libobs and resolves libobs' symbols when the
  # loader maps it, exactly like libobs-opengl. The NDK links shared objects
  # with --no-undefined by default, which would reject every libobs symbol.
  target_link_options(obs-gles PRIVATE "LINKER:-z,undefs")
  target_link_libraries(obs-gles PRIVATE EGL GLESv3 log)
else()
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(EGL REQUIRED IMPORTED_TARGET egl)
  pkg_check_modules(GLES REQUIRED IMPORTED_TARGET glesv2)
  target_link_libraries(obs-gles PRIVATE PkgConfig::EGL PkgConfig::GLES m)
endif()

if(MSVC)
  target_compile_options(obs-gles PRIVATE /W3)
else()
  target_compile_options(obs-gles PRIVATE -Wall -Wextra)
endif()
