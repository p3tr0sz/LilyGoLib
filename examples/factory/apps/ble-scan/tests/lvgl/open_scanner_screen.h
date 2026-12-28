/**
 * @file  open_scanner_screen.h
 * @brief A screen of the app on real LVGL, with a Bluetooth scanner that hears what the test says. The app's clock and
 *        LVGL's go on together.
 */
#pragma once

#include "apps/ble-scan/tests/fake_bluetooth.h"
#include "apps/ble-scan/ui/screens.h"
#include "ui_kit/cards.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/lvgl_memory.h"

#include <new>
#include <stdio.h>

namespace ble_scan {

struct Scene {
    ScanOptions options;
    ScanStart first_start = ScanStart::Started;
    bool is_built_in = true;
};

class OpenScannerScreen : public AppOnPage {
public:
    typedef AppInstance (*Create)(const ScannerParts &parts);

    OpenScannerScreen(Create create, Letters letters, const Scene &scene) : create_(create), letters_(letters)
    {
        store.options = scene.options;
        bluetooth.result = scene.first_start;
        bluetooth.is_built_in = scene.is_built_in;
        open_again();
    }
    ~OpenScannerScreen() { close(); }       /* it uses the members below */

    void open_again()
    {
        AppInstance app = create_({ bluetooth, store, lv_tick_get, memory.get(), letters_ });
        power_ = app.power;
        open(std::move(app.screen));
    }

    /* As the shell tells the app; one that does not listen hears nothing. */
    void screen_off() { if (power_) power_->screen_off(); }
    void screen_on() { if (power_) power_->screen_on(); }

    /* How many places of the display were to be drawn again in this time. */
    int drawn_within(uint32_t ms)
    {
        int count = 0;
        const lv_event_cb_t count_one = [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); };
        lv_display_t *display = lv_display_get_default();
        lv_display_add_event_cb(display, count_one, LV_EVENT_INVALIDATE_AREA, &count);
        run(ms);
        lv_display_remove_event_cb_with_user_data(display, count_one, &count);
        return count;
    }

    /* Four seconds, then the end, and the tick that sees it. */
    void finish_scan()
    {
        run(4000);
        bluetooth.end();
        run(600);
    }

    void click(lv_obj_t *widget) { lv_obj_send_event(widget, LV_EVENT_CLICKED, nullptr); }
    lv_obj_t *text(const char *text) { return find_text(whole_page(), text); }
    bool shows(const char *text) { return this->text(text) != nullptr; }

    void hear_lamps(int count)
    {
        for (int i = 0; i < count; i++) bluetooth.hear(static_cast<uint8_t>(100 + i), "Lamp " + std::to_string(i), -70);
    }

    /* The control of the row with this title. */
    lv_obj_t *control(const char *title) { return ui_row_control(lv_obj_get_parent(text(title))); }
    std::string value(const char *title) { return whole_text(control(title)); }

    lv_obj_t *button(const char *verb) { return lv_obj_get_parent(text(verb)); }

    void turn(const char *title, bool on)
    {
        lv_obj_set_state(control(title), LV_STATE_CHECKED, on);
        lv_obj_send_event(control(title), LV_EVENT_VALUE_CHANGED, nullptr);
    }

    void pick(const char *title, uint32_t option)
    {
        lv_dropdown_set_selected(control(title), option);
        lv_obj_send_event(control(title), LV_EVENT_VALUE_CHANGED, nullptr);
    }

    FakeMemory memory;
    FakeBluetooth bluetooth;
    FakeStore store;

private:
    Create create_;
    Letters letters_;
    PowerListener *power_ = nullptr;
};

/* For closes_properly(): afterwards nothing scans, and what is still heard reaches nobody. */
template <typename Screen, typename Prepare> bool closes_and_stops(Prepare prepare)
{
    bool has_stopped = true;
    const bool closed = closes_properly<Screen>([&](Screen &screen) {
        prepare(screen);
        screen.close();
        has_stopped &= !screen.bluetooth.is_scanning();
        const size_t calls = screen.bluetooth.log.size();
        screen.bluetooth.hear(1, "Late");
        screen.bluetooth.end();
        screen.run(1500);
        has_stopped &= screen.bluetooth.log.size() == calls;        /* no timer starts another scan */
    });
    return closed && has_stopped;
}

/* build() gives up at its first widget, as it does when LVGL has no memory, and the shell closes the app. Not with the
 * simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
inline bool gives_up_without_a_scan(OpenScannerScreen::Create create)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return true;
    }
    lv_obj_t *page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    FakeMemory memory;
    FakeBluetooth bluetooth;
    FakeStore store;
    bool has_thrown = false;
    std::unique_ptr<AppScreen> app = create({ bluetooth, store, lv_tick_get, memory.get(), Letters::Ascii }).screen;
    try {
        LvglShortage nothing_left;
        app->build(page);
    } catch (const std::bad_alloc &) {
        has_thrown = true;
    }
    app.reset();
    lv_obj_delete(page);
    ScriptedScreen::get().run(1500);
    return has_thrown && bluetooth.log.empty();
}

}   // namespace ble_scan
