#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  low_memory_alarm_test.cpp
 * @brief Host tests for LowMemoryAlarm: on the level, wavering around it, recovery.
 */
#include "tools/host_test.h"

#include "core/memory/low_memory_alarm.h"

/* Tells the person when it rings, as MemoryTracker does. */
static bool tell(LowMemoryAlarm &alarm, size_t largest)
{
    if (!alarm.rings(largest)) return false;
    alarm.told();
    return true;
}

TEST(alarm_speaks_once_while_the_block_stays_small)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_FALSE(tell(alarm, 20000));      /* exactly enough */
    EXPECT_TRUE(tell(alarm, 19999));
    EXPECT_FALSE(tell(alarm, 5000));
    EXPECT_FALSE(tell(alarm, 23999));      /* better, but not recovered */
    EXPECT_FALSE(tell(alarm, 19000));
}

TEST(alarm_speaks_again_after_a_recovery)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_TRUE(tell(alarm, 100));
    EXPECT_FALSE(tell(alarm, 24000));
    EXPECT_TRUE(tell(alarm, 19000));
}

TEST(alarm_stays_quiet_while_the_block_wavers_around_the_level)
{
    LowMemoryAlarm alarm(20000, 4000);
    int notices = 0;
    for (int i = 0; i < 50; i++) notices += tell(alarm, i % 2 ? 19990 : 20010);
    EXPECT_EQ(notices, 1);
}

TEST(alarm_recovers_exactly_at_the_margin)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_TRUE(tell(alarm, 0));
    EXPECT_FALSE(tell(alarm, 23999));
    EXPECT_FALSE(tell(alarm, 0));
    EXPECT_FALSE(tell(alarm, 24000));
    EXPECT_TRUE(tell(alarm, 0));
}

TEST(alarm_rings_until_the_person_has_been_told)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_TRUE(alarm.rings(100));
    EXPECT_TRUE(alarm.rings(100));
    alarm.told();
    EXPECT_FALSE(alarm.rings(100));
}

TEST(alarm_nobody_was_told_about_is_over_when_the_block_is_large_again)
{
    LowMemoryAlarm alarm(20000, 4000);
    EXPECT_TRUE(alarm.rings(100));
    EXPECT_FALSE(alarm.rings(20000));
}

#endif /* LIFECYCLE_HOST_TEST */
