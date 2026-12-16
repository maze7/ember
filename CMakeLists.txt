cmake_minimum_required(VERSION 4.3.0)

project(Ember
  VERSION 0.0.1
  DESCRIPTION "Ember game engine"
  LANGUAGES C CXX)

# Fiber context switches are assembly everywhere except Windows, which has
# fibers of its own and whose compiler cannot assemble these files.
if (NOT MSVC)
  enable_language(ASM)
endif()

# Extensions off gives us -std=c++20 instead of -std=gnu++20, so code that
# compiles on one toolchain is much less likely to break on another.
set(CMAKE_CXX_EXTENSIONS OFF)

# We do not use C++20 modules. Scanning for them slows the build and adds
# GCC-only flags to compile_commands.json that clangd rejects.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(EmberModule)

# Core has no toggle because every other module builds on top of it.
option(EMBER_ENABLE_GRAPHICS "Build the graphics module" ON)
option(EMBER_ENABLE_AUDIO "Build the audio module" ON)

# Dev-only extras default to off when a game pulls Ember as a subproject,
# so the game's build never pays for our tests, samples or strictness.
option(EMBER_BUILD_TESTS "Build unit tests" ${PROJECT_IS_TOP_LEVEL})
option(EMBER_BUILD_SAMPLES "Build sample apps" ${PROJECT_IS_TOP_LEVEL})
option(EMBER_WARNINGS_AS_ERRORS "Treat warnings as errors"
	${PROJECT_IS_TOP_LEVEL})

add_subdirectory(src)

if (EMBER_BUILD_SAMPLES)
  # add_subdirectory(samples)
endif()

if (EMBER_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
