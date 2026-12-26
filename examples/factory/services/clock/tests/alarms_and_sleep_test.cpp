#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  alarms_and_sleep_test.cpp
 * @brief Host tests for alarms of a watch that sleeps, restarts, or cannot read its RTC, and for when it must wake up.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

/* Asleep from 7:00 on; does the alarm of 7:01 ring at the first look after this many minutes? */
bool rings_after_sleep_of(uint32_t minutes)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.sleep(minutes * A_MINUTE);
    const bool has_rung = watch.rings();
    EXPECT_EQ(watch.alarms().read(0)->is_on, !has_rung);
    return has_rung;
}

}   // namespace

TEST(alarm_missed_asleep_rings_up_to_ten_minutes_late)
{
    EXPECT_FALSE(rings_after_sleep_of(0));
    EXPECT_TRUE(rings_after_sleep_of(1));
    EXPECT_TRUE(rings_after_sleep_of(2));
    EXPECT_TRUE(rings_after_sleep_of(10));
    EXPECT_TRUE(rings_after_sleep_of(11));      /* 7:11, ten minutes late */
    EXPECT_FALSE(rings_after_sleep_of(12));
    EXPECT_FALSE(rings_after_sleep_of(24 * 60));
    EXPECT_TRUE(rings_after_sleep_of(24 * 60 + 1));
}

TEST(alarms_missed_in_one_sleep_ring_one_after_the_other)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 5));
    watch.alarms().write(1, once(7, 3));
    watch.sleep(8 * A_MINUTE);
    EXPECT_EQ(watch.hour_and_minute(), 703);
    watch.ringing().stop();
    EXPECT_EQ(watch.hour_and_minute(), 705);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
}

TEST(alarm_rings_after_sleep_over_the_end_of_the_year_and_the_29th_of_february)
{
    WatchWithAClock watch({ 2027, 12, 31, 23, 55, 0 });
    watch.alarms().write(0, once(0, 1));
    EXPECT_EQ(watch.ringing().next_wake_ms(), 6 * A_MINUTE + 500);
    watch.sleep(6 * A_MINUTE + 500);
    EXPECT_TRUE(watch.rings());
    watch.ringing().stop();

    WatchWithAClock february({ 2028, 2, 28, 23, 59, 0 });
    february.alarms().write(0, on_days(1 << 2, 0, 0));  /* the 29th is a Tuesday */
    february.sleep(A_MINUTE + 500);
    EXPECT_TRUE(february.rings());
}

TEST(clock_wakes_the_watch_for_what_comes_first)
{
    WatchWithAClock watch({ 2026, 12, 26, 7, 0, 30 });
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
    watch.alarms().write(0, once(7, 3));
    EXPECT_EQ(watch.ringing().next_wake_ms(), 150500u);
    watch.alarms().write(1, once(7, 2));
    EXPECT_EQ(watch.ringing().next_wake_ms(), 90500u);
    watch.countdown().start(100);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 90500u);
    watch.countdown().start(60);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 60001u);
}

TEST(clock_does_not_sleep_over_what_is_due_already)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    fake_ms() += A_MINUTE;
    EXPECT_EQ(watch.ringing().next_wake_ms(), 1u);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 1u);
    EXPECT_TRUE(watch.rings());                 /* asking when to wake up did not hide it */
    watch.ringing().stop();
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
}

TEST(clock_lets_the_watch_sleep_while_it_rings_until_the_next_one_can_ring)
{
    WatchWithAClock watch;
    watch.countdown().start(1);
    EXPECT_TRUE(watch.rings_within(1000));
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
    watch.countdown().start(300);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 300001u);
    watch.countdown().start(10);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 60001u);
    watch.sleep(20 * 1000);                     /* it ended, and waits */
    EXPECT_EQ(watch.ringing().next_wake_ms(), 40001u);
    watch.sleep(40 * 1000 + 1);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 1u);
    EXPECT_FALSE(watch.rings());
    EXPECT_TRUE(watch.ringing().unanswered().has_value());
    EXPECT_TRUE(watch.rings());
}

TEST(alarm_rings_when_somebody_asked_for_the_time_left_after_the_clock_was_set)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 30));
    watch.network_sets({ 2026, 12, 26, 7, 31, 0 });
    EXPECT_EQ(watch.alarms().rings_in_s(0), std::optional<uint32_t>(0));
    EXPECT_TRUE(watch.rings_within(250));
}

TEST(alarm_does_not_ring_for_a_minute_before_the_start_of_the_watch)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.sleep(2 * A_MINUTE);
    watch.restart();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_TRUE(watch.alarms().read(0)->is_on);
}

TEST(alarm_goes_by_the_last_known_time_while_the_rtc_cannot_be_read)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 2));
    watch.rings_within(1000);
    watch.rtc.gives_instead = LocalTime{ 2165, 165, 85, 45, 85, 85 };
    EXPECT_EQ(watch.ringing().next_wake_ms(), 120500u);
    EXPECT_FALSE(watch.rings_within(118 * 1000));
    EXPECT_TRUE(watch.rings_within(3000));
}

TEST(alarm_waits_for_the_first_answer_of_the_rtc)
{
    WatchWithAClock watch;
    watch.store.alarms[0] = once(7, 1);
    watch.rtc.is_readable = false;
    watch.restart();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
    EXPECT_FALSE(watch.alarms().rings_in_s(0).has_value());
    watch.alarms().write(1, once(7, 4));
    watch.clock->alarms.person_set_the_time_of_day();
    watch.rtc.is_readable = true;
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE));
    EXPECT_TRUE(watch.rings_within(A_MINUTE + 1000));
    EXPECT_EQ(watch.hour_and_minute(), 704);
}

TEST(clock_leaves_the_rtc_alone_without_an_alarm)
{
    WatchWithAClock watch;
    watch.alarms().write(0, { 7, 1, 0, false });
    const int before = watch.rtc.readings;
    watch.countdown().start(300);
    watch.rings_within(3 * A_MINUTE);
    watch.ringing().next_wake_ms();
    EXPECT_EQ(watch.rtc.readings, before);
}
#endif /* LIFECYCLE_HOST_TEST */
