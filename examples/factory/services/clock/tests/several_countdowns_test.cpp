#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  several_countdowns_test.cpp
 * @brief Several timers at the same time: none disturbs another, each rings, and which lengths are remembered.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

namespace {

uint32_t ringing_length_s(WatchWithAClock &watch)       /* 0: no timer rings */
{
    const std::optional<Ring> ring = watch.ringing().tick();
    return ring && ring->kind == RingKind::Timer ? ring->length_s : 0;
}

}   // namespace

TEST(timers_count_at_the_same_time_and_each_rings_at_its_end)
{
    WatchWithAClock watch;
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) watch.countdown(slot).start(static_cast<uint32_t>(50 - 10 * slot));
    for (uint32_t length_s = 10; length_s <= 50; length_s += 10) {
        EXPECT_TRUE(watch.rings_within(10 * 1000));
        EXPECT_EQ(ringing_length_s(watch), length_s);
        watch.ringing().stop();
    }
    EXPECT_FALSE(watch.rings_within(5 * A_MINUTE));
}

TEST(timer_that_is_paused_or_cancelled_leaves_the_others_alone)
{
    WatchWithAClock watch;
    watch.countdown(0).start(10);
    watch.countdown(1).start(20);
    watch.countdown(2).start(30);
    watch.countdown(0).pause();
    watch.countdown(1).cancel();
    EXPECT_FALSE(watch.rings_within(29750));
    EXPECT_TRUE(watch.rings_within(250));
    EXPECT_EQ(ringing_length_s(watch), 30u);
    EXPECT_EQ(watch.countdown(0).left_ms(), 10000u);
}

TEST(timers_that_end_together_ring_one_after_the_other)
{
    WatchWithAClock watch;
    watch.countdown(1).start(10);
    watch.countdown(3).start(10);
    EXPECT_TRUE(watch.rings_within(10 * 1000));
    EXPECT_EQ(int(watch.countdown(1).state()), int(CountdownState::Idle));
    EXPECT_EQ(int(watch.countdown(3).state()), int(CountdownState::Running));
    watch.ringing().stop();
    EXPECT_TRUE(watch.rings());
    watch.ringing().stop();
    EXPECT_FALSE(watch.rings_within(A_MINUTE));
}

TEST(timers_that_ended_asleep_ring_in_the_order_of_their_ends)
{
    WatchWithAClock watch;
    watch.countdown(0).start(30);
    watch.countdown(1).start(10);
    watch.countdown(2).start(20);
    watch.sleep(A_MINUTE);
    for (const uint32_t length_s : { 10, 20, 30 }) {
        EXPECT_EQ(ringing_length_s(watch), length_s);
        watch.ringing().stop();
    }
    EXPECT_FALSE(watch.rings());
}

TEST(timers_wake_the_watch_for_the_first_of_them)
{
    WatchWithAClock watch;
    watch.countdown(0).start(300);
    watch.countdown(4).start(60);
    EXPECT_EQ(watch.ringing().next_wake_ms(), 60001u);
    watch.countdown(4).pause();
    EXPECT_EQ(watch.ringing().next_wake_ms(), 300001u);
    watch.countdown(0).cancel();
    EXPECT_EQ(watch.ringing().next_wake_ms(), 0u);
}

TEST(timers_that_nobody_answers_each_leave_a_notice)
{
    WatchWithAClock watch;
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) watch.countdown(slot).start(static_cast<uint32_t>(slot + 1));
    watch.rings_within(1000);
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) {
        watch.sleep(Ringing::ANSWER_WITHIN_MS);
        watch.rings();              /* "nothing" once, */
        watch.rings();              /* then the next one */
    }
    for (uint32_t length_s = 1; length_s <= Countdowns::SLOTS; length_s++) {
        const std::optional<Ring> unanswered = watch.ringing().unanswered();
        EXPECT_TRUE(unanswered && unanswered->length_s == length_s);
        watch.ringing().unanswered_was_told();
    }
}

TEST(timers_remember_lengths_and_says_when_they_were_not_saved)
{
    WatchWithAClock watch;
    EXPECT_EQ(watch.clock->countdowns.recent_length_s(0), 0u);
    EXPECT_TRUE(watch.clock->countdowns.remember_length(90));
    EXPECT_FALSE(watch.clock->countdowns.remember_length(0));
    EXPECT_FALSE(watch.clock->countdowns.remember_length(24 * 60 * 60));
    EXPECT_EQ(watch.clock->countdowns.recent_length_s(0), 90u);
    EXPECT_EQ(watch.clock->countdowns.recent_length_s(1), 0u);
    EXPECT_EQ(watch.clock->countdowns.recent_length_s(3), 0u);
    watch.store.is_writable = false;
    EXPECT_FALSE(watch.clock->countdowns.remember_length(100));
    watch.store.lengths[0] = 4000000000u;       /* damaged */
    EXPECT_EQ(watch.clock->countdowns.recent_length_s(0), 0u);
}
#endif /* LIFECYCLE_HOST_TEST */
