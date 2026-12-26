/**
 * @file  open_scanner_screen.h
 * @brief A screen of the app on real LVGL, with a Bluetooth scanner that hears what the test says. The app's clock and
 *        LVGL's go on together.
 */
#pragma once

#include "apps/ble-scan/tests/fake_bluetooth.h"
#include "apps/ble-scan/ui/screens.h"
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
    typedef std::unique_ptr<AppScreen> (*Create)(const ScannerParts &parts);

    OpenScannerScreen(Create create, Letters letters, const Scene &scene) : create_(create), letters_(letters)
    {
        store.options = scene.options;
        bluetooth.result = scene.first_start;
        bluetooth.is_built_in = scene.is_built_in;
        open_again();
    }
    ~OpenScannerScreen() { close(); }       /* it uses the members below */

    void open_again() { open(create_({ bluetooth, store, lv_tick_get, memory.get(), letters_ })); }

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

    /* The control of the row with this title. */
    lv_obj_t *control(const char *title) { return lv_obj_get_child(lv_obj_get_parent(text(title)), -1); }
    std::string value(const char *title) { return lv_label_get_text(control(title)); }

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
    std::unique_ptr<AppScreen> app = create({ bluetooth, store, lv_tick_get, memory.get(), Letters::Ascii });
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
