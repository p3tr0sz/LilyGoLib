#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  corrected_clock_test.cpp
 * @brief Host tests for a clock that is put right by a little, which must not ring twice, and for an RTC that gives a
 *        wrong time once, which must not cost an alarm.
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

TEST(alarm_rings_once_and_on_time_though_the_rtc_gives_a_wrong_time_in_its_minute)
{
    const LocalTime wrong_times[] = { { 2026, 12, 27, 19, 45, 0 }, { 2026, 12, 26, 7, 6, 0 }, { 2026, 12, 26, 6, 58, 0 },
                                      { 2026, 12, 25, 7, 1, 0 }, { 2031, 1, 1, 0, 0, 0 } };
    for (const LocalTime &wrong : wrong_times) {
        WatchWithAClock watch;
        watch.alarms().write(0, on_days(SATURDAYS, 7, 1));
        watch.rings_within(1000);
        watch.rtc.gives_once = wrong;
        EXPECT_TRUE(watch.rings_within(A_MINUTE));
        EXPECT_FALSE(watch.rtc.gives_once.has_value());
        EXPECT_EQ(watch.rtc.now(), second_of({ 2026, 12, 26, 7, 1, 0 }));
        watch.ringing().stop();
        EXPECT_FALSE(watch.rings_within(AN_HOUR));
    }
}

TEST(alarm_does_not_ring_early_because_of_one_wrong_time)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 3));
    watch.rings_within(1000);
    watch.rtc.gives_once = LocalTime{ 2026, 12, 26, 7, 5, 0 };
    EXPECT_FALSE(watch.rings_within(3 * A_MINUTE - 1250));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
}

TEST(alarm_written_while_the_rtc_gives_one_wrong_time_rings)
{
    WatchWithAClock watch;
    watch.rtc.gives_once = LocalTime{ 2026, 12, 27, 7, 0, 0 };
    watch.alarms().write(0, once(7, 1));
    watch.rtc.gives_once = LocalTime{ 2026, 12, 26, 7, 0, 30 };
    EXPECT_EQ(watch.alarms().rings_in_s(0), std::optional<uint32_t>(60));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
}

TEST(watch_does_not_oversleep_because_of_one_wrong_time)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.rings_within(1000);
    watch.rtc.gives_once = LocalTime{ 2026, 12, 26, 9, 0, 0 };
    EXPECT_EQ(watch.ringing().next_wake_ms(), A_MINUTE - 1000 + 500);
    watch.sleep(A_MINUTE - 500);
    watch.rtc.gives_once = LocalTime{ 2026, 12, 26, 9, 0, 0 };
    EXPECT_TRUE(watch.rings_within(500));
}

TEST(clock_that_was_really_set_counts_from_the_next_look_on)
{
    WatchWithAClock by_a_person;
    by_a_person.alarms().write(0, once(9, 15));
    by_a_person.person_sets({ 2026, 12, 26, 9, 15, 20 });
    EXPECT_TRUE(by_a_person.rings_within(250));

    WatchWithAClock by_network;
    by_network.alarms().write(0, once(9, 15));
    by_network.network_sets({ 2026, 12, 26, 9, 15, 20 });
    EXPECT_TRUE(by_network.rings_within(500));

    WatchWithAClock unseen;                                 /* nobody said so: found at the next minute */
    unseen.alarms().write(0, once(9, 15));
    unseen.rings_within(1000);
    unseen.rtc.set({ 2026, 12, 26, 9, 14, 10 });
    EXPECT_TRUE(unseen.rings_within(A_MINUTE_OR_SO));
}

TEST(alarm_rings_on_time_after_a_sleep_in_which_the_milliseconds_went_wrong)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 30));
    watch.sleep(33 * A_MINUTE);
    watch.rtc.set({ 2026, 12, 26, 7, 28, 0 });
    EXPECT_FALSE(watch.rings_within(2 * A_MINUTE - 1000));
    EXPECT_TRUE(watch.rings_within(2000));
}
#endif /* LIFECYCLE_HOST_TEST */
