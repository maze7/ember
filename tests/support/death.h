#pragma once

// Helpers for tests that expect the process to die. Put them in a suite that ends in DeathTest.
// GoogleTest runs DeathTest suits first, before other tests can leave threads behind.

#include <ember/core/macros.h>

#include <gtest/gtest.h>

#if defined(__unix__) || defined(__APPLE__)
	#include <sys/resource.h>
#endif

namespace ember::tests
{
	// Called inside a death test's child process. A deliberate crash should not leave a core
	// dump behind, and writing one costs more time than the test itself.
	inline void suppress_core_dump()
	{
#if defined(__unix__) || defined(__APPLE__)
		const rlimit none = {0, 0};
		setrlimit(RLIMIT_CORE, &none);
#endif
	}
}

// Passes when the statement kills the process, by any means. Use it for faults the OS raises,
// such as touching memory that is not committed.
#define EMBER_EXPECT_CRASH(...)                                                                    \
	EXPECT_DEATH(                                                                                  \
	    {                                                                                          \
		    ::ember::tests::suppress_core_dump();                                                  \
		    __VA_ARGS__;                                                                           \
	    },                                                                                         \
	    "")

// Passes when the expression trips an EMBER_ASSERT. Builds without asserts skip the expression
// entirely, because running past a compiled-out assert is undefined.
#if EMBER_ASSERTS_ENABLED
	#define EMBER_EXPECT_ASSERT(...)                                                               \
		EXPECT_DEATH(                                                                              \
		    {                                                                                      \
			    ::ember::tests::suppress_core_dump();                                              \
			    static_cast<void>(__VA_ARGS__);                                                    \
		    },                                                                                     \
		    "\\[assert\\]")
#else
	#define EMBER_EXPECT_ASSERT(...) static_cast<void>(sizeof((static_cast<void>(__VA_ARGS__), 0)))
#endif
