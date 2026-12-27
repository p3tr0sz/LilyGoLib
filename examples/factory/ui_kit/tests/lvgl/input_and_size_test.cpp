#if defined(LVGL_HOST_TEST)
/**
 * @file  input_and_size_test.cpp
 * @brief Whether something is pressed, by a finger, the encoder or a key, the end of that, and which screens count as small.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/pressed.h"
#include "ui_kit/screen_size.h"

#include <initializer_list>

static void expect_pressed_until_lifted(ScriptedInput &input)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    EXPECT_FALSE(ui_is_something_pressed());
    screen.press(input, 5, 5);
    EXPECT_TRUE(ui_is_something_pressed());
    screen.lift(input);
    EXPECT_FALSE(ui_is_something_pressed());
}

TEST(finger_on_the_screen_is_something_pressed) { expect_pressed_until_lifted(ScriptedScreen::get().finger); }
TEST(encoder_held_is_something_pressed) { expect_pressed_until_lifted(ScriptedScreen::get().encoder); }
TEST(key_held_is_something_pressed) { expect_pressed_until_lifted(ScriptedScreen::get().keyboard); }

/* Without a widget that takes the finger over, as the cover of a dark display does. */
TEST(finger_that_was_let_go_of_does_nothing_until_it_is_lifted)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    static int touches, taps;
    lv_obj_t *button = lv_button_create(lv_screen_active());
    lv_obj_set_pos(button, 0, 0);
    for (lv_event_code_t code : { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_LONG_PRESSED, LV_EVENT_RELEASED }) {
        lv_obj_add_event_cb(button, [](lv_event_t *) { touches++; }, code, nullptr);
    }
    lv_obj_add_event_cb(button, [](lv_event_t *) { taps++; }, LV_EVENT_CLICKED, nullptr);
    screen.run(50);                             /* it has its size with the next frame */
    screen.press(screen.finger, 5, 5);
    ui_let_go_of_fingers();
    touches = taps = 0;
    screen.run(500);
    screen.lift(screen.finger);
    EXPECT_EQ(touches, 0);
    EXPECT_EQ(taps, 0);
    screen.press(screen.finger, 5, 5);
    screen.lift(screen.finger);
    EXPECT_EQ(taps, 1);
    lv_obj_delete(button);
}

/* Puts the size back, because all tests use the same screen. */
struct ScreenOfSize {
    const int32_t width = lv_display_get_horizontal_resolution(nullptr);
    const int32_t height = lv_display_get_vertical_resolution(nullptr);

    ScreenOfSize(int32_t new_width, int32_t new_height)
    {
        lv_display_set_resolution(nullptr, new_width, new_height);
    }
    ~ScreenOfSize() { lv_display_set_resolution(nullptr, width, height); }
};

static bool is_small(int32_t width, int32_t height)
{
    ScriptedScreen::get();
    const ScreenOfSize size(width, height);
    return ui_is_small_screen();
}

TEST(screens_of_the_boards_are_small_or_not)
{
    EXPECT_FALSE(is_small(410, 502));   /* T-Watch Ultra */
    EXPECT_TRUE(is_small(240, 240));    /* T-Watch S3 */
    EXPECT_TRUE(is_small(480, 222));    /* T-LoRa Pager */
    EXPECT_FALSE(is_small(241, 241));
    EXPECT_TRUE(is_small(240, 502));
}
#endif /* LVGL_HOST_TEST */
