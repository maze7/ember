#include <ember/core/macros.h>
#include <ember/core/types.h>
#include <ember/memory/alignment.h>
#include <ember/memory/memory.h>
#include <ember/memory/virtual_memory.h>

#include <cstddef>
#include <cstdio>

namespace ember
{
	namespace
	{
		// One address range from the platform with a protected page after it. A write that runs off
		// the end faults on that page before it reaches whatever the platform placed next.
		struct AddressRange
		{
			u8* base = nullptr;
			size_t size = 0;

			// Rounds bytes up to whole pages. Zero takes nothing and succeeds. Call release() after
			// a failure as well, since the range may be held without its guard.
			bool acquire(size_t bytes)
			{
				if (bytes == 0)
				{
					return true;
				}

				const size_t page = virtual_memory::page_size();
				size = align_up(bytes, page);
				base = static_cast<u8*>(virtual_memory::allocate(size + page));
				return base != nullptr && virtual_memory::protect(base + size, page);
			}

			void release()
			{
				if (base != nullptr)
				{
					virtual_memory::free(base, size + virtual_memory::page_size());
				}

				base = nullptr;
				size = 0;
			}
		};

		// Set by a successful memory_initialize() and cleared by memory_shutdown()
		constinit bool s_initialized = false;

		// The heap, the block pool and the fiber stacks are the retail memory budget.
		constinit AddressRange s_heap;
		constinit AddressRange s_blocks;
		constinit AddressRange s_stacks;
		constinit AddressRange s_development;

		// Fiber stacks are handed out from the bottom of their range by allocate_stacks() and
		// taken back most recent first.
		constinit size_t s_stacks_used = 0;
		constinit size_t s_stacks_peak = 0;

		// Returns every range to the platform. This is safe on a half-built map, which is how
		// initialize() backs out of a failure.
		void release_all()
		{
			s_development.release();
			s_stacks.release();
			s_blocks.release();
			s_heap.release();

			s_stacks_used = 0;
			s_stacks_peak = 0;
		}
	}

	bool memory_initialize(const MemoryConfig& cfg)
	{
		// EMBER_ASSERT_MSG(s_tagged_heap == nullptr, "memory is initialized once");
		EMBER_ASSERT_MSG(std::has_single_bit(cfg.block_size), "block_size must be a power of two");

		const u64 block_count = align_up(cfg.block_capacity, cfg.block_size) / cfg.block_size;
		// EMBER_ASSERT_MSG(block_count != 0 && block_count <= BlockAllocator::MAX_BLOCKS,
		// "block_capacity must hold between one block and BlockAllocator::MAX_BLOCKS");

		// Take every address range now, so that nothing asks the platform for memory after this.
		const bool acquired = s_heap.acquire(cfg.heap_capacity) &&
		                      s_blocks.acquire(block_count * cfg.block_size) &&
		                      s_stacks.acquire(cfg.fiber_stack_capacity) &&
		                      s_development.acquire(cfg.development_capacity);

		if (!acquired)
		{
			std::fprintf(stderr,
			    "[memory] the system refused the budget: %zu bytes retail, %zu bytes development\n",
			    cfg.heap_capacity + cfg.block_capacity + cfg.fiber_stack_capacity,
			    cfg.development_capacity);

			release_all();
			return false;
		}

		s_initialized = true;
		return true;
	}

	void memory_shutdown()
	{
		// Safe to call after a failed memory_initialize() or a second time, so an exit path can
		// call it without tracking how far startup got.
		if (!s_initialized)
			return;

		// A fiber still running on one of these stacks would fault on its next push, far from the
		// cause. Whoever took stacks needs to hand them back before memory goes away.
		EMBER_ASSERT_MSG(s_stacks_used == 0, "fiber stacks were still held at shutdown");

		release_all();
		s_initialized = false;
	}

	bool memory_initialize_thread()
	{
		return true;
	}

	void memory_shutdown_thread()
	{
	}
}
