#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  running_stopwatch_test.cpp
 * @brief Host tests for the stopwatch and its laps.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

TEST(stopwatch_counts_only_while_it_runs)
{
    WatchWithAClock watch;
    LapStopwatch &stopwatch = watch.clock->stopwatch;
    EXPECT_FALSE(stopwatch.is_running());
    EXPECT_EQ(stopwatch.elapsed_ms(), 0u);
    stopwatch.start();
    fake_ms() += 1234;
    stopwatch.start();                  /* it runs already */
    EXPECT_EQ(stopwatch.elapsed_ms(), 1234u);
    stopwatch.pause();
    fake_ms() += 5000;
    stopwatch.pause();
    EXPECT_FALSE(stopwatch.is_running());
    EXPECT_EQ(stopwatch.elapsed_ms(), 1234u);
    stopwatch.start();
    fake_ms() += 1000;
    EXPECT_EQ(stopwatch.elapsed_ms(), 2234u);
}

TEST(stopwatch_reset_stops_it_and_forgets_the_laps)
{
    WatchWithAClock watch;
    LapStopwatch &stopwatch = watch.clock->stopwatch;
    stopwatch.start();
    fake_ms() += 1000;
    EXPECT_EQ(stopwatch.lap(), LapResult::Added);
    stopwatch.reset();
    EXPECT_FALSE(stopwatch.is_running());
    EXPECT_EQ(stopwatch.elapsed_ms(), 0u);
    EXPECT_EQ(stopwatch.lap_count(), 0u);
    EXPECT_EQ(stopwatch.elapsed_at_lap_ms(0), 0u);
    stopwatch.start();
    fake_ms() += 10;
    EXPECT_EQ(stopwatch.elapsed_ms(), 10u);
}

TEST(stopwatch_keeps_thirty_laps_and_says_when_it_is_full)
{
    WatchWithAClock watch;
    LapStopwatch &stopwatch = watch.clock->stopwatch;
    EXPECT_EQ(stopwatch.lap(), LapResult::NotRunning);
    stopwatch.start();
    for (size_t lap = 1; lap <= 30; lap++) {
        fake_ms() += 100;
        EXPECT_EQ(stopwatch.lap(), LapResult::Added);
    }
    fake_ms() += 100;
    EXPECT_EQ(stopwatch.lap(), LapResult::Full);
    EXPECT_EQ(stopwatch.lap_count(), 30u);
    EXPECT_EQ(stopwatch.elapsed_at_lap_ms(0), 100u);
    EXPECT_EQ(stopwatch.elapsed_at_lap_ms(29), 3000u);
    EXPECT_EQ(stopwatch.elapsed_at_lap_ms(30), 0u);
    stopwatch.pause();
    EXPECT_EQ(stopwatch.lap(), LapResult::NotRunning);
    EXPECT_EQ(stopwatch.lap_count(), 30u);
}

TEST(stopwatch_runs_on_over_the_wrap_and_for_months)
{
    WatchWithAClock watch(SATURDAY_7_00, UINT32_MAX - 500);
    LapStopwatch &stopwatch = watch.clock->stopwatch;
    stopwatch.start();
    fake_ms() += 2000;
    EXPECT_EQ(stopwatch.elapsed_ms(), 2000u);
    for (int day = 0; day < 60; day++) {
        fake_ms() += 24 * AN_HOUR;
        watch.ringing().tick();
    }
    EXPECT_EQ(stopwatch.elapsed_ms(), 2000u + uint64_t(60) * 24 * AN_HOUR);
}

TEST(stopwatch_does_not_care_who_sets_the_time_of_day)
{
    WatchWithAClock watch;
    watch.clock->stopwatch.start();
    fake_ms() += 1000;
    watch.network_sets({ 2027, 6, 1, 0, 0, 0 });
    watch.person_sets({ 2026, 1, 1, 0, 0, 0 });
    EXPECT_EQ(watch.clock->stopwatch.elapsed_ms(), 1000u);
}
#endif /* LIFECYCLE_HOST_TEST */
