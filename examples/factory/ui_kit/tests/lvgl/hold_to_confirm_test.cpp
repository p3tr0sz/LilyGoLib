#if defined(LVGL_HOST_TEST)
/**
 * @file  hold_to_confirm_test.cpp
 * @brief hold_to_confirm() with LVGL's own events: every way a press ends, on touch, encoder and keyboard.
 */
#include "tools/host_test.h"

#include "ui_kit/tests/lvgl/lvgl_memory.h"
#include "ui_kit/tests/lvgl/scripted_screen.h"

#include <initializer_list>

static const int32_t CONTROL_X = 50, CONTROL_Y = 100, CONTROL_W = 300, CONTROL_H = 80;
static const int32_t MIDDLE_X = CONTROL_X + CONTROL_W / 2, MIDDLE_Y = CONTROL_Y + CONTROL_H / 2;

static int actions, confirmations, hints;
static bool page_moves;

static const HoldSurroundings SURROUNDINGS = {
    []() { confirmations++; },
    [](const char *) { hints++; },
    [](lv_obj_t *) { return page_moves; },
};

/* A page with one control, deleted with everything on it at the end of the test. */
class Page {
public:
    enum Kind { WITH_HOLD, WITHOUT_HOLD };

    explicit Page(Kind kind = WITH_HOLD) : screen(ScriptedScreen::get())
    {
        actions = confirmations = hints = 0;
        page_moves = false;
        root = lv_obj_create(lv_screen_active());
        lv_obj_remove_style_all(root);
        lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
        lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
        control = lv_obj_create(root);
        lv_obj_remove_style_all(control);
        lv_obj_set_pos(control, CONTROL_X, CONTROL_Y);
        lv_obj_set_size(control, CONTROL_W, CONTROL_H);
        lv_obj_remove_flag(control, LV_OBJ_FLAG_SCROLLABLE);
        lv_group_add_obj(screen.group, control);
        on_action([](lv_event_t *) { actions++; });
        if (kind == WITH_HOLD) hold_to_confirm(control, "Hold", SURROUNDINGS);
        lv_obj_add_event_cb(root, [](lv_event_t *e) {
            *static_cast<lv_obj_t **>(lv_event_get_user_data(e)) = nullptr;
        }, LV_EVENT_DELETE, &root);
        screen.run(50);
    }

    ~Page()
    {
        if (root) lv_obj_delete(root);
        for (ScriptedInput *input : { &screen.finger, &screen.encoder, &screen.keyboard }) input->down = false;
        screen.run(100);
    }

    void on_action(lv_event_cb_t cb) { lv_obj_add_event_cb(control, cb, LV_EVENT_CLICKED, nullptr); }
    bool fill_is_shown() const { return lv_obj_get_child_count(control) > 0; }

    ScriptedScreen &screen;
    lv_obj_t *root, *control;
};

TEST(control_acts_after_a_full_hold_and_once)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(750);
    EXPECT_EQ(0, actions);
    EXPECT_TRUE(page.fill_is_shown());
    page.screen.run(100);
    EXPECT_EQ(1, actions);
    EXPECT_EQ(1, confirmations);
    page.screen.run(3000);
    EXPECT_EQ(1, actions);
}

/* LVGL sends a click of its own at the release. */
TEST(control_does_not_act_again_when_the_finger_is_lifted_after_the_action)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(1000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, actions);
    EXPECT_EQ(0, hints);
    EXPECT_FALSE(page.fill_is_shown());
}

TEST(control_shows_the_hint_after_a_tap)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(100);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, hints);
    EXPECT_FALSE(page.fill_is_shown());
    page.screen.run(2000);
    EXPECT_EQ(0, actions);
}

/* What a back swipe does when it ends. */
TEST(control_reset_with_the_finger_down_does_not_act)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(300);
    lv_indev_reset(page.screen.finger.device, nullptr);
    EXPECT_FALSE(page.fill_is_shown());
    page.screen.run(2000);
    EXPECT_EQ(0, actions);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, hints);
}

/* The time is up, but the reset comes before the next report that the finger is down. */
TEST(control_reset_after_the_time_is_up_does_not_act)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(300);
    page.screen.stall(2000);
    lv_indev_reset(page.screen.finger.device, nullptr);
    EXPECT_EQ(0, actions);
    EXPECT_FALSE(page.fill_is_shown());
}

TEST(control_that_loses_the_press_does_not_act)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(300);
    lv_indev_wait_release(page.screen.finger.device);
    page.screen.run(2000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(0, hints);
    EXPECT_FALSE(page.fill_is_shown());
}

TEST(control_under_a_scroll_does_not_act)
{
    Page page;
    lv_obj_add_flag(page.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(lv_obj_create(page.root), 0, 900);
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(100);
    page.screen.slide(page.screen.finger, 0, -15, 100);     /* 10 px start a scroll */
    EXPECT_TRUE(lv_obj_get_scroll_y(page.root) > 0);
    EXPECT_FALSE(page.fill_is_shown());
    page.screen.run(2000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(0, hints);
}

TEST(control_on_a_page_that_moves_with_the_finger_does_not_act)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(100);
    page_moves = true;
    page.screen.run(50);
    EXPECT_FALSE(page.fill_is_shown());
    page_moves = false;                                     /* the finger came back */
    page.screen.run(2000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(0, hints);
}

TEST(control_disabled_while_pressed_does_not_act_even_when_enabled_again)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(300);
    lv_obj_add_state(page.control, LV_STATE_DISABLED);
    EXPECT_FALSE(page.fill_is_shown());
    page.screen.run(100);
    lv_obj_remove_state(page.control, LV_STATE_DISABLED);
    page.screen.run(2000);
    EXPECT_EQ(0, actions);
}

TEST(control_acts_for_a_finger_that_slips_over_its_edge)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, CONTROL_Y + CONTROL_H - 3);
    page.screen.slide(page.screen.finger, 0, 10, 200);      /* 8 px below the last row of the control */
    EXPECT_TRUE(page.fill_is_shown());
    page.screen.run(1000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, actions);
    EXPECT_EQ(0, hints);
}

TEST(control_does_not_act_once_the_finger_has_left_it)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.slide(page.screen.finger, 0, CONTROL_H, 200);
    EXPECT_FALSE(page.fill_is_shown());
    page.screen.slide(page.screen.finger, 0, -CONTROL_H, 200);
    page.screen.run(2000);                                  /* back on it, but the hold is over */
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(1, hints);
}

/* A back swipe that slopes, and is slower than the hold. */
TEST(control_dragged_over_slowly_does_not_act_but_shows_the_hint)
{
    Page page;
    page.screen.press(page.screen.finger, CONTROL_X + 20, CONTROL_Y + 15);
    page.screen.slide(page.screen.finger, 60, 45, 870);
    EXPECT_FALSE(page.fill_is_shown());
    page.screen.run(1000);
    EXPECT_EQ(0, hints);                                    /* not before the finger is lifted */
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(1, hints);
}

TEST(control_acts_for_a_finger_that_is_not_quite_still)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    for (int32_t i = 0; i < 5; i++) {
        page.screen.slide(page.screen.finger, 14, -14, 100);
        page.screen.slide(page.screen.finger, -14, 14, 100);
    }
    EXPECT_EQ(1, actions);
}

TEST(control_that_moves_away_from_under_the_finger_does_not_act)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(300);
    lv_obj_set_y(page.control, CONTROL_Y + 25);             /* the finger is still on it */
    page.screen.run(2000);
    EXPECT_EQ(0, actions);
}

/* The scroll starts at the only report between the press and the release. */
TEST(control_under_a_flick_shows_no_hint)
{
    Page page;
    lv_obj_add_flag(page.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(lv_obj_create(page.root), 0, 900);
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.finger.point.y -= 30;
    page.screen.run(16);
    page.screen.lift(page.screen.finger);
    EXPECT_TRUE(lv_obj_get_scroll_y(page.root) > 0);
    EXPECT_EQ(0, hints);
}

/* The state of the hold goes with the control: the sanitizer finds any use after that. */
TEST(control_deleted_by_its_action_is_left_alone)
{
    Page page;
    page.on_action([](lv_event_t *e) { lv_obj_delete(lv_event_get_current_target_obj(e)); });
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(2000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, actions);
}

TEST(control_whose_action_deletes_the_page_is_left_alone)
{
    Page page;
    page.on_action([](lv_event_t *e) { lv_obj_delete(lv_obj_get_parent(lv_event_get_current_target_obj(e))); });
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(2000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, actions);
    EXPECT_TRUE(page.root == nullptr);
}

TEST(control_deleted_while_pressed_does_not_act)
{
    Page page;
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(300);
    lv_obj_delete(page.root);
    page.screen.run(2000);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(0, actions);
}

static void check_button(ScriptedInput ScriptedScreen::*which)
{
    Page page;
    ScriptedInput &button = page.screen.*which;
    page.screen.press(button);
    page.screen.run(300);
    page.screen.lift(button);
    EXPECT_EQ(1, hints);
    page.screen.press(button);
    page.screen.run(700);
    EXPECT_EQ(0, actions);
    page.screen.run(200);                                   /* an encoder reports every 100 ms */
    EXPECT_EQ(1, actions);
    page.screen.run(2000);
    page.screen.lift(button);
    EXPECT_EQ(1, actions);
    EXPECT_FALSE(page.fill_is_shown());
}

TEST(control_can_be_held_with_the_button_of_an_encoder) { check_button(&ScriptedScreen::encoder); }
TEST(control_can_be_held_with_a_key) { check_button(&ScriptedScreen::keyboard); }

/* Every way to press a control for long enough. */
static void press_in_every_way(ScriptedScreen &screen)
{
    screen.press(screen.finger, MIDDLE_X, MIDDLE_Y);
    screen.run(1500);
    screen.lift(screen.finger);
    for (ScriptedInput *button : { &screen.encoder, &screen.keyboard }) {
        screen.press(*button);
        screen.run(1500);
        screen.lift(*button);
    }
}

/* It would act on a plain tap: power off, delete. */
TEST(control_without_memory_for_the_hold_does_nothing_at_all)
{
    Page page(Page::WITHOUT_HOLD);
    lv_group_focus_obj(page.control);
    {
        LvglShortage shortage;
        hold_to_confirm(page.control, "Hold", SURROUNDINGS);
    }
    page.screen.run(50);
    press_in_every_way(page.screen);
    EXPECT_EQ(0, actions);
    EXPECT_EQ(0, confirmations);
    EXPECT_EQ(0, hints);
}

TEST(control_can_be_held_without_memory_for_the_picture_of_it)
{
    Page page;
    LvglShortage shortage;
    shortage.allow(4 * 1024 - 1);                           /* enough to draw, just too little for the fill */
    page.screen.press(page.screen.finger, MIDDLE_X, MIDDLE_Y);
    page.screen.run(700);
    EXPECT_FALSE(page.fill_is_shown());
    EXPECT_EQ(0, actions);
    page.screen.run(200);
    EXPECT_EQ(1, actions);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(1, actions);
    EXPECT_EQ(0, shortage.refused());
}

#endif /* LVGL_HOST_TEST */
