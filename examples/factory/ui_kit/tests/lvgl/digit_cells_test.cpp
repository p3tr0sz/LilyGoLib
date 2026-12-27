#if defined(LVGL_HOST_TEST)
/**
 * @file  digit_cells_test.cpp
 * @brief The time in cells: what it reads, up to the longest, and that nothing moves as it counts.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/digit_cells.h"
#include "ui_kit/theme.h"

#include <stdio.h>
#include <string>

struct Digits {
    lv_obj_t *parent, *box;
    TimeCells time;

    Digits()
    {
        ScriptedScreen::get();
        parent = lv_obj_create(lv_screen_active());
        lv_obj_set_size(parent, 400, 200);
        box = time.build(parent, { LV_FONT_DEFAULT, UI_COLOR_TEXT_PRIMARY });
    }
    ~Digits() { lv_obj_delete(parent); }

    int32_t width()
    {
        lv_obj_update_layout(box);
        return lv_obj_get_width(box);
    }
};

static bool reads(lv_obj_t *box, const char *expected)
{
    std::string text;
    for (uint32_t i = 0; i < lv_obj_get_child_count(box); i++) {
        lv_obj_t *cell = lv_obj_get_child(box, i);
        if (!lv_obj_has_flag(cell, LV_OBJ_FLAG_HIDDEN)) text += lv_label_get_text(cell);
    }
    if (text != expected) printf("       reads \"%s\", not \"%s\"\n", text.c_str(), expected);
    return text == expected;
}

TEST(time_cells_have_hours_only_when_there_are_some)
{
    Digits digits;
    EXPECT_TRUE(reads(digits.box, "00:00"));
    static const struct { uint32_t seconds; const char *text; } CASES[] = {
        { 1, "00:01" }, { 61, "01:01" }, { 3599, "59:59" }, { 3600, "1:00:00" }, { 35999, "9:59:59" },
        { 36000, "10:00:00" }, { TimeCells::MOST_S, "99:59:59" }, { 59, "00:59" },
    };
    for (const auto &one : CASES) {
        digits.time.show(one.seconds);
        EXPECT_TRUE(reads(digits.box, one.text));
    }
}

TEST(time_cells_stand_still_at_the_longest_time)
{
    Digits digits;
    for (uint32_t seconds : { TimeCells::MOST_S + 1, 1000000u, UINT32_MAX }) {
        digits.time.show(seconds);
        EXPECT_TRUE(reads(digits.box, "99:59:59"));
    }
}

TEST(time_cells_are_as_wide_for_every_digit)
{
    Digits digits;
    const int32_t width = digits.width();
    for (uint32_t seconds = 0; seconds < 3600; seconds += 61) {
        digits.time.show(seconds);
        EXPECT_EQ(digits.width(), width);
    }
}

TEST(time_cells_are_drawn_again_only_where_the_time_differs)
{
    Digits digits;
    digits.time.show(3725);
    ScriptedScreen::get().run(100);
    int drawn = 0;
    for (uint32_t i = 0; i < lv_obj_get_child_count(digits.box); i++) {
        lv_obj_add_event_cb(lv_obj_get_child(digits.box, i), [](lv_event_t *event) {
            ++*static_cast<int *>(lv_event_get_user_data(event));
        }, LV_EVENT_DRAW_MAIN, &drawn);
    }
    digits.time.show(3725);
    ScriptedScreen::get().run(100);
    EXPECT_EQ(drawn, 0);
    digits.time.show(3726);
    ScriptedScreen::get().run(100);
    EXPECT_TRUE(drawn > 0);
}

TEST(time_cells_show_nothing_before_they_are_built)
{
    TimeCells time;
    HundredthCells hundredths;
    time.show(5);
    hundredths.show(50);
}

TEST(hundredths_follow_a_point_and_start_again_each_second)
{
    Digits digits;
    HundredthCells hundredths;
    lv_obj_t *box = hundredths.build(digits.parent, { LV_FONT_DEFAULT, UI_COLOR_TEXT_SECONDARY });
    EXPECT_TRUE(reads(box, ".00"));
    hundredths.show(4129);
    EXPECT_TRUE(reads(box, ".12"));
    hundredths.show(4999);
    EXPECT_TRUE(reads(box, ".99"));
    hundredths.show(5000);
    EXPECT_TRUE(reads(box, ".00"));
}
#endif /* LVGL_HOST_TEST */
