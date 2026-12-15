#include "support/death.h"

#include <ember/memory/alignment.h>

#include <gtest/gtest.h>

using namespace ember;

// Constant expressions are checked by the compiler, so these fail the build instead of a run.
static_assert(align_up<u32>(5, 4) == 8);
static_assert(align_down<u32>(5, 4) == 4);

// One test body, run once for each integer width.
template <typename T>
class AlignmentTest : public testing::Test
{
};

using UnsignedTypes = testing::Types<u8, u16, u32, u64>;
TYPED_TEST_SUITE(AlignmentTest, UnsignedTypes);

TYPED_TEST(AlignmentTest, AlignUpRoundsToTheNextMultiple)
{
	using T = TypeParam;

	EXPECT_EQ(align_up(T{0}, T{8}), T{0});
	EXPECT_EQ(align_up(T{1}, T{8}), T{8});
	EXPECT_EQ(align_up(T{8}, T{8}), T{8});
	EXPECT_EQ(align_up(T{9}, T{8}), T{16});
}

TYPED_TEST(AlignmentTest, AlignDownRoundsToThePreviousMultiple)
{
	using T = TypeParam;

	EXPECT_EQ(align_down(T{0}, T{8}), T{0});
	EXPECT_EQ(align_down(T{7}, T{8}), T{0});
	EXPECT_EQ(align_down(T{8}, T{8}), T{8});
	EXPECT_EQ(align_down(T{15}, T{8}), T{8});
}

TYPED_TEST(AlignmentTest, AlignUpReachesTheLargestAlignedValue)
{
	using T = TypeParam;
	const T largest = static_cast<T>(std::numeric_limits<T>::max() - 7);

	EXPECT_EQ(align_up(static_cast<T>(largest - 1), T{8}), largest);
}

TEST(Alignment, PointersAlignLikeIntegers)
{
	alignas(64) unsigned char buffer[128] = {};

	EXPECT_EQ(align_up(buffer + 1, 64), buffer + 64);
	EXPECT_EQ(align_down(buffer + 65, 64), buffer + 64);
	EXPECT_TRUE(is_aligned(buffer, 64));
	EXPECT_FALSE(is_aligned(buffer + 1, 64));
}

TEST(AlignmentDeathTest, AssertsWhenTheAlignmentIsNotAPowerOfTwo)
{
	EMBER_EXPECT_ASSERT(align_up<size_t>(8, 3));
	EMBER_EXPECT_ASSERT(align_down<size_t>(8, 0));
	EMBER_EXPECT_ASSERT(is_aligned(nullptr, 12));
}

TEST(AlignmentDeathTest, AssertsWhenAlignUpWouldOverflow)
{
	EMBER_EXPECT_ASSERT(align_up<u8>(250, 8));
}
