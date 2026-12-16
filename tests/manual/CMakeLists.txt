# Checks that need a person and a real device. Built only on request and never registered with
# CTest; docs/MANUAL_CHECKS.md says when and how to run them.

if(NOT TARGET LightIHIMacOSCapture)
  return()
endif()

add_library(lightihi_pen_check_window STATIC PenCheckWindow.swift ../support/AppKitEventFixture.swift)
target_compile_options(lightihi_pen_check_window PRIVATE ${LIGHTIHI_SWIFT_INTEROP_OPTIONS})
target_link_libraries(lightihi_pen_check_window PUBLIC LightIHIMacOSCapture Microsoft.GSL::GSL "-framework AppKit")

lightihi_add_program(lightihi_pen_check pen_check)
target_link_libraries(lightihi_pen_check PRIVATE LightIHI::Backend lightihi_pen_check_window)
lightihi_configure_target(lightihi_pen_check)
