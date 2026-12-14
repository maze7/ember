#pragma once

#include <ember/core/macros.h>

#include <cstddef>
#include <initializer_list>

namespace ember
{
	template <typename T>
	class Span;

	namespace internal
	{
		template <typename C>
		inline constexpr bool is_span = false;

		template <typename T>
		inline constexpr bool is_span<Span<T>> = true;

		template <typename T>
		inline constexpr bool is_span<const Span<T>> = true;

		// True when P converts to T* by adding qualifiers only. The check runs one level up, P* to
		// T* const*, because a plain pointer conversion also accepts Derived* as Base* and indexing
		// that span would use the wrong stride.
		template <typename P, typename T>
		concept SpanPointer = requires(P* from, T* const* to) { to = from; };

		// Anything with data() and size() except another Span, which converts through its own
		// constructor and must not pick up EMBER_LIFETIMEBOUND on a plain copy. Member checks
		// cannot prove that data() points to size() contiguous elements.
		template <typename C, typename T>
		concept SpanContainer = !is_span<C> && requires(C& c) {
			requires SpanPointer<decltype(c.data()), T>;
			c.size();
		};
	}

	template <typename T>
	class Span
	{
	public:
		Span() = default;

		// data may be null only when count is zero
		Span(T* data, size_t count) : m_data(data), m_size(count)
		{
			EMBER_ASSERT(data != nullptr || count == 0);
		}

		// String literals include their terminating NUL in the count.
		template <size_t N>
		Span(T (&array EMBER_LIFETIMEBOUND)[N]) : m_data(array), m_size(N)
		{
		}

		// Vector, String, StringView, and other types with data() and size().
		template <typename C>
		    requires internal::SpanContainer<C, T>
		Span(C& container EMBER_LIFETIMEBOUND) : m_data(container.data()), m_size(container.size())
		{
		}

		Span(std::initializer_list<T> list EMBER_LIFETIMEBOUND)
		    requires internal::SpanPointer<const T*, T>
		    : Span(list.begin(), list.size())
		{
		}

		// A temporary container, for passing one straight into a call. The temporary binds as
		// const, which limits an owning container to a span of const elements. Its storage is gone
		// at the end of the full expression; do not keep the span past it.
		template <typename C>
		    requires internal::SpanContainer<const C, T>
		Span(const C&& container EMBER_LIFETIMEBOUND)
		    : m_data(container.data()), m_size(container.size())
		{
		}

		// Span<u8> to Span<const u8>, or any other conversion that only adds qualifiers.
		template <typename U>
		    requires internal::SpanPointer<U*, T>
		Span(Span<U> other) : m_data(other.data()), m_size(other.size())
		{
		}

		T* data() const
		{
			return m_data;
		}

		// size() and operator[] are forced inline for unoptimized builds, where an indexing loop
		// would otherwise make two calls per element.
		EMBER_FINLINE size_t size() const
		{
			return m_size;
		}

		bool empty() const
		{
			return m_size == 0;
		}

		EMBER_FINLINE T& operator[](size_t index) const
		{
			EMBER_ASSERT(index < m_size);
			return m_data[index];
		}

		T* begin() const
		{
			return m_data;
		}

		T* end() const
		{
			return m_data + m_size;
		}

		// The elements from offset to the end. offset may equal size().
		Span subspan(size_t offset) const
		{
			EMBER_ASSERT(offset <= m_size);
			return Span(m_data + offset, m_size - offset);
		}

	private:
		T* m_data = nullptr;
		size_t m_size = 0;
	};
}
