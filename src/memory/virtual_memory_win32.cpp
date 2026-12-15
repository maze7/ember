#if defined(_WIN32)

	#include <ember/core/macros.h>
	#include <ember/memory/alignment.h>
	#include <ember/memory/virtual_memory.h>

	#ifndef WIN32_LEAN_AND_MEAN
		#define WIN32_LEAN_AND_MEAN
	#endif
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#include <windows.h>

namespace ember::virtual_memory
{
	namespace
	{
		// These ranges come from our allocators, so invalid alignment or size is a caller bug.
		// We keep these checks separate from operating-system failures.
		void assert_page_range(const void* address, size_t size)
		{
			EMBER_ASSERT(address != nullptr);
			EMBER_ASSERT(is_aligned(address, page_size()));
			EMBER_ASSERT(size != 0 && size % page_size() == 0);
		}
	}

	size_t page_size()
	{
		static const size_t s_page_size = []
		{
			SYSTEM_INFO info = {};
			GetSystemInfo(&info);
			return static_cast<size_t>(info.dwPageSize);
		}();

		return s_page_size;
	}

	void* allocate(size_t size)
	{
		EMBER_ASSERT(size != 0 && size % page_size() == 0);
		return VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	}

	void free(void* address, size_t size)
	{
		assert_page_range(address, size);

		// MEM_RELEASE takes the base address and a zero size, and frees the whole allocation.
		[[maybe_unused]] const BOOL freed = VirtualFree(address, 0, MEM_RELEASE);
		EMBER_ASSERT(freed != 0);
	}

	bool protect(void* address, size_t size)
	{
		assert_page_range(address, size);

		DWORD previous = 0;
		return VirtualProtect(address, size, PAGE_NOACCESS, &previous) != 0;
	}

	bool unprotect(void* address, size_t size)
	{
		assert_page_range(address, size);

		DWORD previous = 0;
		return VirtualProtect(address, size, PAGE_READWRITE, &previous) != 0;
	}
}

#endif // _WIN32
