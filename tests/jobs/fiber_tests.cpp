#include "support/death.h"

#include "jobs/fiber.h"

#include <ember/core/types.h>
#include <ember/memory/virtual_memory.h>

#include <gtest/gtest.h>

#include <cfenv>
#include <thread>

using namespace ember;
using namespace ember::jobs;
namespace vm = ember::virtual_memory;

namespace
{
	// A stack with a protected page below it, as the job system lays them out.
	struct GuardedStack
	{
		u8* base = nullptr;
		size_t page = 0;
		size_t size = 0;

		explicit GuardedStack(size_t pages = 16)
		{
			page = vm::page_size();
			size = pages * page;
			base = static_cast<u8*>(vm::allocate(page + size));
			EXPECT_NE(base, nullptr);
			EXPECT_TRUE(vm::protect(base, page));
		}

		~GuardedStack()
		{
			EXPECT_TRUE(vm::unprotect(base, page));
			vm::free(base, page + size);
		}

		u8* stack() const
		{
			return base + page;
		}

		bool contains(const void* address) const
		{
			const u8* byte = static_cast<const u8*>(address);
			return byte >= stack() && byte < stack() + size;
		}
	};

	// The test's thread, adopted for the length of the test, and the fiber under test.
	struct Pair
	{
		Fiber thread;
		Fiber fiber;

		Pair()
		{
			fiber_adopt_thread(thread);
		}

		~Pair()
		{
			fiber_destroy(fiber);
			fiber_release_thread(thread);
		}

		void start(const GuardedStack& stack, FiberEntry entry, void* arg)
		{
			fiber = fiber_create(stack.stack(), stack.size, entry, arg);
		}
	};

	void yield(Pair& pair)
	{
		fiber_switch(pair.fiber, pair.thread);
	}

	void resume(Pair& pair)
	{
		fiber_switch(pair.thread, pair.fiber);
	}
}

TEST(Fiber, RunsItsEntryOnTheStackItWasGiven)
{
	struct State : Pair
	{
		const void* frame = nullptr;
	};

	GuardedStack stack;
	State state;
	state.start(
	    stack,
	    [](void* arg)
	    {
		    State& self = *static_cast<State*>(arg);

		    // Not a local's address: sanitizers may move locals off the stack.
		    self.frame = __builtin_frame_address(0);
		    yield(self);
	    },
	    &state);

	resume(state);

	EXPECT_TRUE(stack.contains(state.frame));
	EXPECT_FALSE(stack.contains(__builtin_frame_address(0)));
}

TEST(Fiber, ResumesWhereItLeftOff)
{
	struct State : Pair
	{
		int steps = 0;
	};

	GuardedStack stack;
	State state;
	state.start(
	    stack,
	    [](void* arg)
	    {
		    State& self = *static_cast<State*>(arg);

		    for (int i = 1;; ++i)
		    {
			    self.steps = i;
			    yield(self);
		    }
	    },
	    &state);

	for (int i = 1; i <= 1000; ++i)
	{
		resume(state);
		ASSERT_EQ(state.steps, i);
	}
}

namespace
{
	struct Descent : Pair
	{
		u64 sum = 0;
	};

	// Yields 200 frames down, then sums a local from every frame on the way out. A wrong sum
	// means the switch damaged the stack or a callee-saved register.
	EMBER_NOINLINE u64 descend(Descent& state, u64 depth)
	{
		volatile u64 local = depth * 3;

		if (depth == 0)
		{
			yield(state);
			return local;
		}

		return descend(state, depth - 1) + local;
	}
}

TEST(Fiber, KeepsADeepCallStackAcrossASwitch)
{
	GuardedStack stack;
	Descent state;
	state.start(
	    stack,
	    [](void* arg)
	    {
		    Descent& self = *static_cast<Descent*>(arg);
		    self.sum = descend(self, 200);
		    yield(self);
	    },
	    &state);

	resume(state);
	EXPECT_EQ(state.sum, 0u);

	resume(state);
	EXPECT_EQ(state.sum, 3u * (200u * 201u / 2u));
}

TEST(Fiber, KeepsItsOwnRoundingMode)
{
	struct State : Pair
	{
		int before = -1;
		int after = -1;
	};

	GuardedStack stack;
	State state;

	ASSERT_EQ(std::fegetround(), FE_TONEAREST);
	state.start(
	    stack,
	    [](void* arg)
	    {
		    State& self = *static_cast<State*>(arg);
		    self.before = std::fegetround();
		    std::fesetround(FE_UPWARD);
		    yield(self);
		    self.after = std::fegetround();
		    yield(self);
	    },
	    &state);

	resume(state);
	EXPECT_EQ(state.before, FE_TONEAREST) << "a new fiber starts with its creator's mode";
	EXPECT_EQ(std::fegetround(), FE_TONEAREST) << "the fiber's mode leaked into the thread";

	std::fesetround(FE_DOWNWARD);
	resume(state);
	EXPECT_EQ(state.after, FE_UPWARD) << "the thread's mode leaked into the fiber";
	EXPECT_EQ(std::fegetround(), FE_DOWNWARD);

	std::fesetround(FE_TONEAREST);
}

namespace
{
	// Out of line on purpose. pthread_self() is declared const, so an inlined call after a
	// switch is folded into the one before it and reports the thread the fiber left.
	EMBER_NOINLINE void running_thread(std::thread::id& out)
	{
		out = std::this_thread::get_id();
	}
}

namespace
{
	struct Migrant
	{
		Fiber fiber;

		// The thread that resumed the fiber last, which is where it switches back to.
		Fiber* resumer = nullptr;

		std::thread::id first;
		std::thread::id second;
		u64 carried = 0;
	};

	void migrate(void* arg)
	{
		Migrant& self = *static_cast<Migrant*>(arg);
		u64 local = 0x1234'5678'9ABC'DEF0;

		running_thread(self.first);
		fiber_switch(self.fiber, *self.resumer);

		running_thread(self.second);
		self.carried = local;
		fiber_switch(self.fiber, *self.resumer);
	}
}

TEST(Fiber, ContinuesOnAnotherThread)
{
	GuardedStack stack;
	Migrant state;
	state.fiber = fiber_create(stack.stack(), stack.size, migrate, &state);

	Fiber here;
	fiber_adopt_thread(here);
	state.resumer = &here;
	fiber_switch(here, state.fiber);
	fiber_release_thread(here);

	std::thread other(
	    [&state]
	    {
		    Fiber there;
		    fiber_adopt_thread(there);
		    state.resumer = &there;
		    fiber_switch(there, state.fiber);
		    fiber_release_thread(there);
	    });
	other.join();

	fiber_destroy(state.fiber);

	EXPECT_EQ(state.first, std::this_thread::get_id());
	EXPECT_NE(state.second, state.first);
	EXPECT_EQ(state.carried, 0x1234'5678'9ABC'DEF0u);
}

namespace
{
	// The depth is volatile so the compiler cannot prove the recursion endless or turn it into
	// a loop.
	EMBER_NOINLINE u64 exhaust_stack(volatile u64& remaining)
	{
		volatile u8 frame[256];
		frame[0] = 1;

		if (remaining == 0)
		{
			return 0;
		}

		remaining = remaining - 1;
		return exhaust_stack(remaining) + frame[0];
	}
}

TEST(FiberDeathTest, RunningOffTheStackHitsTheGuardPage)
{
	EMBER_EXPECT_CRASH({
		GuardedStack stack;
		Pair pair;
		pair.start(
		    stack,
		    [](void*)
		    {
			    volatile u64 depth = ~u64{0};
			    exhaust_stack(depth);
		    },
		    nullptr);
		resume(pair);
	});
}

TEST(FiberDeathTest, AnEntryThatReturnsTraps)
{
	EMBER_EXPECT_CRASH({
		GuardedStack stack;
		Pair pair;
		pair.start(stack, [](void*) {}, nullptr);
		resume(pair);
	});
}

TEST(FiberDeathTest, RejectsAStackThatIsTooSmall)
{
	GuardedStack stack;
	EMBER_EXPECT_ASSERT(
	    fiber_create(stack.stack(), MIN_FIBER_STACK_SIZE - 1, [](void*) {}, nullptr));
}

TEST(FiberDeathTest, RejectsAThreadThatWasNeverAdopted)
{
	GuardedStack stack;
	Fiber thread;
	Fiber fiber = fiber_create(stack.stack(), stack.size, [](void*) {}, nullptr);
	EMBER_EXPECT_ASSERT(fiber_switch(thread, fiber));
}
