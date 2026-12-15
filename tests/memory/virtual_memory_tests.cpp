#include "support/death.h"

#include <ember/memory/virtual_memory.h>

#include <gtest/gtest.h>

#include <bit>

namespace vm = ember::virtual_memory;

namespace
{
	// Reserves one granule for a test and releases it when the test ends, pass or fail.
	class VirtualMemory : public testing::Test
	{
	protected:
		void SetUp() override
		{
			size = vm::allocation_granularity();
			page = vm::page_size();
			base = static_cast<volatile unsigned char*>(vm::reserve(size));
			ASSERT_NE(base, nullptr);
		}

		void TearDown() override
		{
			if (base != nullptr)
			{
				EXPECT_TRUE(vm::release(address(), size));
			}
		}

		void* address() const
		{
			return const_cast<unsigned char*>(base);
		}

		// Volatile so the compiler cannot drop a read or write the test depends on.
		volatile unsigned char* base = nullptr;
		size_t size = 0;
		size_t page = 0;
	};

	using VirtualMemoryDeathTest = VirtualMemory;
}

TEST_F(VirtualMemory, PageSizesAreConsistent)
{
	EXPECT_TRUE(std::has_single_bit(vm::page_size()));
	EXPECT_GE(vm::allocation_granularity(), vm::page_size());
	EXPECT_EQ(vm::allocation_granularity() % vm::page_size(), 0u);
}

TEST_F(VirtualMemory, CommittedPagesAreZeroedAndWritable)
{
	ASSERT_TRUE(vm::commit(address(), page));

	EXPECT_EQ(base[0], 0);
	EXPECT_EQ(base[page - 1], 0);

	base[page - 1] = 0xAB;
	EXPECT_EQ(base[page - 1], 0xAB);
}

TEST_F(VirtualMemory, PagesCanBeCommittedAgainAfterDecommit)
{
	ASSERT_TRUE(vm::commit(address(), page));
	base[0] = 0xAB;

	ASSERT_TRUE(vm::decommit(address(), page));
	ASSERT_TRUE(vm::commit(address(), page));

	base[0] = 0xCD;
	EXPECT_EQ(base[0], 0xCD);
}

TEST_F(VirtualMemoryDeathTest, ReservedPagesFaultUntilCommitted)
{
	EMBER_EXPECT_CRASH(base[0] = 1);
}

TEST_F(VirtualMemoryDeathTest, DecommittedPagesFault)
{
	ASSERT_TRUE(vm::commit(address(), page));
	ASSERT_TRUE(vm::decommit(address(), page));

	EMBER_EXPECT_CRASH(base[0] = 1);
}

TEST_F(VirtualMemoryDeathTest, AssertsOnARangeThatIsNotPageAligned)
{
	EMBER_EXPECT_ASSERT(vm::commit(const_cast<unsigned char*>(base) + 1, page));
	EMBER_EXPECT_ASSERT(vm::commit(address(), page - 1));
	EMBER_EXPECT_ASSERT(vm::decommit(address(), 0));
	EMBER_EXPECT_ASSERT(vm::release(nullptr, size));
}

TEST_F(VirtualMemoryDeathTest, AssertsOnAnEmptyReservation)
{
	EMBER_EXPECT_ASSERT(vm::reserve(0));
}
