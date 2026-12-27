#if defined(LVGL_HOST_TEST)
/**
 * @file  lit_while_shown_test.cpp
 * @brief With LVGL's own events: every way in which a widget that keeps the display lit goes, and gives it back.
 */
#include "nosy_app.h"

#include "services/display/display.h"
#include "shell/lit_while_shown.h"
#include "ui_kit/tests/lvgl/message_over_app.h"

TEST(lit_while_shown_ends_with_the_widget_or_with_what_it_lies_on)
{
    for (const bool parent_goes : { false, true }) {
        LvglStage stage;
        lv_obj_t *page = lv_obj_create(stage.tile);
        lv_obj_t *widget = lv_obj_create(page);
        keep_display_lit_while_shown(widget);
        stage.screen.run(1000);
        EXPECT_FALSE(display_may_go_dark());
        lv_obj_delete(parent_goes ? page : widget);
        EXPECT_TRUE(display_may_go_dark());
    }
}

/* As the question of the NFC reader: each of its buttons closes it, and so does the way back. */
TEST(lit_while_shown_ends_with_every_answer_to_a_question)
{
    for (const char *answer : { "Connect", "Close" }) {
        AppBelow app;
        static const char *const BUTTONS[] = { "Connect", "Close" };
        lv_obj_t *box = ui_show_message("NFC WiFi", "Connect to \"Home\"?", BUTTONS, 2);
        keep_display_lit_while_shown(box);
        for (size_t i = 0; i < 2; i++) {
            lv_obj_add_event_cb(ui_message_button(box, i), [](lv_event_t *event) {
                lv_msgbox_close(static_cast<lv_obj_t *>(lv_event_get_user_data(event)));
            }, LV_EVENT_CLICKED, box);
        }
        KeyHolder::end_held_press();
        app.screen.run(50);
        EXPECT_FALSE(display_may_go_dark());
        app.tap(button_with(answer));
        app.screen.run(50);
        EXPECT_EQ(messages_open(), 0u);
        EXPECT_TRUE(display_may_go_dark());
    }
}

TEST(lit_while_shown_of_two_ends_with_the_last_one)
{
    LvglStage stage;
    lv_obj_t *page = lv_obj_create(stage.tile), *message = lv_obj_create(lv_layer_top());
    keep_display_lit_while_shown(page);
    keep_display_lit_while_shown(message);
    lv_obj_delete(page);
    EXPECT_FALSE(display_may_go_dark());
    lv_obj_delete(message);
    EXPECT_TRUE(display_may_go_dark());
}

TEST(lit_while_shown_without_memory_changes_nothing)
{
    LvglStage stage;
    lv_obj_t *widget = lv_obj_create(stage.tile);
    {
        const LvglShortage shortage;
        keep_display_lit_while_shown(widget);
    }
    EXPECT_TRUE(display_may_go_dark());
    lv_obj_delete(widget);
    EXPECT_TRUE(display_may_go_dark());
}
#endif /* LVGL_HOST_TEST */
