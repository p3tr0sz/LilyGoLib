#if defined(LVGL_HOST_TEST)
/**
 * @file  message_box_test.cpp
 * @brief MessageBox: how a person answers it, by finger, encoder and by going back, and what is left then.
 */
#include "message_over_app.h"
#include "tools/host_test.h"

TEST(message_tells_which_button_was_tapped_and_goes)
{
    AppBelow app;
    Question question;
    const char *const words[] = { "Delete", "Rename", "Cancel" };
    for (const char *word : words) {
        EXPECT_TRUE(question.ask());
        EXPECT_TRUE(question.box.is_open());
        app.screen.run(50);
        app.tap(button_with(word));
        EXPECT_FALSE(question.box.is_open());
        EXPECT_EQ(messages_open(), 0u);
    }
    EXPECT_EQ(question.heard, " 0 1 2");
}

TEST(message_has_the_encoder_on_its_last_button)
{
    AppBelow app;
    Question question;
    question.ask();
    EXPECT_EQ(word_on(focused_by_keys()), "Cancel");
    EXPECT_TRUE(lv_obj_has_state(focused_by_keys(), LV_STATE_FOCUS_KEY));
    app.press_enter();
    question.ask();
    lv_group_focus_next(KeyHolder::group_with_keys());
    EXPECT_EQ(word_on(focused_by_keys()), "Delete");
    app.press_enter();
    EXPECT_EQ(question.heard, " 2 0");
    EXPECT_TRUE(app.is_the_encoder_here());
    EXPECT_TRUE(focused_by_keys() == app.button);
}

TEST(message_is_answered_with_its_last_button_when_the_person_goes_back)
{
    AppBelow app;
    Question question;
    question.ask();
    go_back();
    question.tell();
    go_back();
    EXPECT_EQ(question.heard, " 2 0");
}

TEST(message_can_get_another_text_while_it_is_open)
{
    AppBelow app;
    Question question;
    question.box.change_text("Nobody asks yet");
    EXPECT_EQ(messages_open(), 0u);
    question.ask();
    lv_group_focus_next(KeyHolder::group_with_keys());
    question.box.change_text("It is gone already");
    EXPECT_TRUE(find_text(lv_layer_top(), "It is gone already") != nullptr);
    EXPECT_TRUE(find_text(lv_layer_top(), "Delete this file?") == nullptr);
    EXPECT_TRUE(find_text(lv_layer_top(), "Question") != nullptr);
    EXPECT_EQ(word_on(focused_by_keys()), "Delete");
    app.press_enter();
    EXPECT_EQ(question.heard, " 0");
}

static void tap_the_text(AppBelow &app, const char *text)
{
    app.screen.run(50);
    app.tap(find_text(lv_layer_top(), text));
    app.screen.run(50);
}

TEST(message_with_one_button_is_answered_with_a_tap_anywhere)
{
    AppBelow app;
    Question question;
    question.tell();
    tap_the_text(app, "Connect to Wi-Fi first");
    EXPECT_EQ(question.heard, " 0");
    question.tell();
    tap_the_text(app, "Offline");
    EXPECT_EQ(question.heard, " 0 0");
}

TEST(message_with_a_choice_wants_a_button)
{
    AppBelow app;
    Question question;
    question.ask();
    tap_the_text(app, "Delete this file?");
    EXPECT_TRUE(question.box.is_open());
    EXPECT_EQ(question.heard, "");
}

TEST(message_that_is_closed_or_replaced_has_no_answer)
{
    AppBelow app;
    Question question;
    question.ask();
    question.tell();
    app.screen.run(50);
    EXPECT_EQ(messages_open(), 1u);
    EXPECT_TRUE(find_text(lv_layer_top(), "Offline") != nullptr);
    question.box.close();
    question.box.close();
    EXPECT_EQ(messages_open(), 0u);
    EXPECT_FALSE(question.box.is_open());
    EXPECT_EQ(question.heard, "");
    EXPECT_TRUE(focused_by_keys() == app.button);
}

/* An alarm comes while the encoder is held on a row: lifting it answers nothing. */
TEST(message_is_not_answered_by_a_press_from_before)
{
    AppBelow app;
    Question question;
    for (ScriptedInput *input : { &app.screen.encoder, &app.screen.keyboard }) {
        app.screen.press(*input);
        question.tell();
        app.screen.run(50);
        app.screen.lift(*input);
        EXPECT_TRUE(question.box.is_open());
        app.screen.press(*input);
        app.screen.lift(*input);
        EXPECT_FALSE(question.box.is_open());
    }
    EXPECT_EQ(question.heard, " 0 0");
}

TEST(message_without_a_listener_just_goes)
{
    AppBelow app;
    MessageBox box;
    box.open("Offline", "Connect to Wi-Fi first", { "OK" });
    app.press_enter();
    EXPECT_FALSE(box.is_open());
    EXPECT_EQ(messages_open(), 0u);
}

TEST(message_with_a_long_text_scrolls_it_with_the_finger)
{
    AppBelow app;
    std::string text;
    for (int i = 0; i < 60; i++) text += "a line of the text\n";
    MessageBox box;
    box.open("Long", text.c_str(), { "Yes", "No" });
    app.screen.run(100);
    lv_area_t before, after;
    lv_obj_t *const label = find_text(lv_layer_top(), text.c_str());
    lv_obj_get_coords(label, &before);
    app.screen.press(app.screen.finger, 200, 200);
    app.screen.slide(app.screen.finger, 0, -150, 200);
    app.screen.lift(app.screen.finger);
    app.screen.run(500);
    lv_obj_get_coords(label, &after);
    EXPECT_TRUE(after.y1 < before.y1 - 50);
    EXPECT_TRUE(box.is_open());
}
#endif /* LVGL_HOST_TEST */
