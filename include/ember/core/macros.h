#pragma once

// Compiler attributes, build switches and assertions shared across Ember. Keep dependencies
// minimal since this header is included widely.

#if defined(_MSC_VER)
	#define EMBER_FINLINE __forceinline
	#define EMBER_NOINLINE __declspec(noinline)
	#define EMBER_DEBUG_BREAK() __debugbreak()
	#define EMBER_LIFETIMEBOUND
#else
	#define EMBER_FINLINE inline __attribute__((always_inline))
	#define EMBER_NOINLINE __attribute__((noinline))
	#if defined(__clang__)
		#define EMBER_DEBUG_BREAK() __builtin_debugtrap()
		#define EMBER_LIFETIMEBOUND [[clang::lifetimebound]]
	#else
		#define EMBER_DEBUG_BREAK() __builtin_trap()
		#define EMBER_LIFETIMEBOUND
	#endif
#endif

// Separation for independently written data to reduce false sharing.
#define EMBER_CACHE_LINE 64

#if !defined(NDEBUG)
	#define EMBER_ASSERTS_ENABLED 1
	#define EMBER_MEMORY_TRACKING 2
#elif defined(TRACY_ENABLE)
	#define EMBER_ASSERTS_ENABLED 1
	#define EMBER_MEMORY_TRACKING 1
#else
	#define EMBER_ASSERTS_ENABLED 0
	#define EMBER_MEMORY_TRACKING 0
#endif

// AddressSanitizer keeps its own picture of the stack and the heap. Code that switches stacks or
// recycles memory by hand checks this to keep that picture accurate.
#if defined(__SANITIZE_ADDRESS__)
	#define EMBER_ASAN_ENABLED 1
#elif defined(__has_feature)
	#if __has_feature(address_sanitizer)
		#define EMBER_ASAN_ENABLED 1
	#endif
#endif

#if !defined(EMBER_ASAN_ENABLED)
	#define EMBER_ASAN_ENABLED 0
#endif

namespace ember
{
	// Reports to stderr without requiring the logger. Only message may be null.
	void assert_fail(const char* condition, const char* message, const char* file, int line,
	    const char* function);

	// Terminates the process. Kept out of line to avoid exposing <cstdlib> to callers.
	[[noreturn]] void halt();
}

#if EMBER_ASSERTS_ENABLED
	#define EMBER_ASSERT_MSG(expr, message)                                                        \
		do                                                                                         \
		{                                                                                          \
			if (!(expr))                                                                           \
			{                                                                                      \
				::ember::assert_fail(#expr, message, __FILE__, __LINE__, __func__);                \
				EMBER_DEBUG_BREAK();                                                               \
			}                                                                                      \
		} while (false)
#else
    // Type-check without evaluation and retain references to assertion-only variables.
	#define EMBER_ASSERT_MSG(expr, message) ((void)sizeof(!(expr)))
#endif

#define EMBER_ASSERT(expr) EMBER_ASSERT_MSG(expr, nullptr)

// Marks a path that must never execute. Asserts, then aborts in every build.
#define EMBER_UNREACHABLE()                                                                        \
	do                                                                                             \
	{                                                                                              \
		EMBER_ASSERT_MSG(false, "unreachable code reached");                                       \
		::ember::halt();                                                                           \
	} while (false)
