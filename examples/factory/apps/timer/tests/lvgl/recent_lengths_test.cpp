#if defined(LVGL_HOST_TEST)
/**
 * @file  recent_lengths_test.cpp
 * @brief The recent lengths below the presets: how each reads, what a tap on one does, and what becomes of them.
 */
#include "open_timer.h"
#include "tools/host_test.h"

using namespace timer;

typedef std::vector<std::string> Words;

static int32_t row_of(lv_obj_t *button)
{
    lv_area_t area;
    lv_obj_update_layout(button);
    lv_obj_get_coords(button, &area);
    return area.y1;
}

TEST(recent_lengths_are_below_the_presets_newest_first)
{
    OpenWithRecent<5400, 302, 3910> open;
    EXPECT_TRUE(open.app.recent() == (Words{ "Recent", "1 h\n30 min", "5 min\n2 s", "1:05:10" }));
    const int32_t presets_end = row_of(open.app.button("30\nmin")), recents = row_of(open.app.button("5 min\n2 s"));
    EXPECT_TRUE(presets_end < recents && recents < row_of(open.app.button("Custom")));
    EXPECT_EQ(row_of(open.app.button("1:05:10")), recents);
    EXPECT_EQ(lv_obj_get_width(open.app.button("1:05:10")), lv_obj_get_width(open.app.button("30\nmin")));
}

TEST(recent_lengths_of_one_unit_read_as_the_presets)
{
    OpenWithRecent<45, 7200> open;
    EXPECT_TRUE(open.app.recent() == (Words{ "Recent", "45\ns", "2\nh" }));
}

/* The service reads a damaged length as none. */
TEST(recent_lengths_behind_a_damaged_one_are_there)
{
    OpenWithRecent<0, 302> open;
    EXPECT_TRUE(open.app.recent() == (Words{ "Recent", "5 min\n2 s" }));
}

TEST(recent_length_starts_with_a_tap_and_is_the_first_afterwards)
{
    OpenWithRecent<5400, 302, 3910> open;
    open.app.tap(open.app.button("1:05:10"));
    EXPECT_EQ(open.app.time(), "1:05:10");
    EXPECT_TRUE(open.app.felt == std::vector<Feedback>{ Feedback::Start });
    open.app.tap(open.app.cancel_button());
    EXPECT_TRUE(open.app.recent() == (Words{ "Recent", "1:05:10", "1 h\n30 min", "5 min\n2 s" }));
    open.app.tap(open.app.button("5 min\n2 s"));
    EXPECT_EQ(open.app.time(), "05:02");
}

TEST(recent_length_of_nearly_a_day_starts_as_long_as_it_is)
{
    OpenWithRecent<86399> open;
    open.app.tap(open.app.button("23:59:59"));
    EXPECT_EQ(open.countdown.length_s(), 86399u);
    EXPECT_EQ(open.app.time(), "23:59:59");
}

TEST(recent_lengths_come_with_the_first_length_of_ones_own_and_stay_three)
{
    OpenTimer open;
    static const struct { uint32_t minutes; Words recent; } STEPS[] = {
        { 2, { "Recent", "2\nmin" } },
        { 4, { "Recent", "4\nmin", "2\nmin" } },
        { 6, { "Recent", "6\nmin", "4\nmin", "2\nmin" } },
        { 7, { "Recent", "7\nmin", "6\nmin", "4\nmin" } },
        { 5, { "Recent", "7\nmin", "6\nmin", "4\nmin" } },          /* a preset */
        { 6, { "Recent", "6\nmin", "7\nmin", "4\nmin" } },
    };
    for (const auto &step : STEPS) {
        open.app.open_custom();
        open.app.turn_wheels(0, step.minutes, 0);
        open.app.tap(open.app.play_pill());
        open.app.run(300);
        open.end();
        EXPECT_TRUE(open.app.recent() == step.recent);
    }
}

TEST(recent_lengths_that_cannot_be_saved_are_there_all_the_same)
{
    OpenTimer open;
    open.countdown.can_save = false;
    open.app.open_custom();
    open.app.turn_wheels(0, 2, 0);
    open.app.tap(open.app.play_pill());
    EXPECT_EQ(open.app.time(), "02:00");
    open.end();
    EXPECT_TRUE(open.app.recent() == (Words{ "Recent", "2\nmin" }));
}

TEST(recent_lengths_without_memory_for_new_buttons_stay_as_they_were_and_come_the_next_time)
{
    OpenWithRecent<5400, 302> open;
    open.app.tap(open.app.button("5 min\n2 s"));
    {
        LvglShortage enough_for_a_message;
        enough_for_a_message.allow(16 * 1024);
        lv_obj_send_event(open.app.cancel_button(), LV_EVENT_CLICKED, nullptr);
        EXPECT_EQ(enough_for_a_message.refused(), 0);
        EXPECT_TRUE(find_text(lv_layer_top(), "Not enough memory") != nullptr);
    }
    EXPECT_TRUE(open.app.shows_lengths());
    EXPECT_TRUE(open.app.recent() == (Words{ "Recent", "1 h\n30 min", "5 min\n2 s" }));
    open.app.tap(open.app.button("1\nmin"));
    open.app.tap(open.app.cancel_button());
    EXPECT_TRUE(open.app.recent() == (Words{ "Recent", "5 min\n2 s", "1 h\n30 min" }));
}
#endif /* LVGL_HOST_TEST */
