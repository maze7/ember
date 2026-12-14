#include <ember/core/macros.h>

#include <cstdio>
#include <cstdlib>

namespace ember
{
	void assert_fail(const char* condition, const char* msg, const char* file, int line,
	    const char* function)
	{
		// We intentionally avoid engine services here; the allocator or logger may be the source
		// of the assertion failure.
		std::fprintf(stderr, "[assert] %s:%d in %s: %s%s%s\n", file, line, function, condition,
		    msg != nullptr ? " - " : "", msg != nullptr ? msg : "");
		std::fflush(stderr);
	}

	void halt()
	{
		std::abort();
	}
}
