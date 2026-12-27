#if defined(LVGL_HOST_TEST)
/**
 * @file  laps_test.cpp
 * @brief The list of laps on real LVGL: what each took, up to a full list, and without memory for a row.
 */
#include "open_stopwatch.h"
#include "tools/host_test.h"

using namespace stopwatch;

typedef std::vector<std::string> Rows;

TEST(laps_show_how_long_each_took_the_newest_on_top)
{
    OpenStopwatch open;
    open.app.tap_main();
    for (uint64_t ms : { 12340, 12340, 72350 }) {
        open.watch.ms = ms;
        open.app.tap_left();
    }
    EXPECT_TRUE(open.app.shows_laps());
    EXPECT_TRUE(open.app.laps() == (Rows{ "Lap 301:00.01", "Lap 200:00.00", "Lap 100:12.34" }));
    EXPECT_EQ(open.app.haptics.played.size(), 4u);
    EXPECT_TRUE(open.app.haptics.played.back() == Haptic::Tap);
}

TEST(laps_may_be_taken_before_any_time_went_by)
{
    OpenStopwatch open;
    open.app.tap_main();
    open.app.tap_left();
    EXPECT_TRUE(open.app.laps() == Rows{ "Lap 100:00.00" });
}

TEST(laps_go_on_after_a_pause_which_adds_none)
{
    OpenStopwatch open;
    open.app.tap_main();
    open.take_laps(1);
    open.app.tap_main();
    EXPECT_EQ(open.app.laps().size(), 1u);
    open.app.tap_main();
    open.take_laps(1);
    EXPECT_TRUE(open.app.laps() == (Rows{ "Lap 200:01.00", "Lap 100:01.00" }));
}

TEST(laps_after_the_thirtieth_are_refused_with_a_word)
{
    OpenStopwatch open;
    open.app.tap_main();
    open.take_laps(29);
    EXPECT_EQ(open.app.laps().size(), 29u);
    open.take_laps(1);
    EXPECT_EQ(open.app.laps().size(), 30u);
    EXPECT_TRUE(find_text(lv_layer_top(), "Lap list is full") == nullptr);
    open.app.haptics.played.clear();
    open.take_laps(1);
    EXPECT_EQ(open.app.laps().size(), 30u);
    EXPECT_EQ(open.app.laps().front(), "Lap 3000:01.00");
    EXPECT_TRUE(find_text(lv_layer_top(), "Lap list is full") != nullptr);
    EXPECT_TRUE(open.app.haptics.played == std::vector<Haptic>{ Haptic::Tap });
}

TEST(laps_without_memory_for_a_row_are_not_taken)
{
    OpenStopwatch open;
    open.app.tap_main();
    open.take_laps(1);
    {
        LvglShortage enough_for_a_message;
        enough_for_a_message.allow(16 * 1024);
        lv_obj_send_event(open.app.left_button(), LV_EVENT_CLICKED, nullptr);
        EXPECT_EQ(enough_for_a_message.refused(), 0);
        EXPECT_TRUE(find_text(lv_layer_top(), "Not enough memory") != nullptr);
    }
    EXPECT_EQ(open.watch.lap_count(), 1u);
    EXPECT_EQ(open.app.laps().size(), 1u);
    open.take_laps(1);
    EXPECT_TRUE(open.app.laps() == (Rows{ "Lap 200:01.00", "Lap 100:01.00" }));
}
#endif /* LVGL_HOST_TEST */
