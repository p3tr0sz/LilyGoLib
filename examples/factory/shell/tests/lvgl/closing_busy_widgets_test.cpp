#if defined(LVGL_HOST_TEST)
/**
 * @file  closing_busy_widgets_test.cpp
 * @brief An app that goes while one of its widgets is still at something of its own: a list inside the page that
 *        scrolls, or a roller that was turned and not confirmed.
 */
#include "nosy_app.h"

/* With the look of the theme, whose scrollbar changes while it scrolls. */
static lv_obj_t *add_list()
{
    lv_obj_t *list = lv_obj_create(s_app->root);
    lv_obj_set_pos(list, 0, 200);
    lv_obj_set_size(list, 300, 300);
    lv_obj_set_size(lv_obj_create(list), 200, 3000);
    lv_obj_update_layout(list);
    s_app->listen_to(list);
    return list;
}

static void scroll(ScriptedScreen &screen, uint32_t ms)
{
    screen.run(50);
    screen.press(screen.finger, 60, 450);
    screen.slide(screen.finger, 0, -200, ms);
}

TEST(closing_while_a_finger_scrolls_a_list_on_the_page)
{
    OpenApp open;
    lv_obj_t *list = add_list();
    scroll(open.stage.screen, 200);
    EXPECT_TRUE(lv_indev_get_scroll_obj(open.stage.screen.finger.device) == list);
    open.close();
}

TEST(closing_while_a_list_on_the_page_still_rolls_after_a_flick)
{
    OpenApp open;
    ScriptedScreen &screen = open.stage.screen;
    lv_obj_t *list = add_list();
    scroll(screen, 60);
    screen.finger.down = false;
    screen.run(20);
    EXPECT_TRUE(lv_indev_get_scroll_obj(screen.finger.device) == list);
    open.close();
}

TEST(closing_while_a_list_on_the_page_scrolls_by_itself)
{
    OpenApp open;
    lv_obj_t *list = add_list();
    lv_obj_scroll_to_y(list, 800, LV_ANIM_ON);
    open.stage.screen.run(50);
    EXPECT_TRUE(lv_obj_get_scroll_y(list) > 0);
    open.close();
}

/* LVGL turns it back when it loses the focus, so the app must not keep what was not confirmed. */
static void close_with_a_turned_roller(lv_roller_mode_t mode)
{
    static lv_obj_t *roller;
    static uint32_t selected_at_the_end;
    OpenApp open;
    /* Or the key, which the roller passes on, scrolls the page. That changes the look of what is on it, and an endless
     * roller then takes what it shows for confirmed. */
    lv_obj_remove_flag(s_app->root, LV_OBJ_FLAG_SCROLLABLE);
    roller = lv_roller_create(s_app->root);
    lv_roller_set_options(roller, "one\ntwo\nthree\nfour\nfive", mode);
    lv_roller_set_selected(roller, 1, LV_ANIM_OFF);
    s_app->listen_to(roller);
    lv_group_focus_obj(roller);
    lv_group_set_editing(open.stage.screen.group, true);
    open.stage.screen.run(200);
    lv_group_send_data(open.stage.screen.group, LV_KEY_DOWN);
    EXPECT_EQ(lv_roller_get_selected(roller), 2u);
    s_script.on_end = [] { selected_at_the_end = lv_roller_get_selected(roller); };
    open.close();
    EXPECT_EQ(selected_at_the_end, 1u);
}

TEST(closing_with_a_roller_turned_by_keys) { close_with_a_turned_roller(LV_ROLLER_MODE_NORMAL); }
TEST(closing_with_an_endless_roller_turned_by_keys) { close_with_a_turned_roller(LV_ROLLER_MODE_INFINITE); }
#endif /* LVGL_HOST_TEST */
