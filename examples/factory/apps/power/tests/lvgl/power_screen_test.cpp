#if defined(LVGL_HOST_TEST)
/**
 * @file  power_screen_test.cpp
 * @brief With LVGL's own events: what the Power app offers on each kind of board, and that only a hold is taken for a wish.
 */
#include "open_power.h"
#include "tools/host_test.h"

using namespace power;

namespace {

struct Offer {
    const char *title, *hint, *asks;
};
constexpr Offer ON_WATCH[] = { { "Power off", "Hold to power off", " off" }, { "Sleep", "Hold to sleep", " sleep" },
                               { "Restart", "Hold to restart", " restart" } };
constexpr Offer ON_BOARD[] = { { "Power Off", "Hold to power off", " off" }, ON_WATCH[1], ON_WATCH[2] };

void expect_offers(Board board, const Offer (&offers)[3])
{
    for (const Offer &offer : offers) {
        OpenPower app(board);
        app.tap(offer.title);
        EXPECT_EQ(app.leaver.asked, "");
        EXPECT_TRUE(app.is_toast(offer.hint));
        app.hold(offer.title);
        EXPECT_EQ(app.leaver.asked, offer.asks);
    }
}

}   // namespace

TEST(power_asks_to_leave_only_after_a_hold_on_the_watch)
{
    expect_offers(Board::Ultra, ON_WATCH);
}

/* Also when the finger is on the words, which lie on a part of their own there. */
TEST(power_asks_to_leave_only_after_a_hold_on_a_small_board)
{
    expect_offers(Board::S3, ON_BOARD);
    expect_offers(Board::Pager, ON_BOARD);
}

TEST(power_asks_once_however_long_the_hold_is)
{
    OpenPower app;
    app.put_finger_on("Sleep");
    app.run(5000);
    app.lift();
    EXPECT_EQ(app.leaver.asked, " sleep");
}

TEST(power_takes_a_hold_with_the_encoder_and_with_a_key)
{
    for (ScriptedInput ScriptedScreen::*const input : { &ScriptedScreen::encoder, &ScriptedScreen::keyboard }) {
        OpenPower app(Board::Pager);
        app.screen().keyboard.key = LV_KEY_ENTER;           /* a test before may have left another one */
        lv_group_focus_obj(app.control("Restart"));
        app.screen().press(app.screen().*input);
        app.run(100);
        app.screen().lift(app.screen().*input);
        app.run(50);
        EXPECT_EQ(app.leaver.asked, "");
        app.screen().press(app.screen().*input);
        app.run(1500);
        app.screen().lift(app.screen().*input);
        app.run(50);
        EXPECT_EQ(app.leaver.asked, " restart");
    }
}

TEST(power_has_no_second_way_to_sleep_where_power_off_is_one)
{
    for (const Board board : { Board::Ultra, Board::S3 }) {
        OpenPower app(board, PowerOffKind::DeepSleep);
        EXPECT_FALSE(app.says("Sleep"));
        app.tap(board == Board::Ultra ? "Power off" : "Deep Sleep");
        EXPECT_TRUE(app.is_toast("Hold to power off, BOOT wakes"));
    }
}

TEST(power_says_nothing_of_usb_where_it_does_not_matter)
{
    OpenPower app;
    EXPECT_FALSE(app.says("Ready: hold Ship mode"));
    const int looks = app.chip.looks;
    app.run(5000);
    EXPECT_EQ(app.chip.looks, looks);
}

TEST(power_follows_usb_in_ship_mode_on_the_watch_page)
{
    OpenPower app(Board::Ultra, PowerOffKind::ShipMode);
    EXPECT_TRUE(app.says("Ready: hold Ship mode"));
    app.chip.is_usb_in = true;
    app.run(1100);
    EXPECT_TRUE(app.says("Unplug USB-C to use ship mode"));
    app.hold("Ship mode");                      /* the shell says why it does not */
    EXPECT_EQ(app.leaver.asked, " off");
    app.chip.is_usb_in = false;
    app.run(1100);
    EXPECT_TRUE(app.says("Ready: hold Ship mode"));
}

TEST(power_follows_usb_in_ship_mode_on_a_small_board)
{
    OpenPower app(Board::Pager, PowerOffKind::ShipMode);
    EXPECT_TRUE(app.says(LV_SYMBOL_OK " READY"));
    EXPECT_TRUE(app.says("Disconnect battery path"));
    app.chip.is_usb_in = true;
    app.run(1100);
    EXPECT_TRUE(app.says(LV_SYMBOL_USB " USB-C CONNECTED"));
    EXPECT_TRUE(app.says("Disconnect USB-C to continue"));
}

TEST(power_does_not_ask_the_chip_in_the_dark_and_is_right_when_it_is_light_again)
{
    OpenPower app(Board::Ultra, PowerOffKind::ShipMode);
    app.power->screen_off();
    const int looks = app.chip.looks;
    app.chip.is_usb_in = true;
    app.run(5000);
    EXPECT_EQ(app.chip.looks, looks);
    app.power->screen_on();
    EXPECT_TRUE(app.says("Unplug USB-C to use ship mode"));
    app.chip.is_usb_in = false;
    app.run(1100);
    EXPECT_TRUE(app.says("Ready: hold Ship mode"));
}

TEST(power_names_the_chip_and_explains_itself_on_a_small_board)
{
    OpenPower app(Board::S3);
    EXPECT_TRUE(app.says("CTRL  AXP2101"));
    EXPECT_TRUE(app.says("HARDWARE SHUTDOWN"));
    EXPECT_TRUE(app.says(LV_SYMBOL_POWER "  Power Off"));
    EXPECT_TRUE(app.says("Reboot the device now"));
}

#endif /* LVGL_HOST_TEST */
