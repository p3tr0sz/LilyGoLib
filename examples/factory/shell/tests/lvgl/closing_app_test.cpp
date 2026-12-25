#if defined(LVGL_HOST_TEST)
/**
 * @file  closing_app_test.cpp
 * @brief With LVGL's own events: an app that listens to all it may listen to hears nothing once it is
 *        destroyed, whatever was going on when it was closed.
 */
#include "nosy_app.h"
#include "ui_kit/while_held.h"

#include <new>

static NosyScript on_defocused(std::function<void()> action)
{
    NosyScript script;
    script.on_field_event = [action](lv_event_code_t code) {
        if (code == LV_EVENT_DEFOCUSED) action();
    };
    return script;
}

TEST(closing_with_a_focused_text_field)
{
    OpenApp open;
    lv_group_focus_obj(s_app->field);
    s_heard.alive.clear();
    open.close();
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_DEFOCUSED) > 0);
}

TEST(closing_with_a_field_being_edited)
{
    OpenApp open;
    lv_group_focus_obj(s_app->field);
    lv_group_set_editing(open.stage.screen.group, true);
    open.close();
    EXPECT_FALSE(lv_group_get_editing(open.stage.screen.group));
}

TEST(closing_with_a_finger_on_a_button)
{
    OpenApp open;
    open.stage.screen.press(open.stage.screen.finger, 60, 60);
    EXPECT_EQ(s_heard.while_alive(LV_EVENT_PRESSED) > 0, true);
    open.close();
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_INDEV_RESET) > 0);
    open.stage.screen.lift(open.stage.screen.finger);
    open.expect_silence();
    EXPECT_EQ(open.stage.icon_taps, 0);
    open.stage.screen.press(open.stage.screen.finger, 60, 60);
    open.stage.screen.lift(open.stage.screen.finger);
    EXPECT_EQ(open.stage.icon_taps, 1);
}

TEST(closing_while_a_finger_scrolls)
{
    OpenApp open;
    ScriptedScreen &screen = open.stage.screen;
    screen.press(screen.finger, 60, 400);
    screen.slide(screen.finger, 0, -150, 200);
    EXPECT_TRUE(lv_indev_get_scroll_obj(screen.finger.device) != nullptr);
    open.close();
    screen.lift(screen.finger);
    open.expect_silence();
}

TEST(closing_while_the_page_still_rolls_after_a_flick)
{
    OpenApp open;
    ScriptedScreen &screen = open.stage.screen;
    screen.press(screen.finger, 60, 400);
    screen.slide(screen.finger, 0, -200, 60);
    screen.finger.down = false;
    screen.run(40);
    EXPECT_TRUE(lv_indev_get_scroll_obj(screen.finger.device) != nullptr);
    open.close();
}

TEST(closing_while_the_page_scrolls_by_itself)
{
    OpenApp open;
    lv_obj_scroll_to_y(s_app->root, 800, LV_ANIM_ON);
    open.stage.screen.run(50);
    open.close();
}

TEST(closing_while_the_encoder_is_held_down)
{
    OpenApp open;
    lv_group_focus_obj(s_app->button);
    open.stage.screen.press(open.stage.screen.encoder);
    open.close();
    open.stage.screen.lift(open.stage.screen.encoder);
    open.expect_silence();
}

TEST(closing_asked_by_a_field_that_loses_the_focus_to_the_close)
{
    OpenApp open(on_defocused([] { s_app->closer.close(); }));
    lv_group_focus_obj(s_app->field);
    open.close();
    /* What it asked for belonged to that opening. */
    open.host.open(open.description);
    open.stage.screen.run(100);
    EXPECT_TRUE(open.host.current_app() != nullptr);
    open.host.close_old_app();
}

TEST(closing_asked_by_a_field_that_loses_the_focus_to_another_widget)
{
    OpenApp open(on_defocused([] { s_app->closer.close(); }));
    lv_group_focus_obj(s_app->field);
    lv_group_focus_obj(s_app->button);
    open.stage.screen.run(20);
    open.expect_closed();
}

TEST(closing_at_once_asked_inside_the_close)
{
    AppHost *host = nullptr;
    OpenApp open(on_defocused([&] { host->close_old_app(); }));
    host = &open.host;
    lv_group_focus_obj(s_app->field);
    open.close();
}

TEST(closing_with_a_field_that_is_replaced_when_it_loses_the_focus)
{
    int replaced = 0;
    OpenApp open(on_defocused([&] {
        if (++replaced > 5) return;         /* the test would not end */
        lv_obj_delete(s_app->field);
        s_app->make_field();
    }));
    lv_group_focus_obj(s_app->field);
    open.close();
    EXPECT_EQ(replaced, 1);
}

TEST(closing_after_a_build_that_failed_with_a_focused_field)
{
    NosyScript script;
    script.on_build = [] {
        lv_group_focus_obj(s_app->field);
        throw std::bad_alloc();
    };
    OpenApp open(script);
    open.expect_closed();
    EXPECT_EQ(open.stage.stopped, 1);
}

/* LVGL puts that list on the screen, not on the page. */
TEST(closing_with_a_finger_on_the_open_list_of_a_dropdown)
{
    OpenApp open;
    s_app->open_a_dropdown();
    open.stage.screen.run(50);
    lv_area_t list;
    lv_obj_get_coords(s_app->dropdown_list, &list);
    open.stage.screen.press(open.stage.screen.finger, list.x1 + 20, list.y1 + 20);
    EXPECT_TRUE(lv_obj_has_state(s_app->dropdown_list, LV_STATE_PRESSED));
    s_heard.alive.clear();
    open.close();
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_INDEV_RESET) > 0);
}

/* What an app does when a hold ends is code of the app. */
static int s_holds_ended_alive, s_holds_ended_after;
static const WhileHeld COUNTED_HOLD = {
    [] {},
    [] { (s_heard.is_alive ? s_holds_ended_alive : s_holds_ended_after)++; },
};

static void close_while_held(ScriptedInput &input)
{
    s_holds_ended_alive = s_holds_ended_after = 0;
    NosyScript script;
    script.on_build = [] { while_held(s_app->button, COUNTED_HOLD); };
    OpenApp open(script);
    lv_group_focus_obj(s_app->button);
    open.stage.screen.press(input, 60, 60);
    EXPECT_EQ(s_holds_ended_alive, 0);
    open.close();
    open.stage.screen.lift(input);
    EXPECT_EQ(s_holds_ended_alive, 1);
    EXPECT_EQ(s_holds_ended_after, 0);
}

TEST(closing_ends_what_lasts_while_a_finger_holds_a_button) { close_while_held(ScriptedScreen::get().finger); }
TEST(closing_ends_what_lasts_while_an_encoder_holds_a_button) { close_while_held(ScriptedScreen::get().encoder); }

/* The shell's message has its own group, which is the default one until the message is closed. */
TEST(closing_while_a_message_has_the_focus)
{
    OpenApp open;
    lv_group_focus_obj(s_app->button);          /* the field would get the focus once this is deleted */
    lv_group_t *message_group = lv_group_create();
    lv_group_set_default(message_group);
    lv_obj_t *message_button = lv_button_create(lv_layer_top());
    EXPECT_TRUE(lv_obj_has_state(message_button, LV_STATE_FOCUSED));
    open.close();
    EXPECT_TRUE(lv_obj_has_state(message_button, LV_STATE_FOCUSED));
    lv_obj_delete(message_button);
    lv_group_delete(message_group);
}
#endif /* LVGL_HOST_TEST */
