#if defined(LVGL_HOST_TEST)
/**
 * @file  board_screen_test.cpp
 * @brief The screen of boards without the watch UI: its numbers, its list with the encoder's focus, and the selected
 *        device.
 */
#include "open_scanner_screen.h"

#include "tools/host_test.h"

using namespace ble_scan;

namespace {

class OpenBoard : public OpenScannerScreen {
public:
    explicit OpenBoard(const Scene &scene = Scene()) : OpenScannerScreen(create_board_screen, Letters::Ascii, scene) {}

    lv_obj_t *box() { return lv_obj_get_child(card("Nearby Devices"), -1); }
    lv_obj_t *card(const char *title) { return lv_obj_get_parent(text(title)); }

    /* The row of the list, not the lines about the selected device. */
    lv_obj_t *row_of(const char *name) { return lv_obj_get_parent(lv_obj_get_parent(find_text(box(), name))); }
    /* The line above the list has this text and is not hidden. */
    bool is_seen(const char *text)
    {
        lv_obj_t *line = lv_obj_get_child(card("Nearby Devices"), -2);
        return !lv_obj_has_flag(line, LV_OBJ_FLAG_HIDDEN) && std::string(lv_label_get_text(line)) == text;
    }

    bool is_marked(const char *name) { return lv_obj_get_style_border_width(row_of(name), LV_PART_MAIN) == 1; }
    std::string selected(const char *title)
    {
        lv_obj_t *label = find_text(card("Selected Device"), title);
        return lv_label_get_text(lv_obj_get_child(lv_obj_get_parent(label), -1));
    }
};

}   // namespace

TEST(ble_board_screen_starts_with_a_scan)
{
    OpenBoard board;
    EXPECT_TRUE(board.bluetooth.is_scanning());
    EXPECT_TRUE(board.shows("Scanning..."));
    EXPECT_TRUE(board.shows("4s active scan / 30s period"));
    EXPECT_TRUE(find_text(board.box(), "Scanning for named devices...") != nullptr);
    EXPECT_EQ(board.value("Shown"), "0");
    EXPECT_EQ(board.value("Strongest"), "--");
    EXPECT_EQ(board.selected("Name"), "--");
}

TEST(ble_board_screen_shows_and_uses_the_saved_options)
{
    Scene scene;
    scene.options.every = ScanEvery::Seconds60;
    scene.options.is_active = false;
    OpenBoard board(scene);
    EXPECT_TRUE(board.shows("4s passive scan / 60s period"));
    EXPECT_EQ(lv_dropdown_get_selected(board.control("Interval")), 2u);
    EXPECT_FALSE(lv_obj_has_state(board.control("Active Scan"), LV_STATE_CHECKED));
}

TEST(ble_board_screen_keeps_the_interval_that_was_picked)
{
    OpenBoard board;
    board.pick("Interval", 0);
    EXPECT_TRUE(board.shows("Scan interval updated."));
    EXPECT_TRUE(board.store.options.every == ScanEvery::Seconds15);
    board.close();
    board.open_again();
    EXPECT_TRUE(board.shows("4s active scan / 15s period"));
    EXPECT_EQ(lv_dropdown_get_selected(board.control("Interval")), 0u);
}

TEST(ble_board_screen_counts_the_devices)
{
    OpenBoard board;
    board.bluetooth.hear(1, "Lamp", -60);
    board.bluetooth.hear(2, "Fan", -50);
    board.bluetooth.hear(3, "", -40);
    board.finish_scan();
    EXPECT_TRUE(board.shows("Scan complete."));
    EXPECT_EQ(board.value("Shown"), "2");
    EXPECT_EQ(board.value("All Seen"), "3");
    EXPECT_EQ(board.value("Named"), "2");
    EXPECT_EQ(board.value("Strongest"), "Fan  -50 dBm");
    EXPECT_TRUE(board.shows("c8:2b:96:11:04:01  Conn Legacy  4s"));
    board.turn("Named Only", false);
    board.run(600);
    EXPECT_EQ(board.value("Strongest"), "c8:2b:96:11:04:03  -40 dBm");
    EXPECT_TRUE(find_text(board.box(), "<unnamed>") != nullptr);
}

TEST(ble_board_screen_selects_the_first_device_and_then_the_tapped_one)
{
    OpenBoard board;
    board.bluetooth.hear(1, "Lamp", -60);
    board.bluetooth.hear(2, "Fan", -50);
    board.finish_scan();
    EXPECT_EQ(board.selected("Name"), "Fan");
    EXPECT_TRUE(board.is_marked("Fan"));
    board.click(board.row_of("Lamp"));
    EXPECT_EQ(board.selected("Name"), "Lamp");
    EXPECT_TRUE(board.is_marked("Lamp"));
    EXPECT_FALSE(board.is_marked("Fan"));
    board.run(3600);
    EXPECT_EQ(board.selected("Name"), "Lamp");
    EXPECT_TRUE(board.is_marked("Lamp"));
}

TEST(ble_board_screen_does_not_draw_the_list_under_a_finger)
{
    OpenBoard board;
    board.bluetooth.hear(1, "Lamp", -60);
    board.bluetooth.hear(2, "Fan", -50);
    board.finish_scan();
    lv_obj_t *row = board.row_of("Lamp");
    lv_obj_scroll_to_view_recursive(row, LV_ANIM_OFF);
    board.run(50);
    lv_area_t area;
    lv_obj_get_coords(row, &area);
    ScriptedInput &finger = ScriptedScreen::get().finger;
    ScriptedScreen::get().press(finger, (area.x1 + area.x2) / 2, area.y1 + 4);
    board.run(6000);
    EXPECT_TRUE(board.row_of("Lamp") == row);
    ScriptedScreen::get().lift(finger);
    board.run(50);
    EXPECT_EQ(board.selected("Name"), "Lamp");
    board.run(3600);
    EXPECT_TRUE(board.row_of("Lamp") != row);
}

/* LVGL gives the focus of a deleted row to the next one, so the old list moved the encoder with every drawing. */
TEST(ble_board_screen_keeps_the_encoder_on_its_device)
{
    OpenBoard board;
    for (int i = 0; i < 10; i++) {
        board.bluetooth.hear(static_cast<uint8_t>(i), "Lamp " + std::to_string(i), static_cast<int8_t>(-40 - i));
    }
    board.finish_scan();
    lv_obj_t *before = board.row_of("Lamp 7");
    lv_group_focus_obj(before);
    board.run(500);
    board.click(board.control("Scan"));
    board.bluetooth.hear(0, "Lamp 0", -90);                     /* moves the others up */
    board.finish_scan();
    lv_obj_t *after = board.row_of("Lamp 7");
    EXPECT_TRUE(after != before);
    EXPECT_TRUE(lv_group_get_focused(board.group()) == after);
    EXPECT_EQ(lv_obj_get_index(after), 6);
    EXPECT_TRUE(lv_obj_is_visible(after));
    EXPECT_EQ(lv_obj_get_child_count(board.box()), 10u);
}

TEST(ble_board_screen_gives_the_focus_away_when_its_device_is_gone)
{
    OpenBoard board;
    board.bluetooth.hear(1, "Lamp");
    board.finish_scan();
    lv_group_focus_obj(board.row_of("Lamp"));
    board.click(board.control("Clear"));
    board.run(3000);
    EXPECT_TRUE(find_text(board.box(), "Scanning for named devices...") != nullptr);
    EXPECT_EQ(lv_obj_get_child_count(board.box()), 1u);
    EXPECT_EQ(board.selected("Name"), "--");
}

TEST(ble_board_screen_shows_names_in_the_letters_its_font_has)
{
    OpenBoard board;
    board.bluetooth.hear(1, "K\xC3\xBC" "che", -40);
    board.finish_scan();
    EXPECT_TRUE(find_text(board.box(), "Kuche") != nullptr);
    EXPECT_EQ(board.value("Strongest"), "Kuche  -40 dBm");
    EXPECT_EQ(board.selected("Name"), "Kuche");
}

TEST(ble_board_screen_draws_24_rows)
{
    OpenBoard board;
    for (int i = 0; i < 48; i++) board.bluetooth.hear(static_cast<uint8_t>(i), "Lamp");
    board.finish_scan();
    EXPECT_EQ(board.value("Shown"), "48");
    EXPECT_EQ(lv_obj_get_child_count(board.box()), 24u);
    EXPECT_TRUE(board.is_seen("Only 24 of 48 named devices listed."));
}

TEST(ble_board_screen_says_how_many_are_listed_only_when_some_are_not)
{
    OpenBoard board;
    for (int i = 0; i < 40; i++) board.bluetooth.hear(static_cast<uint8_t>(i), i < 24 ? "Lamp" : "");
    board.finish_scan();
    EXPECT_FALSE(board.is_seen(""));
    board.turn("Named Only", false);
    EXPECT_TRUE(board.is_seen("Only 24 of 40 devices listed."));
    board.turn("Named Only", true);
    EXPECT_FALSE(board.is_seen("Only 24 of 40 devices listed."));
    EXPECT_FALSE(board.is_seen(""));
}

TEST(ble_board_screen_says_why_no_scan_runs)
{
    Scene scene;
    scene.first_start = ScanStart::BluetoothOff;
    OpenBoard board(scene);
    EXPECT_TRUE(board.shows("Bluetooth is off."));
    EXPECT_TRUE(board.shows("No scan yet."));
    board.run(500);
    EXPECT_TRUE(board.shows("Next scan in 30s"));
}

TEST(ble_board_screen_tells_an_interrupted_scan_from_bluetooth_that_is_off)
{
    OpenBoard board;
    board.bluetooth.end(ScanEnd::Interrupted);
    board.run(600);
    EXPECT_TRUE(board.shows("Scan interrupted."));
    EXPECT_FALSE(board.shows("Bluetooth is off."));
    board.click(board.control("Scan"));
    board.bluetooth.end(ScanEnd::BluetoothOff);
    board.run(600);
    EXPECT_TRUE(board.shows("Bluetooth is off."));
}

TEST(ble_board_screen_in_a_build_without_bluetooth)
{
    Scene scene;
    scene.is_built_in = false;
    OpenBoard board(scene);
    EXPECT_TRUE(board.shows("NimBLE observer role unavailable."));
    EXPECT_TRUE(board.shows("This build cannot scan BLE devices."));
    EXPECT_TRUE(board.shows("BLE scan is not available in this build."));
    board.click(board.control("Scan"));
    EXPECT_TRUE(board.shows("Demo scan ready."));
    board.click(board.control("Clear"));
    EXPECT_TRUE(board.shows("Demo list cleared."));
}

TEST(ble_board_screen_closes_from_every_state)
{
    EXPECT_TRUE(closes_and_stops<OpenBoard>([](OpenBoard &) {}));
    EXPECT_TRUE(closes_and_stops<OpenBoard>([](OpenBoard &board) {
        board.bluetooth.hear(1, "Lamp");
        board.finish_scan();
        lv_group_focus_obj(board.row_of("Lamp"));
    }));
    EXPECT_TRUE(closes_and_stops<OpenBoard>([](OpenBoard &board) { board.bluetooth.end(ScanEnd::Interrupted); }));
}

TEST(ble_board_screen_closes_when_it_was_not_built)
{
    EXPECT_TRUE(gives_up_without_a_scan(create_board_screen));
}
#endif
