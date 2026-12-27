#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  wrong_clock_after_start_test.cpp
 * @brief Host tests for a watch that starts without the time, with that of an RTC that lost its power, or with a wrong one,
 *        and gets the right one later.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;
constexpr LocalTime RTC_WITHOUT_POWER = { 2000, 1, 1, 0, 0, 0 };

int missed_at(WatchWithAClock &watch)
{
    const std::optional<MissedAlarm> missed = watch.ringing().missed();
    return missed ? missed->hour * 100 + missed->minute : -1;
}

/* Has its alarm saved at 7:00, and starts with this time; it runs with it for a minute. */
struct WatchStartedAt : WatchWithAClock {
    WatchStartedAt(const Alarm &alarm, const LocalTime &time)
    {
        alarms().write(0, alarm);
        stop();
        rtc.set(time);
        start();
        EXPECT_FALSE(rings_within(A_MINUTE));
        EXPECT_EQ(missed_at(*this), -1);
    }
};

struct WatchThatRang : WatchWithAClock {
    WatchThatRang()
    {
        alarms().write(0, on_days(EVERY_DAY, 7, 1));
        EXPECT_TRUE(rings_within(A_MINUTE_OR_SO));
        stop();
    }
};

}   // namespace

TEST(alarm_missed_while_the_clock_was_not_set_counts_when_network_time_comes)
{
    WatchStartedAt late(once(7, 1), RTC_WITHOUT_POWER);
    late.network_sets({ 2026, 12, 26, 7, 8, 0 });
    EXPECT_TRUE(late.rings_within(500));
    EXPECT_EQ(late.hour_and_minute(), 701);

    WatchStartedAt too_late(once(7, 1), RTC_WITHOUT_POWER);
    too_late.network_sets({ 2026, 12, 26, 9, 0, 0 });
    EXPECT_FALSE(too_late.rings_within(500));
    EXPECT_EQ(missed_at(too_late), 701);
}

TEST(alarm_that_rang_does_not_ring_again_when_network_time_sets_an_rtc_that_lost_its_power)
{
    WatchThatRang watch;
    watch.rtc.set(RTC_WITHOUT_POWER);
    watch.start();
    EXPECT_FALSE(watch.rings_within(5000));
    EXPECT_EQ(watch.store.minutes[0], std::optional<LocalMinute>(minute_of(second_of({ 2026, 12, 26, 7, 1, 0 }))));
    watch.network_sets({ 2026, 12, 26, 7, 4, 0 });
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
}

TEST(alarm_that_rang_does_not_ring_again_when_the_rtc_loses_the_time_while_the_watch_runs)
{
    WatchThatRang watch;
    watch.start();
    watch.rings_within(500);
    watch.network_sets(RTC_WITHOUT_POWER);
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    watch.network_sets({ 2026, 12, 26, 7, 5, 0 });
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
}

TEST(alarm_still_rings_by_a_clock_that_is_not_set)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(EVERY_DAY, 0, 3));
    watch.stop();
    watch.rtc.set(RTC_WITHOUT_POWER);
    watch.start();
    const int writes = watch.store.writes;
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE));
    EXPECT_TRUE(watch.ringing().next_wake_ms() < 2 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(2 * A_MINUTE));
    watch.restart_after(5000);
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
    EXPECT_EQ(watch.store.writes, writes);
}

TEST(once_alarm_that_rang_by_a_clock_that_is_not_set_is_over)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(0, 3));
    watch.stop();
    watch.rtc.set(RTC_WITHOUT_POWER);
    watch.start();
    EXPECT_TRUE(watch.rings_within(4 * A_MINUTE));
    watch.ringing().stop();
    watch.network_sets({ 2026, 12, 27, 0, 5, 0 });
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
    EXPECT_EQ(missed_at(watch), -1);
    EXPECT_FALSE(watch.alarms().read(0)->is_on);
}

TEST(alarm_saved_by_a_clock_that_is_not_set_is_not_told_as_missed)
{
    WatchWithAClock watch(RTC_WITHOUT_POWER);
    watch.alarms().write(0, once(7, 1));
    EXPECT_FALSE(watch.store.minutes[0].has_value());
    watch.network_sets({ 2026, 12, 26, 9, 0, 0 });
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), -1);
    watch.sleep(23 * AN_HOUR);                              /* from now on it counts */
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), 701);
}

TEST(alarm_saved_by_a_clock_that_is_not_set_rings_after_a_restart_once_the_time_is_known)
{
    WatchWithAClock watch(RTC_WITHOUT_POWER);
    watch.alarms().write(0, once(7, 1));
    watch.network_sets(SATURDAY_7_00);
    watch.rings_within(500);
    watch.restart_after(5 * A_MINUTE);
    EXPECT_TRUE(watch.rings_within(500));
}

TEST(alarm_saved_by_a_clock_that_is_not_set_rings_late_when_network_time_jumps_over_it)
{
    WatchWithAClock watch(RTC_WITHOUT_POWER);
    watch.alarms().write(0, once(7, 1));
    watch.network_sets({ 2026, 12, 26, 7, 11, 0 });
    EXPECT_TRUE(watch.rings_within(500));
}

TEST(alarm_missed_by_a_clock_that_is_not_set_is_not_told)
{
    WatchWithAClock watch(RTC_WITHOUT_POWER);
    watch.alarms().write(0, once(0, 3));
    watch.sleep(AN_HOUR);
    EXPECT_FALSE(watch.rings_within(500));
    EXPECT_EQ(missed_at(watch), -1);
}

TEST(clock_a_person_sets_after_the_start_leaves_nothing_of_before)
{
    for (const LocalTime &time : { LocalTime{ 2026, 12, 26, 7, 5, 0 }, LocalTime{ 2026, 12, 26, 9, 0, 0 } }) {
        WatchStartedAt watch(once(7, 1), RTC_WITHOUT_POWER);
        watch.person_sets(time);
        EXPECT_FALSE(watch.rings_within(5000));
        EXPECT_EQ(missed_at(watch), -1);
        watch.restart_after(1000);
        EXPECT_FALSE(watch.rings_within(5000));
        EXPECT_EQ(missed_at(watch), -1);
        EXPECT_TRUE(watch.alarms().rings_in_s(0) > 21 * 60 * 60u);
    }
}

TEST(alarm_waits_for_an_rtc_that_cannot_be_read_after_the_start)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.rtc.is_readable = false;
    watch.restart_after(3 * A_MINUTE);
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
    EXPECT_EQ(missed_at(watch), -1);
    watch.rtc.is_readable = true;
    EXPECT_TRUE(watch.rings_within(2000));
}

TEST(one_wrong_reading_at_the_start_neither_rings_nor_tells)
{
    for (const LocalTime &wrong : { LocalTime{ 2026, 12, 26, 7, 5, 0 }, LocalTime{ 2026, 12, 27, 9, 0, 0 },
                                    LocalTime{ 2031, 1, 1, 0, 0, 0 }, RTC_WITHOUT_POWER }) {
        WatchWithAClock watch;
        watch.alarms().write(0, once(7, 1));
        watch.stop();
        watch.rtc.gives_once = wrong;
        watch.start();
        EXPECT_FALSE(watch.rings_within(A_MINUTE - 250));
        EXPECT_EQ(missed_at(watch), -1);
        EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    }
}

/* Two hours, a day or six years ahead, until Network Time comes. */
TEST(clock_ahead_since_the_start_leaves_no_notice_and_the_alarm_rings_at_its_real_time)
{
    for (const LocalTime &wrong : { LocalTime{ 2026, 12, 26, 9, 0, 0 }, LocalTime{ 2026, 12, 27, 9, 0, 0 },
                                    LocalTime{ 2032, 5, 5, 9, 0, 0 } }) {
        for (const bool is_told : { true, false }) {
            WatchWithAClock watch;
            watch.alarms().write(0, once(7, 30));
            watch.stop();
            watch.rtc.set(wrong);
            watch.start();
            EXPECT_FALSE(watch.rings_within(A_MINUTE));
            const bool is_missed = missed_at(watch) == 730;
            EXPECT_TRUE(is_missed);
            if (is_told) watch.ringing().missed_was_told();
            watch.network_sets({ 2026, 12, 26, 7, 2, 0 });
            EXPECT_FALSE(watch.rings_within(500));
            EXPECT_EQ(missed_at(watch), -1);
            EXPECT_EQ(watch.ringing().untrue_notice().has_value(), is_told);
            watch.restart();
            watch.rings_within(500);
            watch.restart_after(35 * A_MINUTE);
            EXPECT_TRUE(watch.rings_within(500));
            EXPECT_EQ(watch.hour_and_minute(), 730);
        }
    }
}

TEST(alarm_missed_during_a_restart_rings_late_after_a_clock_that_was_ahead_since_the_start)
{
    for (const LocalTime &wrong : { LocalTime{ 2026, 12, 26, 9, 0, 0 }, LocalTime{ 2026, 12, 27, 9, 0, 0 },
                                    LocalTime{ 2032, 5, 5, 9, 0, 0 } }) {
        WatchWithAClock watch;
        watch.alarms().write(0, once(7, 1));
        watch.stop();
        watch.rtc.set(wrong);
        watch.start();
        watch.rings_within(500);
        watch.ringing().missed_was_told();
        watch.network_sets({ 2026, 12, 26, 7, 5, 0 });
        EXPECT_TRUE(watch.rings_within(500));
        EXPECT_EQ(watch.hour_and_minute(), 701);
        EXPECT_TRUE(watch.ringing().untrue_notice().has_value());       /* it rang after all */
    }
}

TEST(alarm_that_rang_does_not_ring_again_after_a_clock_that_was_ahead_since_the_start)
{
    WatchThatRang before_the_start;
    before_the_start.rtc.set({ 2026, 12, 26, 9, 0, 0 });
    before_the_start.start();
    before_the_start.rings_within(500);
    before_the_start.network_sets({ 2026, 12, 26, 7, 5, 0 });
    EXPECT_FALSE(before_the_start.rings_within(20 * A_MINUTE));

    WatchWithAClock after_it;                               /* a quarter of an hour ahead */
    after_it.alarms().write(0, on_days(EVERY_DAY, 7, 1));
    after_it.stop();
    after_it.rtc.set({ 2026, 12, 26, 7, 11, 0 });
    after_it.start();
    EXPECT_TRUE(after_it.rings_within(500));
    after_it.ringing().stop();
    after_it.rings_within(8 * A_MINUTE);
    after_it.network_sets({ 2026, 12, 26, 7, 5, 0 });
    EXPECT_FALSE(after_it.rings_within(20 * A_MINUTE));
}

/* Half a day ahead when its alarm of 7:30 was written, then without power, and right since the evening before. */
struct WatchThatWasAhead : WatchWithAClock {
    explicit WatchThatWasAhead(const Alarm &alarm) : WatchWithAClock({ 2026, 12, 26, 8, 0, 0 })
    {
        alarms().write(0, alarm);
        stop();
        rtc.set(RTC_WITHOUT_POWER);
        start();
        rings_within(A_MINUTE);
        network_sets({ 2026, 12, 25, 21, 0, 0 });
        EXPECT_FALSE(rings_within(A_MINUTE));
    }
};

TEST(alarm_missed_during_a_restart_rings_late_although_the_file_had_a_minute_of_a_clock_that_was_ahead)
{
    for (const Alarm &alarm : { once(7, 30), on_days(EVERY_DAY, 7, 30) }) {
        WatchThatWasAhead watch(alarm);
        watch.sleep(10 * AN_HOUR + 28 * A_MINUTE);          /* 7:29 */
        EXPECT_FALSE(watch.rings_within(500));
        watch.restart_after(3 * A_MINUTE);
        EXPECT_TRUE(watch.rings_within(500));
    }
}

/* The milliseconds of a long sleep are not exact: here by more than two minutes. */
TEST(alarm_rings_after_a_long_sleep_although_the_file_had_a_minute_of_a_clock_that_was_ahead)
{
    for (const Alarm &alarm : { once(7, 30), on_days(EVERY_DAY, 7, 30) }) {
        WatchThatWasAhead watch(alarm);
        watch.sleep(10 * AN_HOUR + 26 * A_MINUTE);
        watch.rtc.run_ahead_by(3 * A_MINUTE);
        EXPECT_TRUE(watch.rings_within(2000));
    }
}

/* Set in two steps: what the file says counts for the second one, too. */
TEST(alarm_missed_during_a_restart_rings_late_when_a_clock_that_was_ahead_is_set_back_twice)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
    watch.stop();
    watch.rtc.set({ 2026, 12, 26, 9, 0, 0 });
    watch.start();
    watch.rings_within(500);
    watch.network_sets({ 2026, 12, 26, 8, 0, 0 });
    EXPECT_FALSE(watch.rings_within(500));
    watch.network_sets({ 2026, 12, 26, 7, 5, 0 });
    EXPECT_TRUE(watch.rings_within(500));
}
#endif /* LIFECYCLE_HOST_TEST */
