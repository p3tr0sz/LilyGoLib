#ifdef REP_SET_TRACKER_HOST_TEST
/**
 * @file rep_set_tracker_host_test.cpp
 * @brief Host test for RepSetTracker.
 *
 * Build/run from the sketch folder:
 *   c++ -std=c++17 -DREP_SET_TRACKER_HOST_TEST tools/rep_set_tracker_host_test.cpp -o /tmp/rep_set_tracker_test && /tmp/rep_set_tracker_test
 */
#include "../RepSetTracker.h"

#include <stdio.h>

static int g_pass = 0, g_fail = 0;

#define CHECK(cond) \
    do { \
        if (cond) { g_pass++; } \
        else { g_fail++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static const uint32_t IDLE_MS = 3000;

// Feeds one repetition per second, in quarter steps, up to `reps` above `from`.
static uint32_t feedReps(RepSetTracker &tracker, float from, int reps, uint32_t now_ms)
{
    for (int quarter = 1; quarter <= reps * 4; quarter++) {
        now_ms += 250;
        tracker.onSensorCount(from + quarter * 0.25f, now_ms);
        tracker.onTick(now_ms);
    }
    return now_ms;
}

static void test_counts_set_in_progress()
{
    RepSetTracker tracker(IDLE_MS);
    feedReps(tracker, 0, 7, 0);
    CHECK(RepSetTracker::wholeReps(tracker.count()) == 7);
    CHECK(tracker.finishedSets() == 0);
}

static void test_idle_closes_the_set()
{
    RepSetTracker tracker(IDLE_MS);
    uint32_t now = feedReps(tracker, 0, 10, 0);
    tracker.onTick(now + IDLE_MS - 1);
    CHECK(tracker.finishedSets() == 0);
    tracker.onTick(now + IDLE_MS);
    CHECK(tracker.finishedSets() == 1);
    CHECK(RepSetTracker::wholeReps(tracker.lastSetCount()) == 10);
    CHECK(tracker.count() == 0);
}

static void test_sensor_that_keeps_counting_up()
{
    RepSetTracker tracker(IDLE_MS);
    uint32_t now = feedReps(tracker, 0, 10, 0);
    now += IDLE_MS;
    tracker.onTick(now);
    // The sensor repeats its last value while the user rests: no ghost set.
    tracker.onSensorCount(10.0f, now + 500);
    tracker.onTick(now + 2 * IDLE_MS);
    CHECK(tracker.finishedSets() == 1);
    // The second set continues from 10.
    now = feedReps(tracker, 10.0f, 8, now + 2 * IDLE_MS);
    tracker.onTick(now + IDLE_MS);
    CHECK(tracker.finishedSets() == 2);
    CHECK(RepSetTracker::wholeReps(tracker.lastSetCount()) == 8);
}

static void test_sensor_that_restarts_from_zero()
{
    RepSetTracker tracker(IDLE_MS);
    uint32_t now = feedReps(tracker, 0, 10, 0);
    // No idle gap: the sensor count falls back, which closes the first set.
    now = feedReps(tracker, 0, 5, now);
    CHECK(tracker.finishedSets() == 1);
    CHECK(RepSetTracker::wholeReps(tracker.lastSetCount()) == 10);
    CHECK(RepSetTracker::wholeReps(tracker.count()) == 5);
    tracker.onTick(now + IDLE_MS);
    CHECK(tracker.finishedSets() == 2);
    CHECK(RepSetTracker::wholeReps(tracker.lastSetCount()) == 5);
}

static void test_restart_after_idle_close()
{
    RepSetTracker tracker(IDLE_MS);
    uint32_t now = feedReps(tracker, 0, 10, 0);
    now += IDLE_MS;
    tracker.onTick(now);
    now = feedReps(tracker, 0, 6, now);
    tracker.onTick(now + IDLE_MS);
    CHECK(tracker.finishedSets() == 2);
    CHECK(RepSetTracker::wholeReps(tracker.lastSetCount()) == 6);
}

static void test_partial_rep_is_not_a_set()
{
    RepSetTracker tracker(IDLE_MS);
    tracker.onSensorCount(0.6f, 100);
    tracker.onTick(100 + 10 * IDLE_MS);
    CHECK(tracker.finishedSets() == 0);
    tracker.onSensorCount(0.0f, 200 + 10 * IDLE_MS);
    CHECK(tracker.finishedSets() == 0);
    CHECK(tracker.count() == 0);
}

static void test_discard_drops_the_set_in_progress()
{
    RepSetTracker tracker(IDLE_MS);
    uint32_t now = feedReps(tracker, 0, 4, 0);
    tracker.discardCurrentSet();
    CHECK(tracker.count() == 0);
    tracker.onTick(now + IDLE_MS);
    CHECK(tracker.finishedSets() == 0);
    now = feedReps(tracker, 4.0f, 3, now + IDLE_MS);
    tracker.onTick(now + IDLE_MS);
    CHECK(tracker.finishedSets() == 1);
    CHECK(RepSetTracker::wholeReps(tracker.lastSetCount()) == 3);
}

static void test_millis_rollover()
{
    RepSetTracker tracker(IDLE_MS);
    uint32_t before_rollover = 0xFFFFFFFFu - 1000;
    tracker.onSensorCount(5.0f, before_rollover);
    tracker.onTick(before_rollover + 2000);   // wrapped, only 2 s idle
    CHECK(tracker.finishedSets() == 0);
    tracker.onTick(before_rollover + IDLE_MS);
    CHECK(tracker.finishedSets() == 1);
}

int main()
{
    test_counts_set_in_progress();
    test_idle_closes_the_set();
    test_sensor_that_keeps_counting_up();
    test_sensor_that_restarts_from_zero();
    test_restart_after_idle_close();
    test_partial_rep_is_not_a_set();
    test_discard_drops_the_set_in_progress();
    test_millis_rollover();
    printf("rep_set_tracker: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
#endif
