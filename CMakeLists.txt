cmake_minimum_required(VERSION 4.5)

# CMake 4 no longer picks a macOS SDK, and clang-scan-deps from a non-Apple LLVM cannot find the
# system headers without one. A parent project that already chose an SDK keeps its choice.
if(APPLE AND NOT CMAKE_OSX_SYSROOT)
  execute_process(
    COMMAND xcrun --sdk macosx --show-sdk-path
    OUTPUT_VARIABLE LIGHTIHI_MACOS_SDK
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE LIGHTIHI_XCRUN_RESULT)
  if(LIGHTIHI_XCRUN_RESULT EQUAL 0)
    set(CMAKE_OSX_SYSROOT "${LIGHTIHI_MACOS_SDK}" CACHE PATH "macOS SDK" FORCE)
  endif()
endif()

project(LightIHI VERSION 1.0.0 LANGUAGES CXX)

# Compile Swift as separate compile and link steps. The older single-command mode relinks a
# multi-file Swift executable incrementally, fails, and leaves the stale binary for the test to run.
if(POLICY CMP0157)
  cmake_policy(SET CMP0157 NEW)
endif()

include(CTest)
include(FetchContent)
include(cmake/Targets.cmake)

if(NOT TARGET Microsoft.GSL::GSL)
  set(GSL_INSTALL OFF CACHE BOOL "" FORCE)
  set(GSL_TEST OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(
    MicrosoftGSL
    GIT_REPOSITORY https://github.com/microsoft/GSL.git
    GIT_TAG v4.2.2
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(MicrosoftGSL)
endif()

set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(_LIGHTIHI_STANDALONE ON)
else()
  set(_LIGHTIHI_STANDALONE OFF)
endif()

option(LIGHTIHI_BUILD_FAKE_BACKEND "Build the deterministic fake input backend" ${_LIGHTIHI_STANDALONE})
option(LIGHTIHI_BUILD_TESTS "Build the LightIHI conformance and API/ABI smoke tests" ${_LIGHTIHI_STANDALONE})
option(LIGHTIHI_BUILD_EXAMPLES "Build the LightIHI API examples" ${_LIGHTIHI_STANDALONE})
option(LIGHTIHI_BUILD_MANUAL_CHECKS "Build the checks a person runs by hand against a real device" OFF)

add_library(LightIHI SHARED)
add_library(LightIHI::LightIHI ALIAS LightIHI)

file(GLOB _lightihi_modules CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/pen/*.cppm"
     "${CMAKE_CURRENT_SOURCE_DIR}/source/gesture/*.cppm")
target_sources(
  LightIHI
  PUBLIC
  FILE_SET CXX_MODULES
  BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/source"
  FILES ${_lightihi_modules})
lightihi_configure_target(LightIHI)

if(LIGHTIHI_BUILD_FAKE_BACKEND)
  file(GLOB _lightihi_fake_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/backend_fake/*.cpp")
  file(GLOB _lightihi_fake_modules CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/backend_fake/*.cppm")
  add_library(LightIHIFakeBackend SHARED ${_lightihi_fake_sources})
  add_library(LightIHI::FakeBackend ALIAS LightIHIFakeBackend)
  target_sources(
    LightIHIFakeBackend
    PUBLIC FILE_SET CXX_MODULES FILES ${_lightihi_fake_modules})
  target_link_libraries(LightIHIFakeBackend PUBLIC LightIHI::LightIHI)
  target_link_libraries(LightIHIFakeBackend PRIVATE Microsoft.GSL::GSL)
  lightihi_configure_target(LightIHIFakeBackend)
endif()

if(APPLE)
  file(GLOB _lightihi_apple_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/backend_apple/*.cpp")
  add_library(LightIHIAppleInput STATIC ${_lightihi_apple_sources})
  target_include_directories(LightIHIAppleInput PUBLIC source/backend_apple)
  target_link_libraries(LightIHIAppleInput PUBLIC Microsoft.GSL::GSL)
  lightihi_configure_target(LightIHIAppleInput)
endif()

if(APPLE AND CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  enable_language(Swift)
  set(LIGHTIHI_BACKEND "macOS" CACHE INTERNAL "Active LightIHI backend")
  message(STATUS "[LightIHI] Backend: ${LIGHTIHI_BACKEND}")

  execute_process(
    COMMAND xcrun swiftc -print-target-info
    OUTPUT_VARIABLE _lightihi_swift_target_info
    COMMAND_ERROR_IS_FATAL ANY)
  string(JSON _lightihi_swift_resource_path GET "${_lightihi_swift_target_info}" paths runtimeResourcePath)

  set(_lightihi_swift_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
  set(_lightihi_swift_header "${_lightihi_swift_generated_dir}/LightIHIMacOSCapture-Swift.h")
  file(MAKE_DIRECTORY "${_lightihi_swift_generated_dir}")

  file(GLOB _lightihi_capture_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/backend_macos/*.swift")
  add_library(LightIHIMacOSCapture STATIC ${_lightihi_capture_sources})
  set_target_properties(
    LightIHIMacOSCapture
    PROPERTIES Swift_MODULE_NAME LightIHIMacOSCapture
               Swift_MODULE_DIRECTORY "${_lightihi_swift_generated_dir}")
  # Every Swift target that imports the capture module must see the C++ boundary the same way.
  set(LIGHTIHI_SWIFT_INTEROP_OPTIONS
      -cxx-interoperability-mode=default
      "SHELL:-Xcc -fmodule-map-file=${CMAKE_CURRENT_SOURCE_DIR}/source/backend_apple/include/module.modulemap"
      "SHELL:-Xcc -I${CMAKE_CURRENT_SOURCE_DIR}/source/backend_apple")
  target_compile_options(
    LightIHIMacOSCapture
    PRIVATE ${LIGHTIHI_SWIFT_INTEROP_OPTIONS}
            "SHELL:-Xfrontend -clang-header-expose-decls=has-expose-attr"
            -emit-objc-header-path
            "${_lightihi_swift_header}")
  target_link_libraries(LightIHIMacOSCapture PRIVATE Microsoft.GSL::GSL "-framework AppKit")

  file(GLOB _lightihi_backend_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/backend_macos/*.cpp")
  file(GLOB _lightihi_backend_modules CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/backend_macos/*.cppm")
  add_library(LightIHIBackend SHARED ${_lightihi_backend_sources})
  add_library(LightIHI::Backend ALIAS LightIHIBackend)
  add_dependencies(LightIHIBackend LightIHIMacOSCapture)
  set_source_files_properties(
    ${_lightihi_backend_sources}
    PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_STATIC_LIBRARY_PREFIX}LightIHIMacOSCapture${CMAKE_STATIC_LIBRARY_SUFFIX}")
  target_sources(
    LightIHIBackend
    PUBLIC FILE_SET CXX_MODULES FILES ${_lightihi_backend_modules})
  target_include_directories(
    LightIHIBackend
    PRIVATE source/backend_apple)
  target_include_directories(
    LightIHIBackend
    SYSTEM PRIVATE "${_lightihi_swift_generated_dir}" "${_lightihi_swift_resource_path}")
  target_link_libraries(
    LightIHIBackend
    PUBLIC LightIHI::LightIHI
    PRIVATE LightIHIAppleInput LightIHIMacOSCapture Microsoft.GSL::GSL "-framework AppKit")
  lightihi_configure_target(LightIHIBackend)
endif()

if(LIGHTIHI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(LIGHTIHI_BUILD_MANUAL_CHECKS)
  add_subdirectory(tests/manual)
endif()

if(LIGHTIHI_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
