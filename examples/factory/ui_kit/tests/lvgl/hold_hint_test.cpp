#if defined(LVGL_HOST_TEST)
/**
 * @file  hold_hint_test.cpp
 * @brief ui_act_on_hold() as an app has it: the toast after a tap, and what is felt after the hold. How a press can end is
 *        in hold_to_confirm_test.cpp.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/feedback.h"
#include "ui_kit/hold_hint.h"

static int s_actions, s_felt;

struct Delete {
    AppPage app;

    explicit Delete(const char *hint)
        : Delete([hint](lv_obj_t *control) { hint ? ui_act_on_hold(control, hint) : ui_act_on_hold(control); }) {}
    template <typename MakeHeld> explicit Delete(MakeHeld make_held)
    {
        s_actions = s_felt = 0;
        ui_set_feedback([](Feedback kind) { s_felt += kind == Feedback::Success ? 1 : 100; });
        app.screen.run(3000);           /* the toast of the last test */
        lv_obj_set_size(app.button, 200, 80);
        lv_obj_add_event_cb(app.button, [](lv_event_t *) { s_actions++; }, LV_EVENT_CLICKED, nullptr);
        make_held(app.button);
        app.screen.run(50);
    }
    ~Delete() { ui_set_feedback(nullptr); }

    void press(ScriptedInput &input)
    {
        lv_area_t area;
        lv_obj_get_coords(app.button, &area);
        lv_group_focus_obj(app.button);
        app.screen.press(input, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    }
    void hold(ScriptedInput &input, uint32_t ms)
    {
        press(input);
        app.screen.run(ms);
        app.screen.lift(input);
    }
    static bool shows(const char *hint) { return find_text(lv_layer_top(), hint) != nullptr; }
};

TEST(control_to_be_held_says_so_when_it_is_tapped)
{
    for (const char *hint : { "Hold to delete", static_cast<const char *>(nullptr) }) {
        Delete button(hint);
        button.hold(button.app.screen.finger, 50);
        EXPECT_TRUE(Delete::shows(hint ? hint : "Hold to confirm"));
        EXPECT_EQ(s_actions, 0);
        EXPECT_EQ(s_felt, 0);
    }
}

TEST(control_to_be_held_acts_and_is_felt_once_with_a_finger_and_with_an_encoder)
{
    for (const bool has_finger : { true, false }) {
        Delete button("Hold to delete");
        button.hold(has_finger ? button.app.screen.finger : button.app.screen.encoder, 1500);
        EXPECT_EQ(s_actions, 1);
        EXPECT_EQ(s_felt, 1);
        EXPECT_FALSE(Delete::shows("Hold to delete"));
    }
}

TEST(control_on_a_page_that_says_so_itself_shows_no_toast_and_acts_after_a_hold)
{
    Delete button(ui_act_on_hold_as_the_page_says);
    const uint32_t above = lv_obj_get_child_count(lv_layer_top());
    button.hold(button.app.screen.finger, 50);
    button.app.screen.run(50);
    EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), above);
    EXPECT_EQ(s_actions, 0);
    button.hold(button.app.screen.finger, 1500);
    EXPECT_EQ(s_actions, 1);
    EXPECT_EQ(s_felt, 1);
}

TEST(control_to_be_held_does_nothing_while_its_page_moves_with_the_finger)
{
    Delete button("Hold to delete");
    ScriptedInput &finger = button.app.screen.finger;
    button.press(finger);
    button.app.screen.slide(finger, 15, 0, 50);
    button.app.screen.run(40);
    EXPECT_TRUE(ui_swipe_back_is_moving(button.app.button));
    button.app.screen.run(1500);
    button.app.screen.lift(finger);
    EXPECT_EQ(s_actions, 0);
    EXPECT_EQ(s_felt, 0);
}
#endif /* LVGL_HOST_TEST */
