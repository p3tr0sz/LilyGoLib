#if defined(LVGL_HOST_TEST)
/**
 * @file  last_screen_test.cpp
 * @brief The last screens: black over everything, a white line of text, and in the middle the picture, or two bars for sleep.
 */
#include "scripted_power.h"

#include "shell/last_screen.h"

namespace {

lv_area_t place_of(lv_obj_t *widget)
{
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    return area;
}

void expect_black_with_text(lv_obj_t *last, const char *text)
{
    const lv_area_t place = place_of(last);
    EXPECT_EQ(place.x1, 0);
    EXPECT_EQ(place.y1, 0);
    EXPECT_EQ(place.x2 + 1, lv_display_get_horizontal_resolution(nullptr));
    EXPECT_EQ(place.y2 + 1, lv_display_get_vertical_resolution(nullptr));
    EXPECT_EQ(lv_obj_get_style_bg_opa(last, LV_PART_MAIN), LV_OPA_COVER);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(last, LV_PART_MAIN), lv_color_black()));
    lv_obj_t *const label = find_text(last, text);
    EXPECT_TRUE(label != nullptr);
    if (label) EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(label, LV_PART_MAIN), lv_color_white()));
}

}   // namespace

TEST(last_screen_shows_the_picture_it_got_over_a_message)
{
    AppBelow app;
    Question question;
    question.ask();
    const OwnedObject last = show_last_screen("Restarting...", LV_FONT_DEFAULT, picture_of_test());
    EXPECT_TRUE(lv_obj_get_child(lv_layer_top(), -1) == last.get());
    expect_black_with_text(last.get(), "Restarting...");
    lv_obj_t *const image = find_widget(last.get(), &lv_image_class);
    EXPECT_TRUE(image != nullptr);
    if (image) EXPECT_TRUE(lv_image_get_src(image) == &picture_of_test());
}

TEST(last_screen_of_sleep_shows_two_bars_in_the_middle_on_every_board)
{
    AppBelow app;
    for (const Board board : { Board::Ultra, Board::S3, Board::Pager }) {
        const OnBoard on(board);
        const OwnedObject last = show_sleep_screen("Going to sleep...", LV_FONT_DEFAULT);
        expect_black_with_text(last.get(), "Going to sleep...");
        EXPECT_TRUE(find_widget(last.get(), &lv_image_class) == nullptr);
        const lv_area_t left = place_of(lv_obj_get_child(last.get(), 0)), right = place_of(lv_obj_get_child(last.get(), 1));
        EXPECT_TRUE(left.x2 < right.x1);
        const int32_t off_middle = left.x1 - (lv_display_get_horizontal_resolution(nullptr) - 1 - right.x2);
        EXPECT_TRUE(LV_ABS(off_middle) <= 1);               /* an odd width has no middle */
        EXPECT_EQ(left.y1, right.y1);
        EXPECT_TRUE(right.y2 + 10 < place_of(find_text(last.get(), "Going to sleep...")).y1);
    }
}

#endif /* LVGL_HOST_TEST */
