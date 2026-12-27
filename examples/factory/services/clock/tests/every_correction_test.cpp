#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  every_correction_test.cpp
 * @brief Host tests with corrections of the clock from a second to an hour, before and after an alarm, awake and asleep,
 *        and with single wrong readings in between.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

#include <random>

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;

/* How often it rings in this time; each ring is stopped at once. */
int rings_in(WatchWithAClock &watch, uint32_t milliseconds)
{
    int rings = 0;
    for (uint32_t passed = 0; passed < milliseconds; passed += 250) {
        fake_ms() += 250;
        if (!watch.ringing().tick()) continue;
        rings++;
        watch.ringing().stop();
    }
    return rings;
}

void correct_by(WatchWithAClock &watch, LocalSecond seconds)
{
    watch.network_sets(local_time_at(watch.rtc.now() + seconds));
}

/* Three alarms ring a minute after `start` and are stopped; `after_s` later the clock is corrected. */
void ring_and_correct(LocalSecond start, int after_s, int by_s)
{
    WatchWithAClock watch(local_time_at(start));
    const LocalTime rings_at = local_time_at(start + 60);
    for (const size_t slot : { 0, 2, 3 }) {
        watch.alarms().write(slot, on_days(EVERY_DAY, uint8_t(rings_at.hour), uint8_t(rings_at.minute)));
    }
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    const uint32_t rang_at_ms = fake_ms();
    watch.ringing().stop();
    rings_in(watch, after_s * 1000);
    correct_by(watch, by_s);
    const LocalSecond to_go = start + 60 - watch.rtc.now();
    const int64_t again_after_ms = int64_t(fake_ms() - rang_at_ms) + to_go * 1000;
    const int rings = rings_in(watch, 2 * AN_HOUR);
    if (again_after_ms > 119 * 1000 && again_after_ms < 121 * 1000) return;     /* whole seconds: either is fine */
    EXPECT_EQ(rings, to_go > 0 && again_after_ms >= 2 * A_MINUTE ? 1 : 0);
}

LocalTime any_time(std::mt19937 &random)
{
    const auto any = [&random](int from, int to) { return std::uniform_int_distribution<int>(from, to)(random); };
    return { any(2000, 2099), any(1, 12), any(1, 28), any(0, 23), any(0, 59), any(0, 59) };
}

}   // namespace

TEST(correction_after_the_ring_repeats_it_only_after_two_minutes)
{
    for (const LocalTime &start : { SATURDAY_7_00, LocalTime{ 2026, 12, 31, 23, 59, 0 }, LocalTime{ 2028, 2, 28, 23, 59, 0 } }) {
        for (const int after_s : { 0, 1, 20, 59, 60, 90 }) {
            for (const int by_s : { -3600, -600, -300, -181, -61, -60, -30, -5, -1, 1, 5, 59, 60, 300, 599, 3600 }) {
                ring_and_correct(second_of(start), after_s, by_s);
            }
        }
    }
}

TEST(correction_shortly_before_the_minute_loses_no_alarm)
{
    for (const int before_s : { 1, 2, 10, 50 }) {
        for (const int by_s : { -3600, -300, -60, -5, -1, 1, 5, 59, 61, 120, 300, 590, 3600 }) {
            for (const bool falls_asleep : { false, true }) {
                WatchWithAClock watch;
                watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
                watch.alarms().write(1, once(7, 1));
                EXPECT_FALSE(watch.rings_within(A_MINUTE - before_s * 1000));
                correct_by(watch, by_s);
                if (falls_asleep) {
                    const uint32_t wake_ms = watch.ringing().next_wake_ms();
                    EXPECT_TRUE(wake_ms > 0);
                    watch.sleep(wake_ms);
                }
                const bool is_too_late = by_s - before_s > 11 * 60;     /* asleep it wakes for the next day */
                EXPECT_EQ(rings_in(watch, 2 * AN_HOUR), is_too_late && !falls_asleep ? 0 : 1);
            }
        }
    }
}

TEST(correction_does_not_touch_a_running_snooze)
{
    for (const int by_s : { -5, -1, 1, 5, 300 }) {
        WatchWithAClock watch;
        watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
        EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
        EXPECT_TRUE(watch.ringing().snooze());
        const uint32_t from = fake_ms();
        correct_by(watch, by_s);
        EXPECT_TRUE(watch.rings_within(AN_HOUR));
        EXPECT_EQ(fake_ms() - from, 9 * A_MINUTE);
        watch.ringing().stop();
        EXPECT_EQ(rings_in(watch, 2 * AN_HOUR), 0);
    }
}

TEST(alarm_rings_once_a_day_through_corrections_wrong_readings_and_sleep)
{
    std::mt19937 random(20261227);
    const auto any = [&random](int from, int to) { return std::uniform_int_distribution<int>(from, to)(random); };
    for (int round = 0; round < 150; round++) {
        WatchWithAClock watch({ 2026, 12, any(26, 31), 12, 0, 0 }, uint32_t(random()));
        const int at_minute = any(0, 3) ? any(0, 24 * 60 - 1) : 0;                      /* often midnight */
        for (const size_t slot : { 1, 3 }) {
            watch.alarms().write(slot, on_days(EVERY_DAY, uint8_t(at_minute / 60), uint8_t(at_minute % 60)));
        }
        for (int day = 0; day < 3; day++) {
            const LocalSecond to_go = (at_minute * 60 - watch.rtc.now() % 86400 + 86400) % 86400;
            if (to_go > 200) watch.sleep(uint32_t(to_go - 200) * 1000);                 /* then it happens around the minute */
            int rings = 0;
            const int corrected_at = any(1, 390), by_s = any(-59, 59);
            for (int second = 0; second < 400; second++) {
                if (second == corrected_at) correct_by(watch, by_s);
                if (any(0, 40) == 0) watch.rtc.gives_once = any_time(random);
                if (any(0, 60) == 0) {
                    const uint32_t wake_ms = watch.ringing().next_wake_ms();
                    EXPECT_TRUE(wake_ms > 0);
                    watch.sleep(std::min<uint32_t>(wake_ms, uint32_t(any(1, 20)) * 1000));
                }
                rings += rings_in(watch, 1000);
            }
            EXPECT_EQ(rings, 1);
        }
    }
}
#endif /* LIFECYCLE_HOST_TEST */
