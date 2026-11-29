/**
 * @file  ram_watch.h
 * @brief Logs internal RAM when an app opens and when it closes, with the change since it opened.
 *
 * An app that gives back everything it took closes within a few hundred bytes of where it opened;
 * a bigger drop is a leak. Called by the launcher: opened before the app's setup runs, closed in
 * menu_show() after the app's own cleanup.
 *
 *   open 'BLE Scan': free_internal=40960 largest_internal=20480
 *   close 'BLE Scan': free_internal=40912 (-48 since open) largest_internal=20480
 */
#pragma once

void ram_watch_app_opened(const char *app);

/* Does nothing unless an app was opened. */
void ram_watch_app_closed(void);
