#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  current_memory_test.cpp
 * @brief Host tests for current_memory(): the figures of this watch; without memory for them
 *        see services/memory/tests.
 */
#include "tools/host_test.h"

#include "apps/monitor/application/current_memory.h"
#include "core/lifecycle/tests/fake_platform.h"

TEST(current_memory_is_what_the_probe_says_now)
{
    test_platform_set_ram(12345, 6789);
    MemorySnapshot memory;
    EXPECT_TRUE(current_memory(memory));
    EXPECT_EQ(memory.now.free, 12345u);
    EXPECT_EQ(memory.now.largest, 6789u);
    test_platform_set_ram(40 * 1024, 20 * 1024);
}

#endif /* LIFECYCLE_HOST_TEST */
