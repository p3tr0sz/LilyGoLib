/**
 * @file  pause_messages.h
 * @brief What the web desktop is told just before its connection goes, so that it can say why (docs/web-api.md,
 *        Events). Published while the link is still up. UI thread.
 */
#pragma once

/* system.wifi.pausing {by, app}: Wi-Fi goes off for `by` ("Bluetooth") while the app is open. */
void tell_desktop_wifi_pauses(const char *by);

/* system.desktop.pausing {app}: the web desktop alone goes off the network. */
void tell_desktop_it_pauses(const char *by);
