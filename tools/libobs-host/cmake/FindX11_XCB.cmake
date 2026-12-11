# Minimal X11_XCB shim for the host libobs build.
#
# libobs' Linux platform layer calls find_package(X11_XCB REQUIRED) and links
# X11::XCB. Upstream gets that package from its dependency bundle; a distro host
# has the library but no X11_XCBConfig.cmake, so build the imported target from
# pkg-config instead. Nothing here is installed or shipped.

find_package(PkgConfig REQUIRED)
pkg_check_modules(PC_X11_XCB QUIET x11-xcb)

find_path(X11_XCB_INCLUDE_DIR
  NAMES X11/Xlib-xcb.h
  HINTS ${PC_X11_XCB_INCLUDE_DIRS})
find_library(X11_XCB_LIBRARY
  NAMES X11-xcb
  HINTS ${PC_X11_XCB_LIBRARY_DIRS})

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(X11_XCB
  REQUIRED_VARS X11_XCB_LIBRARY X11_XCB_INCLUDE_DIR)

if(X11_XCB_FOUND AND NOT TARGET X11::XCB)
  add_library(X11::XCB UNKNOWN IMPORTED)
  set_target_properties(X11::XCB PROPERTIES
    IMPORTED_LOCATION "${X11_XCB_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${X11_XCB_INCLUDE_DIR}"
    INTERFACE_LINK_LIBRARIES X11::X11)
endif()
