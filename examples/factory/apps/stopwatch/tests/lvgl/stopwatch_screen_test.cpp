#if defined(LVGL_HOST_TEST)
/**
 * @file  stopwatch_screen_test.cpp
 * @brief The buttons and the time on real LVGL: what each tap does, how long times read, when the refreshing stands.
 */
#include "open_stopwatch.h"
#include "tools/host_test.h"
#include "ui_kit/theme.h"

using namespace stopwatch;

typedef std::vector<Haptic> Vibrations;

static constexpr uint64_t AN_HOUR = 60 * 60 * 1000;

TEST(stopwatch_at_zero_can_only_be_started)
{
    OpenStopwatch open;
    EXPECT_EQ(open.app.time(), "00:00.00");
    EXPECT_EQ(open.app.main_symbol(), LV_SYMBOL_PLAY);
    EXPECT_TRUE(open.app.left_picture() == &img_watch_lap);
    EXPECT_TRUE(open.app.is_left_idle());
    EXPECT_FALSE(open.app.shows_laps());
    open.app.tap_left();
    EXPECT_TRUE(open.app.haptics.played.empty());
}

TEST(stopwatch_starts_and_pauses_with_the_right_button)
{
    OpenStopwatch open;
    open.app.tap_main();
    EXPECT_TRUE(open.watch.is_running());
    EXPECT_EQ(open.app.main_symbol(), LV_SYMBOL_PAUSE);
    EXPECT_TRUE(open.app.left_picture() == &img_watch_lap);
    EXPECT_FALSE(open.app.is_left_idle());
    open.watch.ms = 1230;
    open.app.tap_main();
    EXPECT_FALSE(open.watch.is_running());
    EXPECT_EQ(open.app.time(), "00:01.23");
    EXPECT_EQ(open.app.main_symbol(), LV_SYMBOL_PLAY);
    EXPECT_TRUE(open.app.left_picture() == &img_watch_reset);
    EXPECT_FALSE(open.app.is_left_idle());
    EXPECT_TRUE(open.app.haptics.played == (Vibrations{ Haptic::Start, Haptic::Stop }));
}

TEST(stopwatch_paused_before_any_time_went_by_is_at_zero_again)
{
    OpenStopwatch open;
    open.app.tap_main();
    open.app.tap_main();
    EXPECT_EQ(open.app.main_symbol(), LV_SYMBOL_PLAY);
    EXPECT_TRUE(open.app.left_picture() == &img_watch_lap);
    EXPECT_TRUE(open.app.is_left_idle());
}

TEST(stopwatch_reset_clears_time_and_laps_at_once)
{
    OpenStopwatch open;
    open.app.tap_main();
    open.take_laps(2);
    open.app.tap_main();
    open.app.haptics.played.clear();
    open.app.tap_left();
    EXPECT_EQ(open.watch.lap_count(), 0u);
    EXPECT_EQ(open.app.time(), "00:00.00");
    EXPECT_TRUE(open.app.is_left_idle());
    EXPECT_FALSE(open.app.shows_laps());
    EXPECT_TRUE(open.app.laps().empty());
    EXPECT_TRUE(open.app.haptics.played == Vibrations{ Haptic::Tap });
    open.app.tap_main();
    open.take_laps(1);
    EXPECT_TRUE(open.app.laps() == std::vector<std::string>{ "Lap 100:01.00" });
}

TEST(stopwatch_time_reads_right_however_long_it_is)
{
    OpenStopwatch open;
    open.app.tap_main();
    static const struct { uint64_t ms; const char *text; } CASES[] = {
        { 59990, "00:59.99" }, { 60000, "01:00.00" }, { AN_HOUR - 1, "59:59.99" }, { AN_HOUR, "1:00:00.00" },
        { 10 * AN_HOUR - 1, "9:59:59.99" }, { 10 * AN_HOUR, "10:00:00.00" }, { 100 * AN_HOUR - 1, "99:59:59.99" },
        { 100 * AN_HOUR, "100 h 00:00.00" }, { 101 * AN_HOUR - 1, "100 h 59:59.99" }, { 101 * AN_HOUR, "101 h 00:00.00" },
        { uint64_t(UINT32_MAX) + 5, "1193 h 02:47.30" }, { 1000, "00:01.00" },
    };
    for (const auto &one : CASES) {
        open.watch.ms = one.ms;
        open.app.run(100);
        EXPECT_EQ(open.app.time(), one.text);
    }
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(open.app.hours_from_100(), LV_PART_MAIN), UI_COLOR_TEXT_SECONDARY));
}

TEST(stopwatch_reads_the_time_only_while_it_runs)
{
    OpenStopwatch open;
    open.watch.times_read = 0;
    open.app.run(500);
    EXPECT_EQ(open.watch.times_read, 0);
    open.app.tap_main();
    open.watch.times_read = 0;
    open.app.run(500);
    EXPECT_TRUE(open.watch.times_read >= 9 && open.watch.times_read <= 11);
    open.app.tap_main();
    open.watch.times_read = 0;
    open.app.run(500);
    EXPECT_EQ(open.watch.times_read, 0);
}

TEST(stopwatch_stands_with_the_display_off_and_shows_the_time_at_once_after_it)
{
    OpenStopwatch open;
    open.app.tap_main();
    open.app.power->screen_off();
    open.watch.ms = 61000;
    open.watch.times_read = 0;
    open.app.run(500);
    EXPECT_EQ(open.watch.times_read, 0);
    open.app.power->screen_on();
    EXPECT_EQ(open.app.time(), "01:01.00");
    open.watch.ms = 62000;
    open.app.run(100);
    EXPECT_EQ(open.app.time(), "01:02.00");
}

TEST(stopwatch_that_is_paused_does_not_refresh_after_the_display_was_off)
{
    OpenStopwatch open;
    open.app.power->screen_off();
    open.app.power->screen_on();
    open.watch.times_read = 0;
    open.app.run(500);
    EXPECT_EQ(open.watch.times_read, 0);
}
#endif /* LVGL_HOST_TEST */
