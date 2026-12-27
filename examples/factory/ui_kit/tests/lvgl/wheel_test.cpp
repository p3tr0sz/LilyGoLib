#if defined(LVGL_HOST_TEST)
/**
 * @file  wheel_test.cpp
 * @brief A wheel: what is on it, which value it says it has, and how it is turned.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/screen_size.h"
#include "ui_kit/wheel.h"

static int32_t value_of(const AppPage &app, const Wheel &wheel) { return ui_wheel_value(ui_create_wheel(app.content, wheel)); }

TEST(wheel_numbers_have_two_digits_at_least)
{
    EXPECT_EQ(ui_wheel_numbers(0, 3), "00\n01\n02");
    EXPECT_EQ(ui_wheel_numbers(9, 2), "09\n10");
    EXPECT_EQ(ui_wheel_numbers(2024, 2), "2024\n2025");
    EXPECT_EQ(ui_wheel_numbers(5, 1), "05");
    EXPECT_EQ(ui_wheel_numbers(5, 0), "");
}

TEST(wheel_has_the_value_of_its_number_and_the_place_of_its_word)
{
    AppPage app;
    EXPECT_EQ(value_of(app, Wheel::of_numbers(0, 24, 7, 130)), 7);
    EXPECT_EQ(value_of(app, Wheel::of_numbers(1, 31, 31, 104)), 31);
    EXPECT_EQ(value_of(app, Wheel::of_numbers(2024, 12, 2026, 140, WheelEnds::Apart)), 2026);
    EXPECT_EQ(value_of(app, Wheel::of_words("Jan\nFeb\nMar", 2, 120)), 2);
}

TEST(wheel_shows_the_nearest_of_a_value_that_is_not_on_it)
{
    AppPage app;
    for (const WheelEnds ends : { WheelEnds::Joined, WheelEnds::Apart }) {
        EXPECT_EQ(value_of(app, Wheel::of_numbers(1, 31, 0, 104, ends)), 1);
        EXPECT_EQ(value_of(app, Wheel::of_numbers(1, 31, 99, 104, ends)), 31);
        EXPECT_EQ(value_of(app, Wheel::of_words("Jan\nFeb\nMar", -5, 120, ends)), 0);
        EXPECT_EQ(value_of(app, Wheel::of_words("Jan\nFeb\nMar", 3, 120, ends)), 2);
    }
}

/* Keys act on a wheel that is being edited, one step each. */
static int32_t after_keys(AppPage &app, const Wheel &wheel, uint32_t key, int times)
{
    lv_obj_t *const roller = ui_create_wheel(app.content, wheel);
    lv_group_focus_obj(roller);
    lv_group_set_editing(app.screen.group, true);
    for (int i = 0; i < times; i++) lv_group_send_data(app.screen.group, key);
    app.screen.run(500);
    const int32_t value = ui_wheel_value(roller);
    lv_obj_delete(roller);
    return value;
}

TEST(wheel_goes_on_from_the_last_to_the_first_when_its_ends_are_joined)
{
    AppPage app;
    EXPECT_EQ(after_keys(app, Wheel::of_numbers(0, 60, 58, 130), LV_KEY_RIGHT, 3), 1);
    EXPECT_EQ(after_keys(app, Wheel::of_numbers(0, 60, 1, 130), LV_KEY_LEFT, 3), 58);
    EXPECT_EQ(after_keys(app, Wheel::of_numbers(2024, 3, 2025, 130, WheelEnds::Apart), LV_KEY_RIGHT, 3), 2026);
}

TEST(wheel_is_narrower_and_lower_on_a_small_screen)
{
    AppPage app;
    const int32_t width = lv_display_get_horizontal_resolution(nullptr);
    const int32_t height = lv_display_get_vertical_resolution(nullptr);
    lv_obj_t *const large = ui_create_wheel(app.content, Wheel::of_numbers(0, 24, 0, 130));
    lv_display_set_resolution(nullptr, 240, 240);
    lv_obj_t *const small = ui_create_wheel(app.content, Wheel::of_numbers(0, 24, 0, 130));
    app.screen.run(50);
    EXPECT_TRUE(lv_obj_get_width(small) < lv_obj_get_width(large));
    EXPECT_TRUE(lv_obj_get_height(small) < lv_obj_get_height(large));
    lv_display_set_resolution(nullptr, width, height);
}

/* With fingers only: a touched wheel gets no focus, whose frame would stay on it. */
TEST(wheel_is_in_no_group_where_there_are_no_keys)
{
    AppPage app;
    ScriptedInput *const keys[] = { &app.screen.encoder, &app.screen.keyboard };
    for (ScriptedInput *input : keys) lv_indev_set_group(input->device, nullptr);
    EXPECT_TRUE(lv_obj_get_group(ui_create_wheel(app.content, Wheel::of_numbers(0, 24, 7, 130))) == nullptr);
    for (ScriptedInput *input : keys) lv_indev_set_group(input->device, app.screen.group);
    EXPECT_TRUE(lv_obj_get_group(ui_create_wheel(app.content, Wheel::of_numbers(0, 24, 7, 130))) == app.screen.group);
}
#endif /* LVGL_HOST_TEST */
