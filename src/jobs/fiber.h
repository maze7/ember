#pragma once

// A fiber is a call stack that can be suspended and resumed on any thread. The job system runs
// every job on one, so a job that needs to wait gives up its thread, allowing the thread to
// continue working on other jobs.
//
// A switch may resume on another thread, so code in a fiber must not rely on thread_locals, its
// address, or a lock owned by the thread across fiber_switch().
//
// Each platform implements these functions its own way. Where Ember switches contexts itself, the
// registers of a suspended fiber are saved on its own stack. Where the platform provides fibers,
// the Fiber holds the platform's object.

#include <ember/core/macros.h>

#include <cstddef>

namespace ember::jobs
{
	using FiberEntry = void (*)(void* arg);

	// Must not move once created or adopted. A suspended fiber is resumed through its address.
	struct Fiber
	{
		// The saved stack pointer, or the platform's fiber object. Null until created or adopted.
		void* context = nullptr;

#if EMBER_ASAN_ENABLED
		// AddressSanitizer has to be told the bounds of the stack every switch arrives on.
		const void* stack = nullptr;
		size_t stack_size = 0;
		void* fake_stack = nullptr;
#endif // EMBER_ASAN_ENABLED
	};

	// False where the platform gives each fiber a stack of its own.
#if defined(_WIN32)
	inline constexpr bool FIBER_USES_CALLER_STACK = false;
#else
	inline constexpr bool FIBER_USES_CALLER_STACK = true;
#endif

	inline constexpr size_t MIN_FIBER_STACK_SIZE = 4096;

	// The fiber calls entry(arg) the first time it is switched to. `entry` must never return.
	// The stack is borrowed, lowest address first until the fiber is destroyed.
	[[nodiscard]] Fiber fiber_create(void* stack, size_t size, FiberEntry entry, void* arg);

	// Destroys a completed fiber. It must not be running. Does not free the stack.
	void fiber_destroy(Fiber& fiber);

	// Makes the calling thread's own stack a context fibers can switch back to. Adopt before the
	// thread's first switch, and release on the same thread, on that stack, before it exits.
	void fiber_adopt_thread(Fiber& thread);
	void fiber_release_thread(Fiber& thread);

	// Suspends `from`, which must not be the running fiber or adopted thread, and resumes `to`.
	// Returns when something switches back to `from`.
	void fiber_switch(Fiber& from, const Fiber& to);
}
