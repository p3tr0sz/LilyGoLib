#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  every_moment_test.cpp
 * @brief Host tests that go through all moments of what has edges: the start of a minute, the ten minutes an alarm may be
 *        late, and the wrap of the milliseconds after 49 days.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint8_t EVERY_DAY = 0x7F;

}   // namespace

TEST(watch_wakes_in_the_first_second_and_a_half_of_the_minute_whenever_it_falls_asleep)
{
    WatchWithAClock watch({ 2026, 12, 26, 7, 0, 57 });
    watch.alarms().write(0, on_days(EVERY_DAY, 7, 1));
    const uint32_t minute_begins = fake_ms() + 3000;
    for (; fake_ms() < minute_begins + 5; fake_ms()++) {
        const uint32_t wake = watch.ringing().next_wake_ms();
        EXPECT_TRUE(wake > 0);
        EXPECT_TRUE(fake_ms() + wake >= minute_begins);
        EXPECT_TRUE(fake_ms() + wake <= minute_begins + 1500);
    }
    EXPECT_TRUE(watch.rings());
}

TEST(alarm_rings_late_exactly_when_its_minute_was_jumped_over_by_ten_minutes_or_less)
{
    for (int jump = 0; jump <= 30; jump++) {
        for (const int second : { 0, 59 }) {
            WatchWithAClock watch({ 2026, 12, 31, 23, 50, 30 });
            watch.alarms().write(0, on_days(EVERY_DAY, 23, 55));
            watch.rings_within(1000);
            watch.network_sets(local_time_at(second_of({ 2026, 12, 31, 23, 50, second }) + jump * 60));
            EXPECT_EQ(watch.rings_within(500), jump >= 5 && jump <= 15);
        }
    }
}

TEST(nothing_is_early_or_lost_at_the_wrap_of_the_milliseconds)
{
    for (uint32_t before = 0; before <= 11 * A_MINUTE; before += 7333) {
        WatchWithAClock watch(SATURDAY_7_00, UINT32_MAX - before);
        watch.alarms().write(0, once(7, 1));
        EXPECT_FALSE(watch.rings_within(A_MINUTE - 250));
        EXPECT_TRUE(watch.rings_within(1250));
        EXPECT_TRUE(watch.ringing().snooze());
        watch.countdown().start(300);
        EXPECT_FALSE(watch.rings_within(300 * 1000 - 250));
        EXPECT_TRUE(watch.rings_within(500));
        watch.ringing().stop();
        EXPECT_FALSE(watch.rings_within(4 * A_MINUTE - 1000));
        EXPECT_TRUE(watch.rings_within(1500));
        EXPECT_EQ(watch.hour_and_minute(), 701);
    }
}
#endif /* LIFECYCLE_HOST_TEST */
