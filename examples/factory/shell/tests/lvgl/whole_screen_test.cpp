#if defined(LVGL_HOST_TEST)
/**
 * @file  whole_screen_test.cpp
 * @brief With LVGL's own events: an app that has the whole screen is on a page of the shell too, goes back
 *        and closes like one with a title bar, and leaves nothing behind.
 */
#include "nosy_app.h"

static bool covers(const lv_obj_t *widget, const lv_obj_t *other)
{
    lv_area_t a, b;
    lv_obj_get_coords(widget, &a);
    lv_obj_get_coords(other, &b);
    return a.x1 == b.x1 && a.y1 == b.y1 && a.x2 == b.x2 && a.y2 == b.y2;
}

static void go_back(OpenApp &open)
{
    lv_obj_send_event(s_back_button, LV_EVENT_CLICKED, nullptr);
    open.stage.screen.run(20);
}

TEST(whole_screen_page_has_no_bar_margin_or_visible_button)
{
    OpenApp open(NosyScript(), AppFrame::WholeScreen);
    EXPECT_TRUE(covers(s_app->root, lv_screen_active()));
    lv_area_t inside;
    lv_obj_get_content_coords(s_app->root, &inside);
    EXPECT_EQ(lv_area_get_width(&inside), lv_obj_get_width(lv_screen_active()));
    EXPECT_FALSE(lv_obj_is_visible(s_back_button));
    EXPECT_FALSE(lv_obj_has_flag(s_app->root, LV_OBJ_FLAG_SCROLLABLE));
    open.close();
}

TEST(whole_screen_app_hears_nothing_once_it_is_destroyed)
{
    OpenApp open(NosyScript(), AppFrame::WholeScreen);
    ScriptedScreen &screen = open.stage.screen;
    lv_group_focus_obj(s_app->field);
    lv_group_set_editing(screen.group, true);
    screen.press(screen.finger, 60, 60);
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_PRESSED) > 0);
    open.close();
    screen.lift(screen.finger);
    open.expect_silence();
}

TEST(whole_screen_app_goes_back)
{
    OpenApp open(NosyScript(), AppFrame::WholeScreen);
    go_back(open);
    open.expect_closed();
}

TEST(whole_screen_app_goes_back_with_an_encoder_whose_button_shows_only_then)
{
    OpenApp open(NosyScript(), AppFrame::WholeScreen, false);
    ScriptedScreen &screen = open.stage.screen;
    lv_group_focus_obj(s_app->button);
    screen.run(500);
    EXPECT_EQ(lv_obj_get_style_opa(s_back_button, LV_PART_MAIN), LV_OPA_TRANSP);
    lv_group_focus_obj(s_back_button);
    screen.run(500);
    EXPECT_EQ(lv_obj_get_style_opa(s_back_button, LV_PART_MAIN), LV_OPA_COVER);
    screen.press(screen.encoder);
    screen.lift(screen.encoder);
    open.expect_closed();
}

/* It makes its page on the tile and deletes it before it closes; the shell touches neither. */
TEST(old_app_gets_the_tile_itself)
{
    OpenApp open(NosyScript(), AppFrame::OldApp);
    EXPECT_TRUE(s_app->root == open.stage.tile);
    lv_group_focus_obj(s_app->field);
    s_heard.alive.clear();
    open.host.close_old_app();
    EXPECT_TRUE(s_heard.alive.empty());
    EXPECT_TRUE(lv_obj_get_child_count(open.stage.tile) > 0);
}
#endif /* LVGL_HOST_TEST */
