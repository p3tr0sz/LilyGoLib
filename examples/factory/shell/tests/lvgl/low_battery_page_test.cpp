#if defined(LVGL_HOST_TEST)
/**
 * @file  low_battery_page_test.cpp
 * @brief With LVGL's own events: the page over everything while the watch counts down to switching itself off.
 */
#include "ringing_watch.h"

#include "services/display/display.h"
#include "shell/low_battery_page.h"
#include "ui_kit/tests/lvgl/board_of_test.h"
#include "ui_kit/tests/lvgl/held_control.h"
#include "ui_kit/tests/lvgl/swiped_page.h"
#include "ui_kit/try_build.h"

namespace {

constexpr int32_t PICTURE_WIDTH = 144, PICTURE_HEIGHT = 128;
uint8_t s_pixels[PICTURE_WIDTH * PICTURE_HEIGHT * 2];

/* As large as the real one. */
const lv_image_dsc_t &picture()
{
    static lv_image_dsc_t image = {};
    image.header.magic = LV_IMAGE_HEADER_MAGIC;
    image.header.cf = LV_COLOR_FORMAT_RGB565;
    image.header.w = PICTURE_WIDTH;
    image.header.h = PICTURE_HEIGHT;
    image.header.stride = PICTURE_WIDTH * 2;
    image.data = s_pixels;
    image.data_size = sizeof(s_pixels);
    return image;
}

int s_put_off = 0;

struct WarnedWatch : AppBelow {
    WarnedWatch()
    {
        s_told = Told{};
        s_put_off = 0;
    }

    std::string shown() { return texts_in(lv_layer_top()); }
    lv_obj_t *page_of_app() { return AppPage::page(); }
    lv_obj_t *not_now() { return button_saying(lv_layer_top(), "Not now"); }

    CountingHaptics haptics;
    LowBatteryPage page{ { haptics, [] { s_told.wake_ups++; s_told.on_wake(); }, [] { s_put_off++; }, picture() } };
};

lv_area_t place_of(lv_obj_t *widget)
{
    lv_area_t place;
    lv_obj_get_coords(widget, &place);
    return place;
}

}   // namespace

TEST(low_battery_page_says_what_happens_and_counts_down)
{
    WarnedWatch watch;
    EXPECT_FALSE(watch.page.is_open());
    EXPECT_TRUE(watch.page.open());
    watch.page.show_seconds(30);
    EXPECT_TRUE(watch.page.is_open());
    EXPECT_EQ(watch.shown(), "Battery low|Switching off in 30 s|Not now|");
    watch.page.show_seconds(29);
    EXPECT_EQ(watch.shown(), "Battery low|Switching off in 29 s|Not now|");
    watch.page.show_waiting();
    EXPECT_EQ(watch.shown(), "Battery low|Switching off when the file is saved|Not now|");
    watch.page.close();
    EXPECT_EQ(watch.shown(), "");
    EXPECT_FALSE(watch.page.is_open());
    EXPECT_EQ(s_put_off, 0);
}

TEST(low_battery_page_is_complete_when_it_lights_the_display_and_vibrates_once_after_that)
{
    WarnedWatch watch;
    std::string shown;
    int alerts = -1;
    s_told.on_wake = [&] {
        shown = watch.shown();
        alerts = s_told.alerts;
    };
    for (int i = 0; i < 20; i++) {
        EXPECT_TRUE(watch.page.open());         /* the wiring asks for it each time */
        watch.screen.run(250);
    }
    EXPECT_EQ(shown, "Battery low||Not now|");
    EXPECT_EQ(alerts, 0);
    EXPECT_EQ(s_told.alerts, 1);
    EXPECT_EQ(s_told.wake_ups, 1);
}

TEST(low_battery_page_keeps_the_display_lit_as_long_as_it_is_there)
{
    {
        WarnedWatch watch;
        EXPECT_TRUE(display_may_go_dark());
        watch.page.open();
        EXPECT_FALSE(display_may_go_dark());
        watch.page.close();
        EXPECT_TRUE(display_may_go_dark());
        watch.page.open();
    }
    EXPECT_TRUE(display_may_go_dark());         /* also when its owner goes */
    EXPECT_EQ(texts_in(lv_layer_top()), "");
}

TEST(low_battery_page_is_put_off_by_a_tap_on_the_button_only)
{
    WarnedWatch watch;
    watch.page.open();
    watch.screen.press(watch.screen.finger, 200, 5);
    watch.screen.lift(watch.screen.finger);
    watch.screen.run(100);
    EXPECT_TRUE(watch.page.is_open());
    EXPECT_EQ(s_put_off, 0);
    watch.tap(watch.not_now());
    watch.screen.run(100);
    EXPECT_FALSE(watch.page.is_open());
    EXPECT_EQ(s_put_off, 1);
}

TEST(low_battery_page_lets_no_tap_through_to_the_app_below)
{
    WarnedWatch watch;
    int taps = 0;
    lv_obj_t *const below = lv_button_create(lv_screen_active());
    lv_obj_set_size(below, 400, 120);
    count(below, LV_EVENT_CLICKED, taps);
    watch.screen.run(50);
    watch.tap(below);
    EXPECT_EQ(taps, 1);                         /* a finger does reach it without the page */
    watch.page.open();
    watch.tap(below);
    EXPECT_EQ(taps, 1);
    EXPECT_TRUE(watch.page.is_open());
    lv_obj_delete(below);                       /* the screen stays for the next test, `taps` does not */
}

/* On a board without keys nothing else makes LVGL work out where it is. */
TEST(low_battery_page_has_its_button_in_place_at_once)
{
    WarnedWatch watch;
    for (ScriptedInput ScriptedScreen::*key : KEYS) lv_indev_set_group((watch.screen.*key).device, nullptr);
    watch.page.open();
    const lv_area_t button = place_of(watch.not_now());     /* does not make LVGL work it out either */
    EXPECT_TRUE(button.x1 == 24 && button.y2 > 470);
    for (ScriptedInput ScriptedScreen::*key : KEYS) lv_indev_set_group((watch.screen.*key).device, watch.screen.group);
}

TEST(low_battery_page_that_opens_under_a_finger_is_not_answered_by_it)
{
    WarnedWatch watch;
    watch.page.open();
    const lv_point_t button = middle_of(watch.not_now());
    watch.page.close();
    watch.screen.press(watch.screen.finger, button.x, button.y);
    watch.page.open();
    watch.screen.run(200);
    watch.screen.lift(watch.screen.finger);
    watch.screen.run(100);
    EXPECT_TRUE(watch.page.is_open());
    EXPECT_EQ(s_put_off, 0);
}

TEST(low_battery_page_has_the_encoder_and_gives_it_back)
{
    WarnedWatch watch;
    watch.page.open();
    EXPECT_TRUE(focused_by_keys() == watch.not_now());
    EXPECT_TRUE(lv_obj_has_state(watch.not_now(), LV_STATE_FOCUS_KEY));
    watch.press_enter();
    watch.screen.run(100);
    EXPECT_FALSE(watch.page.is_open());
    EXPECT_EQ(s_put_off, 1);
    EXPECT_TRUE(watch.is_the_encoder_here());
    EXPECT_TRUE(focused_by_keys() == watch.button);

    watch.page.open();
    watch.page.close();                         /* USB has come */
    EXPECT_TRUE(watch.is_the_encoder_here());
    EXPECT_TRUE(focused_by_keys() == watch.button);
}

TEST(low_battery_page_is_not_answered_by_a_key_that_is_down_when_it_opens)
{
    WarnedWatch watch;
    watch.screen.press(watch.screen.encoder);
    watch.page.open();
    watch.screen.run(200);
    watch.screen.lift(watch.screen.encoder);
    watch.screen.run(100);
    EXPECT_TRUE(watch.page.is_open());
    EXPECT_EQ(s_put_off, 0);
}

/* As push-to-talk: it would go on for as long as the page is there. */
TEST(low_battery_page_ends_what_a_key_holds_below)
{
    for (ScriptedInput ScriptedScreen::*key : KEYS) {
        WarnedWatch watch;
        Resets ended(watch.button);
        watch.screen.press(watch.screen.*key);
        watch.page.open();
        EXPECT_EQ(ended.times, 1);
        watch.screen.lift(watch.screen.*key);
    }
}

TEST(low_battery_page_comes_back_over_a_message_and_leaves_it_there)
{
    WarnedWatch watch;
    watch.page.open();
    Question question;
    question.tell();
    EXPECT_TRUE(focused_by_keys() != watch.not_now());
    watch.page.stay_on_top();
    watch.screen.run(100);
    EXPECT_TRUE(focused_by_keys() == watch.not_now());
    watch.tap(watch.not_now());
    EXPECT_FALSE(watch.page.is_open());
    EXPECT_EQ(s_put_off, 1);
    EXPECT_EQ(question.heard, "");
    watch.press_enter();
    EXPECT_EQ(question.heard, " 0");
    EXPECT_TRUE(watch.is_the_encoder_here());
}

TEST(low_battery_page_over_a_message_that_goes_below_it_keeps_the_encoder)
{
    WarnedWatch watch;
    Question question;
    question.tell();
    watch.page.open();
    EXPECT_TRUE(focused_by_keys() == watch.not_now());
    question.box.close();
    EXPECT_TRUE(focused_by_keys() == watch.not_now());
    watch.press_enter();
    EXPECT_EQ(s_put_off, 1);
    EXPECT_TRUE(watch.is_the_encoder_here());
}

TEST(low_battery_page_that_comes_back_over_a_message_ends_what_a_key_holds_there)
{
    WarnedWatch watch;
    watch.page.open();
    Question question;
    question.tell();
    Resets ended(button_with("OK"));
    watch.screen.press(watch.screen.encoder);
    watch.page.stay_on_top();
    EXPECT_EQ(ended.times, 1);
    watch.screen.lift(watch.screen.encoder);
    EXPECT_EQ(question.heard, "");
    EXPECT_TRUE(watch.page.is_open());
}

/* A press on the button goes on over many looks of the wiring. */
TEST(low_battery_page_that_is_on_top_already_does_not_lose_a_press)
{
    WarnedWatch watch;
    watch.page.open();
    watch.screen.press(watch.screen.encoder);
    for (int i = 0; i < 4; i++) {
        watch.page.open();
        watch.page.stay_on_top();
        watch.page.show_seconds(10u - unsigned(i));
        watch.screen.run(50);
    }
    watch.screen.lift(watch.screen.encoder);
    watch.screen.run(100);
    EXPECT_EQ(s_put_off, 1);
}

TEST(low_battery_page_lies_below_an_alarm_that_rings_later)
{
    RingingWatch ringing;
    s_put_off = 0;
    LowBatteryPage page{ { ringing.haptics, [] {}, [] { s_put_off++; }, picture() } };
    page.open();
    EXPECT_FALSE(ringing.page.is_open());
    ringing.countdown().start(1);
    ringing.run(1000);
    EXPECT_TRUE(ringing.page.is_open());
    ringing.tap("Stop");
    EXPECT_FALSE(ringing.page.is_open());
    EXPECT_TRUE(page.is_open());
    ringing.tap("Not now");
    EXPECT_FALSE(page.is_open());
    EXPECT_EQ(s_put_off, 1);
}

TEST(low_battery_page_fits_on_the_display_of_every_board)
{
    for (const Board board : ALL_BOARDS) {
        WarnedWatch watch;
        const OnBoard on(board);
        const int32_t width = lv_display_get_horizontal_resolution(nullptr);
        const int32_t height = lv_display_get_vertical_resolution(nullptr);
        EXPECT_TRUE(watch.page.open());
        watch.page.show_waiting();
        watch.screen.run(50);
        lv_obj_t *const page = lv_obj_get_child(lv_layer_top(), -1);
        int32_t end_of_last = -1;
        for (uint32_t i = 0; i < lv_obj_get_child_count(page); i++) {
            const lv_area_t place = place_of(lv_obj_get_child(page, static_cast<int32_t>(i)));
            EXPECT_TRUE(place.x1 >= 0 && place.x2 < width && place.y2 < height);
            EXPECT_TRUE(place.y1 > end_of_last);
            end_of_last = place.y2;
        }
        EXPECT_EQ(lv_obj_get_child_count(page), 4u);
        watch.page.close();
        watch.screen.run(50);
    }
}

TEST(low_battery_page_never_lets_lvgl_run_out_whatever_is_left)
{
    WarnedWatch watch;
    bool was_opened = false;
    for (size_t left = 0; left <= UI_ROOM_FOR_PART; left += UI_ROOM_FOR_PART / 64) {
        LvglShortage shortage;
        shortage.allow(left);
        const bool is_open = watch.page.open();
        EXPECT_EQ(is_open, watch.page.is_open());
        EXPECT_EQ(is_open, watch.not_now() != nullptr);
        EXPECT_EQ(is_open, !display_may_go_dark());
        if (is_open) watch.page.show_seconds(30);
        watch.screen.run(50);
        EXPECT_EQ(shortage.refused(), 0);
        was_opened |= is_open;
        watch.page.close();
    }
    EXPECT_TRUE(was_opened);
    EXPECT_TRUE(watch.is_the_encoder_here());
    watch.screen.run(5000);                     /* until "Not enough memory" is gone: the next test has the same top layer */
}

TEST(low_battery_page_keeps_a_swipe_from_the_page_below)
{
    WarnedWatch watch;
    int times_back = 0;
    count(last_back_button(), LV_EVENT_CLICKED, times_back);
    for (const bool is_warned : { true, false }) {
        if (is_warned) watch.page.open();
        else watch.page.close();
        watch.screen.press(watch.screen.finger, 5, 450);
        watch.screen.slide(watch.screen.finger, 150, 0, 100);
        watch.screen.run(40);
        EXPECT_EQ(lv_obj_get_x(watch.page_of_app()) > 0, !is_warned);
        watch.screen.lift(watch.screen.finger);
        watch.screen.run(300);
        EXPECT_EQ(times_back, is_warned ? 0 : 1);
    }
}

TEST(low_battery_page_leaves_no_memory_behind_after_twenty_warnings)
{
    WarnedWatch watch;
    size_t settled = 0;
    for (int warning = 0; warning < 20; warning++) {
        watch.page.open();
        watch.page.show_seconds(30);
        watch.screen.run(100);
        if (warning % 2) watch.tap(watch.not_now());
        else watch.page.close();
        watch.screen.run(100);
        if (warning == 3) settled = lvgl_blocks();
        if (warning > 3) EXPECT_EQ(lvgl_blocks(), settled);
    }
}
#endif /* LVGL_HOST_TEST */
