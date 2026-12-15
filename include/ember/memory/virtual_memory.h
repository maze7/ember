#pragma once

#include <ember/core/types.h>

#include <cstddef>

namespace ember::virtual_memory
{
	// The page size. It differs between targets.
	size_t page_size();

	// Returns `size` bytes of readable, writable memory, or null if the platform refuses.
	[[nodiscard]] void* allocate(size_t size);

	// Returns a whole range to the platform. Pass the `address` and `size` allocate() was given.
	void free(void* address, size_t size);

	// Makes pages inaccessible until unprotect() and keeps their contents.
	// Both return false if the platform refuses.
	[[nodiscard]] bool protect(void* address, size_t size);
	[[nodiscard]] bool unprotect(void* address, size_t size);
}
