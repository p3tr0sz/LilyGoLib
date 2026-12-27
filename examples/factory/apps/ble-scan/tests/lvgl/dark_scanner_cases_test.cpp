#if defined(LVGL_HOST_TEST)
/**
 * @file  dark_scanner_cases_test.cpp
 * @brief What else can happen in the dark: a scan that cannot start, breaks off or never ends, the light without the
 *        dark before it, a finger on a row, and an open list of choices.
 */
#include "open_board_screen.h"
#include "open_watch_screen.h"

#include "tools/host_test.h"

#include <functional>

using namespace ble_scan;

namespace {

constexpr uint32_t UNTIL_THE_NEXT_SCAN_MS = 33000;

template <typename Screen> void hear_one(Screen &screen)
{
    screen.bluetooth.hear(1, "Fan", -50);
    screen.finish_scan();
}

/* Every text but those in the list: the ages in its rows are as old as the last drawing. */
void add_texts(lv_obj_t *object, lv_obj_t *list, std::string &texts)
{
    if (object == list) return;
    if (lv_obj_check_type(object, &lv_label_class)) texts += std::string(lv_label_get_text(object)) + "|";
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) add_texts(lv_obj_get_child(object, i), list, texts);
}

template <typename Screen> std::string texts_of(Screen &screen)
{
    screen.run(500);        /* a lit screen is as old as its last tick */
    std::string texts;
    add_texts(screen.whole_page(), screen.box(), texts);
    return texts;
}

template <typename Screen> void expect_same_as_lit_after(const std::function<void(Screen &)> &happens)
{
    std::string lit, dark;
    {
        Screen screen;
        hear_one(screen);
        happens(screen);
        lit = texts_of(screen);
    }
    Screen screen;
    hear_one(screen);
    screen.screen_off();
    happens(screen);
    screen.screen_on();
    dark = texts_of(screen);
    EXPECT_STREQ(dark.c_str(), lit.c_str());
}

template <typename Screen> void next_scan_ends(Screen &screen, ScanEnd how)
{
    screen.run(UNTIL_THE_NEXT_SCAN_MS);
    screen.bluetooth.end(how);
    screen.run(600);
}

template <typename Screen> void next_scan_does_not_start(Screen &screen, ScanStart why)
{
    screen.bluetooth.result = why;
    screen.run(UNTIL_THE_NEXT_SCAN_MS);
}

template <typename Screen> void says_what_a_lit_one_says()
{
    expect_same_as_lit_after<Screen>([](Screen &screen) { screen.run(9000); });
    expect_same_as_lit_after<Screen>([](Screen &screen) { next_scan_does_not_start(screen, ScanStart::Failed); });
    expect_same_as_lit_after<Screen>([](Screen &screen) { next_scan_does_not_start(screen, ScanStart::BluetoothOff); });
    expect_same_as_lit_after<Screen>([](Screen &screen) { next_scan_ends(screen, ScanEnd::BluetoothOff); });
    expect_same_as_lit_after<Screen>([](Screen &screen) { next_scan_ends(screen, ScanEnd::Interrupted); });
    expect_same_as_lit_after<Screen>([](Screen &screen) { screen.run(60000); });        /* the end is lost */
    expect_same_as_lit_after<Screen>([](Screen &screen) { screen.run(600000); });
}

template <typename Screen> void may_be_told_twice()
{
    Screen screen;
    screen.screen_on();
    screen.screen_on();
    screen.screen_off();
    screen.screen_off();
    hear_one(screen);
    EXPECT_FALSE(screen.lists("Fan"));
    screen.screen_on();
    EXPECT_TRUE(screen.lists("Fan"));
}

/* The cover of the shell keeps fingers away from the rows. Without it a row goes under one, and nothing breaks. */
template <typename Screen> void takes_a_row_away_under_a_finger()
{
    Screen screen;
    hear_one(screen);
    screen.screen_off();
    lv_obj_scroll_to_view_recursive(screen.row_of("Fan"), LV_ANIM_OFF);
    screen.run(50);
    lv_area_t place;
    lv_obj_get_coords(screen.row_of("Fan"), &place);
    ScriptedInput &finger = ScriptedScreen::get().finger;
    ScriptedScreen::get().press(finger, (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2);
    screen.screen_on();
    screen.run(500);
    ScriptedScreen::get().lift(finger);
    screen.run(500);
    EXPECT_TRUE(screen.lists("Fan"));
}

}   // namespace

TEST(ble_watch_screen_says_after_the_dark_what_a_lit_one_says) { says_what_a_lit_one_says<OpenWatch>(); }
TEST(ble_board_screen_says_after_the_dark_what_a_lit_one_says) { says_what_a_lit_one_says<OpenBoard>(); }
TEST(ble_watch_screen_may_be_told_twice_of_dark_and_light) { may_be_told_twice<OpenWatch>(); }
TEST(ble_board_screen_may_be_told_twice_of_dark_and_light) { may_be_told_twice<OpenBoard>(); }
TEST(ble_watch_screen_takes_a_row_away_under_a_finger_with_the_light) { takes_a_row_away_under_a_finger<OpenWatch>(); }
TEST(ble_board_screen_takes_a_row_away_under_a_finger_with_the_light) { takes_a_row_away_under_a_finger<OpenBoard>(); }

TEST(ble_watch_screen_keeps_an_open_list_of_choices_through_the_dark)
{
    OpenWatch watch;
    watch.open_options();
    watch.run(500);
    lv_dropdown_open(watch.control("Every"));
    watch.run(100);
    watch.screen_off();
    watch.run(6000);
    watch.screen_on();
    watch.run(100);
    EXPECT_TRUE(lv_dropdown_is_open(watch.control("Every")));
}
#endif /* LVGL_HOST_TEST */
