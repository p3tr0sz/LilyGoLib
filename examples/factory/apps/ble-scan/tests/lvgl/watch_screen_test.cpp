#if defined(LVGL_HOST_TEST)
/**
 * @file  watch_screen_test.cpp
 * @brief The screen of the watch: what it shows of the scanner, that a finger always gets the row it touches, and that
 *        it closes in every state. The simulator has no Bluetooth, so nothing else shows these.
 */
#include "open_watch_screen.h"

#include "tools/host_test.h"

using namespace ble_scan;

TEST(ble_watch_screen_starts_with_a_scan)
{
    OpenWatch watch;
    EXPECT_TRUE(watch.bluetooth.is_scanning());
    EXPECT_TRUE(watch.shows("Nearby"));
    EXPECT_TRUE(watch.shows("Scanning..."));
    EXPECT_TRUE(watch.shows("4s active scan / 30s period"));
    EXPECT_FALSE(watch.shows("Scanning for named devices..."));
    watch.run(2600);
    EXPECT_TRUE(watch.shows("Scanning for named devices..."));
}

TEST(ble_watch_screen_shows_the_devices_and_the_sum)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp", -60);
    watch.bluetooth.hear(2, "T-Watch", -90);
    watch.bluetooth.hear(3, "", -40);
    watch.finish_scan();
    EXPECT_TRUE(watch.shows("3 found, 2 named"));
    EXPECT_TRUE(watch.shows("Next scan in 30s"));
    EXPECT_TRUE(watch.shows_before("T-Watch", "Lamp"));
    EXPECT_TRUE(watch.shows("Conn Legacy \xC2\xB7 4s ago"));
    EXPECT_TRUE(watch.shows("-60 dBm"));
    EXPECT_FALSE(watch.shows("c8:2b:96:11:04:03"));
}

TEST(ble_watch_screen_shows_unnamed_devices_by_their_address)
{
    Scene scene;
    scene.options.is_named_only = false;
    OpenWatch watch(scene);
    watch.bluetooth.hear(3);
    watch.finish_scan();
    EXPECT_TRUE(watch.shows("c8:2b:96:11:04:03"));
    watch.open_device("c8:2b:96:11:04:03");
    EXPECT_TRUE(watch.shows("Device"));
    EXPECT_EQ(watch.value("Name"), "<unnamed>");
}

TEST(ble_watch_screen_shows_accents_and_a_title_without_them)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "K\xC3\xBC" "che \xF0\x9F\x8E\xA7");
    watch.finish_scan();
    EXPECT_TRUE(watch.shows("1 found, 1 named"));
    watch.open_device("K\xC3\xBC" "che ?");
    EXPECT_EQ(watch.value("Name"), "K\xC3\xBC" "che ?");
    EXPECT_TRUE(watch.shows("Kuche ?"));
}

TEST(ble_watch_screen_shows_24_of_the_devices)
{
    OpenWatch watch;
    for (int i = 0; i < 30; i++) {
        watch.bluetooth.hear(static_cast<uint8_t>(i), "Lamp " + std::to_string(i), static_cast<int8_t>(-30 - i));
    }
    watch.finish_scan();
    EXPECT_TRUE(watch.shows("30 found, 30 named"));
    EXPECT_TRUE(watch.shows("Lamp 23"));
    EXPECT_FALSE(watch.shows("Lamp 24"));
    EXPECT_TRUE(watch.shows("Only 24 of 30 named devices listed."));
}

TEST(ble_watch_screen_says_nothing_about_more_when_all_are_listed)
{
    OpenWatch watch;
    for (int i = 0; i < 48; i++) watch.bluetooth.hear(static_cast<uint8_t>(i), i < 24 ? "Lamp" : "");
    watch.finish_scan();
    EXPECT_TRUE(watch.shows("48 found, 24 named"));
    EXPECT_FALSE(watch.shows("Only 24 of 24 named devices listed."));
    EXPECT_FALSE(watch.shows("Only 24 of 48 devices listed."));
    watch.open_options();
    watch.turn("Named only", false);
    EXPECT_TRUE(watch.shows("Only 24 of 48 devices listed."));
}

/* The old list was drawn again under the finger, and the tap was lost. */
TEST(ble_watch_screen_does_not_draw_the_list_under_a_finger)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp");
    watch.finish_scan();
    lv_area_t area;
    lv_obj_t *row = watch.row_of("Lamp");
    lv_obj_scroll_to_view_recursive(row, LV_ANIM_OFF);
    watch.run(50);
    lv_obj_get_coords(row, &area);
    ScriptedInput &finger = ScriptedScreen::get().finger;
    ScriptedScreen::get().press(finger, (area.x1 + area.x2) / 2, area.y1 + 4);
    watch.run(6000);
    EXPECT_TRUE(watch.row_of("Lamp") == row);
    ScriptedScreen::get().lift(finger);
    watch.run(50);
    EXPECT_TRUE(watch.shows("Address"));
}

TEST(ble_watch_screen_clears_the_list_and_scans)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp");
    watch.finish_scan();
    watch.open_options();
    watch.click(watch.control("Clear"));
    EXPECT_TRUE(watch.bluetooth.is_scanning());
    watch.run(3000);
    EXPECT_FALSE(watch.shows("Lamp"));
    EXPECT_TRUE(watch.shows("Scanning for named devices..."));
}

TEST(ble_watch_screen_colours_the_status_and_the_signal)
{
    Scene scene;
    scene.first_start = ScanStart::BluetoothOff;
    OpenWatch watch(scene);
    lv_obj_t *status = watch.text("Bluetooth is off.");
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(status, LV_PART_MAIN), lv_color_hex(0xFF4444)));
    watch.bluetooth.result = ScanStart::Started;
    watch.click(watch.control("Scan"));
    watch.bluetooth.hear(1, "Lamp", -80);
    watch.finish_scan();
    status = watch.text("1 found, 1 named");
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(status, LV_PART_MAIN), lv_color_hex(0xA0A0A0)));
    lv_obj_t *icon = lv_obj_get_child(watch.row_of("Lamp"), 0);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(icon, LV_PART_MAIN), lv_color_hex(0xFF6B35)));
}

TEST(ble_watch_screen_tells_an_interrupted_scan_from_bluetooth_that_is_off)
{
    OpenWatch watch;
    watch.bluetooth.end(ScanEnd::Interrupted);
    watch.run(600);
    EXPECT_TRUE(watch.shows("Scan interrupted."));
    EXPECT_FALSE(watch.shows("Bluetooth is off."));
    watch.click(watch.control("Scan"));
    watch.bluetooth.end(ScanEnd::BluetoothOff);
    watch.run(600);
    EXPECT_TRUE(watch.shows("Bluetooth is off."));
}

TEST(ble_watch_screen_in_a_build_without_bluetooth)
{
    Scene scene;
    scene.is_built_in = false;
    OpenWatch watch(scene);
    EXPECT_TRUE(watch.shows("Bluetooth scanning isn't in this build"));
    EXPECT_FALSE(lv_obj_is_visible(watch.text("")));
    watch.click(watch.control("Scan"));
    EXPECT_TRUE(watch.shows("Demo scan ready."));
    watch.open_options();
    watch.turn("Named only", false);
    EXPECT_TRUE(watch.store.options.is_named_only);
    watch.click(watch.control("Clear"));
    EXPECT_TRUE(watch.shows("Demo list cleared."));
    watch.run(60000);
    EXPECT_EQ(watch.bluetooth.log, "");
}

TEST(ble_watch_screen_closes_from_every_state)
{
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &) {}));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) {
        watch.bluetooth.hear(1, "Lamp");
        watch.run(2600);
    }));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) { watch.finish_scan(); }));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) { watch.open_options(); }));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) {
        watch.bluetooth.hear(1, "Lamp");
        watch.run(2600);
        watch.open_device("Lamp");
    }));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) {
        watch.open_options();
        watch.click(s_back_button);
        watch.run(50);
    }));
}

namespace {

template <ScanStart RESULT> struct WatchThatFails : OpenWatch {
    WatchThatFails() : OpenWatch({ ScanOptions(), RESULT, RESULT != ScanStart::NotInThisBuild }) {}
};

}   // namespace

TEST(ble_watch_screen_closes_after_an_error)
{
    EXPECT_TRUE(closes_and_stops<WatchThatFails<ScanStart::Failed>>([](OpenWatch &) {}));
    EXPECT_TRUE(closes_and_stops<WatchThatFails<ScanStart::BluetoothOff>>([](OpenWatch &watch) { watch.run(1000); }));
    EXPECT_TRUE(closes_and_stops<WatchThatFails<ScanStart::NotInThisBuild>>([](OpenWatch &) {}));
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) { watch.bluetooth.end(ScanEnd::Interrupted); }));
}

TEST(ble_watch_screen_closes_when_it_was_not_built)
{
    ScriptedScreen::get();
    FakeMemory memory;
    FakeBluetooth bluetooth;
    FakeStore store;
    create_watch_screen({ bluetooth, store, lv_tick_get, memory.get(), Letters::Latin }).screen.reset();
    EXPECT_EQ(bluetooth.log, "");
    EXPECT_TRUE(gives_up_without_a_scan(create_watch_screen));
}

TEST(ble_watch_screen_opens_again_at_once)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp");
    watch.run(2600);
    watch.close();
    watch.open_again();
    EXPECT_TRUE(watch.bluetooth.is_scanning());
    EXPECT_FALSE(watch.shows("Lamp"));
    watch.bluetooth.hear(2, "Fan");
    watch.run(2600);
    EXPECT_TRUE(watch.shows("Fan"));
}
#endif
