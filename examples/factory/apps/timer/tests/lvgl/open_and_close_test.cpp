#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The app opened over a timer in every state, and closed from each: the timer goes on without it.
 */
#include "open_timer.h"
#include "tools/host_test.h"

using namespace timer;

TEST(timer_opened_again_shows_the_running_one_at_once)
{
    FakeCountdown countdown;
    {
        OpenApp app(countdown);
        app.tap(app.button("3\nmin"));
    }
    EXPECT_TRUE(countdown.state() == CountdownState::Running);
    countdown.left = 61000;
    for (int opening = 0; opening < 2; opening++) {
        OpenApp app(countdown);
        EXPECT_TRUE(app.shows_ring());
        EXPECT_FALSE(app.shows_lengths());
        EXPECT_EQ(app.time(), "01:01");
        EXPECT_EQ(app.main_symbol(), LV_SYMBOL_PAUSE);
        EXPECT_TRUE(app.felt.empty());
    }
}

TEST(timer_opened_while_paused_can_go_on)
{
    FakeCountdown countdown;
    countdown.start(60);
    countdown.pause();
    countdown.left = 1;
    OpenApp app(countdown);
    EXPECT_EQ(app.time(), "00:01");
    EXPECT_EQ(app.main_symbol(), LV_SYMBOL_PLAY);
    app.tap(app.main_button());
    EXPECT_TRUE(countdown.state() == CountdownState::Running);
}

TEST(timer_that_ended_while_the_app_was_closed_leaves_the_lengths)
{
    FakeCountdown countdown;
    countdown.start(60);
    countdown.cancel();
    OpenApp app(countdown);
    EXPECT_TRUE(app.shows_lengths());
    EXPECT_FALSE(app.shows_ring());
}

/* Of a timer that runs, the lengths behind it are there too, for when it ends. */
TEST(timer_opened_while_running_shows_the_recent_lengths_at_its_end)
{
    FakeCountdown countdown;
    countdown.recent = { 302 };
    countdown.start(302);
    OpenApp app(countdown);
    app.tap(app.cancel_button());
    EXPECT_TRUE(app.recent() == (std::vector<std::string>{ "Recent", "5 min\n2 s" }));
}

TEST(timer_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenTimer>([](OpenTimer &) {}));
    EXPECT_TRUE(closes_properly<OpenTimer>([](OpenTimer &open) { open.app.tap(open.app.button("1\nmin")); }));
    EXPECT_TRUE(closes_properly<OpenTimer>([](OpenTimer &open) {
        open.app.tap(open.app.button("1\nmin"));
        open.app.tap(open.app.main_button());
    }));
    EXPECT_TRUE(closes_properly<OpenTimer>([](OpenTimer &open) {
        open.app.tap(open.app.button("1\nmin"));
        open.app.power->screen_off();
    }));
    EXPECT_TRUE(closes_properly<OpenTimer>([](OpenTimer &open) {
        open.app.tap(open.app.button("1\nmin"));
        open.end();
    }));
}

TEST(timer_closes_properly_with_the_custom_page_open_or_on_its_way)
{
    typedef OpenWithRecent<5400, 302, 3910> WithRecent;
    EXPECT_TRUE(closes_properly<WithRecent>([](WithRecent &) {}));
    EXPECT_TRUE(closes_properly<WithRecent>([](WithRecent &open) { open.app.open_custom(); }));
    EXPECT_TRUE(closes_properly<WithRecent>([](WithRecent &open) { open.app.tap(open.app.button("Custom")); }));
    EXPECT_TRUE(closes_properly<WithRecent>([](WithRecent &open) {
        open.app.open_custom();
        open.app.tap(open.app.play_pill());
    }));
}

/* Not with the simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
TEST(timer_without_memory_for_its_page_gives_up_and_goes)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return;
    }
    FakeCountdown countdown;
    countdown.start(60);
    lv_obj_t *page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    const LeftBehind before = LeftBehind::now();
    AppInstance app = create_screen(TimerSession(countdown));
    bool has_thrown = false;
    try {
        LvglShortage nothing_left;
        app.screen->build(page);
    } catch (const std::bad_alloc &) {
        has_thrown = true;
    }
    EXPECT_TRUE(has_thrown);
    app.screen.reset();
    EXPECT_EQ(LeftBehind::now().timers, before.timers);
    lv_obj_delete(page);
    EXPECT_TRUE(countdown.state() == CountdownState::Running);
}
#endif /* LVGL_HOST_TEST */
