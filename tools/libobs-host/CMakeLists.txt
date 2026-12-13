# Host build of libobs on its own, for developing and testing graphics backends.
#
# libobs/CMakeLists.txt assumes its parent (obs-studio/CMakeLists.txt) has
# already included the platform helpers and set the version/destination
# variables, so it cannot be configured directly. This wrapper supplies exactly
# that context: no UI, no plugins, no Qt, no ECM.
#
# Used by the libobs-gles host test on the development host. The Android build uses
# platform/android and does not go through this file.
#
#   git submodule update --init --depth 1 \
#     third_party/obs-studio third_party/simde third_party/uthash
#   cmake -S tools/libobs-host -B build-libobs \
#     -DSIMDe_INCLUDE_DIR=$PWD/third_party/simde \
#     -DUthash_INCLUDE_DIR=$PWD/third_party/uthash/src
#   cmake --build build-libobs --target test-gles
#   ctest --test-dir build-libobs --output-on-failure

cmake_minimum_required(VERSION 3.28...3.30)

set(OBS_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/obs-studio"
    CACHE PATH "obs-studio checkout to build libobs from")
get_filename_component(OBS_SOURCE_DIR "${OBS_SOURCE_DIR}" ABSOLUTE)

if(NOT EXISTS "${OBS_SOURCE_DIR}/libobs/CMakeLists.txt")
  message(FATAL_ERROR
    "OBS_SOURCE_DIR does not look like an obs-studio checkout: ${OBS_SOURCE_DIR}\n"
    "Run: git submodule update --init --depth 1 third_party/obs-studio")
endif()

project(libobs-host LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake"
  "${OBS_SOURCE_DIR}/cmake/common"
  "${OBS_SOURCE_DIR}/cmake/linux"
  "${OBS_SOURCE_DIR}/cmake/finders")

# Version metadata libobs embeds in obsversion.c. The checkout is pinned to
# 33.0.3 by .gitmodules; keep these in sync when the pin moves.
set(OBS_VERSION "33.0.3")
set(OBS_VERSION_CANONICAL "33.0.3")
set(OBS_VERSION_MAJOR 33)
set(OBS_VERSION_MINOR 0)
set(OBS_VERSION_PATCH 3)
set(OBS_BUILD_NUMBER 0)

# Destinations the Linux helper functions expect the parent to have set. They
# only matter for install() and the post-build copy, which the host tests skip.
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

include(helpers)

# libobs selects its platform sources from these flags. Without them it builds
# with no posix platform layer at all, which links but leaves os_event_* and
# friends undefined.
set(OS_LINUX TRUE)

# The Linux platform defaults normally turn these into compile definitions.
# They are baked into libobs as install-relative paths; the host test loads no
# modules, so plausible values are enough.
add_compile_definitions(
  OBS_INSTALL_PREFIX=""
  OBS_DATA_PATH="share/obs"
  OBS_PLUGIN_PATH="lib/obs-plugins"
  OBS_SCRIPT_PLUGIN_PATH="lib/obs-scripting")

# libobs adds deps/libcaption itself, relative to CMAKE_SOURCE_DIR, which is
# this wrapper. Provide the target up front so libobs reuses it.
if(NOT TARGET OBS::caption)
  add_subdirectory("${OBS_SOURCE_DIR}/deps/libcaption" "${CMAKE_BINARY_DIR}/deps/libcaption")
endif()

add_subdirectory("${OBS_SOURCE_DIR}/libobs" libobs)

# libobs expects the parent to list its core modules; the host build has none.
set(OBS_MODULES_ENABLED "")
set_obs_core_modules()

# The GLES backend, built next to libobs so the host test can dlopen it.
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../graphics/obs-gles" obs-gles)

# Milestone 1 of Phase 2: libobs loads libobs-gles, renders offscreen and reads
# the colour back. Skipped (77) when the backend is not built.
enable_testing()
add_executable(test-gles test-gles.c)
target_link_libraries(test-gles PRIVATE libobs)
add_dependencies(test-gles obs-gles)
add_test(NAME gles_offscreen COMMAND test-gles $<TARGET_FILE:obs-gles>)
set_tests_properties(gles_offscreen PROPERTIES SKIP_RETURN_CODE 77)

# Milestone 2: an OBS effect compiles to GLSL ES and a textured quad draws.
add_executable(test-effect test-effect.c)
target_link_libraries(test-effect PRIVATE libobs)
add_dependencies(test-effect obs-gles)
add_test(NAME gles_effect COMMAND test-effect $<TARGET_FILE:obs-gles>)
set_tests_properties(gles_effect PROPERTIES SKIP_RETURN_CODE 77)

# The effects that ship with libobs (includes, helper functions, sampler states,
# ddx/ddy, texture_rect, several techniques per file) compile on GLES too. The
# obs-studio checkout is already required for the host build, so its data dir is
# a stable input.
add_executable(test-effects test-effects.c)
target_link_libraries(test-effects PRIVATE libobs)
add_dependencies(test-effects obs-gles)
add_test(NAME gles_effects
  COMMAND test-effects $<TARGET_FILE:obs-gles> "${OBS_SOURCE_DIR}/libobs/data")
set_tests_properties(gles_effects PROPERTIES SKIP_RETURN_CODE 77)

# Milestone 3: the OBS conversion effect renders the shared NV12 test pattern.
# Luma goes through GS_R8, chroma through GS_R8G8, and format_conversion.effect's
# NV12_Reverse technique (the one obs-source.c uses for async NV12 frames) draws
# it with gs_draw(GS_TRIS, 0, 3) and no vertex buffer.
add_executable(test-nv12 test-nv12.c
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/common/test-pattern.c")
target_link_libraries(test-nv12 PRIVATE libobs)
target_include_directories(test-nv12 PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/common")
add_dependencies(test-nv12 obs-gles)
add_test(NAME gles_nv12
  COMMAND test-nv12 $<TARGET_FILE:obs-gles> "${OBS_SOURCE_DIR}/libobs/data")
set_tests_properties(gles_nv12 PROPERTIES SKIP_RETURN_CODE 77)

# Milestone 4: the engine itself. obs_reset_video() loads libobs-gles, compiles
# the core effects and starts the video thread; obs_display then drives the
# render loop (load swapchain, resize, begin scene, draw, present) from that
# thread, exactly as it will on an Android surface.
add_executable(test-engine test-engine.c
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/host/fake-camera.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/common/test-pattern.c")
target_link_libraries(test-engine PRIVATE libobs)
target_include_directories(test-engine PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/common"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/host")
add_dependencies(test-engine obs-gles)
add_test(NAME gles_engine
  COMMAND test-engine $<TARGET_FILE:obs-gles> "${OBS_SOURCE_DIR}/libobs/data")
set_tests_properties(gles_engine PROPERTIES SKIP_RETURN_CODE 77)

# Milestone 5: capture lifecycle through the mobile core API. The host has no
# Camera2/AAudio, so the core swaps in the fake pattern source as the camera;
# what is verified is start/rotate/stop against a live display.
add_executable(test-capture test-capture.c
  "${CMAKE_CURRENT_SOURCE_DIR}/../../core/mobile-context.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../core/module-registry.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/host/fake-camera.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/common/test-pattern.c")
target_link_libraries(test-capture PRIVATE libobs)
target_include_directories(test-capture PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../core"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/common"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../platform/host")
target_compile_definitions(test-capture PRIVATE OBS_MOBILE_FAKE_SOURCES=1)
add_dependencies(test-capture obs-gles)
add_test(NAME gles_capture
  COMMAND test-capture $<TARGET_FILE:obs-gles> "${OBS_SOURCE_DIR}/libobs/data")
set_tests_properties(gles_capture PROPERTIES SKIP_RETURN_CODE 77)
