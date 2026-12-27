#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  wrong_rtc_time_test.cpp
 * @brief Host tests for an RTC that gives a wrong time once, which must not cost an alarm, and for one that was really
 *        set, which counts at once.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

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

TEST(alarm_rings_once_and_on_time_though_the_rtc_does_not_answer_in_its_minute)
{
    for (const uint32_t milliseconds : { 250u, 500u, 1000u, 5000u, 60 * 1000u }) {
        WatchWithAClock watch;
        watch.alarms().write(0, on_days(SATURDAYS, 7, 1));
        EXPECT_FALSE(watch.rings_within(A_MINUTE - 250));
        watch.rtc.is_readable = false;
        EXPECT_TRUE(watch.rings_within(1000));
        watch.ringing().stop();
        EXPECT_FALSE(watch.rings_within(milliseconds));
        watch.rtc.is_readable = true;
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
