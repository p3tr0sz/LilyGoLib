#if defined(LVGL_HOST_TEST)
/**
 * @file  hold_out_of_sight_test.cpp
 * @brief hold_to_confirm() on a control that is hidden, covered or scrolled away while it is held, and on one that only
 *        looks as if it was.
 */
#include "tools/host_test.h"

#include "ui_kit/message_box.h"
#include "ui_kit/tests/lvgl/page_with_hold.h"
#include "ui_kit/toast.h"

static constexpr uint32_t ALMOST_MS = 770;      /* after press(), which takes 20 ms: the action is due with the next reports */
static ScriptedInput ScriptedScreen::*const INPUTS[] = { &ScriptedScreen::finger, &ScriptedScreen::encoder, &ScriptedScreen::keyboard };

/* A message gives the encoder and the keys back to the default group. Made before the message, so it goes after it. */
struct KeysComeBack {
    explicit KeysComeBack(PageWithHold &page) { lv_group_set_default(page.screen.group); }
    ~KeysComeBack() { lv_group_set_default(nullptr); }
};

static void press_control(PageWithHold &page, ScriptedInput ScriptedScreen::*input)
{
    lv_group_focus_obj(page.control);
    page.screen.press(page.screen.*input, MIDDLE_X, MIDDLE_Y);
}

/* The rest of the hold, and long after it. */
static void expect_nothing_comes(PageWithHold &page, ScriptedInput ScriptedScreen::*input)
{
    page.screen.run(2000);
    EXPECT_FALSE(page.fill_is_shown());
    page.screen.lift(page.screen.*input);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(0, confirmations);
    EXPECT_EQ(0, hints);
}

static lv_obj_t *cover_with_widget(lv_obj_t *parent, int32_t y, int32_t height)
{
    lv_obj_t *const cover = lv_obj_create(parent);
    lv_obj_remove_style_all(cover);
    lv_obj_set_pos(cover, 0, y);
    lv_obj_set_size(cover, LV_PCT(100), height);
    return cover;
}

TEST(control_hidden_while_held_does_not_act)
{
    for (ScriptedInput ScriptedScreen::*input : INPUTS) {
        PageWithHold page;
        press_control(page, input);
        page.screen.run(300);
        lv_obj_add_flag(page.control, LV_OBJ_FLAG_HIDDEN);
        expect_nothing_comes(page, input);
    }
}

TEST(control_on_a_page_hidden_while_held_does_not_act_even_when_it_is_shown_again)
{
    for (ScriptedInput ScriptedScreen::*input : INPUTS) {
        PageWithHold page;
        press_control(page, input);
        page.screen.run(300);
        lv_obj_add_flag(page.root, LV_OBJ_FLAG_HIDDEN);
        page.screen.run(150);                               /* an encoder reports every 100 ms */
        lv_obj_remove_flag(page.root, LV_OBJ_FLAG_HIDDEN);
        expect_nothing_comes(page, input);
    }
}

TEST(control_under_a_message_does_not_act)
{
    for (ScriptedInput ScriptedScreen::*input : INPUTS) {
        PageWithHold page;
        press_control(page, input);
        page.screen.run(300);
        int answers = 0;
        const KeysComeBack after_message(page);
        MessageBox message([&answers](size_t) { answers++; });
        EXPECT_TRUE(message.open("Rain soon", "", { "OK" }));
        expect_nothing_comes(page, input);
        EXPECT_EQ(0, answers);
        EXPECT_TRUE(message.is_open());
    }
}

/* The cover comes after the last report before the action, and LVGL has not laid it out yet. */
TEST(control_covered_or_hidden_right_before_the_hold_is_full_does_not_act)
{
    for (const bool is_covered : { true, false }) {
        PageWithHold page;
        press_control(page, &ScriptedScreen::finger);
        page.screen.run(ALMOST_MS);
        EXPECT_EQ(0, actions);
        const KeysComeBack after_message(page);
        MessageBox message;
        if (is_covered) message.open("Rain soon", "", { "OK" });
        else lv_obj_add_flag(page.root, LV_OBJ_FLAG_HIDDEN);
        EXPECT_EQ(is_covered, message.is_open());
        expect_nothing_comes(page, &ScriptedScreen::finger);
    }
}

/* Where the shell covers a dark display. */
TEST(control_under_something_on_the_system_layer_does_not_act)
{
    PageWithHold page;
    press_control(page, &ScriptedScreen::finger);
    page.screen.run(300);
    lv_obj_t *const cover = lv_obj_create(lv_layer_sys());
    lv_obj_set_size(cover, LV_PCT(100), LV_PCT(100));
    expect_nothing_comes(page, &ScriptedScreen::finger);
    lv_obj_delete(cover);
}

TEST(control_under_another_page_of_the_same_screen_does_not_act)
{
    PageWithHold page;
    press_control(page, &ScriptedScreen::finger);
    page.screen.run(300);
    lv_obj_t *const other_page = cover_with_widget(lv_screen_active(), 0, LV_PCT(100));
    expect_nothing_comes(page, &ScriptedScreen::finger);
    lv_obj_delete(other_page);
}

TEST(control_covered_right_before_the_finger_is_lifted_shows_no_hint)
{
    PageWithHold page;
    press_control(page, &ScriptedScreen::finger);
    const KeysComeBack after_message(page);
    MessageBox message;
    EXPECT_TRUE(message.open("Rain soon", "", { "OK" }));
    page.screen.finger.down = false;                        /* the next report is the release */
    page.screen.run(60);
    EXPECT_EQ(0, hints);
}

TEST(control_under_a_toast_acts)
{
    PageWithHold page;
    press_control(page, &ScriptedScreen::finger);
    page.screen.run(300);
    ui_toast("Saved");
    lv_obj_t *const toast = lv_obj_get_child(lv_layer_top(), -1);
    lv_obj_set_size(toast, LV_PCT(100), LV_PCT(100));       /* over the control for certain */
    lv_obj_align(toast, LV_ALIGN_CENTER, 0, 0);
    page.screen.run(600);
    EXPECT_EQ(1, actions);
    page.screen.lift(page.screen.finger);
    page.screen.run(2000);                                  /* the toast goes */
}

TEST(control_scrolled_away_while_held_does_not_act)
{
    for (ScriptedInput ScriptedScreen::*input : INPUTS) {
        PageWithHold page;
        lv_obj_add_flag(page.root, LV_OBJ_FLAG_SCROLLABLE);
        cover_with_widget(page.root, 1500, 10);
        page.screen.run(20);
        press_control(page, input);
        page.screen.run(300);
        lv_obj_scroll_to_y(page.root, 600, LV_ANIM_OFF);
        page.screen.run(2000);
        EXPECT_FALSE(page.fill_is_shown());
        page.screen.lift(page.screen.*input);
        EXPECT_EQ(0, actions);
    }
}

/* The next row of a list begins right below, and what covers another part of the control does not count. */
TEST(control_acts_for_a_finger_that_slips_onto_its_neighbour)
{
    PageWithHold page;
    lv_obj_t *const neighbour = cover_with_widget(page.root, CONTROL_Y + CONTROL_H, CONTROL_H);
    lv_obj_add_flag(neighbour, LV_OBJ_FLAG_CLICKABLE);
    page.screen.run(20);
    page.screen.press(page.screen.finger, MIDDLE_X, CONTROL_Y + CONTROL_H - 4);
    page.screen.slide(page.screen.finger, 0, 16, 200);
    page.screen.run(1000);
    EXPECT_EQ(1, actions);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, actions);
}

TEST(control_held_beside_what_covers_a_part_of_it_acts)
{
    PageWithHold page;
    press_control(page, &ScriptedScreen::finger);
    page.screen.run(300);
    lv_obj_t *const keyboard = cover_with_widget(lv_layer_top(), MIDDLE_Y + 10, LV_PCT(50));
    page.screen.run(600);
    EXPECT_EQ(1, actions);
    page.screen.lift(page.screen.finger);
    lv_obj_delete(keyboard);
}

/* A row whose switch or picture takes the finger and passes its events up. */
TEST(control_held_on_a_part_that_takes_the_finger_acts)
{
    PageWithHold page;
    lv_obj_t *const part = lv_obj_create(page.control);
    lv_obj_set_size(part, LV_PCT(100), LV_PCT(100));
    lv_obj_add_flag(part, LV_OBJ_FLAG_EVENT_BUBBLE);
    page.screen.run(20);
    press_control(page, &ScriptedScreen::finger);
    page.screen.run(900);
    EXPECT_EQ(1, actions);
    page.screen.lift(page.screen.finger);
}

#endif /* LVGL_HOST_TEST */
