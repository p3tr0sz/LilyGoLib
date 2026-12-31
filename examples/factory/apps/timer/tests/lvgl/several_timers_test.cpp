#if defined(LVGL_HOST_TEST)
/**
 * @file  several_timers_test.cpp
 * @brief Several timers at once: one made small again goes on in the list above the lengths, where each can be paused and
 *        opened.
 */
#include "open_timer.h"
#include "tools/host_test.h"

using namespace timer;

typedef std::vector<Feedback> Vibrations;

namespace {

/* One of 5 and one of 3 minutes, and the list is shown. */
struct TwoTimers : OpenTimer {
    TwoTimers()
    {
        for (const char *const length : { "5\nmin", "3\nmin" }) {
            app.tap(app.button(length));
            app.tap(app.small_button());
        }
        app.felt.clear();
    }
};

}   // namespace

TEST(timer_made_small_goes_on_in_the_list_above_the_lengths)
{
    OpenTimer open;
    EXPECT_EQ(open.app.row_text(0), "");
    open.app.tap(open.app.button("5\nmin"));
    open.app.tap(open.app.small_button());
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_FALSE(open.app.shows_ring());
    EXPECT_EQ(open.app.row_text(0), "05:005 min" LV_SYMBOL_PAUSE);
    open.countdown.left = 61000;
    open.app.run(250);
    EXPECT_EQ(open.app.row_text(0), "01:015 min" LV_SYMBOL_PAUSE);
    EXPECT_TRUE(open.app.felt == Vibrations{ Feedback::Start });
}

TEST(timers_started_one_after_the_other_are_all_in_the_list)
{
    TwoTimers open;
    EXPECT_EQ(open.app.row_text(0), "05:005 min" LV_SYMBOL_PAUSE);
    EXPECT_EQ(open.app.row_text(1), "03:003 min" LV_SYMBOL_PAUSE);
    EXPECT_EQ(open.app.row_text(2), "");
}

TEST(timer_in_the_list_opens_large_with_a_tap)
{
    TwoTimers open;
    open.app.tap(open.app.row(0));
    EXPECT_TRUE(open.app.shows_ring());
    EXPECT_EQ(open.app.time(), "05:00");
    open.app.tap(open.app.cancel_button());
    EXPECT_EQ(open.app.row_text(0), "");
    EXPECT_EQ(open.app.row_text(1), "03:003 min" LV_SYMBOL_PAUSE);
}

TEST(timer_in_the_list_is_paused_by_its_own_button_and_stays_in_the_list)
{
    TwoTimers open;
    open.app.tap(open.app.row_button(1));
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_EQ(open.app.row_text(1), "03:003 min" LV_SYMBOL_PLAY);
    EXPECT_TRUE(open.countdown.at(0).state() == CountdownState::Running);
    open.app.tap(open.app.row_button(1));
    EXPECT_TRUE(open.countdown.at(1).state() == CountdownState::Running);
    EXPECT_TRUE(open.app.felt == (Vibrations{ Feedback::Stop, Feedback::Start }));
}

TEST(timer_that_ends_goes_from_the_list_and_leaves_the_others)
{
    TwoTimers open;
    open.end();
    EXPECT_EQ(open.app.row_text(0), "");
    EXPECT_EQ(open.app.row_text(1), "03:003 min" LV_SYMBOL_PAUSE);
}

TEST(timer_shown_large_stays_when_another_one_ends)
{
    TwoTimers open;
    open.app.tap(open.app.row(1));
    open.end();
    EXPECT_TRUE(open.app.shows_ring());
    EXPECT_EQ(open.app.time(), "03:00");
}

TEST(timer_too_many_is_not_started_and_all_others_go_on)
{
    OpenTimer open;
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) open.countdown.at(slot).start(600);
    open.app.power->screen_on();
    open.app.tap(open.app.button("1\nmin"));
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_TRUE(open.app.felt.empty());
    for (size_t slot = 0; slot < Countdowns::SLOTS; slot++) EXPECT_EQ(open.countdown.at(slot).length_s(), 600u);
}

TEST(timers_opened_again_are_a_list_when_there_are_several)
{
    FakeCountdowns countdown;
    countdown.at(1).start(60);
    countdown.at(4).start(5400);
    OpenApp app(countdown);
    EXPECT_TRUE(app.shows_lengths());
    EXPECT_EQ(app.row_text(1), "01:001 min" LV_SYMBOL_PAUSE);
    EXPECT_EQ(app.row_text(4), "1:30:001 h 30 min" LV_SYMBOL_PAUSE);
}

TEST(timers_of_the_list_stand_and_are_unread_once_all_are_paused)
{
    TwoTimers open;
    open.app.tap(open.app.row_button(0));
    open.countdown.times_read = 0;
    open.app.run(1000);
    EXPECT_TRUE(open.countdown.times_read > 0);         /* the other one goes on */
    open.app.tap(open.app.row_button(1));
    open.countdown.times_read = 0;
    open.app.run(1000);
    EXPECT_EQ(open.countdown.times_read, 0);
}

TEST(timers_close_properly_as_a_list)
{
    EXPECT_TRUE(closes_properly<TwoTimers>([](TwoTimers &) {}));
    EXPECT_TRUE(closes_properly<TwoTimers>([](TwoTimers &open) { open.app.tap(open.app.row(0)); }));
}
#endif /* LVGL_HOST_TEST */
