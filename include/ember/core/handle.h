#pragma once

#include <ember/core/macros.h>
#include <ember/core/types.h>

namespace ember
{
	// Generic generational handle type. References an element owned by a Pool or another container.
	template <typename Tag>
	class Handle
	{
	public:
		static constexpr u32 INDEX_BITS = 20;
		static constexpr u32 GENERATION_BITS = 12;
		static constexpr u32 MAX_INDEX = (1u << INDEX_BITS) - 1;
		static constexpr u32 MAX_GENERATION = (1u << GENERATION_BITS) - 1;

		Handle() = default;

		Handle(u32 index, u32 generation)
		{
			EMBER_ASSERT(index <= MAX_INDEX);
			EMBER_ASSERT(generation != 0 && generation <= MAX_GENERATION);

			bits = (generation << INDEX_BITS) | index;
		}

		constexpr u32 index() const
		{
			return bits & MAX_INDEX;
		}

		constexpr u32 generation() const
		{
			return bits >> INDEX_BITS;
		}

		constexpr bool is_null() const
		{
			return bits == 0;
		}

		constexpr explicit operator bool() const
		{
			return !is_null();
		}

		constexpr bool operator==(const Handle&) const = default;

	private:
		u32 bits = 0;
	};
}
