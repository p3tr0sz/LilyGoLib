#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  low_memory_alarm_test.cpp
 * @brief Host tests for LowMemoryAlarm: on the level, wavering around it, recovery.
 */
#include "tools/host_test.h"

#include "core/memory/low_memory_alarm.h"

TEST(alarm_speaks_once_while_the_block_stays_small)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_FALSE(alarm.falls_low(20000));      /* exactly enough */
    EXPECT_TRUE(alarm.falls_low(19999));
    EXPECT_FALSE(alarm.falls_low(5000));
    EXPECT_FALSE(alarm.falls_low(23999));      /* better, but not recovered */
    EXPECT_FALSE(alarm.falls_low(19000));
}

TEST(alarm_speaks_again_after_a_recovery)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_TRUE(alarm.falls_low(100));
    EXPECT_FALSE(alarm.falls_low(24000));
    EXPECT_TRUE(alarm.falls_low(19000));
}

TEST(alarm_stays_quiet_while_the_block_wavers_around_the_level)
{
    LowMemoryAlarm alarm(20000, 4000);
    int notices = 0;
    for (int i = 0; i < 50; i++) notices += alarm.falls_low(i % 2 ? 19990 : 20010);
    EXPECT_EQ(notices, 1);
}

TEST(alarm_recovers_exactly_at_the_margin)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_TRUE(alarm.falls_low(0));
    EXPECT_FALSE(alarm.falls_low(23999));
    EXPECT_FALSE(alarm.falls_low(0));
    EXPECT_FALSE(alarm.falls_low(24000));
    EXPECT_TRUE(alarm.falls_low(0));
}

#endif /* LIFECYCLE_HOST_TEST */
