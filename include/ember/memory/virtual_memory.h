#pragma once

#include <cstddef>

namespace ember::virtual_memory
{
	size_t page_size();

	size_t allocation_granularity();

	[[nodiscard]] void* reserve(size_t size);

	[[nodiscard]] bool commit(void* address, size_t size);

	[[nodiscard]] bool decommit(void* address, size_t size);
}
