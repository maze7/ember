include_guard(GLOBAL)

# Warnings are applied PRIVATE on purpose. A game linking Ember should
# not inherit our warning policy, and third party code should never see it.
function(ember_apply_warnings target)
  if (MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  set_target_properties(${target} PROPERTIES
    COMPILE_WARNING_AS_ERROR ${EMBER_WARNINGS_AS_ERRORS})
endfunction()

# Usage:
#   ember_add_module(Graphics
#     HEADERS        include/ember/graphics/renderer.h
#     SOURCES        src/renderer.cpp
#     PUBLIC_DEPS    Ember::Core
#     PRIVATE_DEPS   Vulkan::Vulkan)
function(ember_add_module name)
  cmake_parse_arguments(PARSE_ARGV 1 arg
    ""
    ""
    "HEADERS;SOURCES;PUBLIC_DEPS;PRIVATE_DEPS"
  )

  string(TOLOWER "${name}" lower_name)
  string(TOUPPER "${name}" upper_name)
  set(target ember_${lower_name})

  add_library(${target} STATIC)

  # Everything links against the namespaced alias. CMake treats names with
  # "::" as targets only, so a typo or a disabled module becomes a clear
  # configure error instead of a confusing linker failure.
  add_library(Ember::${name} ALIAS ${target})

  # Public headers live in one include/ tree at the repo root, not beside the
  # module's sources. Anchoring on Ember_SOURCE_DIR keeps this working no
  # matter which subdirectory calls us, and lets callers list headers exactly
  # as a game would #include them.
  list(TRANSFORM arg_HEADERS PREPEND "${Ember_SOURCE_DIR}/include/")

  target_sources(${target}
    PRIVATE
      ${arg_SOURCES}
    PUBLIC
      FILE_SET HEADERS
      BASE_DIRS "${Ember_SOURCE_DIR}/include"
      FILES ${arg_HEADERS}
  )

  # Requesting the standard as a PUBLIC feature means anything that includes
  # our headers is guaranteed to compile with at least C++20 as well.
  target_compile_features(${target} PUBLIC cxx_std_20)

  # The define travels with the target, so game code can only see
  # EMBER_HAS_AUDIO when the audio module is actually linked.
  target_compile_definitions(${target} PUBLIC EMBER_HAS_${upper_name}=1)

  target_link_libraries(${target}
    PUBLIC ${arg_PUBLIC_DEPS}
    PRIVATE ${arg_PRIVATE_DEPS}
  )

  ember_apply_warnings(${target})

  # Recorded so the umbrella target can pick up whatever ended up enabled
  # without keeping a second hand-maintained list of modules.
  set_property(GLOBAL APPEND PROPERTY EMBER_MODULES ${target})
endfunction()
