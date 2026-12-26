/**
 * @file  ui_resource_notice.h
 * @brief Tells the person why an app did not open: "Can't open BLE Scanner" over the reason its
 *        resources gave ("Not enough memory for Bluetooth (31 KB free)."). Only a vibration when there is no
 *        memory for the message either.
 */
#pragma once

void ui_resource_notice_show(const char *app_name, const char *reason);
