#if defined(LVGL_HOST_TEST)
/**
 * @file  dark_screen_test.cpp
 * @brief With LVGL's own events: what a finger and a key do while the display is dark and when it is lit, and what is on
 *        the display at that moment.
 */
#include "dark_watch.h"

#include "ui_kit/tests/lvgl/message_over_app.h"

namespace {

constexpr lv_point_t ON_THE_APP = { 200, 300 }, ON_THE_ICON = { 100, 100 };

/* What is on the display is what it looks like from now on, and nothing takes the touches any more. */
void expect_lit_with(const char *how, const char *app_said, const char *on_top)
{
    EXPECT_EQ(s_backlight.told, how);
    EXPECT_EQ(s_backlight.level, LIT_LEVEL);
    EXPECT_EQ(s_backlight.app_said, app_said);
    EXPECT_EQ(s_backlight.on_top, on_top);
    EXPECT_EQ(s_backlight.frames_drawn_late, 0);
    EXPECT_FALSE(s_backlight.was_covered);
    EXPECT_FALSE(is_covered());
}

struct Message {
    int answers = 0;
    MessageBox box{ [this](size_t) { answers++; } };

    void open() { box.open("Offline", "Connect to Wi-Fi first", { "OK" }); }
};

lv_point_t middle_of_ok() { return middle_of(button_with("OK")); }

}   // namespace

TEST(dark_screen_touch_lights_the_app_and_presses_nothing)
{
    DarkWatch watch;
    watch.open_app();
    watch.go_dark();
    EXPECT_STREQ(lv_label_get_text(s_lamp_label), "dark");
    watch.poll();
    EXPECT_EQ(s_backlight.level, 0);
    watch.tap_shortly(ON_THE_APP);
    EXPECT_EQ(s_backlight.level, 0);            /* nothing but the shell's look lights it */
    watch.poll();
    expect_lit_with("fade in", "lit again", "");
    EXPECT_EQ(s_lamp_taps, 0);
    watch.tap_shortly(ON_THE_APP);
    EXPECT_EQ(s_lamp_taps, 1);
}

TEST(dark_screen_touch_that_goes_on_after_the_light_presses_nothing_either)
{
    DarkWatch watch;
    watch.open_app();
    watch.go_dark();
    watch.put_finger_on(ON_THE_APP);
    watch.poll();
    watch.stage.screen.slide(watch.stage.screen.finger, -80, 0, 300);
    watch.stage.screen.run(2000);
    watch.lift_finger();
    EXPECT_EQ(s_lamp_taps, 0);
    watch.tap_shortly(ON_THE_APP);
    EXPECT_EQ(s_lamp_taps, 1);
}

/* The desktop switches the display off while somebody holds a button. */
TEST(dark_screen_finger_that_is_down_when_it_goes_dark_presses_nothing_more)
{
    DarkWatch watch;
    watch.open_app();
    watch.put_finger_on(ON_THE_APP);
    watch.go_dark();
    watch.lift_finger();
    EXPECT_EQ(s_lamp_taps, 0);
    watch.poll();                               /* it was still down when the display was dark */
    expect_lit_with("fade in", "lit again", "");
}

TEST(dark_screen_finger_that_slides_onto_an_icon_after_the_light_does_not_open_it)
{
    DarkWatch watch;
    watch.go_dark();
    watch.put_finger_on(ON_THE_APP);
    watch.poll();
    watch.stage.screen.slide(watch.stage.screen.finger, ON_THE_ICON.x - ON_THE_APP.x, ON_THE_ICON.y - ON_THE_APP.y, 200);
    watch.lift_finger();
    EXPECT_EQ(watch.stage.icon_taps, 0);
}

/* For LVGL the finger and the pointer of the desktop are two devices. */
TEST(dark_screen_second_pointer_that_was_down_before_presses_nothing)
{
    DarkWatch watch;
    watch.open_app();
    static bool is_down;
    is_down = true;
    lv_indev_t *pointer = lv_indev_create();
    lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(pointer, [](lv_indev_t *, lv_indev_data_t *data) {
        data->point = ON_THE_APP;
        data->state = is_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    });
    watch.stage.screen.run(60);
    watch.go_dark();
    watch.put_finger_on(ON_THE_APP);
    watch.poll();
    is_down = false;
    watch.stage.screen.run(60);
    watch.lift_finger();
    EXPECT_EQ(s_lamp_taps, 0);
    lv_indev_delete(pointer);
}

TEST(dark_screen_short_tap_on_the_dark_face_opens_nothing)
{
    DarkWatch watch;
    watch.go_dark();
    watch.tap_shortly(ON_THE_ICON);
    EXPECT_EQ(watch.stage.icon_taps, 0);
    watch.poll();
    expect_lit_with("fade in", "", "");
    EXPECT_EQ(watch.stage.icon_taps, 0);
    watch.tap_shortly(ON_THE_ICON);
    EXPECT_EQ(watch.stage.icon_taps, 1);
}

TEST(dark_screen_encoder_and_keys_light_it_and_press_nothing)
{
    for (ScriptedInput ScriptedScreen::*input : { &ScriptedScreen::encoder, &ScriptedScreen::keyboard }) {
        DarkWatch watch;
        watch.go_dark();
        watch.press_key(watch.stage.screen.*input);
        EXPECT_EQ(watch.stage.icon_taps, 0);
        watch.poll();
        expect_lit_with("fade in", "", "");
        watch.press_key(watch.stage.screen.*input);
        EXPECT_EQ(watch.stage.icon_taps, 1);
    }
}

TEST(dark_screen_key_that_goes_on_after_the_light_presses_nothing)
{
    DarkWatch watch;
    watch.go_dark();
    watch.stage.screen.press(watch.stage.screen.keyboard);
    watch.poll();
    EXPECT_EQ(s_backlight.level, LIT_LEVEL);
    watch.stage.screen.run(300);
    watch.stage.screen.lift(watch.stage.screen.keyboard);
    EXPECT_EQ(watch.stage.icon_taps, 0);
}

TEST(dark_screen_key_that_is_down_when_it_goes_dark_presses_nothing_more)
{
    for (ScriptedInput ScriptedScreen::*input : { &ScriptedScreen::encoder, &ScriptedScreen::keyboard }) {
        DarkWatch watch;
        int long_presses = 0;
        lv_obj_add_event_cb(watch.stage.launcher_icon, [](lv_event_t *event) {
            ++*static_cast<int *>(lv_event_get_user_data(event));
        }, LV_EVENT_LONG_PRESSED, &long_presses);
        watch.stage.screen.press(watch.stage.screen.*input);
        watch.go_dark();
        watch.stage.screen.run(1000);
        watch.stage.screen.lift(watch.stage.screen.*input);
        EXPECT_EQ(watch.stage.icon_taps, 0);
        EXPECT_EQ(long_presses, 0);
        EXPECT_FALSE(lv_obj_has_state(watch.stage.launcher_icon, LV_STATE_PRESSED));
        lv_obj_remove_event_cb_with_user_data(watch.stage.launcher_icon, nullptr, &long_presses);
    }
}

TEST(dark_screen_encoder_that_is_turned_lights_it_and_moves_no_focus)
{
    DarkWatch watch;
    lv_obj_t *other = lv_button_create(watch.stage.tile);
    lv_group_focus_obj(watch.stage.launcher_icon);
    watch.go_dark();
    watch.stage.screen.encoder.turned = 1;
    watch.stage.screen.run(50);
    watch.poll();
    EXPECT_EQ(s_backlight.level, LIT_LEVEL);
    EXPECT_EQ(lv_group_get_focused(watch.stage.launcher_group), watch.stage.launcher_icon);
    lv_obj_delete(other);
}

TEST(dark_screen_message_lights_it_and_is_not_answered_unseen)
{
    DarkWatch watch;
    watch.open_app();
    watch.go_dark();
    Message message;
    message.open();
    watch.tap_shortly(middle_of_ok());
    EXPECT_EQ(message.answers, 0);
    watch.poll();
    expect_lit_with("set level", "lit again", "Offline|Connect to Wi-Fi first|OK|");
    watch.tap_shortly(middle_of_ok());
    EXPECT_EQ(message.answers, 1);
    EXPECT_EQ(s_lamp_taps, 0);
}

/* What lights it may be no touch at all: the desktop, or an alarm. */
TEST(dark_screen_light_starts_the_timeout_again)
{
    DarkWatch watch;
    watch.go_dark();
    watch.stage.screen.run(3000);
    EXPECT_TRUE(lv_display_get_inactive_time(nullptr) >= 3000);
    watch.display.light_now();
    EXPECT_TRUE(lv_display_get_inactive_time(nullptr) < 100);
}

TEST(dark_screen_that_rings_shows_the_page_before_the_light_comes_on)
{
    DarkWatch watch;
    watch.open_app();
    watch.countdown().start(1);
    watch.go_dark();
    watch.run(1000);
    const std::string page = watch.shown();
    EXPECT_TRUE(page != "");
    expect_lit_with("set level", "lit again", page.c_str());
    watch.tap("Stop");
    EXPECT_EQ(watch.shown(), "");
    EXPECT_EQ(s_lamp_taps, 0);
}

TEST(dark_screen_rings_and_is_not_answered_by_the_finger_that_was_there_before)
{
    DarkWatch watch;
    watch.countdown().start(1);
    watch.go_dark();
    watch.put_finger_on(lv_point_t{ 205, 430 });        /* where "Stop" will be */
    watch.run(1500);
    EXPECT_TRUE(watch.shown() != "");
    watch.lift_finger();
    EXPECT_TRUE(watch.shown() != "");
}

/* AppHost closes it once its call has returned. */
TEST(dark_screen_app_that_closes_when_it_is_told_leaves_a_lit_launcher)
{
    DarkWatch watch;
    watch.open_app();
    s_lamp.on_lit = [](AppCloser &closer) { closer.close(); };
    watch.go_dark();
    watch.tap_shortly(ON_THE_APP);
    watch.poll();
    expect_lit_with("fade in", "lit again", "");
    watch.stage.screen.run(200);
    EXPECT_TRUE(watch.host.current_app() == nullptr);
    EXPECT_FALSE(is_covered());
    watch.tap_shortly(ON_THE_ICON);
    EXPECT_EQ(watch.stage.icon_taps, 1);
}

TEST(dark_screen_app_that_closes_when_it_goes_dark_leaves_a_lit_launcher)
{
    DarkWatch watch;
    watch.open_app();
    s_lamp.on_dark = [](AppCloser &closer) { closer.close(); };
    watch.go_dark();
    EXPECT_TRUE(watch.host.current_app() == nullptr);
    EXPECT_EQ(s_backlight.level, 0);
    watch.poll();
    expect_lit_with("fade in", "", "");
    EXPECT_FALSE(is_covered());
    watch.tap_shortly(ON_THE_ICON);
    EXPECT_EQ(watch.stage.icon_taps, 1);
}

TEST(dark_screen_app_that_throws_when_it_is_told_is_lit_all_the_same)
{
    DarkWatch watch;
    watch.open_app();
    s_lamp.on_dark = s_lamp.on_lit = [](AppCloser &) { throw std::bad_alloc(); };
    watch.go_dark();
    EXPECT_TRUE(watch.display.is_dark());
    watch.tap_shortly(ON_THE_APP);
    watch.poll();
    EXPECT_FALSE(watch.display.is_dark());
    EXPECT_EQ(s_backlight.level, LIT_LEVEL);
    EXPECT_FALSE(is_covered());
}

TEST(dark_screen_app_that_closes_in_the_dark_is_not_told_any_more)
{
    DarkWatch watch;
    watch.open_app();
    watch.go_dark();
    int told = 0;
    s_lamp.on_lit = [&](AppCloser &) { told++; };
    watch.host.close();
    watch.stage.screen.run(50);
    EXPECT_TRUE(watch.host.current_app() == nullptr);
    watch.display.light_now();
    EXPECT_EQ(told, 0);
    expect_lit_with("set level", "", "");
}

/* On the watch the first request LVGL is refused restarts the firmware. */
TEST(dark_screen_cover_takes_no_memory_where_only_fingers_operate_the_watch)
{
    DarkWatch watch;
    for (const ScriptedInput *input : { &watch.stage.screen.encoder, &watch.stage.screen.keyboard }) {
        lv_indev_set_group(input->device, nullptr);
    }
    const LvglShortage shortage;
    watch.dark_screen.cover();
    EXPECT_TRUE(is_covered());
    watch.dark_screen.uncover();
    EXPECT_FALSE(is_covered());
    EXPECT_EQ(shortage.refused(), 0);
}

TEST(dark_screen_is_covered_without_memory_for_the_keys)
{
    DarkWatch watch;
    {
        const LvglShortage shortage;
        watch.dark_screen.cover();
        EXPECT_TRUE(shortage.refused() > 0);
    }
    EXPECT_TRUE(is_covered());
    watch.tap_shortly(ON_THE_ICON);
    EXPECT_EQ(watch.stage.icon_taps, 0);
    watch.dark_screen.uncover();
    watch.tap_shortly(ON_THE_ICON);
    EXPECT_EQ(watch.stage.icon_taps, 1);
}

TEST(dark_screen_leaves_no_memory_after_twenty_times)
{
    DarkWatch watch;
    size_t settled = 0;
    for (int time = 0; time < 20; time++) {
        watch.go_dark();
        watch.tap_shortly(ON_THE_ICON);
        watch.poll();
        watch.stage.screen.run(500);
        if (time == 3) settled = lvgl_blocks();
        if (time > 3) EXPECT_EQ(lvgl_blocks(), settled);
    }
}

TEST(dark_screen_cover_takes_the_touches_from_when_it_is_shown_until_it_is_hidden)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    lv_point_t corner = { lv_obj_get_width(lv_layer_sys()) - 1, lv_obj_get_height(lv_layer_sys()) - 1 };
    const auto is_met = [&corner] { return lv_indev_search_obj(lv_layer_sys(), &corner) != nullptr; };
    DarkCover cover;
    cover.show();
    EXPECT_TRUE(is_met());                      /* before the next frame: LVGL may read the finger first */
    cover.hide();
    EXPECT_FALSE(is_met());
    const DarkCover never_shown;
    screen.run(50);
    EXPECT_FALSE(is_met());
}

TEST(dark_screen_cover_draws_nothing)
{
    DarkWatch watch;
    watch.go_dark();
    const lv_obj_t *cover = lv_obj_get_child(lv_layer_sys(), -1);
    for (const lv_part_t part : { LV_PART_MAIN, LV_PART_SCROLLBAR }) {
        EXPECT_EQ(lv_obj_get_style_bg_opa(cover, part), LV_OPA_TRANSP);
        EXPECT_EQ(lv_obj_get_style_border_width(cover, part), 0);
        EXPECT_EQ(lv_obj_get_style_outline_width(cover, part), 0);
        EXPECT_EQ(lv_obj_get_style_shadow_width(cover, part), 0);
    }
    EXPECT_EQ(lv_obj_get_child_count(cover), 0u);
}
#endif /* LVGL_HOST_TEST */
