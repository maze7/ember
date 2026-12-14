#pragma once

#include <ember/core/types.h>

#include <cstddef>

namespace ember
{
	class Allocator
	{
	public:
		virtual void* allocate(size_t size, size_t alignment) = 0;
		virtual void deallocate(void* ptr, size_t size, size_t alignment) = 0;

	protected:
		~Allocator() = default;
	};
}
