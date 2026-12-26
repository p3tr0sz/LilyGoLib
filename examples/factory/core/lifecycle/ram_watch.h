/**
 * @file  ram_watch.h
 * @brief Logs internal RAM when an app opens and when it closes, with the change since it opened.
 *
 * An app that gives back everything it took closes within a few hundred bytes of where it opened;
 * a bigger drop is a leak. Called by the launcher: opened before the app's resources are taken,
 * closed in menu_show() after the app's cleanup and the release of its resources.
 *
 *   open 'BLE Scan': free_internal=40960 largest_internal=20480
 *   close 'BLE Scan': free_internal=40912 (-48 since open) largest_internal=20480
 *   refused 'BLE Scan': Not enough memory for Bluetooth (31 KB free).
 */
#pragma once

class AppRamObserver;   /* core/memory/app_ram_observer.h */

/* Who else hears of every open, refusal and close, after its log line; nullptr for no one. It must
 * outlive the watch, or be taken away again. */
void ram_watch_set_observer(AppRamObserver *observer);

void ram_watch_app_opened(const char *app);

/* The app did not get its resources or its memory and did not open. Does nothing unless one was opened. */
void ram_watch_app_refused(const char *reason);

/* Does nothing unless an app was opened. */
void ram_watch_app_closed(void);
