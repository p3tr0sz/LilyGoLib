#if defined(LVGL_HOST_TEST)
/**
 * @file  watch_sub_pages_test.cpp
 * @brief The two sub-pages of the screen of the watch: a device and the options.
 */
#include "open_watch_screen.h"

#include "tools/host_test.h"

#include <utility>

using namespace ble_scan;

TEST(ble_watch_screen_opens_the_device_of_the_row_also_when_the_order_has_changed)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp", -40);
    watch.bluetooth.hear(2, "Fan", -60);
    watch.finish_scan();
    watch.click(watch.scan_button());
    watch.bluetooth.hear(2, "Fan", -30);        /* the first one now, but the list is not drawn again yet */
    watch.run(500);
    EXPECT_TRUE(watch.shows_before("Lamp", "Fan"));
    watch.open_device("Lamp");
    EXPECT_EQ(watch.value("Name"), "Lamp");
    EXPECT_EQ(watch.value("Address"), "c8:2b:96:11:04:01  Public");
    EXPECT_EQ(watch.value("Type"), "Conn Legacy");
}

TEST(ble_watch_screen_opens_the_device_of_every_row)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp", -40);
    watch.bluetooth.hear(2, "Fan", -60);
    watch.bluetooth.hear(3, "Lock", -80);
    watch.finish_scan();
    for (const auto &[name, address] : { std::pair("Fan", "c8:2b:96:11:04:02  Public"),
                                         std::pair("Lock", "c8:2b:96:11:04:03  Public") }) {
        watch.open_device(name);
        EXPECT_EQ(watch.value("Name"), name);
        EXPECT_EQ(watch.value("Address"), address);
        watch.go_back();
    }
}

TEST(ble_watch_screen_keeps_the_page_of_a_device_up_to_date)
{
    Scene scene;
    scene.options.is_auto_refresh = false;
    OpenWatch watch(scene);
    watch.bluetooth.hear(1, "Lamp", -40);
    watch.finish_scan();
    watch.open_device("Lamp");
    EXPECT_EQ(watch.value("Signal"), "-40 dBm");
    EXPECT_EQ(watch.value("Seen"), "1 scan, 4s ago");
    watch.run(2000);
    EXPECT_EQ(watch.value("Seen"), "1 scan, 6s ago");
    watch.run(41000);
    EXPECT_EQ(watch.value("Name"), "--");
    EXPECT_EQ(watch.value("Signal"), "--");
}

TEST(ble_watch_screen_opens_nothing_for_a_device_that_is_gone)
{
    Scene scene;
    scene.options.is_auto_refresh = false;
    OpenWatch watch(scene);
    watch.bluetooth.hear(1, "Lamp");
    watch.finish_scan();
    watch.run(39000);
    ScriptedInput &finger = ScriptedScreen::get().finger;       /* the list stays as it is under a finger */
    ScriptedScreen::get().press(finger, 5, 495);
    watch.run(4000);
    EXPECT_TRUE(watch.shows("Lamp"));
    watch.open_device("Lamp");
    EXPECT_FALSE(watch.shows("Address"));
    ScriptedScreen::get().lift(finger);
    watch.run(600);
    EXPECT_FALSE(watch.shows("Lamp"));
}

/* A double tap, or the tap of an impatient finger. */
TEST(ble_watch_screen_has_one_sub_page_at_a_time)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp", -40);
    watch.bluetooth.hear(2, "Fan", -60);
    watch.finish_scan();
    watch.click(watch.row_of("Lamp"));
    watch.click(watch.row_of("Lamp"));
    watch.click(watch.row_of("Fan"));
    watch.run(300);
    EXPECT_EQ(watch.sub_pages(), 1u);
    EXPECT_EQ(watch.value("Name"), "Fan");
    watch.go_back();
    EXPECT_EQ(watch.sub_pages(), 0u);
}

TEST(ble_watch_screen_opens_no_page_without_memory)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Lamp");
    watch.finish_scan();
    {
        lv_obj_t *const lamp = watch.row_of("Lamp"), *const options = lv_obj_get_parent(watch.text("Options"));
        LvglShortage nothing_left;
        watch.click(lamp);
        watch.click(options);
        EXPECT_EQ(nothing_left.refused(), 0);
    }
    EXPECT_EQ(watch.sub_pages(), 0u);
    watch.open_device("Lamp");
    EXPECT_EQ(watch.value("Name"), "Lamp");
}

TEST(ble_watch_screen_options_show_and_change_what_is_set)
{
    Scene scene;
    scene.options.is_active = false;
    scene.options.every = ScanEvery::Seconds60;
    OpenWatch watch(scene);
    watch.open_options();
    EXPECT_FALSE(lv_obj_has_state(watch.control("Active scan"), LV_STATE_CHECKED));
    EXPECT_TRUE(lv_obj_has_state(watch.control("Named only"), LV_STATE_CHECKED));
    EXPECT_TRUE(lv_obj_has_state(watch.control("Auto refresh"), LV_STATE_CHECKED));
    EXPECT_STREQ(lv_dropdown_get_options(watch.control("Every")), "15 s\n30 s\n60 s");
    EXPECT_EQ(lv_dropdown_get_selected(watch.control("Every")), 2u);

    watch.turn("Active scan", true);
    EXPECT_TRUE(watch.store.options.is_active);
    EXPECT_TRUE(watch.shows("4s active scan / 60s period"));
    watch.turn("Named only", false);
    EXPECT_TRUE(watch.shows("Showing all devices."));
    watch.turn("Auto refresh", false);
    EXPECT_TRUE(watch.shows("Auto refresh off."));
    watch.pick("Every", 0);
    EXPECT_TRUE(watch.store.options.every == ScanEvery::Seconds15);
    EXPECT_TRUE(watch.shows("Scan interval updated."));
}

TEST(ble_watch_screen_options_work_again_after_their_page_was_closed)
{
    OpenWatch watch;
    watch.open_options();
    watch.turn("Auto refresh", false);
    watch.go_back();
    watch.run(3000);
    watch.open_options();
    EXPECT_FALSE(lv_obj_has_state(watch.control("Auto refresh"), LV_STATE_CHECKED));
    watch.turn("Auto refresh", true);
    EXPECT_TRUE(watch.store.options.is_auto_refresh);
}
#endif
