#pragma once

#include <cstddef>

// Thin wrapper over the OS page allocator. Ranges given to commit() and decommit() must be page
// aligned and inside one reservation, or they assert. A null or false result means the OS refused.
namespace ember::virtual_memory
{
	// Never assume 4 KiB: it is 16 KiB on Apple silicon.
	size_t page_size();

	// The size and alignment unit of reserve().
	// Equal to page_size() on POSIX, typically 64 KiB on Windows.
	size_t allocation_granularity();

	// Reserves address space without using memory. Any access faults until commit().
	// `size` is rounded up to allocation_granularity()
	[[nodiscard]] void* reserve(size_t size);

	// Makes a range readable and writable. Zero-filled the first time; contents are unspecified
	// when committed again after decommit().
	[[nodiscard]] bool commit(void* address, size_t size);

	// Returns the range's memory to the OS. The addresses stay reserved and fault on access.
	[[nodiscard]] bool decommit(void* address, size_t size);

	// Frees a whole reservation. `address` and `size` must match what reserve() gave.
	[[nodiscard]] bool release(void* address, size_t size);
}
