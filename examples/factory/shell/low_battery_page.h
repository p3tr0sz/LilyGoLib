/**
 * @file  low_battery_page.h
 * @brief The page over everything while the watch counts down to switching itself off, because its battery is almost empty.
 *        When it warns, and for how long, is for services/power/low_battery.h to say.
 *
 * It lies on LVGL's top layer like the ring page, which covers it. UI thread only.
 */
#pragma once

#include "services/display/display.h"
#include "services/haptics/haptics.h"
#include "ui_kit/key_holder.h"

#include <optional>

struct LowBatteryPageParts {
    Haptics &haptics;
    void (*wake_display)();
    void (*not_now)();                      /* the button. The page is closed by then */
    const lv_image_dsc_t &picture;
};

class LowBatteryPage {
public:
    explicit LowBatteryPage(const LowBatteryPageParts &parts) : parts_(parts) {}
    ~LowBatteryPage() { close(); }
    LowBatteryPage(const LowBatteryPage &) = delete;
    LowBatteryPage &operator=(const LowBatteryPage &) = delete;

    /* Lights the display and vibrates once. false: LVGL has no memory for it, and a toast says so. */
    bool open();
    void close();
    bool is_open() const { return page_ != nullptr; }

    /* Only while it is open. */
    void show_seconds(uint32_t seconds);
    void show_waiting();
    void stay_on_top();                     /* over a message that came since */

private:
    void build(lv_obj_t *layer);
    void add_picture();
    void add_button();
    void take_keys();

    static void not_now_cb(lv_event_t *event);

    const LowBatteryPageParts parts_;
    lv_obj_t *page_ = nullptr, *text_ = nullptr, *button_ = nullptr;
    std::optional<KeyHolder> keys_;
    std::optional<ScreenStaysOn> stays_on_;
};
