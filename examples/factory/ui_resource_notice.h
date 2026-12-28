/**
 * @file  ui_resource_notice.h
 * @brief What the person is told about an app that did not open or stopped, over everything.
 */
#pragma once

/* "Can't open BLE Scanner" over the reason its resources gave ("Not enough memory for Bluetooth (31 KB free)."). Only a
 * vibration when there is no memory for the message either. */
void ui_resource_notice_show(const char *app_name, const char *reason);

/* It threw, and the watch goes on; or it took the watch down with it. app_name: nullptr if nobody knows which one it was. */
void ui_app_stopped_notice_show(const char *app_name);
void ui_app_restarted_notice_show(const char *app_name);
