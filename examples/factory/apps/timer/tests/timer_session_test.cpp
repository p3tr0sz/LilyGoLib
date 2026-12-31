#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  timer_session_test.cpp
 * @brief What a person can do with the timer, in each state, and which lengths are remembered.
 */
#include "apps/timer/application/timer_session.h"
#include "fake_countdown.h"
#include "tools/host_test.h"

using namespace timer;

typedef std::vector<uint32_t> Lengths;

namespace {

struct Bench {
    FakeCountdowns countdown;
    TimerSession session{ countdown };

    bool is_idle() const { return !session.looked_at(); }
    bool is_running() const { return !is_idle() && session.looked_at()->is_running; }
    uint32_t seconds_left() const { return is_idle() ? 0 : session.looked_at()->seconds_left; }
    uint32_t thousandths_left() const { return is_idle() ? 0 : session.looked_at()->thousandths_left; }
};

}   // namespace

TEST(session_starts_every_preset_and_remembers_none)
{
    Bench b;
    b.countdown.recent = { 45 };
    for (const uint32_t seconds : { 60, 180, 300, 600, 900, 1800 }) {
        EXPECT_TRUE(b.session.start(seconds));
        EXPECT_TRUE(b.is_running());
        EXPECT_EQ(b.seconds_left(), seconds);
        EXPECT_EQ(b.thousandths_left(), 1000u);
        b.session.cancel();
    }
    EXPECT_TRUE(b.countdown.remembered.empty());
}

TEST(session_remembers_any_other_length_and_puts_a_recent_one_first_again)
{
    Bench b;
    for (const uint32_t seconds : { 1, 45, 86399 }) EXPECT_TRUE(b.session.start(seconds));
    EXPECT_TRUE(b.session.recent_lengths() == (RecentLengths{ 86399, 45, 1 }));
    EXPECT_TRUE(b.session.start(1));
    EXPECT_TRUE(b.session.recent_lengths() == (RecentLengths{ 1, 86399, 45 }));
}

TEST(session_refuses_no_length_and_more_than_a_day_and_the_running_one_goes_on)
{
    Bench b;
    b.session.start(90);
    EXPECT_FALSE(b.session.start(0));
    EXPECT_FALSE(b.session.start(24 * 60 * 60));
    EXPECT_TRUE(b.is_running());
    EXPECT_EQ(b.seconds_left(), 90u);
    EXPECT_TRUE(b.countdown.remembered == Lengths{ 90 });
}

TEST(session_starts_a_length_that_cannot_be_saved)
{
    Bench b;
    b.countdown.can_save = false;
    EXPECT_TRUE(b.session.start(90));
    EXPECT_TRUE(b.is_running());
    EXPECT_EQ(b.session.recent_lengths()[0], 90u);
}

TEST(session_pauses_and_goes_on_in_turn_and_keeps_what_is_left)
{
    Bench b;
    b.session.start(60);
    b.countdown.left = 1;
    b.session.pause_or_resume();
    EXPECT_FALSE(b.is_running());
    EXPECT_FALSE(b.is_idle());
    EXPECT_EQ(b.seconds_left(), 1u);
    EXPECT_EQ(b.thousandths_left(), 0u);
    b.session.pause_or_resume();
    EXPECT_TRUE(b.is_running());
}

TEST(session_cancels_a_running_and_a_paused_timer_and_twice_is_once)
{
    Bench b;
    for (const bool is_paused : { false, true }) {
        b.session.start(60);
        if (is_paused) b.session.pause_or_resume();
        b.session.cancel();
        b.session.cancel();
        EXPECT_TRUE(b.is_idle());
        EXPECT_EQ(b.seconds_left(), 0u);
    }
    b.session.pause_or_resume();
    EXPECT_TRUE(b.is_idle());
}

TEST(session_suggests_the_newest_length_or_five_minutes)
{
    Bench b;
    EXPECT_EQ(b.session.suggested_length_s(), 300u);
    b.countdown.recent = { 3910, 45 };
    EXPECT_EQ(b.session.suggested_length_s(), 3910u);
}

TEST(session_shows_nothing_left_of_a_timer_that_waits_behind_another_ring)
{
    Bench b;
    b.session.start(60);
    b.countdown.left = 0;
    EXPECT_TRUE(b.is_running());
    EXPECT_EQ(b.seconds_left(), 0u);
    EXPECT_EQ(b.thousandths_left(), 0u);
}

TEST(session_starts_timers_beside_each_other_until_no_more_fit)
{
    Bench b;
    for (uint32_t minute = 1; minute <= Countdowns::SLOTS; minute++) {
        EXPECT_TRUE(b.session.start(60 * minute));
        EXPECT_EQ(b.seconds_left(), 60 * minute);           /* it looks at the new one */
    }
    EXPECT_FALSE(b.session.start(45));
    EXPECT_TRUE(b.countdown.remembered == (Lengths{ 120, 240 }));       /* the others are presets */
    EXPECT_EQ(b.seconds_left(), 300u);
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) EXPECT_EQ(b.session.started(slot)->length_s, 60 * (slot + 1));
    b.session.look_at(1);
    b.session.cancel();
    EXPECT_TRUE(b.session.start(45));                       /* in the place that is free */
    EXPECT_EQ(b.session.started(1)->length_s, 45u);
}

TEST(session_changes_only_the_timer_it_was_asked_to)
{
    Bench b;
    b.session.start(60);
    b.session.start(120);
    b.session.pause_or_resume(0);
    EXPECT_FALSE(b.session.started(0)->is_running);
    EXPECT_TRUE(b.session.started(1)->is_running);
    b.session.cancel();
    EXPECT_FALSE(b.session.started(1).has_value());
    EXPECT_TRUE(b.session.started(0).has_value());
    EXPECT_FALSE(b.session.is_any_running());
    b.session.pause_or_resume(0);
    EXPECT_TRUE(b.session.is_any_running());
}

TEST(session_that_looks_at_no_timer_changes_none)
{
    Bench b;
    b.session.start(60);
    b.session.look_away();
    b.session.pause_or_resume();
    b.session.cancel();
    EXPECT_TRUE(b.is_idle());
    EXPECT_TRUE(b.session.started(0)->is_running);
}

TEST(session_looks_at_the_only_timer_at_first_and_at_none_of_several)
{
    FakeCountdowns timers;
    EXPECT_FALSE(TimerSession(timers).looked_at().has_value());
    timers.at(3).start(60);
    EXPECT_EQ(TimerSession(timers).looked_at()->length_s, 60u);
    timers.at(1).start(120);
    EXPECT_FALSE(TimerSession(timers).looked_at().has_value());
}
#endif /* LIFECYCLE_HOST_TEST */
