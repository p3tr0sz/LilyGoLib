#if defined(LVGL_HOST_TEST)
/**
 * @file  key_holder_test.cpp
 * @brief Who has the encoder and the keys while messages, pages of the app and the shell come and go in any order.
 */
#include "message_over_app.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/sub_page.h"

static void add_button(lv_obj_t *content) { lv_button_create(content); }

/* An app that opens a page by itself, from a timer. */
TEST(page_that_opens_under_a_message_leaves_it_the_encoder)
{
    AppBelow app;
    SubPage page;
    Question question;
    question.tell();
    lv_obj_t *const ok = focused_by_keys();
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(focused_by_keys() == ok);
    app.press_enter();
    EXPECT_EQ(question.heard, " 0");
    EXPECT_TRUE(app.is_the_encoder_here());
    EXPECT_TRUE(focused_by_keys() && ui_page_of(focused_by_keys()) == ui_page_of(page.content()));
    page.close();
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(focused_by_keys() == app.button);
}

TEST(page_that_opens_and_closes_under_a_message_gives_the_focus_back_to_the_app)
{
    AppBelow app;
    SubPage page;
    Question question;
    question.tell();
    lv_obj_t *const ok = focused_by_keys();
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    page.close();
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(focused_by_keys() == ok);
    question.box.close();
    EXPECT_TRUE(focused_by_keys() == app.button);
}

TEST(message_over_an_open_page_gives_the_focus_back_to_that)
{
    AppBelow app;
    SubPage page;
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    lv_obj_t *const on_page = focused_by_keys();
    Question question;
    question.tell();
    page.close();
    app.screen.run(SLIDE_MS);
    question.box.close();
    EXPECT_TRUE(on_page && focused_by_keys() == app.button);
}

TEST(two_messages_have_the_encoder_one_after_the_other)
{
    AppBelow app;
    Question lower, upper;
    lower.ask();
    lv_obj_t *const cancel = focused_by_keys();
    upper.tell();
    app.press_enter();
    EXPECT_EQ(upper.heard, " 0");
    EXPECT_TRUE(focused_by_keys() == cancel);
    app.press_enter();
    EXPECT_EQ(lower.heard, " 2");
    EXPECT_TRUE(app.is_the_encoder_here());
    EXPECT_TRUE(focused_by_keys() == app.button);
}

TEST(lower_one_of_two_messages_may_go_first)
{
    AppBelow app;
    Question lower, upper;
    lower.ask();
    upper.tell();
    lv_obj_t *const ok = focused_by_keys();
    lower.box.close();
    EXPECT_TRUE(focused_by_keys() == ok);
    upper.box.close();
    EXPECT_TRUE(app.is_the_encoder_here());
    EXPECT_TRUE(focused_by_keys() == app.button);
}

/* An app is opened or closed under a message of the shell. */
TEST(encoder_goes_to_the_group_that_is_the_default_one_when_the_message_goes)
{
    AppBelow app;
    lv_group_t *const launcher = lv_group_create();
    lv_obj_t *const icon = lv_button_create(lv_screen_active());
    lv_group_add_obj(launcher, icon);
    Question question;
    question.tell();
    lv_obj_t *const ok = focused_by_keys();
    ui_set_default_group(launcher);
    EXPECT_TRUE(focused_by_keys() == ok);
    question.box.close();
    EXPECT_TRUE(lv_group_get_default() == launcher && focused_by_keys() == icon);
    ui_set_default_group(app.screen.group);
    EXPECT_TRUE(app.is_the_encoder_here());
    lv_obj_delete(icon);
    lv_group_delete(launcher);
}

TEST(message_leaves_the_default_group_to_the_app)
{
    AppBelow app;
    Question question;
    question.tell();
    EXPECT_TRUE(lv_group_get_default() == app.screen.group);
    lv_obj_t *const row = lv_button_create(app.content);
    EXPECT_TRUE(lv_obj_get_group(row) == app.screen.group);
    question.box.close();
    lv_obj_delete(row);
}

/* LVGL reads both at once, and goes on with the turn after the click. */
TEST(encoder_may_be_turned_while_its_click_closes_the_message)
{
    AppBelow app;
    Question question;
    question.tell();
    app.screen.press(app.screen.encoder);
    app.screen.encoder.turned = 1;
    app.screen.lift(app.screen.encoder);
    EXPECT_EQ(question.heard, " 0");
    EXPECT_TRUE(app.is_the_encoder_here());
}
#endif /* LVGL_HOST_TEST */
