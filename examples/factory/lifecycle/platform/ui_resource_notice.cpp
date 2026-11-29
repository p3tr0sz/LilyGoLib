/**
 * @file  ui_resource_notice.cpp
 * @brief Why an app did not open, as the watch's standard message pop-up (ui_resource_notice.h).
 */
#include "ui_resource_notice.h"

#include "../../ui_define.h"

#include <stdio.h>

void ui_resource_notice_show(const char *app_name, const char *reason)
{
    char title[48];
    if (app_name && app_name[0]) {
        snprintf(title, sizeof(title), "Can't open %s", app_name);
    } else {
        snprintf(title, sizeof(title), "Can't open the app");
    }
    hw_haptic(HW_HAPTIC_FAILURE);
    ui_msg_pop_up(title, reason && reason[0] ? reason : "What it needs is busy. Try again.");
}
