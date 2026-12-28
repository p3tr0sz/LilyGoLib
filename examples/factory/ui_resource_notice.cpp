/**
 * @file  ui_resource_notice.cpp
 * @brief Why an app did not open, or that it stopped, as the watch's standard message pop-up (ui_resource_notice.h).
 */
#include "ui_resource_notice.h"

#include "ui_define.h"
#include "core/memory/memory_room.h"

#include <stdio.h>

/* The pop-up takes 10.5 KB of LVGL's memory, measured in the simulator. */
static constexpr size_t ROOM_FOR_POPUP = 16 * 1024;

void ui_resource_notice_show(const char *app_name, const char *reason)
{
    char title[48];
    if (app_name && app_name[0]) {
        snprintf(title, sizeof(title), "Can't open %s", app_name);
    } else {
        snprintf(title, sizeof(title), "Can't open the app");
    }
    hw_haptic(HW_HAPTIC_FAILURE);
    /* LVGL restarts the watch when it is refused memory. The log has the reason too (core/lifecycle/ram_watch.h). */
    if (!memory_has_room_for(HeapToAsk::kPsram, ROOM_FOR_POPUP)) return;
    ui_msg_pop_up(title, reason && reason[0] ? reason : "What it needs is busy. Try again.");
}

/* watch-ux-guidelines.md 7.2 */
static void show_stopped(const char *app_name, const char *what_now)
{
    char title[48];
    if (app_name && app_name[0]) {
        snprintf(title, sizeof(title), "%s stopped", app_name);
    } else {
        snprintf(title, sizeof(title), "Something went wrong");
    }
    ui_msg_pop_up(title, what_now);
}

void ui_app_stopped_notice_show(const char *app_name) { show_stopped(app_name, "Back on the watch face."); }

void ui_app_restarted_notice_show(const char *app_name) { show_stopped(app_name, "The watch restarted to recover."); }
