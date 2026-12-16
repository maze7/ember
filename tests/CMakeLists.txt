# GoogleTest is only configured when tests are, and is never
# installed or shipped.
set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
# Windows only: use the same runtime library as the engine.
set(gtest_force_shared_crt ON)

# SYSTEM keeps our warning policy out of GoogleTest's headers.
add_subdirectory("${Ember_SOURCE_DIR}/third_party/googletest" googletest
	EXCLUDE_FROM_ALL SYSTEM)

include(GoogleTest)

# One test executable per module, so a module's tests can only see what
# that module links.
#
# Usage:
# 	ember_add_tests(Core
# 		SOURCES memory/virtual_memory_tests.cpp)
function(ember_add_tests module)
	cmake_parse_arguments(PARSE_ARGV 1 arg "" "" SOURCES)

	string(TOLOWER "${module}" lower_name)
	set(target ember_${lower_name}_tests)

	add_executable(${target}
		${arg_SOURCES}
		"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/support/main.cpp")

	# Lets a test write #include "support/death.h", and include a module's
	# private headers, such as "jobs/fiber.h".
	target_include_directories(${target} PRIVATE
		"${CMAKE_CURRENT_FUNCTION_LIST_DIR}"
		"${Ember_SOURCE_DIR}/src")
	target_link_libraries(${target} PRIVATE Ember::${module} GTest::gtest)
	ember_apply_warnings(${target})

	# Registers every TEST with CTest as its own process. PRE_TEST lists them when
	# ctest runs, so a test binary that crashes cannot break the build.
	gtest_discover_tests(${target}
		DISCOVERY_MODE PRE_TEST
		PROPERTIES LABELS "${lower_name}" TIMEOUT 30)
endfunction()

ember_add_tests(Core
	SOURCES
		memory/alignment_tests.cpp
		memory/virtual_memory_tests.cpp
		jobs/fiber_tests.cpp
)
