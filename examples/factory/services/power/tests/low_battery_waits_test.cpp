#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  low_battery_waits_test.cpp
 * @brief Host tests for a low battery while an alarm rings or something is written.
 */
#include "low_battery_watch.h"

#include <utility>

TEST(low_battery_does_not_begin_to_warn_while_something_rings)
{
    WatchOnBattery watch;
    watch.meanwhile = Meanwhile::Ring;
    watch.battery = LOW;
    EXPECT_EQ(watch.run(2 * A_MINUTE), Advice::Nothing);
    watch.meanwhile = Meanwhile::Nothing;
    EXPECT_EQ(watch.run(POLL_MS), Advice::Warn);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
}

TEST(low_battery_countdown_waits_while_something_rings_or_is_written)
{
    for (const auto [meanwhile, advice] : { std::pair{ Meanwhile::Ring, Advice::Warn },
                                            std::pair{ Meanwhile::Writing, Advice::WarnAndWait } }) {
        WatchOnBattery watch;
        watch.warn();
        watch.run(10 * A_SECOND);
        watch.meanwhile = meanwhile;
        for (int i = 0; i < 100; i++) EXPECT_EQ(watch.run(A_SECOND), advice);
        EXPECT_EQ(watch.low.seconds_left(), 20u);
        watch.meanwhile = Meanwhile::Nothing;
        const uint32_t rest_ms = watch.ms_until(Advice::SwitchOff);
        EXPECT_TRUE(rest_ms >= 20 * A_SECOND && rest_ms <= 21 * A_SECOND);
    }
}

TEST(low_battery_does_not_switch_off_when_something_begins_at_the_last_moment)
{
    for (const Meanwhile meanwhile : { Meanwhile::Ring, Meanwhile::Writing }) {
        WatchOnBattery watch;
        watch.warn_and_count_down();
        watch.meanwhile = meanwhile;
        watch.run(A_MINUTE);
        EXPECT_EQ(watch.switched_off, 0);
        watch.battery = { 3200, true };                 /* and by now it charges */
        watch.run(5 * A_SECOND);
        watch.meanwhile = Meanwhile::Nothing;
        EXPECT_EQ(watch.run(A_MINUTE), Advice::Nothing);
        EXPECT_EQ(watch.switched_off, 0);
    }
}

/* The reading that was right when it began may be 5 s old when it ends. */
TEST(low_battery_reads_again_when_what_it_waited_for_has_ended)
{
    for (const Meanwhile meanwhile : { Meanwhile::Ring, Meanwhile::Writing }) {
        for (uint32_t held_ms = 5 * A_SECOND; held_ms <= 11 * A_SECOND; held_ms += POLL_MS) {
            WatchOnBattery watch;
            watch.warn_and_count_down();
            watch.meanwhile = meanwhile;
            watch.run(held_ms);
            watch.battery = { 3200, true };
            watch.meanwhile = Meanwhile::Nothing;
            EXPECT_EQ(watch.run(A_MINUTE), Advice::Nothing);
            EXPECT_EQ(watch.switched_off, 0);

            WatchOnBattery still_low;
            still_low.warn_and_count_down();
            still_low.meanwhile = meanwhile;
            still_low.run(held_ms);
            still_low.meanwhile = Meanwhile::Nothing;
            EXPECT_TRUE(still_low.ms_until(Advice::SwitchOff) <= 2 * POLL_MS);
        }
    }
}

TEST(low_battery_reads_no_more_often_while_it_waits)
{
    WatchOnBattery watch;
    watch.warn_and_count_down();
    watch.meanwhile = Meanwhile::Writing;
    watch.run(POLL_MS);
    const int before = watch.readings;
    watch.run(A_MINUTE);
    EXPECT_TRUE(watch.readings - before <= 12);
}

TEST(low_battery_shows_the_warning_while_something_is_written)
{
    WatchOnBattery watch;
    watch.meanwhile = Meanwhile::Writing;
    watch.battery = LOW;
    EXPECT_TRUE(watch.ms_until(Advice::WarnAndWait) > 0);
    watch.run(2 * A_MINUTE);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
}

TEST(low_battery_can_be_put_off_and_taken_back_while_the_countdown_waits)
{
    for (const Meanwhile meanwhile : { Meanwhile::Ring, Meanwhile::Writing }) {
        WatchOnBattery watch;
        watch.warn();
        watch.meanwhile = meanwhile;
        watch.run(A_SECOND);
        watch.low.put_off(watch.now_ms);
        EXPECT_EQ(watch.run(A_MINUTE), Advice::Nothing);

        WatchOnBattery charging;
        charging.warn();
        charging.meanwhile = meanwhile;
        charging.battery = { 3200, true };
        EXPECT_EQ(charging.run(5 * A_SECOND), Advice::Nothing);
    }
}
#endif /* LIFECYCLE_HOST_TEST */
