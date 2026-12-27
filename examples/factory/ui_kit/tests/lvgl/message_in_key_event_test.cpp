#if defined(LVGL_HOST_TEST)
/**
 * @file  message_in_key_event_test.cpp
 * @brief A message that opens while LVGL is in an event of the encoder or of a key: LVGL does nothing more with the
 *        control it was working on, which may be gone by then.
 */
#include "held_control.h"
#include "tools/host_test.h"
#include "ui_kit/while_held.h"

static const HoldSurroundings QUIET = { [] {}, [](const char *) {}, [](lv_obj_t *) { return false; } };
static constexpr uint32_t LONGER_THAN_A_HOLD_MS = 2500;

/* What asks before it deletes, at the end of a hold. */
struct AskingHold : AppBelow {
    Question question;
    std::function<void()> then = [] {};
    int clicks = 0;

    AskingHold()
    {
        hold_to_confirm(button, "Hold", QUIET);
        lv_obj_add_event_cb(button, [](lv_event_t *event) {
            AskingHold &self = *static_cast<AskingHold *>(lv_event_get_user_data(event));
            self.clicks++;
            self.question.tell();
            self.then();
        }, LV_EVENT_CLICKED, this);
    }

    void expect_one_question()
    {
        EXPECT_EQ(clicks, 1);
        EXPECT_EQ(question.heard, "");
        press_enter();
        EXPECT_EQ(question.heard, " 0");
        EXPECT_TRUE(is_the_encoder_here());
    }
};

TEST(hold_that_opens_a_message_at_its_end_acts_once_and_can_be_held_again)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        AskingHold app;
        for (int round = 0; round < 2; round++) {
            app.clicks = 0;
            app.question.heard.clear();
            app.screen.press(app.screen.*key);
            app.screen.run(LONGER_THAN_A_HOLD_MS);
            app.screen.lift(app.screen.*key);
            app.expect_one_question();
        }
    }
}

TEST(hold_that_opens_a_message_at_its_end_may_delete_its_control)
{
    enum class DeletedBy { Itself, TheEndOfThePress };
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        for (const DeletedBy who : { DeletedBy::Itself, DeletedBy::TheEndOfThePress }) {
            AskingHold app;
            Resets resets(app.button, [&] { if (who == DeletedBy::TheEndOfThePress) lv_obj_delete(app.button); });
            if (who == DeletedBy::Itself) app.then = [&] { lv_obj_delete(app.button); };
            app.screen.press(app.screen.*key);
            app.screen.run(LONGER_THAN_A_HOLD_MS);
            EXPECT_EQ(resets.times, 1);
            app.screen.lift(app.screen.*key);
            app.expect_one_question();
        }
    }
}

/* LVGL reports Enter as a key first and presses the control after it. */
TEST(message_that_opens_with_the_enter_key_leaves_nothing_held)
{
    static int s_started, s_ended;
    static const WhileHeld TALK = { [] { s_started++; }, [] { s_ended++; } };
    s_started = s_ended = 0;
    AppBelow app;
    Question question;
    while_held(app.button, TALK);
    const OnFirst opens(app.button, LV_EVENT_KEY, [&] { question.tell(); });
    app.screen.press(app.screen.keyboard);
    app.screen.run(200);
    EXPECT_TRUE(question.box.is_open());
    EXPECT_FALSE(lv_obj_has_state(app.button, LV_STATE_PRESSED));
    app.screen.lift(app.screen.keyboard);
    app.press_enter();
    EXPECT_EQ(question.heard, " 0");
    EXPECT_EQ(s_ended, s_started);
}

/* The last steps of a turn do not reach the control behind the message, which is still edited after it. */
TEST(message_that_opens_at_a_step_of_an_edited_bar_stops_the_turn_and_leaves_the_editing)
{
    AppBelow app;
    Question question;
    lv_obj_t *const bar = lv_slider_create(app.content);
    lv_group_focus_obj(bar);
    lv_group_set_editing(app.screen.group, true);
    const OnFirst opens(bar, LV_EVENT_VALUE_CHANGED, [&] { question.tell(); });
    app.screen.encoder.turned = 3;
    app.screen.run(50);
    EXPECT_TRUE(question.box.is_open());
    EXPECT_EQ(lv_slider_get_value(bar), 1);
    app.press_enter();
    EXPECT_EQ(question.heard, " 0");
    EXPECT_TRUE(lv_group_get_editing(app.screen.group));
    app.screen.encoder.turned = 3;
    app.screen.run(50);
    EXPECT_EQ(lv_slider_get_value(bar), 4);
    lv_group_set_editing(app.screen.group, false);
}
#endif /* LVGL_HOST_TEST */
