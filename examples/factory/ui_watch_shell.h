/**
 * @file      ui_watch_shell.h
 * @license   MIT
 * @date      2026-11-03
 *
 * Smartwatch-style shell: the watch face is home, swiping up opens a
 * vertical app list, and swiping right goes back. Include after ui_define.h.
 */
#pragma once

/* ── App registry (filled by register_app() in ui_main.cpp) ── */
typedef struct {
    const char *name;
    const lv_img_dsc_t *icon;
    app_t *app_func;
    const char *category;   /* Filter chip in the app list: "WiFi", "NFC", … (never NULL) */
} ui_app_entry_t;

/* The category a registered app name belongs to; "Tools" when it has no
 * explicit one. Keyed on the name passed to register_app() (before the
 * watch_name remap). Defined in ui_main.cpp (app_categories[]). */
const char *ui_app_category_for(const char *name);

/* A one-line "what this does" for a registered app name, or NULL when none is
 * known. Shown under the name in the app list and as the body in the Help app.
 * Keyed on the name passed to register_app(). Defined in ui_main.cpp
 * (app_help[]). The web desktop's "?" button has its own copy in
 * /sd/web/help.txt, which describes the web windows rather than these screens. */
const char *ui_app_help_for(const char *name);

/* The name an app was registered under (register_app) for the name the registry shows: the watch
 * renames a few ("BLE Scan" shows as "BLE Scanner", watch_app_names in ui_main.cpp). Any other
 * name comes back unchanged. */
const char *ui_app_register_name(const char *name);

uint32_t ui_app_registry_count(void);
const ui_app_entry_t *ui_app_registry_get(uint32_t index);
const ui_app_entry_t *ui_app_registry_find(const char *name);

/* Take the app's resources (app_t.resources), build it on the app tile and switch to it.
 * false: it was not opened and nothing changed on screen (its resources were refused, or the
 * screen is off); true otherwise — also when setup failed and the launcher went back. */
bool ui_launch_app(app_t *app);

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
void watch_shell_launch(app_t *app, watch_view_t return_view);
void watch_shell_on_app_exit(void);
void watch_shell_poll(void);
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
uint32_t watch_app_name_hash(const char *name);
const ui_app_entry_t *watch_app_find_by_hash(uint32_t hash);
/* Apps in the app list's order (the person's saved order, then the rest);
 * returns how many it wrote to out. */
uint32_t watch_app_list_order(const ui_app_entry_t **out, uint32_t max);
/* The category order ("All" first), shared with the face-corner picker so
 * its sections match the app list. Writes the entry count to *count. */
const char *const *watch_app_category_order(uint32_t *count);
void watch_face_editor_build(lv_obj_t *content);
void watch_lock_screen_build(lv_obj_t *content);
/* Open the face editor as an app; slot >= 0 also opens that slot's choices. */
void watch_face_editor_open(int slot);

/* Stopwatch, Timer and Alarm apps (ui_watch_clock.cpp: ui_stopwatch_main, …).
 * The engine runs while the apps are closed and rings over any screen. */
void watch_clock_init(void);
/* Milliseconds until the next timer or alarm is due, for the light-sleep wake-up;
 * 0 when nothing is due. */
uint32_t watch_clock_next_wake_ms(void);
/* Turns the screen back on if it is off (simulator overlay) and resets the idle timer. */
void watch_shell_wake(void);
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
