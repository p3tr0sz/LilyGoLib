#if defined(LVGL_HOST_TEST)
/**
 * @file  sim_black_screen_test.cpp
 * @brief What stands for a backlight that is off: nothing below it is seen, and a click anywhere reaches it.
 */
#include "lvgl_stage.h"

#include "shell/sim_black_screen.h"
#include "tools/host_test.h"

TEST(sim_black_screen_covers_everything_and_says_how_to_wake)
{
    LvglStage stage;
    lv_obj_t *page = lv_obj_create(lv_layer_top());         /* such as an alarm */
    lv_obj_t *black = sim_create_black_screen("click to wake");
    lv_obj_update_layout(black);
    EXPECT_TRUE(lv_obj_get_parent(black) == lv_layer_top());
    EXPECT_TRUE(lv_obj_get_index(black) > lv_obj_get_index(page));
    EXPECT_EQ(lv_obj_get_width(black), lv_display_get_horizontal_resolution(nullptr));
    EXPECT_EQ(lv_obj_get_height(black), lv_display_get_vertical_resolution(nullptr));
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(black, LV_PART_MAIN), lv_color_black()));
    EXPECT_EQ(lv_obj_get_style_bg_opa(black, LV_PART_MAIN), LV_OPA_COVER);
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(black, 0)), "click to wake");
    lv_obj_delete(black);
    lv_obj_delete(page);
}

TEST(sim_black_screen_hears_a_click_on_its_hint_and_beside_it)
{
    LvglStage stage;
    lv_obj_t *black = sim_create_black_screen("click to wake");
    int clicks = 0;
    lv_obj_add_event_cb(black, [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); }, LV_EVENT_CLICKED, &clicks);
    lv_obj_update_layout(black);
    lv_area_t hint;
    lv_obj_get_coords(lv_obj_get_child(black, 0), &hint);
    for (lv_point_t place : { lv_point_t{ (hint.x1 + hint.x2) / 2, (hint.y1 + hint.y2) / 2 }, lv_point_t{ 5, 5 } }) {
        stage.screen.press(stage.screen.finger, place.x, place.y);
        stage.screen.run(50);
        stage.screen.lift(stage.screen.finger);
        stage.screen.run(50);
    }
    EXPECT_EQ(clicks, 2);
    lv_obj_delete(black);
}
#endif /* LVGL_HOST_TEST */
