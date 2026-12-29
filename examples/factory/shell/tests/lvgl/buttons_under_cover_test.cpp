#if defined(LVGL_HOST_TEST)
/**
 * @file  buttons_under_cover_test.cpp
 * @brief The board's buttons while a page of the shell, a message or a toast lies over the app: the app hears of none but
 *        under the toast, and what the shell does with a press goes on.
 */
#include "dark_watch.h"

#include "shell/low_battery_page.h"
#include "ui_kit/message_box.h"
#include "ui_kit/toast.h"

#include <memory>

namespace {

const lv_image_dsc_t NO_PICTURE = {};

/* As ui_main.cpp makes the power menu: LVGL gives it its place only with the next frame. */
struct PowerMenu {
    PowerMenu() { lv_obj_set_size(overlay, LV_PCT(100), LV_PCT(100)); }
    ~PowerMenu() { lv_obj_delete(overlay); }
    lv_obj_t *overlay = lv_obj_create(lv_layer_top());
};

struct Buttons : DarkWatch {
    Buttons()
    {
        open_app();
        host.pass_buttons_on();
    }

    void press(ButtonPress press = ButtonPress::Click)
    {
        lv_display_trigger_activity(nullptr);           /* as hal_interface.cpp does with every press */
        host.note_button(AppButton::Boot, press);
        host.pass_buttons_on();
    }
    std::string heard() { return s_lamp_label ? lv_label_get_text(s_lamp_label) : "to close"; }

    void expect_deaf()
    {
        press();
        press(ButtonPress::LongPress);
        run(1000);
        host.pass_buttons_on();
        EXPECT_EQ(heard(), "lit");
        EXPECT_TRUE(host.current_app() != nullptr);
    }
    void expect_hears_again()
    {
        host.pass_buttons_on();
        run(1000);
        press();
        EXPECT_EQ(heard(), "pressed 1");
    }
    void expect_press_lights_it()
    {
        go_dark();
        press();
        poll();
        EXPECT_EQ(s_backlight.level, LIT_LEVEL);
        host.pass_buttons_on();
        EXPECT_EQ(heard(), "lit again");
    }
};

}   // namespace

TEST(buttons_under_the_ring_page_are_not_for_the_app)
{
    Buttons watch;
    watch.alarms().write(0, once(7, 1));
    watch.run(61 * 1000);
    EXPECT_TRUE(watch.page.is_open());
    watch.expect_deaf();
    EXPECT_TRUE(watch.page.is_open());
    watch.tap("Stop");
    EXPECT_FALSE(watch.page.is_open());
    watch.expect_hears_again();
}

TEST(buttons_under_the_low_battery_page_are_not_for_the_app)
{
    Buttons watch;
    LowBatteryPage page{ { watch.haptics, [] {}, [] {}, NO_PICTURE } };
    EXPECT_TRUE(page.open());
    watch.expect_deaf();
    page.close();
    watch.expect_hears_again();
}

TEST(buttons_under_the_power_menu_are_not_for_the_app)
{
    Buttons watch;
    auto menu = std::make_unique<PowerMenu>();
    watch.expect_deaf();
    menu.reset();
    watch.expect_hears_again();
}

TEST(buttons_under_a_message_are_not_for_the_app)
{
    Buttons watch;
    MessageBox message{ [](size_t) {} };
    EXPECT_TRUE(message.open("Hello", "A notice", { "OK" }));
    watch.expect_deaf();
    message.close();
    watch.expect_hears_again();
}

TEST(buttons_awaited_by_something_unseen_are_not_for_the_app)
{
    Buttons watch;
    watch.stage.is_button_awaited = true;
    watch.expect_deaf();
    watch.stage.is_button_awaited = false;
    watch.expect_hears_again();
}

/* Whichever of the two lies on top. */
TEST(buttons_under_a_message_with_a_toast_over_it_are_not_for_the_app)
{
    Buttons watch;
    MessageBox message{ [](size_t) {} };
    EXPECT_TRUE(message.open("Hello", "A notice", { "OK" }));
    ui_toast("Saved");
    EXPECT_TRUE(lv_obj_get_child_count(lv_layer_top()) == 2);
    watch.press();
    EXPECT_EQ(watch.heard(), "lit");
}

TEST(buttons_beside_what_leaves_one_side_free_are_for_the_app)
{
    for (const lv_align_t side : { LV_ALIGN_LEFT_MID, LV_ALIGN_RIGHT_MID, LV_ALIGN_TOP_MID, LV_ALIGN_BOTTOM_MID }) {
        Buttons watch;
        const PowerMenu half;
        const bool is_as_high = side == LV_ALIGN_LEFT_MID || side == LV_ALIGN_RIGHT_MID;
        lv_obj_set_size(half.overlay, LV_PCT(is_as_high ? 50 : 100), LV_PCT(is_as_high ? 100 : 50));
        lv_obj_set_align(half.overlay, side);
        watch.press();
        EXPECT_EQ(watch.heard(), "pressed 1");
    }
}

/* A toast is there for reading only. So is whatever lets the finger through or is hidden. */
TEST(buttons_under_what_takes_no_touches_are_for_the_app)
{
    Buttons watch;
    ui_toast("Saved");
    EXPECT_EQ(watch.shown(), "Saved|");
    PowerMenu open, hidden;
    lv_obj_remove_flag(open.overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(hidden.overlay, LV_OBJ_FLAG_HIDDEN);
    watch.press();
    EXPECT_EQ(watch.heard(), "pressed 1");
}

TEST(buttons_light_the_dark_display_under_every_cover)
{
    {
        Buttons watch;
        watch.expect_press_lights_it();
    }
    {
        Buttons watch;
        const PowerMenu menu;
        watch.expect_press_lights_it();
    }
    {
        Buttons watch;
        MessageBox message{ [](size_t) {} };
        message.open("Hello", "A notice", { "OK" });
        watch.expect_press_lights_it();
    }
    {
        Buttons watch;
        LowBatteryPage page{ { watch.haptics, [] {}, [] {}, NO_PICTURE } };
        page.open();
        watch.expect_press_lights_it();
    }
    {
        Buttons watch;
        watch.alarms().write(0, once(7, 1));
        watch.run(61 * 1000);
        EXPECT_TRUE(watch.page.is_open());
        watch.expect_press_lights_it();
    }
    {
        Buttons watch;
        watch.stage.is_button_awaited = true;
        watch.expect_press_lights_it();
    }
}
#endif /* LVGL_HOST_TEST */
