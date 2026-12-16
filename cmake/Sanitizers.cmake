# Optional sanitizer instrumentation for LightIHI-owned C++ targets.
#
# The presets turn these on; nothing is instrumented by default. Compile options stay PRIVATE, link
# options are PUBLIC so a consumer that links an instrumented LightIHI also links its runtime.

option(LIGHTIHI_ENABLE_ASAN "Instrument LightIHI targets with AddressSanitizer" OFF)
option(LIGHTIHI_ENABLE_UBSAN "Instrument LightIHI targets with UndefinedBehaviorSanitizer" OFF)
option(LIGHTIHI_ENABLE_TSAN "Instrument LightIHI targets with ThreadSanitizer" OFF)

function(lightihi_enable_sanitizer target sanitizer)
  if(MSVC)
    if(sanitizer STREQUAL "asan")
      target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/fsanitize=address>")
    else()
      message(WARNING "[LightIHI] Sanitizer '${sanitizer}' is not supported on MSVC")
    endif()
    return()
  endif()

  set(flags "")
  if(sanitizer STREQUAL "asan")
    list(APPEND flags -fsanitize=address -fno-omit-frame-pointer)
  elseif(sanitizer STREQUAL "ubsan")
    list(APPEND flags -fsanitize=undefined -fno-omit-frame-pointer)
  elseif(sanitizer STREQUAL "tsan")
    list(APPEND flags -fsanitize=thread)
  else()
    message(FATAL_ERROR "[LightIHI] Unknown sanitizer: ${sanitizer}")
  endif()

  target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${flags}>")
  target_link_options(${target} PUBLIC ${flags})
endfunction()

function(lightihi_apply_enabled_sanitizers target)
  if(LIGHTIHI_ENABLE_ASAN)
    lightihi_enable_sanitizer(${target} asan)
  endif()
  if(LIGHTIHI_ENABLE_UBSAN)
    lightihi_enable_sanitizer(${target} ubsan)
  endif()
  if(LIGHTIHI_ENABLE_TSAN)
    lightihi_enable_sanitizer(${target} tsan)
  endif()
endfunction()
