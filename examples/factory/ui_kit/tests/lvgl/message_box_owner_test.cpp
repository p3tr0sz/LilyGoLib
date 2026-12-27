#if defined(LVGL_HOST_TEST)
/**
 * @file  message_box_owner_test.cpp
 * @brief MessageBox when its owner goes, asks again or has no memory in the answer, and when the app closes under it.
 */
#include "message_over_app.h"
#include "tools/host_test.h"

#include <functional>
#include <new>

typedef std::function<void(AppBelow &app)> Answer;

/* Each brings LVGL to click the button in the middle of another kind of work. */
static const Answer WAYS[] = {
    [](AppBelow &app) { app.tap(button_with("OK")); },
    [](AppBelow &app) { app.press_enter(); },
    [](AppBelow &app) {
        app.screen.press(app.screen.keyboard);
        app.screen.lift(app.screen.keyboard);
    },
    [](AppBelow &) { go_back(); },
    [](AppBelow &app) {
        app.tap(find_text(lv_layer_top(), "text"));
        app.screen.run(50);
    },
};

TEST(message_may_destroy_its_owner_with_the_answer)
{
    AppBelow app;
    for (const Answer &answer : WAYS) {
        std::unique_ptr<MessageBox> box;
        box = std::make_unique<MessageBox>([&](size_t) { box.reset(); });
        box->open("title", "text", { "OK" });
        app.screen.run(50);
        answer(app);
        EXPECT_TRUE(!box);
        EXPECT_EQ(messages_open(), 0u);
        EXPECT_TRUE(focused_by_keys() == app.button);
    }
}

TEST(message_may_be_followed_by_the_next_one_in_the_answer)
{
    AppBelow app;
    for (const Answer &answer : WAYS) {
        int answers = 0;
        MessageBox box([&](size_t) {
            if (++answers == 1) box.open("title", "second", { "OK" });
        });
        box.open("title", "text", { "OK" });
        app.screen.run(50);
        answer(app);
        app.screen.run(50);
        EXPECT_TRUE(box.is_open() && find_text(lv_layer_top(), "second"));
        EXPECT_EQ(answers, 1);
        app.press_enter();
        EXPECT_EQ(answers, 2);
        EXPECT_FALSE(box.is_open());
    }
}

TEST(message_whose_owner_has_no_memory_tells_the_person)
{
    AppBelow app;
    MessageBox box([](size_t) { throw std::bad_alloc(); });
    box.open("title", "text", { "OK" });
    app.press_enter();
    EXPECT_FALSE(box.is_open());
    EXPECT_TRUE(find_text(lv_layer_top(), "Not enough memory") != nullptr);
}

/* The answer closes the app, as "no sensor" does. */
TEST(message_may_close_the_app_with_the_answer)
{
    for (const Answer &answer : WAYS) {
        AppBelow app;
        auto box = std::make_unique<MessageBox>();
        box = std::make_unique<MessageBox>([&](size_t) { app.close([&] { box.reset(); }); });
        box->open("title", "text", { "OK" });
        app.screen.run(50);
        answer(app);
        EXPECT_TRUE(!box);
        EXPECT_EQ(messages_open(), 0u);
        ui_set_default_group(app.screen.group);
    }
}

TEST(message_goes_with_its_app)
{
    AppBelow app;
    auto question = std::make_unique<Question>();
    question->ask();
    lv_group_t *const launcher = lv_group_create();
    app.close([&] { question.reset(); });
    EXPECT_EQ(messages_open(), 0u);
    ui_set_default_group(launcher);
    EXPECT_TRUE(lv_indev_get_group(app.screen.encoder.device) == launcher);
    ui_set_default_group(app.screen.group);
    lv_group_delete(launcher);
}

/* A tap beside the button clicks it a moment later. */
TEST(message_that_goes_before_the_tap_beside_it_counts_has_no_answer)
{
    AppBelow app;
    Question question;
    question.tell();
    app.screen.run(50);
    lv_obj_t *const text = lv_obj_get_parent(find_text(lv_layer_top(), "Connect to Wi-Fi first"));
    lv_obj_send_event(text, LV_EVENT_CLICKED, nullptr);
    lv_obj_send_event(text, LV_EVENT_CLICKED, nullptr);
    question.box.close();
    app.screen.run(50);
    EXPECT_EQ(question.heard, "");
    question.tell();
    lv_obj_t *const again = lv_obj_get_parent(find_text(lv_layer_top(), "Connect to Wi-Fi first"));
    lv_obj_send_event(again, LV_EVENT_CLICKED, nullptr);
    lv_obj_send_event(again, LV_EVENT_CLICKED, nullptr);
    app.screen.run(50);
    EXPECT_EQ(question.heard, " 0");
}

TEST(message_that_somebody_else_deletes_is_closed)
{
    AppBelow app;
    Question question;
    question.ask();
    lv_obj_clean(lv_layer_top());
    EXPECT_FALSE(question.box.is_open());
    EXPECT_TRUE(focused_by_keys() == app.button);
    EXPECT_TRUE(question.tell());
}

/* What the answer has captured is there until it returns. */
TEST(answer_may_go_on_after_it_destroyed_its_message)
{
    AppBelow app;
    std::string after;
    std::unique_ptr<MessageBox> box;
    const std::string captured(60, 'c');
    box = std::make_unique<MessageBox>([&after, &box, captured](size_t) {
        box.reset();
        after = captured;
    });
    box->open("title", "text", { "OK" });
    app.press_enter();
    EXPECT_EQ(after, captured);
}
#endif /* LVGL_HOST_TEST */
