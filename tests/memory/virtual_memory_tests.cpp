#include "support/death.h"

#include <ember/core/types.h>
#include <ember/memory/alignment.h>
#include <ember/memory/virtual_memory.h>

#include <gtest/gtest.h>

#include <bit>
#include <limits>

using namespace ember;
namespace vm = ember::virtual_memory;

namespace
{
	constexpr size_t PAGE_COUNT = 4;

	// Volatile so the compiler cannot drop a read or write the test depends on.
	using Bytes = volatile u8*;

	void fill(Bytes bytes, size_t size, u8 value)
	{
		for (size_t i = 0; i < size; ++i)
		{
			bytes[i] = value;
		}
	}

	bool holds(Bytes bytes, size_t size, u8 value)
	{
		for (size_t i = 0; i < size; ++i)
		{
			if (bytes[i] != value)
			{
				return false;
			}
		}

		return true;
	}

	// Gives each test a block of four pages and frees it when the test ends, pass or fail.
	class VirtualMemory : public testing::Test
	{
	protected:
		void SetUp() override
		{
			page = vm::page_size();
			size = PAGE_COUNT * page;
			base = static_cast<Bytes>(vm::allocate(size));
			ASSERT_NE(base, nullptr);
		}

		void TearDown() override
		{
			if (base != nullptr)
			{
				vm::free(address(), size);
			}
		}

		void* address(size_t page_index = 0) const
		{
			return const_cast<u8*>(base) + page_index * page;
		}

		Bytes base = nullptr;
		size_t size = 0;
		size_t page = 0;
	};

	using VirtualMemoryDeathTest = VirtualMemory;
}

// page_size()

TEST_F(VirtualMemory, PageSizeIsAStablePowerOfTwo)
{
	EXPECT_TRUE(std::has_single_bit(page));
	EXPECT_GE(page, 4096u);
	EXPECT_EQ(vm::page_size(), page);
}

// allocate()

TEST_F(VirtualMemory, AllocationsArePageAligned)
{
	EXPECT_TRUE(is_aligned(address(), page));
}

TEST_F(VirtualMemory, AllocationsAreZeroed)
{
	EXPECT_TRUE(holds(base, size, 0));
}

TEST_F(VirtualMemory, EveryByteIsWritable)
{
	fill(base, size, 0xAB);
	EXPECT_TRUE(holds(base, size, 0xAB));
}

TEST_F(VirtualMemory, AllocationsDoNotOverlap)
{
	Bytes other = static_cast<Bytes>(vm::allocate(size));
	ASSERT_NE(other, nullptr);

	const bool apart = other + size <= base || base + size <= other;
	EXPECT_TRUE(apart);

	fill(base, size, 0xAA);
	fill(other, size, 0x55);
	EXPECT_TRUE(holds(base, size, 0xAA));
	EXPECT_TRUE(holds(other, size, 0x55));

	vm::free(const_cast<u8*>(other), size);
}

// A new allocation is zeroed even when the platform hands back an address it has used before.
TEST_F(VirtualMemory, MemoryIsZeroedAgainAfterFree)
{
	for (int round = 0; round < 8; ++round)
	{
		Bytes block = static_cast<Bytes>(vm::allocate(size));
		ASSERT_NE(block, nullptr);

		EXPECT_TRUE(holds(block, size, 0));
		fill(block, size, 0xAB);

		vm::free(const_cast<u8*>(block), size);
	}
}

TEST_F(VirtualMemory, LargeAllocationsAreUsableFromEndToEnd)
{
	constexpr size_t LARGE = size_t{64} * 1024 * 1024;
	ASSERT_EQ(LARGE % page, 0u);

	Bytes block = static_cast<Bytes>(vm::allocate(LARGE));
	ASSERT_NE(block, nullptr);

	block[0] = 1;
	block[LARGE / 2] = 2;
	block[LARGE - 1] = 3;
	EXPECT_EQ(block[0], 1);
	EXPECT_EQ(block[LARGE / 2], 2);
	EXPECT_EQ(block[LARGE - 1], 3);

	vm::free(const_cast<u8*>(block), LARGE);
}

// The largest size that passes the page check. No platform can supply it, so this is the one
// portable way to see allocate() report a refusal instead of crashing.
TEST_F(VirtualMemory, AllocateReturnsNullWhenThePlatformRefuses)
{
	const size_t too_large = std::numeric_limits<size_t>::max() & ~(page - 1);

	EXPECT_EQ(vm::allocate(too_large), nullptr);
}

// protect() & unprotect()

TEST_F(VirtualMemory, ProtectKeepsContents)
{
	fill(base, size, 0xAB);

	ASSERT_TRUE(vm::protect(address(), size));
	ASSERT_TRUE(vm::unprotect(address(), size));

	EXPECT_TRUE(holds(base, size, 0xAB));
}

TEST_F(VirtualMemory, UnprotectedPagesAreWritableAgain)
{
	ASSERT_TRUE(vm::protect(address(), size));
	ASSERT_TRUE(vm::unprotect(address(), size));

	fill(base, size, 0xCD);
	EXPECT_TRUE(holds(base, size, 0xCD));
}

// The guard page layout: first and last page protected, the pages between them in use.
TEST_F(VirtualMemory, ProtectAffectsOnlyThePagesItIsGiven)
{
	ASSERT_TRUE(vm::protect(address(0), page));
	ASSERT_TRUE(vm::protect(address(PAGE_COUNT - 1), page));

	Bytes interior = base + page;
	const size_t interior_size = (PAGE_COUNT - 2) * page;

	fill(interior, interior_size, 0xAB);
	EXPECT_TRUE(holds(interior, interior_size, 0xAB));
}

TEST_F(VirtualMemory, UnprotectAffectsOnlyThePagesItIsGiven)
{
	ASSERT_TRUE(vm::protect(address(), size));
	ASSERT_TRUE(vm::unprotect(address(1), page));

	fill(base + page, page, 0xAB);
	EXPECT_TRUE(holds(base + page, page, 0xAB));
}

TEST_F(VirtualMemory, ProtectAndUnprotectCanBeRepeated)
{
	EXPECT_TRUE(vm::unprotect(address(), size));

	EXPECT_TRUE(vm::protect(address(), size));
	EXPECT_TRUE(vm::protect(address(), size));

	EXPECT_TRUE(vm::unprotect(address(), size));
	EXPECT_TRUE(vm::unprotect(address(), size));

	base[0] = 1;
	EXPECT_EQ(base[0], 1);
}

// TearDown frees the block with a protected page still in it, as a fiber stack would be.
TEST_F(VirtualMemory, FreeAcceptsABlockWithProtectedPages)
{
	EXPECT_TRUE(vm::protect(address(0), page));
}

// A range that is not mapped is the one refusal both platforms agree on.
TEST_F(VirtualMemory, ProtectAndUnprotectReturnFalseWhenThePlatformRefuses)
{
	void* freed = address();
	vm::free(freed, size);
	base = nullptr;

	EXPECT_FALSE(vm::protect(freed, size));
	EXPECT_FALSE(vm::unprotect(freed, size));
}

// faults

// Both ends, so a protect() that stops short of the whole range is caught.
TEST_F(VirtualMemoryDeathTest, WritingAProtectedPageFaults)
{
	ASSERT_TRUE(vm::protect(address(), size));

	EMBER_EXPECT_CRASH(base[0] = 1);
	EMBER_EXPECT_CRASH(base[size - 1] = 1);
}

TEST_F(VirtualMemoryDeathTest, ReadingAProtectedPageFaults)
{
	ASSERT_TRUE(vm::protect(address(), size));

	EMBER_EXPECT_CRASH([[maybe_unused]] const u8 value = base[0]);
}

// An overrun or underrun of one byte must land on the guard page.
TEST_F(VirtualMemoryDeathTest, GuardPagesCatchTheFirstByteOutOfBounds)
{
	ASSERT_TRUE(vm::protect(address(0), page));
	ASSERT_TRUE(vm::protect(address(PAGE_COUNT - 1), page));

	EMBER_EXPECT_CRASH(base[page - 1] = 1);
	EMBER_EXPECT_CRASH(base[(PAGE_COUNT - 1) * page] = 1);
}

// Proves free() returns the pages. With a free() that did nothing, every other test would
// still pass.
TEST_F(VirtualMemoryDeathTest, FreedMemoryFaults)
{
	EMBER_EXPECT_CRASH(vm::free(address(), size); base[0] = 1);
}

// caller bugs

TEST_F(VirtualMemoryDeathTest, AllocateAssertsOnASizeThatIsNotWholePages)
{
	EMBER_EXPECT_ASSERT(vm::allocate(0));
	EMBER_EXPECT_ASSERT(vm::allocate(page - 1));
	EMBER_EXPECT_ASSERT(vm::allocate(page + 1));
}

TEST_F(VirtualMemoryDeathTest, FreeAssertsOnARangeThatIsNotWholePages)
{
	EMBER_EXPECT_ASSERT(vm::free(nullptr, size));
	EMBER_EXPECT_ASSERT(vm::free(const_cast<u8*>(base) + 1, size));
	EMBER_EXPECT_ASSERT(vm::free(address(), 0));
	EMBER_EXPECT_ASSERT(vm::free(address(), size - 1));
}

TEST_F(VirtualMemoryDeathTest, ProtectAssertsOnARangeThatIsNotWholePages)
{
	EMBER_EXPECT_ASSERT(vm::protect(nullptr, page));
	EMBER_EXPECT_ASSERT(vm::protect(const_cast<u8*>(base) + 1, page));
	EMBER_EXPECT_ASSERT(vm::protect(address(), 0));
	EMBER_EXPECT_ASSERT(vm::protect(address(), page - 1));
}

TEST_F(VirtualMemoryDeathTest, UnprotectAssertsOnARangeThatIsNotWholePages)
{
	EMBER_EXPECT_ASSERT(vm::unprotect(nullptr, page));
	EMBER_EXPECT_ASSERT(vm::unprotect(const_cast<u8*>(base) + 1, page));
	EMBER_EXPECT_ASSERT(vm::unprotect(address(), 0));
	EMBER_EXPECT_ASSERT(vm::unprotect(address(), page - 1));
}
