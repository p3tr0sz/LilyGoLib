#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  corrected_clock_test.cpp
 * @brief Host tests for a clock that goes back: by a little, which must not ring twice, or by more, which must.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint8_t WEEKEND = SATURDAYS | SUNDAYS;

/* The alarm of 7:01 rang and was stopped at once. */
struct WatchThatRang : WatchWithAClock {
    WatchThatRang()
    {
        alarms().write(0, on_days(WEEKEND, 7, 1));
        EXPECT_TRUE(rings_within(A_MINUTE_OR_SO));
        ringing().stop();
    }

    void network_sets_back_by(LocalSecond seconds) { network_sets(local_time_at(rtc.now() - seconds)); }
};

}   // namespace

TEST(alarm_that_was_stopped_does_not_ring_again_after_a_small_correction)
{
    for (const int seconds : { 1, 2, 5, 60 }) {
        WatchThatRang watch;
        watch.network_sets_back_by(seconds);
        EXPECT_FALSE(watch.rings_within(23 * AN_HOUR));
        EXPECT_TRUE(watch.rings_within(2 * AN_HOUR));       /* that of the next day */
        EXPECT_EQ(watch.rtc.now(), second_of({ 2026, 12, 27, 7, 1, 0 }));
    }
}

TEST(alarm_rings_again_when_the_clock_goes_back_by_an_hour)
{
    WatchThatRang by_network;
    by_network.network_sets_back_by(60 * 60);
    EXPECT_FALSE(by_network.rings_within(59 * A_MINUTE));
    EXPECT_TRUE(by_network.rings_within(2 * A_MINUTE));

    WatchThatRang by_a_person;
    by_a_person.person_sets({ 2026, 12, 26, 6, 1, 0 });
    EXPECT_FALSE(by_a_person.rings_within(59 * A_MINUTE));
    EXPECT_TRUE(by_a_person.rings_within(2 * A_MINUTE));
}

TEST(alarm_rings_when_the_clock_goes_back_into_its_minute)
{
    WatchWithAClock watch({ 2026, 12, 26, 8, 0, 0 });
    watch.alarms().write(0, once(7, 30));
    watch.rings_within(1000);
    watch.network_sets({ 2026, 12, 26, 7, 30, 20 });
    EXPECT_TRUE(watch.rings_within(500));
}

TEST(alarm_tells_the_time_left_right_after_the_clock_went_back)
{
    WatchWithAClock watch({ 2026, 12, 26, 8, 0, 0 });
    watch.alarms().write(0, once(7, 30));
    watch.rings_within(1000);
    watch.network_sets(SATURDAY_7_00);
    EXPECT_EQ(watch.alarms().rings_in_s(0), std::optional<uint32_t>(30 * 60));
}

TEST(alarm_with_days_written_in_its_own_minute_stays_quiet_when_a_person_sets_the_clock_within_it)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(WEEKEND, 7, 0));
    watch.rings_within(1000);
    watch.person_sets({ 2026, 12, 26, 7, 0, 30 });
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE));
    EXPECT_TRUE(watch.alarms().rings_in_s(0) > 23 * 60 * 60u);
}

TEST(another_alarm_of_the_minute_that_comes_again_rings)
{
    WatchThatRang watch;
    watch.network_sets_back_by(5);
    watch.rings_within(1000);
    watch.alarms().write(1, once(7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE));
    EXPECT_FALSE(watch.alarms().read(1)->is_on);
}

TEST(alarm_written_anew_before_its_minute_comes_again_rings)
{
    WatchThatRang watch;
    watch.network_sets_back_by(5);
    watch.rings_within(1000);
    watch.alarms().write(0, once(7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE));
}

TEST(alarm_written_for_a_minute_that_is_over_stays_quiet_when_the_clock_goes_back_to_a_later_one)
{
    WatchThatRang watch;
    watch.rings_within(3 * A_MINUTE);
    watch.alarms().write(0, once(7, 2));
    watch.network_sets({ 2026, 12, 26, 7, 3, 0 });
    EXPECT_FALSE(watch.rings_within(10 * A_MINUTE));
}

TEST(alarm_switched_on_for_tomorrow_does_not_ring_after_a_small_correction)
{
    WatchThatRang watch;
    watch.alarms().write(0, once(7, 1));
    watch.network_sets_back_by(5);
    EXPECT_FALSE(watch.rings_within(23 * AN_HOUR));
    EXPECT_TRUE(watch.rings_within(2 * AN_HOUR));
}

TEST(watch_that_sleeps_right_after_a_small_correction_wakes_for_the_next_day)
{
    WatchThatRang watch;
    watch.network_sets_back_by(3);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 24 * AN_HOUR + 3 * 1000 + 500);
    watch.sleep(5 * A_MINUTE);                              /* somebody looks at the watch */
    EXPECT_FALSE(watch.rings_within(1000));
    watch.sleep(watch.ringing().next_wake_ms());
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(watch.hour_and_minute(), 701);
}

TEST(watch_that_sleeps_right_after_the_clock_was_set_back_wakes_for_the_alarm)
{
    WatchThatRang three_minutes;                            /* longer than one ring, and not over yet when it falls asleep */
    three_minutes.network_sets_back_by(3 * 60);
    EXPECT_EQ(three_minutes.ringing().next_wake_ms(), 3 * A_MINUTE + 500);
    three_minutes.sleep(3 * A_MINUTE + 500);
    EXPECT_TRUE(three_minutes.rings_within(500));

    WatchWithAClock watch({ 2026, 12, 26, 8, 0, 0 });
    watch.alarms().write(0, once(7, 30));
    EXPECT_FALSE(watch.rings_within(1000));
    watch.network_sets(SATURDAY_7_00);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 30 * A_MINUTE + 500);
    watch.sleep(30 * A_MINUTE + 500);
    EXPECT_TRUE(watch.rings_within(500));
    EXPECT_EQ(watch.hour_and_minute(), 730);
}

/* 13 minutes after the ring it is 7:33: it was not that of 7:30, but one of a clock that was ahead. */
TEST(alarm_that_rang_by_a_clock_that_was_ahead_rings_late_when_the_clock_jumps_over_its_real_minute)
{
    WatchWithAClock watch({ 2026, 12, 26, 7, 29, 50 });
    watch.alarms().write(0, on_days(WEEKEND, 7, 30));
    EXPECT_TRUE(watch.rings_within(A_MINUTE));
    watch.ringing().stop();
    watch.rings_within(3 * A_MINUTE);
    watch.network_sets(SATURDAY_7_00);
    EXPECT_FALSE(watch.rings_within(10 * A_MINUTE));
    watch.network_sets({ 2026, 12, 26, 7, 33, 0 });
    EXPECT_TRUE(watch.rings_within(500));
}

/* As when the wrong time zone was picked. */
TEST(alarm_that_rang_does_not_ring_again_when_the_clock_is_set_back_and_right_again)
{
    for (const bool is_by_a_person : { false, true }) {
        for (const bool restarts : { false, true }) {
            WatchThatRang watch;
            watch.rings_within(3 * A_MINUTE);
            const LocalTime an_hour_ago = local_time_at(watch.rtc.now() - 3600);
            if (is_by_a_person) watch.person_sets(an_hour_ago);
            else watch.network_sets(an_hour_ago);
            EXPECT_FALSE(watch.rings_within(2 * A_MINUTE));
            watch.network_sets(local_time_at(watch.rtc.now() + 3600));
            EXPECT_FALSE(watch.rings_within(500));
            if (restarts) watch.restart();
            EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
        }
    }
}

TEST(alarm_does_not_ring_twice_within_two_minutes_when_the_clock_is_wrong_for_seconds)
{
    WatchThatRang watch;
    watch.rings_within(20 * 1000);
    watch.network_sets_back_by(3600);
    EXPECT_FALSE(watch.rings_within(20 * 1000));
    watch.network_sets(local_time_at(watch.rtc.now() + 3600));
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
}

TEST(alarm_a_person_puts_back_by_seconds_after_its_ring_does_not_repeat_it)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(0x7F, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.ringing().stop();
    watch.person_sets({ 2026, 12, 26, 7, 0, 50 });
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
}
#endif /* LIFECYCLE_HOST_TEST */
