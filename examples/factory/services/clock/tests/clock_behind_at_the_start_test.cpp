#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  clock_behind_at_the_start_test.cpp
 * @brief Host tests for a watch that starts with a clock that is behind the minutes in settings.json, until Network Time
 *        sets it: what was over before the start neither rings again nor is told, except where nobody can know (alarm_slot.h).
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;

int missed_at(WatchWithAClock &watch)
{
    const std::optional<MissedAlarm> missed = watch.ringing().missed();
    return missed ? missed->hour * 100 + missed->minute : -1;
}

void starts_at(WatchWithAClock &watch, const LocalTime &time)
{
    watch.stop();
    watch.rtc.set(time);
    watch.start();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_EQ(missed_at(watch), -1);
}

/* At 7:01, every day. */
struct WatchThatRang : WatchWithAClock {
    WatchThatRang()
    {
        alarms().write(0, on_days(EVERY_DAY, 7, 1));
        EXPECT_TRUE(rings_within(A_MINUTE_OR_SO));
    }
};

}   // namespace

/* Written at 8:00 for 7:30, so for tomorrow. The first start with a clock that is behind puts its own minute into the file. */
TEST(clock_behind_at_one_start_brings_no_notice_of_what_was_over_when_the_alarm_was_written)
{
    for (const bool starts_twice : { false, true }) {
        WatchWithAClock watch({ 2026, 12, 26, 8, 0, 0 });
        watch.alarms().write(0, once(7, 30));
        starts_at(watch, { 2026, 12, 26, 6, 0, 0 });
        if (starts_twice) starts_at(watch, { 2026, 12, 26, 6, 10, 0 });
        watch.network_sets({ 2026, 12, 26, 8, 5, 0 });
        EXPECT_FALSE(watch.rings_within(500));
        EXPECT_EQ(missed_at(watch), starts_twice ? 730 : -1);
        watch.ringing().missed_was_told();
        watch.restart_after(1000);
        EXPECT_FALSE(watch.rings_within(500));
        EXPECT_EQ(missed_at(watch), -1);
    }
}

TEST(alarm_that_rang_does_not_ring_again_after_a_clock_that_was_behind_at_the_start)
{
    WatchThatRang watch;
    starts_at(watch, { 2026, 12, 26, 6, 45, 0 });
    watch.network_sets({ 2026, 12, 26, 7, 6, 0 });
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
}

/* After its ring a small correction went back over it. */
TEST(alarm_that_rang_does_not_ring_again_when_network_time_comes_just_before_its_minute)
{
    WatchThatRang watch;
    starts_at(watch, { 2026, 12, 26, 6, 45, 0 });
    watch.network_sets({ 2026, 12, 26, 7, 0, 0 });
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
}

/* A notice at 8:00, and Network Time says 7:50 after the next start: the file is ahead, and that alone says nothing. */
TEST(missed_alarm_comes_again_when_network_time_comes_before_the_minute_in_the_file)
{
    for (const LocalTime &behind : { LocalTime{ 2026, 12, 26, 6, 45, 0 }, LocalTime{ 2000, 1, 1, 0, 0, 0 } }) {
        for (const uint8_t minute : { 1, 45 }) {
            WatchWithAClock watch;
            watch.alarms().write(0, once(7, minute));
            watch.sleep(AN_HOUR);
            EXPECT_FALSE(watch.rings_within(500));
            watch.ringing().missed_was_told();
            starts_at(watch, behind);
            watch.network_sets({ 2026, 12, 26, 7, 50, 0 });
            EXPECT_EQ(watch.rings_within(500), minute == 45);
            EXPECT_EQ(missed_at(watch), minute == 45 || behind.year == 2000 ? -1 : 701);
        }
    }
}

/* The same, but the watch saw the clock go back: the file goes with it. */
TEST(missed_alarm_is_not_told_again_after_the_clock_went_back_over_no_alarm)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 45));
    watch.sleep(AN_HOUR);
    EXPECT_FALSE(watch.rings_within(500));
    watch.ringing().missed_was_told();
    watch.network_sets({ 2026, 12, 26, 7, 50, 0 });
    EXPECT_FALSE(watch.rings_within(500));
    starts_at(watch, { 2000, 1, 1, 0, 0, 0 });
    watch.network_sets({ 2026, 12, 26, 7, 52, 0 });
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), -1);
}

/* It is no jump: the clock is right, and the minute in the file was written by one that was ahead. */
TEST(alarm_is_missed_in_a_sleep_over_a_minute_in_the_file_that_is_ahead)
{
    for (const uint32_t milliseconds : { 95 * A_MINUTE, 3 * AN_HOUR }) {
        WatchWithAClock watch({ 2026, 12, 26, 8, 0, 0 });
        watch.alarms().write(0, once(7, 30));
        starts_at(watch, { 2026, 12, 26, 6, 0, 0 });
        watch.sleep(milliseconds);
        watch.rtc.run_ahead_by(3000);                       /* no quartz is exact */
        EXPECT_EQ(watch.rings_within(500), milliseconds < 2 * AN_HOUR);
        EXPECT_EQ(missed_at(watch), milliseconds < 2 * AN_HOUR ? -1 : 730);
    }
}

TEST(alarm_that_the_clock_jumped_over_after_the_minute_in_the_file_rings_late)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    starts_at(watch, { 2026, 12, 26, 6, 0, 0 });
    watch.network_sets({ 2026, 12, 26, 7, 5, 0 });
    EXPECT_TRUE(watch.rings_within(500));
}

TEST(minute_in_the_file_that_is_ahead_of_the_clock_says_nothing)
{
    WatchWithAClock watch({ 2026, 12, 28, 8, 0, 0 });
    watch.alarms().write(0, once(7, 1));
    starts_at(watch, { 2026, 12, 26, 6, 0, 0 });
    watch.restart_after(65 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(500));
}
#endif /* LIFECYCLE_HOST_TEST */
