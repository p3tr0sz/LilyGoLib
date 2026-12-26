#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  clock_test.cpp
 * @brief Host tests for the real clock: it goes on, in milliseconds.
 */
#include "tools/host_test.h"

#include "core/time/clock.h"

#include <chrono>

TEST(clock_counts_the_milliseconds_of_a_wait)
{
    using std::chrono::steady_clock;
    const Clock now = milliseconds_since_start;
    const auto start = steady_clock::now();
    const uint32_t before = now();
    uint32_t passed = 0;
    while (passed < 5) passed = now() - before;
    EXPECT_TRUE(steady_clock::now() - start > std::chrono::milliseconds(3));
    EXPECT_TRUE(steady_clock::now() - start > std::chrono::milliseconds(passed - 1));
}

#endif /* LIFECYCLE_HOST_TEST */
