#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  low_battery_test.cpp
 * @brief Host tests for when a watch with an almost empty battery warns, and when it switches itself off.
 */
#include "tools/host_test.h"

#include "services/power/low_battery.h"

#include <utility>

namespace {

constexpr uint32_t POLL_MS = 250, A_SECOND = 1000, A_MINUTE = 60 * A_SECOND;
constexpr BatteryReading LOW = { 3299, false }, BETWEEN = { 3350, false }, FULL = { 4100, false }, NO_ANSWER = { 0, false };

typedef LowBatteryAdvice Advice;

/* The shell's timer, on a watch whose battery and time the test moves. */
struct Watch {
    explicit Watch(uint32_t start_ms = 100000) : now_ms(start_ms) {}

    Advice poll()
    {
        if (low.wants_reading(now_ms)) {
            low.read(battery, now_ms);
            readings++;
        }
        advice = low.tick(now_ms, meanwhile);
        if (advice == Advice::SwitchOff) switched_off++;
        return advice;
    }

    Advice run(uint32_t ms)
    {
        for (uint32_t passed = 0; passed < ms; passed += POLL_MS) {
            now_ms += POLL_MS;
            poll();
        }
        return advice;
    }

    /* How long it takes until it says so; 0: not within ten minutes. */
    uint32_t ms_until(Advice wanted)
    {
        for (uint32_t passed = POLL_MS; passed <= 10 * A_MINUTE; passed += POLL_MS) {
            if (run(POLL_MS) == wanted) return passed;
        }
        return 0;
    }

    void warn()
    {
        battery = LOW;
        EXPECT_TRUE(ms_until(Advice::Warn) > 0);
    }

    /* The page shows 0 s, and the last reading is still to come. */
    void warn_and_count_down()
    {
        warn();
        for (int i = 0; low.seconds_left() > 0 && i < 1000; i++) run(POLL_MS);
        EXPECT_EQ(low.seconds_left(), 0u);
        EXPECT_EQ(switched_off, 0);
    }

    LowBattery low;
    BatteryReading battery = FULL;
    Meanwhile meanwhile = Meanwhile::Nothing;
    uint32_t now_ms;
    Advice advice = Advice::Nothing;
    int readings = 0, switched_off = 0;
};

}   // namespace

TEST(low_battery_says_nothing_about_a_good_one)
{
    Watch watch;
    EXPECT_EQ(watch.ms_until(Advice::Warn), 0u);
    EXPECT_EQ(watch.switched_off, 0);
}

TEST(low_battery_warns_after_half_a_minute_and_switches_off_half_a_minute_later)
{
    Watch watch;
    watch.battery = LOW;
    watch.poll();
    EXPECT_EQ(watch.ms_until(Advice::Warn), 30 * A_SECOND);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
    const uint32_t countdown_ms = watch.ms_until(Advice::SwitchOff);
    EXPECT_TRUE(countdown_ms >= 30 * A_SECOND && countdown_ms <= 31 * A_SECOND);
}

TEST(low_battery_reads_the_battery_every_five_seconds)
{
    Watch watch;
    watch.poll();
    EXPECT_EQ(watch.readings, 1);
    watch.run(A_MINUTE);
    EXPECT_EQ(watch.readings, 13);
}

TEST(low_battery_counts_the_seconds_down_one_by_one)
{
    Watch watch;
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
        Watch watch;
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
        Watch watch;
        watch.battery = edge.battery;
        EXPECT_EQ(watch.ms_until(Advice::Warn) > 0, edge.warns);
        EXPECT_EQ(watch.ms_until(Advice::SwitchOff) > 0, edge.warns);
    }
}

TEST(low_battery_takes_the_warning_back_with_usb_a_better_voltage_or_a_reading_that_cannot_be_right)
{
    for (const BatteryReading reading : { BatteryReading{ 3100, true }, BatteryReading{ 0, true }, BatteryReading{ 3401, false },
                                          NO_ANSWER, BatteryReading{ 2499, false } }) {
        Watch watch;
        watch.warn();
        watch.battery = reading;
        EXPECT_TRUE(watch.ms_until(Advice::Nothing) <= 5 * A_SECOND);
        EXPECT_EQ(watch.ms_until(Advice::SwitchOff), 0u);
    }
}

TEST(low_battery_goes_on_with_the_countdown_when_the_voltage_is_only_a_little_better)
{
    for (const uint16_t millivolts : { 3300, 3400 }) {
        Watch watch;
        watch.warn();
        watch.battery = { millivolts, false };
        EXPECT_TRUE(watch.ms_until(Advice::SwitchOff) > 0);
    }
}

TEST(low_battery_warns_anew_with_a_whole_countdown_after_usb_has_gone)
{
    Watch watch;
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
        Watch watch;
        watch.warn_and_count_down();
        const int before = watch.readings;
        watch.battery = reading;
        EXPECT_EQ(watch.run(POLL_MS), Advice::Nothing);
        EXPECT_EQ(watch.readings, before + 1);
        watch.run(A_MINUTE);
        EXPECT_EQ(watch.switched_off, 0);
    }
    Watch watch;
    watch.warn_and_count_down();
    EXPECT_EQ(watch.run(POLL_MS), Advice::SwitchOff);
}

TEST(low_battery_put_off_warns_again_after_five_minutes)
{
    Watch watch;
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
    for (const BatteryReading good : { BatteryReading{ 3200, true }, FULL }) {
        Watch watch;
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
    Watch watch;
    watch.warn();
    watch.low.put_off(watch.now_ms);
    watch.battery = NO_ANSWER;
    watch.run(10 * A_SECOND);
    watch.battery = LOW;
    EXPECT_EQ(watch.ms_until(Advice::Warn), 5 * A_MINUTE - 10 * A_SECOND);
}

TEST(low_battery_put_off_says_nothing_more_when_the_battery_is_no_longer_low)
{
    Watch watch;
    watch.warn();
    watch.low.put_off(watch.now_ms);
    watch.battery = BETWEEN;
    EXPECT_EQ(watch.ms_until(Advice::Warn), 0u);
}

/* The chip refused, or it is the simulator: whoever switches off puts it off first. */
TEST(low_battery_tries_again_five_minutes_after_the_watch_did_not_go_off)
{
    Watch watch;
    watch.warn();
    EXPECT_TRUE(watch.ms_until(Advice::SwitchOff) > 0);
    EXPECT_EQ(watch.run(A_SECOND), Advice::SwitchOff);          /* until somebody says what became of it */
    watch.low.put_off(watch.now_ms);
    EXPECT_EQ(watch.ms_until(Advice::Warn), 5 * A_MINUTE);
}

TEST(low_battery_does_not_begin_to_warn_while_something_rings)
{
    Watch watch;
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
        Watch watch;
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
        Watch watch;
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
            Watch watch;
            watch.warn_and_count_down();
            watch.meanwhile = meanwhile;
            watch.run(held_ms);
            watch.battery = { 3200, true };
            watch.meanwhile = Meanwhile::Nothing;
            EXPECT_EQ(watch.run(A_MINUTE), Advice::Nothing);
            EXPECT_EQ(watch.switched_off, 0);

            Watch still_low;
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
    Watch watch;
    watch.warn_and_count_down();
    watch.meanwhile = Meanwhile::Writing;
    watch.run(POLL_MS);
    const int before = watch.readings;
    watch.run(A_MINUTE);
    EXPECT_TRUE(watch.readings - before <= 12);
}

TEST(low_battery_shows_the_warning_while_something_is_written)
{
    Watch watch;
    watch.meanwhile = Meanwhile::Writing;
    watch.battery = LOW;
    EXPECT_TRUE(watch.ms_until(Advice::WarnAndWait) > 0);
    watch.run(2 * A_MINUTE);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
}

TEST(low_battery_can_be_put_off_and_taken_back_while_the_countdown_waits)
{
    for (const Meanwhile meanwhile : { Meanwhile::Ring, Meanwhile::Writing }) {
        Watch watch;
        watch.warn();
        watch.meanwhile = meanwhile;
        watch.run(A_SECOND);
        watch.low.put_off(watch.now_ms);
        EXPECT_EQ(watch.run(A_MINUTE), Advice::Nothing);

        Watch charging;
        charging.warn();
        charging.meanwhile = meanwhile;
        charging.battery = { 3200, true };
        EXPECT_EQ(charging.run(5 * A_SECOND), Advice::Nothing);
    }
}

/* Light sleep: the time goes on, nothing is read. */
TEST(low_battery_adds_up_short_looks_at_a_watch_that_sleeps_in_between)
{
    Watch watch;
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
    Watch watch;
    watch.warn();
    watch.low.put_off(watch.now_ms);
    watch.now_ms += 60 * A_MINUTE;
    EXPECT_EQ(watch.run(POLL_MS), Advice::Warn);
    EXPECT_EQ(watch.low.seconds_left(), 30u);
}

/* Nobody could see the countdown, nor press the button. */
TEST(low_battery_does_not_count_the_time_the_watch_stood_still)
{
    Watch watch;
    watch.warn();
    watch.now_ms += 10 * A_MINUTE;
    EXPECT_EQ(watch.poll(), Advice::Warn);
    EXPECT_EQ(watch.low.seconds_left(), 29u);
}

TEST(low_battery_goes_on_when_the_milliseconds_wrap_around)
{
    for (uint32_t before_ms = 0; before_ms <= 70 * A_SECOND; before_ms += 5 * A_SECOND) {
        Watch watch(UINT32_MAX - before_ms);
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
    Watch watch(0);
    watch.battery = LOW;
    watch.poll();
    EXPECT_EQ(watch.readings, 1);
    EXPECT_EQ(watch.ms_until(Advice::Warn), 30 * A_SECOND);
}
#endif /* LIFECYCLE_HOST_TEST */
