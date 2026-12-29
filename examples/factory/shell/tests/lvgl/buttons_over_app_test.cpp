#if defined(LVGL_HOST_TEST)
/**
 * @file  buttons_over_app_test.cpp
 * @brief The board's buttons and an app on a real page, with a display that goes dark: what the app hears and does.
 */
#include "dark_watch.h"

namespace {

/* What the board does with a press: it counts as a touch, and is noted (hal_interface.cpp, services/buttons/). */
void press_boot(DarkWatch &watch, ButtonPress press = ButtonPress::Click)
{
    lv_display_trigger_activity(nullptr);
    watch.host.note_button(AppButton::Boot, press);
}

uint32_t timers()
{
    uint32_t count = 0;
    for (lv_timer_t *timer = lv_timer_get_next(nullptr); timer; timer = lv_timer_get_next(timer)) count++;
    return count;
}

/* It has the buttons only if the test says so. */
AppInstance create_lamp(const AppContext &context, bool has_buttons)
{
    auto screen = std::make_unique<LampApp>(context.closer);
    AppInstance instance;
    instance.power = screen.get();
    if (has_buttons) instance.buttons = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

}   // namespace

TEST(buttons_reach_the_open_app_which_draws_what_it_heard)
{
    DarkWatch watch;
    watch.open_app();
    press_boot(watch);
    press_boot(watch);
    watch.host.pass_buttons_on();
    EXPECT_STREQ(lv_label_get_text(s_lamp_label), "pressed 2");
    const int before = frames();
    watch.stage.screen.run(50);
    EXPECT_TRUE(frames() > before);
}

/* The shell looks every 200 ms whether to light the display, the main loop takes the presses in each pass. */
TEST(buttons_in_the_dark_light_the_display_and_are_not_for_the_app)
{
    for (const bool is_lit_first : { false, true }) {
        DarkWatch watch;
        watch.open_app();
        watch.go_dark();
        press_boot(watch);
        if (is_lit_first) watch.poll();
        watch.host.pass_buttons_on();
        watch.poll();
        EXPECT_EQ(s_backlight.level, LIT_LEVEL);
        EXPECT_EQ(s_backlight.told, "fade in");
        watch.host.pass_buttons_on();
        EXPECT_STREQ(lv_label_get_text(s_lamp_label), "lit again");
        press_boot(watch);
        watch.host.pass_buttons_on();
        EXPECT_STREQ(lv_label_get_text(s_lamp_label), "pressed 1");
    }
}

TEST(buttons_close_an_app_that_wants_it_and_the_launcher_hears_nothing)
{
    DarkWatch watch;
    watch.open_app();
    press_boot(watch, ButtonPress::LongPress);
    press_boot(watch);
    watch.host.pass_buttons_on();
    watch.stage.screen.run(50);
    EXPECT_TRUE(watch.host.current_app() == nullptr);
    press_boot(watch);
    watch.host.pass_buttons_on();
    EXPECT_EQ(watch.stage.icon_taps, 0);
    watch.open_app();
    watch.host.pass_buttons_on();
    EXPECT_STREQ(lv_label_get_text(s_lamp_label), "lit");
}

/* The presses are taken in the main loop, which runs anyway: no timer wakes the watch for them. */
TEST(buttons_run_no_timer_for_any_app_lit_or_dark)
{
    struct Timers {
        uint32_t lit, dark;
    } with_app[2] = {};
    static bool s_has_buttons;
    for (const bool has_buttons : { false, true }) {
        DarkWatch watch;
        s_has_buttons = has_buttons;
        watch.app.create = [](const AppContext &context) { return create_lamp(context, s_has_buttons); };
        const uint32_t before = timers();
        watch.open_app();
        press_boot(watch);
        watch.host.pass_buttons_on();
        EXPECT_STREQ(lv_label_get_text(s_lamp_label), has_buttons ? "pressed 1" : "lit");
        with_app[has_buttons].lit = timers() - before;
        watch.go_dark();
        with_app[has_buttons].dark = timers() - before;
    }
    EXPECT_EQ(with_app[true].lit, with_app[false].lit);
    EXPECT_EQ(with_app[true].dark, with_app[false].dark);
}
#endif /* LVGL_HOST_TEST */
