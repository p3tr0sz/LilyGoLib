#if defined(LVGL_HOST_TEST)
/**
 * @file  message_without_memory_test.cpp
 * @brief MessageBox when memory is refused, for LVGL with any amount left and for `new` at any piece: either the message
 *        is there, or nothing is left of it, the person is told and the encoder is where it was.
 */
#include "core/memory/tests/allocation_control.h"
#include "message_over_app.h"
#include "tools/host_test.h"
#include "ui_kit/click_soon.h"

static bool is_person_told() { return find_text(lv_layer_top(), "Not enough memory") != nullptr; }

static const char *const LONG_TEXT =
    "Connect and power an external module on the pins to use this test. No module was found at its address. Check the "
    "wiring, the power and the ground, and whether the module is the right one, before you open this app again.";

static bool open_long(MessageBox &box) { return box.open("Not detected", LONG_TEXT, { "Try again", "Help", "Close" }); }

TEST(message_never_lets_lvgl_run_out_whatever_is_left)
{
    AppBelow app;
    MessageBox box;
    bool was_opened = false, was_refused = false;
    for (size_t left = 0; left <= 2 * UI_ROOM_FOR_MESSAGE; left += UI_ROOM_FOR_MESSAGE / 32) {
        LvglShortage shortage;
        shortage.allow(left);
        const bool is_open = open_long(box);
        app.screen.run(50);
        EXPECT_EQ(is_open, box.is_open());
        EXPECT_EQ(is_open, !app.is_the_encoder_here());
        EXPECT_EQ(shortage.refused(), 0);
        EXPECT_TRUE(shortage.most_held() <= UI_ROOM_FOR_MESSAGE);
        (is_open ? was_opened : was_refused) = true;
        box.close();
        app.screen.run(2000);
    }
    EXPECT_TRUE(was_opened && was_refused);
}

TEST(message_leaves_nothing_whenever_new_gets_no_memory)
{
    AppBelow app;
    MessageBox box;
    size_t enough = 0;
    for (; enough < 100; enough++) {
        const size_t before = lvgl_blocks();
        bool is_open;
        {
            const NoMemory after(enough);
            is_open = open_long(box);
        }
        EXPECT_EQ(is_open, box.is_open());
        if (is_open) break;
        EXPECT_TRUE(is_person_told());
        EXPECT_TRUE(focused_by_keys() == app.button);
        app.screen.run(3000);
        EXPECT_EQ(messages_open(), 0u);
        EXPECT_TRUE(lvgl_blocks() <= before);
    }
    EXPECT_TRUE(enough > 0 && enough < 100);
}

TEST(message_stays_when_there_is_no_memory_for_the_next_one)
{
    AppBelow app;
    Question question;
    question.ask();
    {
        LvglShortage none;
        EXPECT_FALSE(question.tell());
    }
    EXPECT_TRUE(question.box.is_open());
    app.press_enter();
    EXPECT_EQ(question.heard, " 2");
    EXPECT_TRUE(focused_by_keys() == app.button);
}

/* A refused tap beside the button may be tapped again. */
TEST(message_without_memory_for_a_tap_beside_it_stays)
{
    AppBelow app;
    Question question;
    question.tell();
    lv_obj_t *const area = lv_obj_get_parent(find_text(lv_layer_top(), "Connect to Wi-Fi first"));
    {
        LvglShortage none;
        lv_obj_send_event(area, LV_EVENT_CLICKED, nullptr);
        EXPECT_EQ(none.refused(), 0);
    }
    app.screen.run(50);
    EXPECT_TRUE(question.box.is_open());
    lv_obj_send_event(area, LV_EVENT_CLICKED, nullptr);
    app.screen.run(50);
    EXPECT_EQ(question.heard, " 0");
}

TEST(messages_leave_nothing_behind)
{
    AppBelow app;
    LeftBehind before = LeftBehind::now();
    for (int round = 0; round < 10; round++) {
        Question question;
        question.ask();
        app.press_enter();
        question.tell();
        app.screen.run(50);
        app.tap(button_with("OK"));
        question.ask();
        question.box.close();
        const LeftBehind after = LeftBehind::now();
        if (round == 0) before.blocks = after.blocks;
        EXPECT_EQ(after.widgets, before.widgets);
        EXPECT_EQ(after.timers, before.timers);
        EXPECT_TRUE(after.blocks <= before.blocks);
    }
}

/* LVGL is not asked for what it does not have: the person taps again later. */
TEST(late_click_asks_whether_there_is_memory_for_its_timer)
{
    AppBelow app;
    Question question;
    question.tell();
    {
        LvglShortage shortage;
        shortage.allow(900);
        ui_click_soon(button_with("OK"));
        EXPECT_EQ(shortage.refused(), 0);
    }
    app.screen.run(100);
    EXPECT_TRUE(question.box.is_open());
    ui_click_soon(button_with("OK"));
    app.screen.run(100);
    EXPECT_EQ(question.heard, " 0");
}
#endif /* LVGL_HOST_TEST */
