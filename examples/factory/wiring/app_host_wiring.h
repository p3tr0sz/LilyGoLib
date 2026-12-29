/**
 * @file  app_host_wiring.h
 * @brief Connects the one open app (shell/app_host.h) and what the watch does around it (shell/watch_stage.h) to the display,
 *        the launcher, the theme and the messages. ui_app_host() and ui_launch_app() are declared in ui_watch_shell.h.
 */
#pragma once

#include "shell/watch_stage.h"

/* First of all, on the thread that runs LVGL: apps open and close on no other. */
void app_host_note_ui_thread();
void app_host_start(const LauncherScreen &screen);      /* once, when the launcher stands: from now on apps open */
void app_host_pass_buttons_on();        /* in each pass of the main loop, after the board has reported them */
