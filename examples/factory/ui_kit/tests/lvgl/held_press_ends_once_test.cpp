#if defined(LVGL_HOST_TEST)
/**
 * @file  held_press_ends_once_test.cpp
 * @brief A control held with the encoder or a key hears LV_EVENT_INDEV_RESET exactly once when messages come, wherever they
 *        are opened, and one that is not held so hears nothing.
 */
#include "held_control.h"
#include "tools/host_test.h"

TEST(held_control_hears_which_input_let_go_of_it_once_in_whichever_of_its_events_the_message_opens)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        for (lv_event_code_t code : { LV_EVENT_PRESSED, LV_EVENT_LONG_PRESSED, LV_EVENT_LONG_PRESSED_REPEAT }) {
            AppBelow app;
            Question question;
            const Resets resets(app.button);
            const OnFirst opens(app.button, code, [&] { question.tell(); });
            app.screen.press(app.screen.*key);
            app.screen.run(1500);
            EXPECT_TRUE(question.box.is_open());
            EXPECT_EQ(resets.times, 1);
            EXPECT_TRUE(resets.input == (app.screen.*key).device);
            app.screen.lift(app.screen.*key);
            EXPECT_EQ(question.heard, "");
            app.press_enter();
            EXPECT_EQ(question.heard, " 0");
            EXPECT_EQ(resets.times, 1);
        }
    }
}

/* A tap with the other hand. LVGL goes on with the finger. */
TEST(held_control_hears_its_end_once_when_a_finger_opens_the_message)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        AppBelow app;
        Question question;
        const Resets resets(app.button), of_the_tapped(app.other_button);
        const OnFirst opens(app.other_button, LV_EVENT_CLICKED, [&] { question.tell(); });
        app.screen.press(app.screen.*key);
        app.screen.run(100);
        lv_obj_remove_flag(app.other_button, LV_OBJ_FLAG_CLICK_FOCUSABLE);      /* or the tap takes the focus away */
        app.tap(app.other_button);
        EXPECT_TRUE(question.box.is_open());
        EXPECT_EQ(resets.times, 1);
        EXPECT_EQ(of_the_tapped.times, 0);
        app.screen.lift(app.screen.*key);
        app.tap(button_with("OK"));
        EXPECT_EQ(question.heard, " 0");
        EXPECT_EQ(resets.times, 1);
    }
}

TEST(held_control_hears_its_end_once_however_many_messages_come)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        AppBelow app;
        const Resets resets(app.button);
        Question first, second;
        app.screen.press(app.screen.*key);
        app.screen.run(300);
        first.tell();
        second.tell();
        first.box.close();
        second.box.close();
        app.screen.run(100);
        EXPECT_FALSE(lv_obj_has_state(app.button, LV_STATE_PRESSED));
        first.tell();                   /* the key is still down, but holds nothing */
        EXPECT_EQ(resets.times, 1);
        app.screen.lift(app.screen.*key);
        first.box.close();
        app.screen.press(app.screen.*key);
        first.tell();
        EXPECT_EQ(resets.times, 2);
        app.screen.lift(app.screen.*key);
    }
}

/* It has the focus of the encoder too, whose key is up. */
TEST(control_held_with_a_finger_is_still_held_under_a_message)
{
    AppBelow app;
    const Resets resets(app.button);
    lv_area_t area;
    lv_obj_get_coords(app.button, &area);
    lv_obj_add_flag(app.other_button, LV_OBJ_FLAG_HIDDEN);
    app.screen.press(app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    app.screen.run(100);
    EXPECT_TRUE(lv_obj_has_state(app.button, LV_STATE_PRESSED));
    EXPECT_TRUE(focused_by_keys() == app.button);
    Question question;
    question.tell();
    app.screen.run(100);
    EXPECT_EQ(resets.times, 0);
    EXPECT_TRUE(lv_obj_has_state(app.button, LV_STATE_PRESSED));
    app.screen.lift(app.screen.finger);
    EXPECT_EQ(question.heard, "");
}
#endif /* LVGL_HOST_TEST */
