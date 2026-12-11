# Minimal XCB shim for the host libobs build.
#
# libobs calls find_package(XCB REQUIRED XCB OPTIONAL_COMPONENTS XINPUT) and
# links XCB::XCB (plus XCB::XINPUT when present). Distros ship the library but
# not an XCBConfig.cmake, so build the imported targets from pkg-config.

find_package(PkgConfig REQUIRED)
pkg_check_modules(PC_XCB QUIET xcb)
pkg_check_modules(PC_XCB_XINPUT QUIET xcb-xinput)

find_path(XCB_INCLUDE_DIR
  NAMES xcb/xcb.h
  HINTS ${PC_XCB_INCLUDE_DIRS})
find_library(XCB_LIBRARY
  NAMES xcb
  HINTS ${PC_XCB_LIBRARY_DIRS})

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(XCB
  REQUIRED_VARS XCB_LIBRARY XCB_INCLUDE_DIR)

if(XCB_FOUND AND NOT TARGET XCB::XCB)
  add_library(XCB::XCB UNKNOWN IMPORTED)
  set_target_properties(XCB::XCB PROPERTIES
    IMPORTED_LOCATION "${XCB_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${XCB_INCLUDE_DIR}")
endif()

if(PC_XCB_XINPUT_FOUND AND NOT TARGET XCB::XINPUT)
  add_library(XCB::XINPUT INTERFACE IMPORTED)
  set_target_properties(XCB::XINPUT PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${PC_XCB_XINPUT_INCLUDE_DIRS}"
    INTERFACE_LINK_LIBRARIES "${PC_XCB_XINPUT_LIBRARIES}")
endif()
