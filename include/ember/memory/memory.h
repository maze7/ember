#pragma once

#include <ember/core/types.h>

namespace ember
{
	struct MemoryConfig
	{
		// Capacity of the retail heap, in bytes.
		u64 heap_capacity = 0;

		// Backing capacity for the block allocator, rounded up to whole blocks.
		u64 block_bytes = 0;

		// Total number of bytes reserved for debug memory
		u64 debug_bytes = 0;
	};

	bool memory_initialize(const MemoryConfig& config = {});
	void memory_shutdown();

	bool memory_initialize_thread();
	void memory_shutdown_thread();
}
