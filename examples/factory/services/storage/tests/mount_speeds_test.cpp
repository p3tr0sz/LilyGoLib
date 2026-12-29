#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  mount_speeds_test.cpp
 * @brief Host tests for the speeds a card is tried at.
 */
#include "tools/host_test.h"

#include "services/storage/mount_speeds.h"

#include <vector>

namespace {

typedef std::vector<uint32_t> Speeds;

Speeds in_order(const MountSpeeds &speeds)
{
    return Speeds(speeds.hz.begin(), speeds.hz.begin() + speeds.count);
}

}   // namespace

TEST(mount_speeds_start_with_the_usual_one_and_have_none_twice)
{
    EXPECT_EQ(in_order(mount_speeds(4000000)), (Speeds{ 4000000, 20000000, 10000000, 1000000 }));
    EXPECT_EQ(in_order(mount_speeds(10000000)), (Speeds{ 10000000, 20000000, 4000000, 1000000 }));
}

TEST(mount_speeds_have_the_name_of_the_clock_that_the_bus_gives)
{
    for (const uint32_t usual_hz : { 20000000, 25000000, 40000000 }) {
        EXPECT_EQ(in_order(mount_speeds(usual_hz)), (Speeds{ 20000000, 10000000, 4000000, 1000000 }));
    }
}

TEST(mount_speeds_have_room_for_a_usual_one_that_is_not_in_the_list)
{
    EXPECT_EQ(in_order(mount_speeds(800000)), (Speeds{ 800000, 20000000, 10000000, 4000000, 1000000 }));
    EXPECT_EQ(mount_speeds(800000).count, CardMount::MOST_SPEEDS);
}

TEST(mount_speeds_are_none_for_a_board_without_a_slot)
{
    EXPECT_EQ(mount_speeds(0).count, 0u);
    EXPECT_EQ(lowest_mount_speed(0).count, 0u);
}

TEST(lowest_mount_speed_may_be_the_usual_one)
{
    EXPECT_EQ(in_order(lowest_mount_speed(4000000)), Speeds{ 1000000 });
    EXPECT_EQ(in_order(lowest_mount_speed(800000)), Speeds{ 800000 });
}
#endif
