// POSIX fibers. The registers of a suspended fiber live on its own stack, and the switch code
// in fiber_x86_64_sysv.S moves between stacks. The stack belongs to the caller.

#include "fiber.h"

#include <ember/core/types.h>
#include <ember/memory/alignment.h>

#include <cstdint>

#if EMBER_ASAN_ENABLED
	#include <pthread.h>
	#include <sanitizer/common_interface_defs.h>
#endif

extern "C"
{
	void ember_fiber_switch(void** from, void* to);
	void ember_fiber_trampoline();
}

namespace ember::jobs
{
	namespace
	{
#if defined(__x86_64__)
		// What ember_fiber_switch leaves on a suspended stack. Shared with fiber_x86_64_sysv.S.
		struct SwitchFrame
		{
			u32 mxcsr = 0;
			u16 x87_control = 0;
			u16 unused = 0;
			u64 r15 = 0;
			u64 r14 = 0;
			u64 r13 = 0;
			u64 r12 = 0;
			u64 rbx = 0;
			u64 rbp = 0;
			u64 return_address = 0;
		};

		static_assert(sizeof(SwitchFrame) == 64);

		// A new fiber inherits the floating point modes of the thread that creates it.
		void capture_float_modes(SwitchFrame& frame)
		{
			__asm__ volatile("stmxcsr %0" : "=m"(frame.mxcsr));
			__asm__ volatile("fnstcw %0" : "=m"(frame.x87_control));
		}
#else
	#error "Unsupported POSIX fiber architecture"
#endif

		// Kept at the top of the fiber's stack for its first frame.
		struct Start
		{
			FiberEntry entry = nullptr;
			void* arg = nullptr;
		};

		void fiber_main(void* arg)
		{
#if EMBER_ASAN_ENABLED
			__sanitizer_finish_switch_fiber(nullptr, nullptr, nullptr);
#endif

			const Start* start = static_cast<const Start*>(arg);
			start->entry(start->arg);

			EMBER_ASSERT_MSG(false, "a fiber entry returned");
			halt();
		}
	}

	Fiber fiber_create(void* stack, size_t size, FiberEntry entry, void* arg)
	{
		EMBER_ASSERT(stack != nullptr && entry != nullptr);
		EMBER_ASSERT(size >= MIN_FIBER_STACK_SIZE);

		// rsp must sit on a 16 byte boundary when the trampoline makes its call.
		// Start and SwitchFrame are both multipoles of 16 bytes, so aligning the top is enough.
		u8* top = align_down(static_cast<u8*>(stack) + size, size_t{16});

		Start* start = reinterpret_cast<Start*>(top) - 1;
		*start = Start{.entry = entry, .arg = arg};

		SwitchFrame* frame = reinterpret_cast<SwitchFrame*>(start) - 1;
		*frame = SwitchFrame{};
		frame->r12 = reinterpret_cast<uintptr_t>(start);
		frame->r13 = reinterpret_cast<uintptr_t>(&fiber_main);
		frame->return_address = reinterpret_cast<uintptr_t>(&ember_fiber_trampoline);
		capture_float_modes(*frame);

		Fiber fiber;
		fiber.context = frame;
#if EMBER_ASAN_ENABLED
		fiber.stack = stack;
		fiber.stack_size = size;
#endif

		return fiber;
	}

	void fiber_destroy(Fiber& fiber)
	{
		fiber = Fiber{};
	}

	void fiber_adopt_thread(Fiber& thread)
	{
		thread = Fiber{};

		// Non-null marks the thread as adopted. The first switch away replaces it.
		thread.context = &thread;

#if EMBER_ASAN_ENABLED
	// ASan must be told the bounds of the stack it is returning to.
	#if defined(__APPLE__)
		const pthread_t self = pthread_self();
		thread.stack_size = pthread_get_stacksize_np(self);
		thread.stack = static_cast<const u8*>(pthread_get_stackaddr_np(self)) - thread.stack_size;
	#else
		pthread_attr_t attributes;
		void* address = nullptr;
		pthread_getattr_np(pthread_self(), &attributes);
		pthread_attr_getstack(&attributes, &address, &thread.stack_size);
		pthread_attr_destroy(&attributes);
		thread.stack = address;
	#endif
#endif
	}

	void fiber_release_thread(Fiber& thread)
	{
		EMBER_ASSERT_MSG(thread.context != nullptr, "releasing a thread that was never adopted");
		thread = Fiber{};
	}

	void fiber_switch(Fiber& from, const Fiber& to)
	{
		EMBER_ASSERT(&from != &to);
		EMBER_ASSERT_MSG(from.context != nullptr, "switching away from a thread never adopted");
		EMBER_ASSERT_MSG(to.context != nullptr, "switching to a fiber that was never created");

#if EMBER_ASAN_ENABLED
		__sanitizer_start_switch_fiber(&from.fake_stack, to.stack, to.stack_size);
#endif

		ember_fiber_switch(&from.context, to.context);

#if EMBER_ASAN_ENABLED
		__sanitizer_finish_switch_fiber(from.fake_stack, nullptr, nullptr);
#endif
	}
}
