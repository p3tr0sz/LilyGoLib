#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  one_ring_at_a_time_test.cpp
 * @brief Host tests for what rings when several things are due, and for a ring nobody answers.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

constexpr uint32_t TICK = 250;

bool timer_rings(WatchWithAClock &watch)
{
    const std::optional<Ring> ring = watch.ringing().tick();
    return ring && ring->kind == RingKind::Timer;
}

}   // namespace

TEST(timer_snooze_and_alarm_due_together_ring_one_after_the_other)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_TRUE(watch.ringing().snooze());
    watch.alarms().write(1, once(7, 10));
    watch.countdown().start(9 * 60);
    EXPECT_TRUE(watch.rings_within(9 * A_MINUTE_OR_SO));
    EXPECT_TRUE(timer_rings(watch));
    EXPECT_EQ(watch.countdown().state(), CountdownState::Idle);
    watch.rings_within(5 * TICK);
    EXPECT_TRUE(timer_rings(watch));
    watch.ringing().stop();
    EXPECT_EQ(watch.hour_and_minute(), 701);
    watch.ringing().stop();
    EXPECT_EQ(watch.hour_and_minute(), 710);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
}

TEST(timer_that_ends_while_an_alarm_rings_waits_with_nothing_left)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.countdown().start(70);
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    watch.rings_within(TICK);
    fake_ms() += 20 * 1000;
    EXPECT_EQ(watch.hour_and_minute(), 701);
    EXPECT_EQ(watch.countdown().state(), CountdownState::Running);
    EXPECT_EQ(watch.countdown().left_ms(), 0u);
    watch.ringing().stop();
    EXPECT_TRUE(timer_rings(watch));
}

TEST(alarm_that_comes_while_the_timer_rings_waits_also_when_the_clock_is_corrected_meanwhile)
{
    for (const int correction_s : { 0, -3, 3, 5 * 60 }) {
        WatchWithAClock watch({ 2026, 12, 26, 7, 0, 30 });
        watch.alarms().write(0, once(7, 1));
        watch.countdown().start(20);
        EXPECT_TRUE(watch.rings_within(21 * 1000));
        watch.rings_within(0);
        for (int look = 0; look < 80; look++) {
            if (look == 60) watch.network_sets(local_time_at(watch.rtc.now() + correction_s));
            fake_ms() += TICK;
            EXPECT_TRUE(timer_rings(watch));
        }
        watch.ringing().stop();
        EXPECT_EQ(watch.hour_and_minute(), 701);
        watch.ringing().stop();
        EXPECT_FALSE(watch.rings_within(20 * A_MINUTE));
    }
}

TEST(rtc_is_read_once_a_minute_while_something_rings)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    const int before = watch.rtc.readings;
    for (int look = 0; look < 220; look++) {                /* 55 seconds */
        fake_ms() += TICK;
        EXPECT_TRUE(watch.ringing().tick().has_value());
    }
    EXPECT_TRUE(watch.rtc.readings - before <= 1);
}

TEST(ring_answered_twice_changes_nothing_more)
{
    WatchWithAClock watch;
    EXPECT_FALSE(watch.ringing().snooze());
    watch.ringing().stop();
    watch.alarms().write(0, once(7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_TRUE(watch.ringing().snooze());
    EXPECT_FALSE(watch.ringing().snooze());
    watch.ringing().stop();
    EXPECT_TRUE(watch.alarms().snoozed().has_value());
    EXPECT_FALSE(watch.ringing().unanswered().has_value());
}

TEST(timer_cannot_be_snoozed)
{
    WatchWithAClock watch;
    watch.countdown().start(1);
    EXPECT_TRUE(watch.rings_within(1000));
    EXPECT_FALSE(watch.ringing().snooze());
    EXPECT_TRUE(timer_rings(watch));
}

TEST(ring_nobody_answers_ends_after_a_minute_and_is_reported)
{
    WatchWithAClock watch;
    watch.alarms().write(0, on_days(SATURDAYS, 7, 1));
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    fake_ms() += A_MINUTE - 1;
    EXPECT_TRUE(watch.rings());
    EXPECT_FALSE(watch.ringing().unanswered().has_value());
    fake_ms() += 1;
    EXPECT_FALSE(watch.rings());
    const std::optional<Ring> unanswered = watch.ringing().unanswered();
    EXPECT_TRUE(unanswered && unanswered->hour == 7 && unanswered->minute == 1);
    EXPECT_TRUE(watch.ringing().unanswered().has_value());
    watch.ringing().unanswered_was_told();
    EXPECT_FALSE(watch.ringing().unanswered().has_value());
    watch.ringing().unanswered_was_told();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
}

TEST(alarm_that_waited_behind_a_ring_nobody_answered_still_rings)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 1));
    watch.countdown().start(59);
    EXPECT_TRUE(watch.rings_within(A_MINUTE_OR_SO));
    EXPECT_TRUE(timer_rings(watch));
    EXPECT_FALSE(watch.rings_within(0));
    for (uint32_t passed = 0; passed < A_MINUTE - TICK; passed += TICK) {
        fake_ms() += TICK;
        EXPECT_TRUE(timer_rings(watch));
    }
    fake_ms() += TICK;
    EXPECT_FALSE(watch.rings());                /* the page of the one closes before the other opens */
    EXPECT_EQ(watch.hour_and_minute(), 701);
}

TEST(only_the_last_eight_unanswered_rings_are_kept)
{
    WatchWithAClock watch;
    for (uint32_t seconds = 1; seconds <= 10; seconds++) {
        watch.countdown().start(seconds);
        EXPECT_TRUE(watch.rings_within(seconds * 1000));
        fake_ms() += A_MINUTE;
        EXPECT_FALSE(watch.rings());
    }
    for (uint32_t seconds = 3; seconds <= 10; seconds++) {
        EXPECT_EQ(watch.ringing().unanswered()->length_s, seconds);
        watch.ringing().unanswered_was_told();
    }
    EXPECT_FALSE(watch.ringing().unanswered().has_value());
}

TEST(ring_limit_holds_over_the_wrap)
{
    WatchWithAClock watch(SATURDAY_7_00, UINT32_MAX - 30 * 1000);
    watch.countdown().start(1);
    EXPECT_TRUE(watch.rings_within(1000));
    fake_ms() += A_MINUTE - TICK;
    EXPECT_TRUE(watch.rings());
    fake_ms() += TICK;
    EXPECT_FALSE(watch.rings());
}
#endif /* LIFECYCLE_HOST_TEST */
