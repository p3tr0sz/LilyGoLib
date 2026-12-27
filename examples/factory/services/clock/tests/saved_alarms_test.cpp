#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  saved_alarms_test.cpp
 * @brief Host tests for alarms on a watch that is awake: when they ring, what is saved, and a clock that is set.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

TEST(alarm_rings_at_the_start_of_its_minute_and_once_switches_itself_off)
{
    WatchWithAClock watch;
    EXPECT_TRUE(watch.alarms().write(1, once(7, 2)));
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE - 250));
    EXPECT_TRUE(watch.rings_within(1000));
    EXPECT_EQ(watch.hour_and_minute(), 702);
    EXPECT_FALSE(watch.alarms().read(1)->is_on);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(25 * AN_HOUR));
}

TEST(alarm_with_days_rings_again_on_the_next_of_them)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(SATURDAYS | SUNDAYS, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_TRUE(watch.alarms().read(0)->is_on);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(24 * AN_HOUR - 2000));
    EXPECT_TRUE(watch.rings_within(3000));
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(5 * 24 * AN_HOUR));
}

TEST(alarm_written_in_its_own_minute_rings_the_next_day)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 0));
    EXPECT_EQ(watch.alarms().rings_in_s(0), std::optional<uint32_t>(24 * 60 * 60));
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE));
}

TEST(alarm_written_after_the_clock_went_back_unseen_does_not_ring_at_once)
{
    WatchWithAClock watch({ 2026, 12, 26, 12, 0, 0 });
    watch.alarms().write(0, once(13, 0));
    watch.rings_within(1000);
    watch.alarms().remove(0);
    watch.network_sets(SATURDAY_7_00);
    watch.rings_within(1000);
    watch.alarms().write(0, once(7, 0));
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE));
}

TEST(alarms_of_the_same_minute_ring_once_and_both_are_over)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.alarms().write(2, once(7, 1));
    watch.alarms().write(3, on_days(SATURDAYS, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_FALSE(watch.alarms().read(0)->is_on);
    EXPECT_FALSE(watch.alarms().read(2)->is_on);
    EXPECT_TRUE(watch.alarms().read(3)->is_on);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
}

TEST(alarm_says_in_how_many_seconds_it_rings)
{
    WatchWithAClock watch({ 2026, 12, 26, 7, 0, 20 });
    watch.alarms().write(0, once(7, 1));
    watch.alarms().write(1, { 7, 1, 0, false });
    EXPECT_EQ(watch.alarms().rings_in_s(0), std::optional<uint32_t>(40));
    EXPECT_FALSE(watch.alarms().rings_in_s(1).has_value());
    EXPECT_FALSE(watch.alarms().rings_in_s(2).has_value());
    EXPECT_FALSE(watch.alarms().rings_in_s(4).has_value());
}

TEST(alarm_that_does_not_exist_is_refused)
{
    WatchWithAClock watch;
    EXPECT_FALSE(watch.alarms().write(4, once(8, 0)));
    EXPECT_FALSE(watch.alarms().write(0, once(24, 0)));
    EXPECT_FALSE(watch.alarms().write(0, once(8, 60)));
    EXPECT_FALSE(watch.alarms().remove(4));
    EXPECT_FALSE(watch.alarms().read(4).has_value());
    EXPECT_EQ(watch.store.writes, 0);
}

TEST(alarm_that_was_saved_damaged_is_a_free_slot)
{
    WatchWithAClock watch;
    watch.store.alarms = { once(25, 0), once(7, 99), on_days(0xFF, 7, 1), std::nullopt };
    watch.restart();
    EXPECT_FALSE(watch.alarms().read(0).has_value());
    EXPECT_FALSE(watch.alarms().read(1).has_value());
    EXPECT_EQ(watch.alarms().read(2)->days, 0x7F);
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_EQ(watch.hour_and_minute(), 701);
}

TEST(alarm_rings_until_the_restart_when_the_store_refuses)
{
    WatchWithAClock watch;
    watch.store.is_writable = false;
    EXPECT_FALSE(watch.alarms().write(0, once(7, 1)));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
    EXPECT_FALSE(watch.alarms().remove(0));
    EXPECT_FALSE(watch.alarms().read(0).has_value());
}

TEST(alarm_rings_after_the_network_set_the_clock_over_it)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(SATURDAYS, 7, 30));
    watch.network_sets({ 2026, 12, 26, 7, 40, 58 });
    EXPECT_TRUE(watch.rings_within(500));               /* the second look: one reading alone does not count */
    watch.ringing().stop();
    watch.alarms().write(1, once(8, 0));
    watch.network_sets({ 2026, 12, 26, 8, 11, 0 });
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_TRUE(watch.alarms().read(1)->is_on);
}

TEST(alarm_does_not_ring_late_when_a_person_set_the_clock)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 30));
    watch.person_sets({ 2026, 12, 26, 7, 31, 0 });
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
    watch.person_sets({ 2026, 12, 26, 7, 30, 40 });
    EXPECT_TRUE(watch.rings_within(250));               /* the minute it was set to */
}

TEST(alarm_still_rings_when_a_person_sets_the_clock_within_its_minute)
{
    WatchWithAClock watch({ 2026, 12, 26, 7, 0, 59 });
    watch.alarms().write(0, once(7, 1));
    fake_ms() += 1000;                                  /* the minute began, and nobody has looked yet */
    watch.person_sets({ 2026, 12, 26, 7, 1, 30 });
    EXPECT_TRUE(watch.rings_within(250));
    watch.ringing().stop();
    watch.person_sets({ 2026, 12, 26, 7, 1, 10 });
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
}

TEST(alarm_rings_again_when_its_minute_comes_again)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(SATURDAYS, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.ringing().stop();
    watch.rings_within(9 * A_MINUTE);
    watch.network_sets(SATURDAY_7_00);
    EXPECT_FALSE(watch.rings_within(A_MINUTE - 250));
    EXPECT_TRUE(watch.rings_within(1000));
    watch.ringing().stop();
    watch.rings_within(5 * A_MINUTE);
    watch.person_sets(SATURDAY_7_00);
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
}

TEST(alarm_that_rang_does_not_ring_again_when_the_clock_goes_back_to_a_later_minute)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(SATURDAYS, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.ringing().stop();
    watch.rings_within(5 * A_MINUTE);
    watch.network_sets({ 2026, 12, 26, 7, 2, 0 });
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
}

TEST(alarm_in_the_hour_that_summer_time_skips_rings_only_within_ten_minutes)
{
    WatchWithAClock watch({ 2027, 3, 28, 1, 59, 0 });
    watch.alarms().write(0, once(2, 30));
    watch.alarms().write(1, once(2, 55));
    watch.rings_within(A_MINUTE - 250);
    watch.network_sets({ 2027, 3, 28, 3, 0, 0 });
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(watch.hour_and_minute(), 255);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_TRUE(watch.alarms().read(0)->is_on);
}
#endif /* LIFECYCLE_HOST_TEST */
