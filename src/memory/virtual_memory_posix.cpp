#if defined(__unix__) || defined(__APPLE__)

	#include <ember/core/macros.h>
	#include <ember/memory/alignment.h>
	#include <ember/memory/virtual_memory.h>

	#include <sys/mman.h>
	#include <unistd.h>

namespace ember::virtual_memory
{
	namespace
	{
		// These ranges come from our allocators, so invalid alignment or size is a caller bug.
		// This keeps those checks separate from operating-system failures.
		void assert_page_range(const void* address, size_t size)
		{
			EMBER_ASSERT(address != nullptr);
			EMBER_ASSERT(is_aligned(address, page_size()));
			EMBER_ASSERT(size != 0 && size % page_size() == 0);
		}
	}

	size_t page_size()
	{
		static const size_t s_page_size = static_cast<size_t>(sysconf(_SC_PAGESIZE));
		return s_page_size;
	}

	void* allocate(size_t size)
	{
		EMBER_ASSERT(size != 0 && size % page_size() == 0);

		void* address =
		    mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

		return address == MAP_FAILED ? nullptr : address;
	}

	void free(void* address, size_t size)
	{
		assert_page_range(address, size);

		[[maybe_unused]] const int result = munmap(address, size);
		EMBER_ASSERT(result == 0);
	}

	bool protect(void* address, size_t size)
	{
		assert_page_range(address, size);
		return mprotect(address, size, PROT_NONE) == 0;
	}

	bool unprotect(void* address, size_t size)
	{
		assert_page_range(address, size);
		return mprotect(address, size, PROT_READ | PROT_WRITE) == 0;
	}
}

#endif // __unix__ || __APPLE__
