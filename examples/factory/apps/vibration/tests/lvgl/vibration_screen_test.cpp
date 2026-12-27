#if defined(LVGL_HOST_TEST)
/**
 * @file  vibration_screen_test.cpp
 * @brief What each control does with the motor: an effect is tried at each step, felt and saved once at the end.
 */
#include "open_vibration.h"
#include "tools/host_test.h"

using namespace vibration;

static const char *const NOT_SAVED = "The effect was not saved";

static bool is_told_that_it_was_not_saved() { return find_text(lv_layer_top(), NOT_SAVED) != nullptr; }

TEST(vibration_shows_the_chosen_effect_and_the_note_and_does_nothing_by_itself)
{
    for (const uint8_t effect : { FIRST_TAP_EFFECT, LAST_TAP_EFFECT }) {
        FakeHaptics haptics;
        haptics.effect = effect;
        OpenApp app(haptics);
        EXPECT_EQ(app.effect_in_row(), std::to_string(effect));
        EXPECT_TRUE(find_text(app.page(), "The note.") != nullptr);
        app.open_effect();
        EXPECT_EQ(app.effect_on_page(), std::to_string(effect));
        EXPECT_EQ(haptics.heard, "");
    }
}

TEST(vibration_play_plays_the_effect_also_when_vibration_is_off)
{
    OpenVibration open;
    open.app.tap_play();
    EXPECT_EQ(open.haptics.heard, " play");
}

TEST(vibration_play_waits_for_the_finger_to_lift_and_a_scroll_from_the_button_plays_nothing)
{
    OpenVibration open;
    lv_obj_set_height(lv_obj_create(open.app.page()), 2 * lv_obj_get_height(open.app.page()));     /* so it scrolls */
    open.app.run(50);
    open.app.put_finger_on(open.app.play_button());
    EXPECT_EQ(open.haptics.heard, "");
    open.app.slide_finger(0, -60);
    open.app.lift_finger();
    EXPECT_TRUE(lv_obj_get_scroll_y(open.app.page()) > 0);
    EXPECT_EQ(open.haptics.heard, "");
}

TEST(vibration_plus_and_minus_are_felt_once_with_the_new_effect_and_saved)
{
    OpenVibration open;
    open.app.open_effect();
    open.app.tap(open.app.button(LV_SYMBOL_PLUS));
    EXPECT_EQ(open.haptics.heard, " 16 tap =16");
    EXPECT_EQ(open.app.effect_in_row(), "16");
    open.haptics.heard.clear();
    open.app.tap(open.app.button(LV_SYMBOL_MINUS));
    EXPECT_EQ(open.haptics.heard, " 10 tap =10");
    EXPECT_FALSE(is_told_that_it_was_not_saved());
}

/* What was heard ends with a tap and the last effect, and nothing was saved before. */
static bool is_saved_once_at_the_end(const FakeHaptics &haptics)
{
    const std::string end = " " + std::to_string(haptics.effect) + " tap =" + std::to_string(haptics.effect);
    const std::string &heard = haptics.heard;
    return heard.size() > end.size() && heard.compare(heard.size() - end.size(), end.size(), end) == 0
        && heard.find("tap") == heard.rfind("tap") && heard.find('=') == heard.rfind('=');
}

TEST(vibration_bar_tries_each_effect_and_saves_the_last_when_the_finger_lifts)
{
    OpenVibration open;
    open.app.open_effect();
    open.app.drag_bar(60);
    EXPECT_EQ(open.haptics.heard.find_first_of("=t"), std::string::npos);
    open.app.lift_finger();
    EXPECT_TRUE(is_saved_once_at_the_end(open.haptics));
    EXPECT_EQ(open.app.effect_in_row(), std::to_string(open.haptics.effect));
}

TEST(vibration_plus_that_is_held_saves_once_when_it_is_let_go)
{
    OpenVibration open;
    open.app.open_effect();
    open.app.put_finger_on(open.app.button(LV_SYMBOL_PLUS));
    open.app.run(1000);
    EXPECT_EQ(open.haptics.heard.find_first_of("=t"), std::string::npos);
    open.app.lift_finger();
    EXPECT_TRUE(is_saved_once_at_the_end(open.haptics));
}

TEST(vibration_reaches_the_first_and_the_last_effect_and_goes_no_further)
{
    OpenVibration open;
    open.app.open_effect();
    open.app.drag_bar(400);
    open.app.lift_finger();
    EXPECT_EQ(unsigned(open.haptics.effect), unsigned(LAST_TAP_EFFECT));
    open.app.drag_bar(-400);
    open.app.lift_finger();
    EXPECT_EQ(unsigned(open.haptics.effect), unsigned(FIRST_TAP_EFFECT));
    open.haptics.heard.clear();
    open.app.tap(open.app.button(LV_SYMBOL_MINUS));
    EXPECT_EQ(open.haptics.heard, " tap");
}

TEST(vibration_says_when_an_effect_was_not_saved_and_goes_on_with_it)
{
    OpenVibration open;
    open.haptics.can_save = false;
    open.app.open_effect();
    open.app.tap(open.app.button(LV_SYMBOL_PLUS));
    EXPECT_TRUE(is_told_that_it_was_not_saved());
    EXPECT_EQ(open.app.effect_on_page(), "16");
    EXPECT_EQ(open.app.effect_in_row(), "16");
    open.app.run(2000);
    EXPECT_FALSE(is_told_that_it_was_not_saved());
}
#endif /* LVGL_HOST_TEST */
