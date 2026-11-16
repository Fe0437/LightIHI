# The single policy every LightPHI-owned C++ target follows.
#
# Call this instead of repeating warnings, the exception/RTTI policy, sanitizer wiring and the
# library version properties at each target. Shared libraries additionally get the project version
# and, on Windows, automatic symbol export.

include(${CMAKE_CURRENT_LIST_DIR}/Warnings.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Sanitizers.cmake)

function(lightphi_configure_target target)
  lightphi_set_warnings(${target})
  lightphi_disable_exceptions(${target})
  lightphi_apply_enabled_sanitizers(${target})

  target_compile_features(${target} PUBLIC cxx_std_23)
  set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)

  get_target_property(type ${target} TYPE)
  if(type STREQUAL "SHARED_LIBRARY")
    set_target_properties(${target} PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION ${PROJECT_VERSION_MAJOR})
    if(WIN32)
      set_target_properties(${target} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    endif()
  endif()
endfunction()

# A program is one folder: every C++ source in it, so adding a file to the folder never changes the
# build. `folder` is relative to the calling CMakeLists.txt.
function(lightphi_add_program target folder)
  file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${folder}/*.cpp")
  if(NOT sources)
    message(FATAL_ERROR "[LightPHI] ${target} has no source under ${folder}")
  endif()
  add_executable(${target} ${sources})
endfunction()
