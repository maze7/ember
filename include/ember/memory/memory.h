#pragma once

#include <ember/core/types.h>

namespace ember
{
	struct MemoryConfig
	{
		// Capacity of the retail heap, in bytes.
		u64 heap_capacity = 0;

		// Backing capacity for the block allocator, rounded up to whole blocks.
		u64 block_capacity = 0;

		// Size of the blocks the block allocator will distribute.
		u64 block_size = 0;

		// Total capacity reserved for fiber stacks
		u64 fiber_stack_capacity = 0;

		// Total number of bytes reserved for development memory. Zero in shipping builds.
		u64 development_capacity = 0;
	};

	// Initializes the memory system, reserves all application address ranges up-front and carves
	// between the TLSF heap, BlockAllocator and Fiber stacks. Should only be called once.
	bool memory_initialize(const MemoryConfig& config = {});

	// Shuts down the memory system, relinquishing all reserved address ranges for the application.
	void memory_shutdown();
}
