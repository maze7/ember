#include <gtest/gtest.h>

// Every test executable shares this entry point, so engine-wide setup has one home.
int main(int argc, char** argv)
{
	// Death tests fork by default, which is unsafe because the engine is multithreaded.
	// This style starts the binary again for each one instead. It is set before InitGoogleTest
	// so --gtest_death_test_style on the command line still wins.
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	::testing::InitGoogleTest(&argc, argv);

	return RUN_ALL_TESTS();
}
