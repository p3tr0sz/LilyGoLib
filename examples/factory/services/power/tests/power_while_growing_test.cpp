#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  power_while_growing_test.cpp
 * @brief Host tests for how long a file that comes in keeps the watch on.
 */
#include "tools/host_test.h"

#include "services/power/power_while_growing.h"

TEST(power_stays_on_while_a_file_grows_and_not_after_it)
{
    PowerWhileGrowing file;
    uint32_t now_ms = UINT32_MAX - 20 * 1000;           /* over the end of the milliseconds */
    for (uint32_t size = 0; size < 100; size++) {
        file.look(size, now_ms += 5000);
        EXPECT_FALSE(power_may_go_off());
    }
    file.done();
    EXPECT_TRUE(power_may_go_off());
}

TEST(power_may_go_off_when_the_sender_has_gone_and_stays_on_when_it_is_back)
{
    PowerWhileGrowing file;
    file.look(100, 1000);
    file.look(100, 1000 + PowerWhileGrowing::GIVEN_UP_AFTER_MS - 1);
    EXPECT_FALSE(power_may_go_off());
    file.look(100, 1000 + PowerWhileGrowing::GIVEN_UP_AFTER_MS);
    EXPECT_TRUE(power_may_go_off());
    file.look(100, 500 * 1000);
    EXPECT_TRUE(power_may_go_off());
    file.look(101, 501 * 1000);
    EXPECT_FALSE(power_may_go_off());
}

/* It begins with the size at which the one before ended. */
TEST(power_stays_on_for_the_next_file_too)
{
    PowerWhileGrowing file;
    for (int i = 0; i < 3; i++) {
        file.look(0, 1000);
        EXPECT_FALSE(power_may_go_off());
        file.done();
        EXPECT_TRUE(power_may_go_off());
    }
}
#endif /* LIFECYCLE_HOST_TEST */
