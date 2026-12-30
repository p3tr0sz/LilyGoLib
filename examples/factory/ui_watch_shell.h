/**
 * @file      ui_watch_shell.h
 * @license   MIT
 * @date      2026-11-03
 *
 * Smartwatch-style shell: the watch face is home, swiping up opens a
 * vertical app list, and swiping right goes back. Include after ui_define.h.
 */
#pragma once

#include <vector>

#include "core/app/app_order.h"
#include "shell/app_catalog.h"

class AppHost;
/* The one open app (shell/app_host.h). */
AppHost &ui_app_host();

/* Take the app's resources, build it on the app tile and switch to it.
 * false: it was not opened and nothing changed on screen (its resources were refused, or the
 * screen is off); true otherwise — also when setup failed and the launcher went back. */
bool ui_launch_app(const AppDescription &app);

#if FACTORY_WATCH_UI

typedef enum {
    WATCH_VIEW_FACE,
    WATCH_VIEW_LIST,
    WATCH_VIEW_QUICK,   /* Quick settings shade, pulled down from the face */
    WATCH_VIEW_APP,
    WATCH_VIEW_LOCK,    /* Lock mode "Clock": idle clock page before the screen turns off */
} watch_view_t;

/* Shell (ui_watch_shell.cpp) */
void watch_shell_setup(lv_obj_t *home_tile);
void watch_shell_launch(const AppDescription &app, watch_view_t return_view);
/* A finger moves the page of the open app aside: what it was opened from shows under it. */
void watch_shell_show_under_app(void);
void watch_shell_on_app_exit(void);
void watch_shell_poll(void);
/* A button of the watch that no app wanted: the next look puts the display to sleep, or ends the dim clock. */
void watch_shell_button_clicked(void);
void watch_shell_show_face(bool anim);
void watch_shell_list_drag(int32_t dy);
void watch_shell_list_drag_end(bool open);
/* Quick settings shade: a swipe down on the face pulls it in from the top. dy is
 * how far down the finger has moved; open decides whether to settle or retract. */
void watch_shell_quick_drag(int32_t dy);
void watch_shell_quick_drag_end(bool open);
bool watch_shell_input_guard_active(void);
watch_view_t watch_shell_get_view(void);
void watch_shell_unlock(void);

/* Lock clock page (setupClock() in ui_main.cpp) */
void lock_clock_show(void);
void lock_clock_hide(void);

/* Watch face (ui_watch_face.cpp) */
lv_obj_t *watch_face_create(lv_obj_t *parent);
void watch_face_update(void);
void watch_face_rebuild(void);   /* After the slot settings change */
/* What a slot shows, with the built-in default resolved. */
watch_slot_setting_t watch_face_slot_resolved(uint8_t index);

/* Face editor and lock screen pages (ui_watch_face_edit.cpp) */
/* Apps in the app list's order (the person's saved order, then the rest);
 * returns how many it wrote to out. */
size_t watch_app_list_order(const AppDescription **out, size_t max);
/* The categories in the app list's order, shared with the face-corner picker so
 * its sections match the app list. */
std::vector<const char *> watch_app_category_order(void);
void watch_face_editor_build(lv_obj_t *content);
void watch_lock_screen_build(lv_obj_t *content);
/* Open the face editor as an app; slot >= 0 also opens that slot's choices. */
void watch_face_editor_open(int slot);

/* For what wants to be seen: lights the display at once if it is dark or off, and resets the idle timer. Called when
 * there is something to see. */
void watch_shell_wake(void);
/* The desktop, on the UI thread. Dark until a touch, also over what stays lit otherwise. */
void watch_shell_go_dark(void);
void watch_shell_set_brightness(uint8_t level);     /* of the backlight. Lights a dark display too */
/* Settings > Date & time (ui_clock_tools.cpp) */
void ui_clock_settings_build(lv_obj_t *content);

/* App list (ui_app_list.cpp) */
lv_obj_t *app_list_create(lv_obj_t *parent);
void app_list_update(void);
void app_list_scroll_to_top(void);    /* back on the categories, from the top */
/* Swipe right on the list: leaves the open category. false: the categories
 * were listed already, so the swipe goes back to the face. */
bool app_list_back(void);

/* Quick settings shade (ui_quick_settings.cpp) */
lv_obj_t *quick_settings_create(lv_obj_t *parent);
void quick_settings_prepare(void);   /* Sync controls to the hardware before showing */
void quick_settings_update(void);    /* Refresh the time and live states while shown */

#endif /* FACTORY_WATCH_UI */
