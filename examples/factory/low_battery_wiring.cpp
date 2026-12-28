/**
 * @file  low_battery_wiring.cpp
 * @brief See low_battery_wiring.h.
 */
#include "low_battery_wiring.h"

#include <LilyGoLog.h>

#include "dark_display_wiring.h"
#include "ring_wiring.h"
#include "shell/low_battery_page.h"
#include "ui_define.h"
#include "ui_last_screen.h"
#include "ui_watch_shell.h"

LV_IMAGE_DECLARE(img_batter_low);

namespace {

constexpr uint32_t POLL_MS = 250;

std::optional<LowBattery> s_low_battery;

void not_now() { s_low_battery->put_off(lv_tick_get()); }

void wake_display()
{
#if FACTORY_WATCH_UI
    watch_shell_wake();
#else
    leave_clock_page();
#endif
}

/* The desktop can darken the display while the page is there. */
void light_when_dark()
{
#if FACTORY_WATCH_UI
    if (dark_display().is_dark()) wake_display();
#else
    if (hw_get_disp_backlight() > 0) return;
    user_setting_params_t settings;
    hw_get_user_setting(settings);
    hw_set_disp_backlight(settings.brightness_level);
#endif
}

/* Never destroyed, like the ring page: LVGL is gone before the statics go. */
LowBatteryPage &page()
{
    static LowBatteryPage &page = *new LowBatteryPage({ haptics(), wake_display, not_now, img_batter_low });
    return page;
}

Meanwhile meanwhile()
{
    if (is_ring_page_open()) return Meanwhile::Ring;
    return power_may_go_off() ? Meanwhile::Nothing : Meanwhile::Writing;
}

/* The next warning is for a watch that is still on after this: the chip refused, or it is the simulator. */
void switch_off()
{
    page().close();
    not_now();
    LILYGO_LOG_PRINTF("Low battery: switching off\n");
    if (!ui_switch_off(img_batter_low)) ui_say_not_switched_off();
}

/* Without memory for the page nothing counts down: once more later. NES on the pager draws over the page, and there the countdown
 * goes on unseen. */
void warn(LowBatteryAdvice advice)
{
    if (!page().open()) return not_now();
    if (!is_ring_page_open()) page().stay_on_top();
    if (advice == LowBatteryAdvice::WarnAndWait) page().show_waiting();
    else page().show_seconds(s_low_battery->seconds_left());
}

void poll_cb(lv_timer_t *)
{
    if (page().is_open()) light_when_dark();        /* also right before the end: after a refusal it must not count as dark */
    const uint32_t now_ms = lv_tick_get();
    if (s_low_battery->wants_reading(now_ms)) s_low_battery->read(read_battery(), now_ms);
    const LowBatteryAdvice advice = s_low_battery->tick(now_ms, meanwhile());
    switch (advice) {
    case LowBatteryAdvice::Nothing: return page().close();
    case LowBatteryAdvice::SwitchOff: return switch_off();
    case LowBatteryAdvice::Warn:
    case LowBatteryAdvice::WarnAndWait: return warn(advice);
    }
}

}   // namespace

void low_battery_start()
{
    s_low_battery.emplace();
    lv_timer_create(poll_cb, POLL_MS, nullptr);
}

#ifndef ARDUINO

void sim_set_low_battery_times(const LowBatteryTimes &times)
{
    page().close();
    s_low_battery.emplace(times);
}

bool sim_is_low_battery_shown() { return page().is_open(); }
uint32_t sim_low_battery_seconds_left() { return s_low_battery->seconds_left(); }

#endif
