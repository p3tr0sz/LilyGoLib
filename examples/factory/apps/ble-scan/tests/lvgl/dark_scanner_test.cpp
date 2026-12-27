#if defined(LVGL_HOST_TEST)
/**
 * @file  dark_scanner_test.cpp
 * @brief The app under a dark display: it scans and counts, but draws nothing. With the light everything is up to date
 *        at once, also while the finger that lit it is still down.
 */
#include "open_board_screen.h"
#include "open_watch_screen.h"

#include "tools/host_test.h"

using namespace ble_scan;

namespace {

/* The first scan is over and the next one is half a minute away. */
template <typename Screen> void go_dark_with_one_device(Screen &screen)
{
    screen.bluetooth.hear(1, "Fan", -50);
    screen.finish_scan();
    screen.run(500);
    screen.screen_off();
}

template <typename Screen> void scans_and_draws_nothing()
{
    Screen screen;
    go_dark_with_one_device(screen);
    const size_t scans = screen.bluetooth.log.size();
    EXPECT_EQ(screen.drawn_within(29000), 0);
    screen.run(2000);
    EXPECT_TRUE(screen.bluetooth.is_scanning());
    EXPECT_TRUE(screen.bluetooth.log.size() > scans);
    screen.hear_lamps(3);
    EXPECT_EQ(screen.drawn_within(6000), 0);
    screen.bluetooth.end();
    EXPECT_EQ(screen.drawn_within(4000), 0);
    EXPECT_FALSE(screen.lists("Lamp 0"));
    screen.screen_on();
    EXPECT_TRUE(screen.lists("Lamp 0"));
    screen.run(1000);
    EXPECT_TRUE(screen.drawn_within(4000) > 0);
}

/* Shorter in the dark than the two or three seconds between two drawings. */
template <typename Screen> void is_up_to_date_after_a_moment()
{
    Screen screen;
    go_dark_with_one_device(screen);
    screen.screen_on();
    screen.click(screen.control("Scan"));
    screen.run(2600);
    screen.screen_off();
    screen.hear_lamps(1);
    screen.run(600);
    EXPECT_FALSE(screen.lists("Lamp 0"));
    screen.screen_on();
    EXPECT_TRUE(screen.lists("Lamp 0"));
}

/* The shell hides its cover before it tells the app, and the finger that lit the display is still down then. It can
 * press no row, so nothing speaks against drawing the list. */
template <typename Screen> void is_up_to_date_under_the_finger_that_lit_it()
{
    Screen screen;
    go_dark_with_one_device(screen);
    screen.click(screen.control("Scan"));
    screen.hear_lamps(1);
    screen.run(600);
    ScriptedInput &finger = ScriptedScreen::get().finger;
    ScriptedScreen::get().press(finger, 5, 495);
    screen.run(50);
    screen.screen_on();
    EXPECT_TRUE(screen.lists("Lamp 0"));
    ScriptedScreen::get().lift(finger);
    screen.run(50);
}

}   // namespace

TEST(ble_watch_screen_in_the_dark_scans_and_draws_nothing) { scans_and_draws_nothing<OpenWatch>(); }
TEST(ble_board_screen_in_the_dark_scans_and_draws_nothing) { scans_and_draws_nothing<OpenBoard>(); }
TEST(ble_watch_screen_is_up_to_date_after_a_moment_in_the_dark) { is_up_to_date_after_a_moment<OpenWatch>(); }
TEST(ble_board_screen_is_up_to_date_after_a_moment_in_the_dark) { is_up_to_date_after_a_moment<OpenBoard>(); }
TEST(ble_watch_screen_is_up_to_date_under_the_finger_that_lit_it) { is_up_to_date_under_the_finger_that_lit_it<OpenWatch>(); }
TEST(ble_board_screen_is_up_to_date_under_the_finger_that_lit_it) { is_up_to_date_under_the_finger_that_lit_it<OpenBoard>(); }

TEST(ble_watch_screen_shows_status_and_ages_at_once_with_the_light)
{
    OpenWatch watch;
    go_dark_with_one_device(watch);
    EXPECT_TRUE(watch.shows("Conn Legacy \xC2\xB7 4s ago"));
    watch.run(6000);
    EXPECT_TRUE(watch.shows("Conn Legacy \xC2\xB7 4s ago"));
    watch.screen_on();
    EXPECT_FALSE(watch.shows("Conn Legacy \xC2\xB7 4s ago"));
    EXPECT_TRUE(watch.shows("1 found, 1 named"));
    watch.screen_off();
    watch.run(24000);
    watch.bluetooth.hear(2, "Lock", -40);
    watch.finish_scan();
    EXPECT_TRUE(watch.shows("1 found, 1 named"));
    watch.screen_on();
    EXPECT_TRUE(watch.shows("2 found, 2 named"));
    EXPECT_TRUE(watch.shows("Next scan in 30s"));
}

TEST(ble_watch_screen_brings_the_open_page_of_a_device_up_to_date_with_the_light)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Fan", -50);
    watch.finish_scan();
    watch.open_device("Fan");
    watch.click(watch.control("Scan"));
    watch.run(1000);
    watch.screen_off();
    watch.bluetooth.hear(1, "Fan", -77);
    EXPECT_EQ(watch.drawn_within(3000), 0);
    EXPECT_EQ(watch.value("Signal"), "-50 dBm");
    watch.screen_on();
    EXPECT_EQ(watch.value("Signal"), "-77 dBm");
    EXPECT_EQ(watch.sub_pages(), 1u);
    watch.screen_off();
    watch.run(60000);
    EXPECT_EQ(watch.value("Name"), "Fan");
    watch.screen_on();
    EXPECT_EQ(watch.value("Name"), "--");
    watch.go_back();
    EXPECT_FALSE(watch.lists("Fan"));
}

TEST(ble_watch_screen_keeps_the_options_page_through_the_dark)
{
    OpenWatch watch;
    watch.open_options();
    watch.run(1000);
    watch.screen_off();
    EXPECT_EQ(watch.drawn_within(6000), 0);
    watch.screen_on();
    EXPECT_EQ(watch.sub_pages(), 1u);
    watch.turn("Named only", false);
    EXPECT_TRUE(watch.shows("Showing all devices."));
    EXPECT_FALSE(watch.store.options.is_named_only);
}

TEST(ble_board_screen_keeps_the_encoder_on_its_device_through_the_dark)
{
    OpenBoard board;
    board.bluetooth.hear(1, "Fan", -50);
    board.bluetooth.hear(2, "Lock", -60);
    board.finish_scan();
    lv_group_focus_obj(board.row_of("Lock"));
    board.run(500);
    board.screen_off();
    board.click(board.control("Scan"));
    board.hear_lamps(3);
    board.run(3000);
    board.screen_on();
    EXPECT_TRUE(board.lists("Lamp 0"));
    EXPECT_TRUE(lv_group_get_focused(board.group()) == board.row_of("Lock"));
}

TEST(ble_screens_close_from_the_dark)
{
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) { watch.screen_off(); }));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) { go_dark_with_one_device(watch); }));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) {
        watch.bluetooth.hear(1, "Fan");
        watch.finish_scan();
        watch.open_device("Fan");
        watch.screen_off();
        watch.run(2000);
    }));
    EXPECT_TRUE(closes_and_stops<OpenBoard>([](OpenBoard &board) {
        go_dark_with_one_device(board);
        board.run(2000);
        board.screen_on();
    }));
}

TEST(ble_screens_without_bluetooth_stay_as_they_are_through_the_dark)
{
    Scene scene;
    scene.is_built_in = false;
    {
        OpenWatch watch(scene);
        watch.screen_off();
        watch.screen_on();
        EXPECT_TRUE(watch.shows("Bluetooth scanning isn't in this build"));
        EXPECT_FALSE(lv_obj_is_visible(watch.box()));
    }
    OpenBoard board(scene);
    board.screen_off();
    board.screen_on();
    EXPECT_TRUE(board.lists("BLE scan is not available in this build."));
    EXPECT_EQ(lv_obj_get_child_count(board.box()), 1u);
}
#endif /* LVGL_HOST_TEST */
