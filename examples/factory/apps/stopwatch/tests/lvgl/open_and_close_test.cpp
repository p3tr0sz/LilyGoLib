#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The app opened over a stopwatch in every state, and closed from each: the stopwatch goes on without it.
 */
#include "open_stopwatch.h"
#include "tools/host_test.h"

using namespace stopwatch;

TEST(stopwatch_opened_again_shows_the_running_time_and_the_laps_at_once)
{
    FakeStopwatch watch;
    {
        OpenApp app(watch);
        app.tap_main();
        watch.ms = 5000;
        app.tap_left();
    }
    EXPECT_TRUE(watch.is_running());
    watch.ms = 3 * 60 * 1000;
    for (int opening = 0; opening < 2; opening++) {
        OpenApp app(watch);
        EXPECT_EQ(app.time(), "03:00.00");
        EXPECT_EQ(app.main_symbol(), LV_SYMBOL_PAUSE);
        EXPECT_FALSE(app.is_left_idle());
        EXPECT_TRUE(app.shows_laps());
        EXPECT_TRUE(app.laps() == std::vector<std::string>{ "Lap 100:05.00" });
        EXPECT_TRUE(app.haptics.played.empty());
    }
}

TEST(stopwatch_opened_while_paused_offers_the_reset)
{
    FakeStopwatch watch;
    watch.ms = 1000;
    OpenApp app(watch);
    EXPECT_EQ(app.time(), "00:01.00");
    EXPECT_EQ(app.main_symbol(), LV_SYMBOL_PLAY);
    EXPECT_TRUE(app.left_picture() == &img_watch_reset);
    EXPECT_FALSE(app.is_left_idle());
}

TEST(stopwatch_opened_with_a_full_list_shows_all_thirty)
{
    FakeStopwatch watch;
    watch.start();
    for (uint64_t lap = 1; lap <= LapStopwatch::MOST_LAPS; lap++) watch.laps.push_back(lap * lap * 1000);
    OpenApp app(watch);
    const std::vector<std::string> laps = app.laps();
    EXPECT_EQ(laps.size(), 30u);
    EXPECT_EQ(laps.front(), "Lap 3000:59.00");
    EXPECT_EQ(laps.back(), "Lap 100:01.00");
}

TEST(stopwatch_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenStopwatch>([](OpenStopwatch &) {}));
    EXPECT_TRUE(closes_properly<OpenStopwatch>([](OpenStopwatch &open) { open.app.tap_main(); }));
    EXPECT_TRUE(closes_properly<OpenStopwatch>([](OpenStopwatch &open) {
        open.app.tap_main();
        open.take_laps(2);
        open.app.tap_main();
    }));
    EXPECT_TRUE(closes_properly<OpenStopwatch>([](OpenStopwatch &open) {
        open.app.tap_main();
        open.take_laps(30);
    }));
    EXPECT_TRUE(closes_properly<OpenStopwatch>([](OpenStopwatch &open) {
        open.app.tap_main();
        open.app.power->screen_off();
    }));
}

/* Not with the simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
TEST(stopwatch_without_memory_for_its_page_gives_up_and_goes)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return;
    }
    FakeStopwatch watch;
    watch.start();
    FakeHaptics haptics;
    lv_obj_t *page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    const LeftBehind before = LeftBehind::now();
    AppInstance app = create_screen(watch, haptics);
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
    EXPECT_TRUE(watch.is_running());
}
#endif /* LVGL_HOST_TEST */
