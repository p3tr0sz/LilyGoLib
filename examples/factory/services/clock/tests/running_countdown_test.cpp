#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  running_countdown_test.cpp
 * @brief Host tests for the timer and the lengths it remembers.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

TEST(timer_counts_down_and_rings_once)
{
    WatchWithAClock watch;
    EXPECT_TRUE(watch.countdown().start(60));
    EXPECT_EQ(watch.countdown().state(), CountdownState::Running);
    EXPECT_EQ(watch.countdown().left_ms(), 60000u);
    EXPECT_FALSE(watch.rings_within(59750));
    EXPECT_EQ(watch.countdown().left_ms(), 250u);
    EXPECT_TRUE(watch.rings_within(250));
    const std::optional<Ring> ring = watch.ringing().tick();
    EXPECT_TRUE(ring && ring->kind == RingKind::Timer && ring->length_s == 60);
    EXPECT_EQ(watch.countdown().state(), CountdownState::Idle);
    EXPECT_EQ(watch.countdown().left_ms(), 0u);
    EXPECT_EQ(watch.countdown().length_s(), 60u);
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
}

TEST(timer_paused_keeps_what_is_left)
{
    WatchWithAClock watch;
    watch.countdown().start(60);
    watch.rings_within(20 * 1000);
    watch.countdown().pause();
    EXPECT_FALSE(watch.rings_within(AN_HOUR));
    EXPECT_EQ(watch.countdown().state(), CountdownState::Paused);
    EXPECT_EQ(watch.countdown().left_ms(), 40000u);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
    watch.countdown().pause();
    watch.countdown().resume();
    watch.countdown().resume();
    EXPECT_FALSE(watch.rings_within(39750));
    EXPECT_TRUE(watch.rings_within(250));
}

TEST(timer_paused_with_its_last_millisecond_rings_only_after_it_goes_on_days_later)
{
    WatchWithAClock watch;
    watch.countdown().start(60);
    watch.sleep(59999);
    watch.countdown().pause();
    EXPECT_EQ(watch.countdown().left_ms(), 1u);
    watch.sleep(3 * 24 * AN_HOUR);
    EXPECT_FALSE(watch.rings());
    watch.countdown().resume();
    EXPECT_EQ(watch.countdown().left_ms(), 1u);
    EXPECT_TRUE(watch.rings_within(250));
}

TEST(timer_ignores_what_does_not_fit_its_state)
{
    WatchWithAClock watch;
    watch.countdown().pause();
    watch.countdown().resume();
    watch.countdown().cancel();
    EXPECT_EQ(watch.countdown().state(), CountdownState::Idle);
    EXPECT_FALSE(watch.rings_within(1000));
}

TEST(timer_cancelled_or_started_anew_does_not_ring_for_the_old_length)
{
    WatchWithAClock watch;
    watch.countdown().start(10);
    watch.countdown().cancel();
    EXPECT_FALSE(watch.rings_within(20 * 1000));
    watch.countdown().start(10);
    watch.countdown().start(30);
    EXPECT_FALSE(watch.rings_within(29 * 1000));
    EXPECT_TRUE(watch.rings_within(1000));
}

TEST(timer_refuses_no_length_and_more_than_a_day)
{
    WatchWithAClock watch;
    watch.countdown().start(30);
    EXPECT_FALSE(watch.countdown().start(0));
    EXPECT_FALSE(watch.countdown().start(24 * 60 * 60));
    EXPECT_EQ(watch.countdown().length_s(), 30u);
    EXPECT_EQ(watch.countdown().state(), CountdownState::Running);
    EXPECT_TRUE(watch.countdown().start(24 * 60 * 60 - 1));
    EXPECT_EQ(watch.countdown().left_ms(), 86399000u);
}

TEST(timer_runs_over_the_wrap_and_through_sleep)
{
    WatchWithAClock watch(SATURDAY_7_00, UINT32_MAX - 1000);
    watch.countdown().start(5);
    EXPECT_FALSE(watch.rings_within(4750));
    EXPECT_TRUE(watch.rings_within(250));
    watch.ringing().stop();
    watch.countdown().start(60);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 60001u);
    watch.sleep(AN_HOUR);
    EXPECT_EQ(watch.countdown().left_ms(), 0u);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 1u);
    EXPECT_TRUE(watch.rings());
}

TEST(timer_remembers_lengths_and_says_when_they_were_not_saved)
{
    WatchWithAClock watch;
    EXPECT_EQ(watch.countdown().recent_length_s(0), 0u);
    EXPECT_TRUE(watch.countdown().remember_length(90));
    EXPECT_FALSE(watch.countdown().remember_length(0));
    EXPECT_FALSE(watch.countdown().remember_length(24 * 60 * 60));
    EXPECT_EQ(watch.countdown().recent_length_s(0), 90u);
    EXPECT_EQ(watch.countdown().recent_length_s(1), 0u);
    EXPECT_EQ(watch.countdown().recent_length_s(3), 0u);
    watch.store.is_writable = false;
    EXPECT_FALSE(watch.countdown().remember_length(100));
    watch.store.lengths[0] = 4000000000u;       /* damaged */
    EXPECT_EQ(watch.countdown().recent_length_s(0), 0u);
}
#endif /* LIFECYCLE_HOST_TEST */
