#if defined(LVGL_HOST_TEST)
/**
 * @file  key_held_under_message_test.cpp
 * @brief A control of the app is held down with the encoder or a key, as push-to-talk is, when a message takes them.
 */
#include "message_over_app.h"
#include "tools/host_test.h"
#include "ui_kit/while_held.h"

#include <functional>
#include <memory>

static int s_started, s_ended;
static std::function<void()> s_on_end;

/* Its button is held down until lift() or a message. */
struct AppBeingHeld : AppBelow {
    ScriptedInput &input;

    explicit AppBeingHeld(ScriptedInput ScriptedScreen::*key, std::function<void()> on_end = [] {}) : input(screen.*key)
    {
        static const WhileHeld TALK = { [] { s_started++; }, [] { s_ended++; s_on_end(); } };
        s_started = s_ended = 0;
        s_on_end = std::move(on_end);
        while_held(button, TALK);
        screen.press(input);
        screen.run(200);
    }
    ~AppBeingHeld() { s_on_end = [] {}; }

    void lift()
    {
        screen.lift(input);
        screen.run(200);
    }
};

static ScriptedInput ScriptedScreen::*const KEYS[] = { &ScriptedScreen::encoder, &ScriptedScreen::keyboard };

TEST(control_held_with_a_key_hears_its_end_when_a_message_comes)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        AppBeingHeld app(key);
        EXPECT_EQ(s_started, 1);
        EXPECT_EQ(s_ended, 0);
        Question question;
        question.tell();
        EXPECT_EQ(s_ended, 1);
        EXPECT_FALSE(lv_obj_has_state(app.button, LV_STATE_PRESSED));
        app.lift();
        EXPECT_EQ(question.heard, "");
        app.press_enter();
        EXPECT_EQ(question.heard, " 0");
        EXPECT_EQ(s_started, 1);
        EXPECT_EQ(s_ended, 1);
    }
}

TEST(control_that_is_not_held_hears_nothing_of_a_message)
{
    AppBeingHeld app(&ScriptedScreen::encoder);
    app.lift();
    int resets = 0;
    lv_obj_add_event_cb(app.button, [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); },
                        LV_EVENT_INDEV_RESET, &resets);
    Question question;
    question.tell();
    EXPECT_EQ(resets, 0);
    EXPECT_EQ(s_ended, 1);
}

TEST(hold_goes_on_when_there_is_no_memory_for_the_message)
{
    AppBeingHeld app(&ScriptedScreen::encoder);
    Question question;
    {
        LvglShortage shortage;
        shortage.allow(900);
        EXPECT_FALSE(question.tell());
    }
    EXPECT_EQ(s_ended, 0);
    app.lift();
    EXPECT_EQ(s_ended, 1);
}

TEST(end_of_the_hold_may_delete_the_control)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        lv_obj_t *control = nullptr;
        AppBeingHeld app(key, [&control] { lv_obj_delete(control); });
        control = app.button;
        Question question;
        question.tell();
        EXPECT_EQ(s_ended, 1);
        app.lift();
        app.press_enter();
        EXPECT_EQ(question.heard, " 0");
        EXPECT_TRUE(app.is_the_encoder_here());
    }
}

TEST(end_of_the_hold_may_open_the_next_message)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        Question first, next;
        AppBeingHeld app(key, [&next] { next.ask(); });
        first.tell();
        EXPECT_EQ(messages_open(), 2u);
        app.lift();
        app.press_enter();
        EXPECT_EQ(next.heard, " 2");
        app.press_enter();
        EXPECT_EQ(first.heard, " 0");
        EXPECT_TRUE(app.is_the_encoder_here());
        EXPECT_TRUE(focused_by_keys() == app.button);
    }
}

TEST(end_of_the_hold_may_destroy_the_message)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        auto question = std::make_unique<Question>();
        AppBeingHeld app(key, [&question] { question.reset(); });
        question->tell();
        EXPECT_TRUE(question == nullptr);
        EXPECT_EQ(messages_open(), 0u);
        EXPECT_TRUE(app.is_the_encoder_here());
        app.lift();
        EXPECT_EQ(s_started, 1);
        EXPECT_TRUE(focused_by_keys() == app.button);
    }
}

/* The button that is held goes with its message. */
TEST(message_may_be_replaced_while_a_key_holds_its_button)
{
    AppBelow app;
    Question question;
    question.tell();
    app.screen.press(app.screen.encoder);
    EXPECT_TRUE(lv_obj_has_state(focused_by_keys(), LV_STATE_PRESSED));
    question.ask();
    app.screen.lift(app.screen.encoder);
    EXPECT_EQ(question.heard, "");
    app.press_enter();
    EXPECT_EQ(question.heard, " 2");
}
#endif /* LVGL_HOST_TEST */
