#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  channel_wait_test.cpp
 * @brief How long a node holds back.
 */
#include "apps/mesh/domain/channel_wait.h"

#include "tools/host_test.h"

using namespace mesh;

static uint32_t longest_wait(uint32_t times_busy)
{
    return wait_before_sending_ms(long_fast_in_europe().modem, times_busy, 0xFFFFFFFF);
}

TEST(mesh_wait_grows_with_a_busy_channel_up_to_a_limit)
{
    EXPECT_EQ(longest_wait(0), 7u * 45);
    EXPECT_EQ(longest_wait(1), 15u * 45);
    EXPECT_EQ(longest_wait(5), 255u * 45);
    EXPECT_EQ(longest_wait(0xFFFFFFFF), 255u * 45);
    EXPECT_EQ(wait_before_sending_ms(long_fast_in_europe().modem, 3, 0), 0u);
}
#endif
