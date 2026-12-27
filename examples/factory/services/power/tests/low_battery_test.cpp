#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  low_battery_test.cpp
 * @brief Host tests for when a watch with an almost empty battery warns, and when it switches itself off.
 */
#include "low_battery_watch.h"

TEST(low_battery_says_nothing_about_a_good_one)
{
    WatchOnBattery watch;
    EXPECT_EQ(watch.ms_until(Advice::Warn), 0u);
    EXPECT_EQ(watch.switched_off, 0);
}

TEST(low_battery_warns_after_half_a_minute_and_switches_off_half_a_minute_later)
{
    WatchOnBattery watch;
    watch.battery = LOW;
    watch.poll();
    EXPECT_EQ(watch.ms_until(Advice::Warn), 30 * A_SECOND);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
    const uint32_t countdown_ms = watch.ms_until(Advice::SwitchOff);
    EXPECT_TRUE(countdown_ms >= 30 * A_SECOND && countdown_ms <= 31 * A_SECOND);
}

TEST(low_battery_reads_the_battery_every_five_seconds)
{
    WatchOnBattery watch;
    watch.poll();
    EXPECT_EQ(watch.readings, 1);
    watch.run(A_MINUTE);
    EXPECT_EQ(watch.readings, 13);
}

TEST(low_battery_counts_the_seconds_down_one_by_one)
{
    WatchOnBattery watch;
    watch.warn();
    for (uint32_t left = 30; left > 0; left--) {
        EXPECT_EQ(watch.low.seconds_left(), left);
        watch.run(A_SECOND);
    }
    EXPECT_EQ(watch.low.seconds_left(), 0u);
}

/* A speaker or a radio pulls the voltage down for a moment. */
TEST(low_battery_ignores_low_readings_with_a_better_one_between)
{
    for (const BatteryReading better : { BatteryReading{ 3300, false }, BETWEEN, FULL, NO_ANSWER, BatteryReading{ 3000, true } }) {
        WatchOnBattery watch;
        for (int i = 0; i < 20; i++) {
            watch.battery = LOW;
            EXPECT_EQ(watch.run(6 * 5 * A_SECOND), Advice::Nothing);        /* six of seven */
            watch.battery = better;
            EXPECT_EQ(watch.run(5 * A_SECOND), Advice::Nothing);
        }
    }
}

TEST(low_battery_knows_the_edges_of_each_voltage)
{
    const struct {
        BatteryReading battery;
        bool warns;
    } edges[] = { { { 3299, false }, true }, { { 3300, false }, false }, { { 2500, false }, true }, { { 2499, false }, false },
                  { { 1, false }, false }, { { 0, false }, false }, { { UINT16_MAX, false }, false }, { { 3299, true }, false },
                  { { 0, true }, false } };
    for (const auto &edge : edges) {
        WatchOnBattery watch;
        watch.battery = edge.battery;
        EXPECT_EQ(watch.ms_until(Advice::Warn) > 0, edge.warns);
        EXPECT_EQ(watch.ms_until(Advice::SwitchOff) > 0, edge.warns);
    }
}

TEST(low_battery_takes_the_warning_back_with_usb_a_better_voltage_or_a_reading_that_cannot_be_right)
{
    for (const BatteryReading reading : { BatteryReading{ 3100, true }, BatteryReading{ 0, true }, BatteryReading{ 3401, false },
                                          NO_ANSWER, BatteryReading{ 2499, false } }) {
        WatchOnBattery watch;
        watch.warn();
        watch.battery = reading;
        EXPECT_TRUE(watch.ms_until(Advice::Nothing) <= 5 * A_SECOND);
        EXPECT_EQ(watch.ms_until(Advice::SwitchOff), 0u);
    }
}

TEST(low_battery_goes_on_with_the_countdown_when_the_voltage_is_only_a_little_better)
{
    for (const uint16_t millivolts : { 3300, 3400 }) {
        WatchOnBattery watch;
        watch.warn();
        watch.battery = { millivolts, false };
        EXPECT_TRUE(watch.ms_until(Advice::SwitchOff) > 0);
    }
}

TEST(low_battery_warns_anew_with_a_whole_countdown_after_usb_has_gone)
{
    WatchOnBattery watch;
    watch.warn();
    watch.run(20 * A_SECOND);
    watch.battery = { 3200, true };
    EXPECT_EQ(watch.run(5 * A_SECOND), Advice::Nothing);
    watch.battery = LOW;
    const uint32_t until_warning = watch.ms_until(Advice::Warn);
    EXPECT_TRUE(until_warning >= 30 * A_SECOND && until_warning <= 35 * A_SECOND);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
}

/* The last reading may be 5 s old when the time is over. */
TEST(low_battery_reads_once_more_before_it_switches_off)
{
    for (const BatteryReading reading : { BatteryReading{ 3200, true }, FULL, NO_ANSWER }) {
        WatchOnBattery watch;
        watch.warn_and_count_down();
        const int before = watch.readings;
        watch.battery = reading;
        EXPECT_EQ(watch.run(POLL_MS), Advice::Nothing);
        EXPECT_EQ(watch.readings, before + 1);
        watch.run(A_MINUTE);
        EXPECT_EQ(watch.switched_off, 0);
    }
    WatchOnBattery watch;
    watch.warn_and_count_down();
    EXPECT_EQ(watch.run(POLL_MS), Advice::SwitchOff);
}

TEST(low_battery_put_off_warns_again_after_five_minutes)
{
    WatchOnBattery watch;
    watch.warn();
    watch.run(10 * A_SECOND);
    watch.low.put_off(watch.now_ms);
    EXPECT_EQ(watch.ms_until(Advice::Warn), 5 * A_MINUTE);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
    EXPECT_EQ(watch.switched_off, 0);
    watch.low.put_off(watch.now_ms);
    EXPECT_EQ(watch.ms_until(Advice::Warn), 5 * A_MINUTE);
}

TEST(low_battery_put_off_is_over_with_usb_or_a_good_voltage)
{
    for (const BatteryReading good : { BatteryReading{ 3200, true }, BatteryReading{ 0, true }, FULL }) {
        WatchOnBattery watch;
        watch.warn();
        watch.low.put_off(watch.now_ms);
        watch.battery = good;
        watch.run(10 * A_SECOND);
        watch.battery = LOW;
        const uint32_t until_warning = watch.ms_until(Advice::Warn);
        EXPECT_TRUE(until_warning >= 30 * A_SECOND && until_warning <= 35 * A_SECOND);
    }
}

TEST(low_battery_put_off_lasts_although_a_reading_fails)
{
    WatchOnBattery watch;
    watch.warn();
    watch.low.put_off(watch.now_ms);
    watch.battery = NO_ANSWER;
    watch.run(10 * A_SECOND);
    watch.battery = LOW;
    EXPECT_EQ(watch.ms_until(Advice::Warn), 5 * A_MINUTE - 10 * A_SECOND);
}

TEST(low_battery_put_off_says_nothing_more_when_the_battery_is_no_longer_low)
{
    WatchOnBattery watch;
    watch.warn();
    watch.low.put_off(watch.now_ms);
    watch.battery = BETWEEN;
    EXPECT_EQ(watch.ms_until(Advice::Warn), 0u);
}

/* The chip refused, or it is the simulator: whoever switches off puts it off first. */
TEST(low_battery_tries_again_five_minutes_after_the_watch_did_not_go_off)
{
    WatchOnBattery watch;
    watch.warn();
    EXPECT_TRUE(watch.ms_until(Advice::SwitchOff) > 0);
    EXPECT_EQ(watch.run(A_SECOND), Advice::SwitchOff);          /* until somebody says what became of it */
    watch.low.put_off(watch.now_ms);
    EXPECT_EQ(watch.ms_until(Advice::Warn), 5 * A_MINUTE);
}

/* Light sleep: the time goes on, nothing is read. */
TEST(low_battery_adds_up_short_looks_at_a_watch_that_sleeps_in_between)
{
    WatchOnBattery watch;
    watch.battery = LOW;
    int looks = 0;
    while (watch.advice != Advice::Warn && looks < 100) {
        watch.now_ms += 60 * A_MINUTE;
        watch.run(6 * A_SECOND);
        looks++;
    }
    EXPECT_EQ(looks, 4);
}

TEST(low_battery_put_off_ends_in_the_sleep)
{
    WatchOnBattery watch;
    watch.warn();
    watch.low.put_off(watch.now_ms);
    watch.now_ms += 60 * A_MINUTE;
    EXPECT_EQ(watch.run(POLL_MS), Advice::Warn);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
}

/* Nobody could see the countdown, nor press the button. */
TEST(low_battery_does_not_count_the_time_the_watch_stood_still)
{
    WatchOnBattery watch;
    watch.warn();
    watch.now_ms += 10 * A_MINUTE;
    EXPECT_EQ(watch.poll(), Advice::Warn);
    EXPECT_EQ(watch.low.seconds_left(), 29u);
}

TEST(low_battery_goes_on_when_the_milliseconds_wrap_around)
{
    for (uint32_t before_ms = 0; before_ms <= 70 * A_SECOND; before_ms += 5 * A_SECOND) {
        WatchOnBattery watch(UINT32_MAX - before_ms);
        watch.battery = LOW;
        watch.poll();
        EXPECT_EQ(watch.ms_until(Advice::Warn), 30 * A_SECOND);
        EXPECT_TRUE(watch.ms_until(Advice::SwitchOff) <= 31 * A_SECOND);
        watch.low.put_off(watch.now_ms);
        EXPECT_EQ(watch.ms_until(Advice::Warn), 5 * A_MINUTE);
    }
}

TEST(low_battery_works_from_the_first_millisecond_on)
{
    WatchOnBattery watch(0);
    watch.battery = LOW;
    watch.poll();
    EXPECT_EQ(watch.readings, 1);
    EXPECT_EQ(watch.ms_until(Advice::Warn), 30 * A_SECOND);
}
#endif /* LIFECYCLE_HOST_TEST */
