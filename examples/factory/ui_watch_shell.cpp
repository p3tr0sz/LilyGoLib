/**
 * @file      ui_watch_shell.cpp
 * @license   MIT
 * @date      2026-11-03
 *
 * Navigation for the smartwatch shell:
 *   watch face --swipe up--> app list --tap--> app
 *   back (swipe right) returns app -> list (or face, if launched from a face slot) -> face.
 * Idle time on the face or list turns the screen off; any wake source returns to the face.
 * In an app, and while a desktop is connected, it goes dark instead (shell/dark_display.h).
 * With lock mode "Clock", idle first shows a clock page for one more timeout.
 * With lock mode "Always on" (AOD), idle keeps the dim clock on instead of turning off.
 * A click on either button does at once what idle time does, without the clock page in between.
 */
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "wiring/ring_wiring.h"
#include "wiring/dark_display_wiring.h"
#include "wiring/mesh_wiring.h"
#include "web_server.h"
#include "services/crash_log/crash_log.h"
#include "services/display/display.h"
#include "shell/app_host.h"
#include "shell/sim_black_screen.h"
#include "shell/sleep_wish.h"

#if FACTORY_WATCH_UI

#define WATCH_WAKE_GUARD_MS     500
#define WATCH_LIST_OPEN_MS      220
#define WATCH_LIST_CLOSE_MS     180
#define WATCH_UPDATE_PERIOD_MS  1000

static lv_obj_t *home_tile;
static lv_obj_t *face;
static lv_obj_t *list;
static lv_obj_t *list_back_target;
static lv_obj_t *quick;             /* Quick settings shade */
static lv_obj_t *quick_back_target;
static lv_timer_t *update_timer;
static watch_view_t view = WATCH_VIEW_FACE;
static watch_view_t app_return_view = WATCH_VIEW_LIST;
static uint32_t wake_tick;
static bool wake_guard;
static SleepWish sleep_wish;
static bool aod_active;              /* Always-on display: the dim clock is held on */
static uint8_t aod_saved_brightness;
#ifndef ARDUINO
static lv_obj_t *screen_off_overlay;
static lv_obj_t *aod_dim_overlay;   /* The simulator has no backlight: dim with an overlay */
#endif

static int32_t screen_width(void)
{
    return lv_display_get_horizontal_resolution(NULL);
}

static int32_t screen_height(void)
{
    return lv_display_get_vertical_resolution(NULL);
}

static void anim_set_x(void *obj, int32_t v) { lv_obj_set_x((lv_obj_t *)obj, v); }

static void anim_set_y(void *obj, int32_t v) { lv_obj_set_y((lv_obj_t *)obj, v); }

static void list_reset_hidden(void)
{
    lv_anim_delete(list, NULL);
    lv_obj_add_flag(list, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(list, 0, 0);
}

static void slide(lv_obj_t *panel, lv_anim_exec_xcb_t exec_cb, int32_t from, int32_t to,
                  uint32_t duration, lv_anim_completed_cb_t ready_cb)
{
    lv_anim_delete(panel, NULL);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, panel);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, duration);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&a, exec_cb);
    if (ready_cb) {
        lv_anim_set_completed_cb(&a, ready_cb);
    }
    lv_anim_start(&a);
}

static void list_hidden_ready_cb(lv_anim_t *)
{
    list_reset_hidden();
    /* Next time the list opens from the face it starts at the top. */
    app_list_scroll_to_top();
}

static void quick_reset_hidden(void)
{
    if (!quick) return;
    lv_anim_delete(quick, NULL);
    lv_obj_add_flag(quick, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(quick, 0, -screen_height());
}

static void quick_hidden_ready_cb(lv_anim_t *) { quick_reset_hidden(); }

watch_view_t watch_shell_get_view(void)
{
    return view;
}

bool watch_shell_input_guard_active(void)
{
    if (!wake_guard) return false;
    if (lv_tick_elaps(wake_tick) >= WATCH_WAKE_GUARD_MS) {
        wake_guard = false;
        return false;
    }
    return true;
}

void watch_shell_show_face(bool anim)
{
    view = WATCH_VIEW_FACE;
    watch_face_update();
    /* The shade retracts up, the way it came in. */
    if (quick && !lv_obj_has_flag(quick, LV_OBJ_FLAG_HIDDEN)) {
        if (anim) {
            slide(quick, anim_set_y, lv_obj_get_y(quick), -screen_height(),
                          WATCH_LIST_CLOSE_MS, quick_hidden_ready_cb);
        } else {
            quick_reset_hidden();
        }
    }
    if (!anim || lv_obj_has_flag(list, LV_OBJ_FLAG_HIDDEN)) {
        list_reset_hidden();
        return;
    }
    /* Back is a rightward swipe, so the list leaves to the right: from its style
     * x, because after the swipe slid it out the laid-out x is a frame behind. */
    slide(list, anim_set_x, lv_obj_get_style_x(list, LV_PART_MAIN), screen_width(),
                 WATCH_LIST_CLOSE_MS, list_hidden_ready_cb);
}

void watch_shell_quick_drag(int32_t dy)
{
    if (view != WATCH_VIEW_FACE || !quick) return;
    int32_t height = screen_height();
    dy = LV_CLAMP(0, dy, height);
    lv_anim_delete(quick, NULL);
    if (lv_obj_has_flag(quick, LV_OBJ_FLAG_HIDDEN)) {
        quick_settings_prepare();
        lv_obj_remove_flag(quick, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_pos(quick, 0, -height + dy);
}

void watch_shell_quick_drag_end(bool open)
{
    if (view != WATCH_VIEW_FACE || !quick || lv_obj_has_flag(quick, LV_OBJ_FLAG_HIDDEN)) return;
    if (open) {
        view = WATCH_VIEW_QUICK;
        slide(quick, anim_set_y, lv_obj_get_y(quick), 0, WATCH_LIST_OPEN_MS, NULL);
    } else {
        slide(quick, anim_set_y, lv_obj_get_y(quick), -screen_height(),
                      WATCH_LIST_CLOSE_MS, quick_hidden_ready_cb);
    }
}

void watch_shell_list_drag(int32_t dy)
{
    if (view != WATCH_VIEW_FACE) return;
    int32_t height = screen_height();
    dy = LV_CLAMP(0, dy, height);
    lv_anim_delete(list, NULL);
    if (lv_obj_has_flag(list, LV_OBJ_FLAG_HIDDEN)) {
        app_list_update();
        lv_obj_remove_flag(list, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_pos(list, 0, height - dy);
}

void watch_shell_list_drag_end(bool open)
{
    if (view != WATCH_VIEW_FACE || lv_obj_has_flag(list, LV_OBJ_FLAG_HIDDEN)) return;
    if (open) {
        view = WATCH_VIEW_LIST;
        slide(list, anim_set_y, lv_obj_get_y(list), 0, WATCH_LIST_OPEN_MS, NULL);
    } else {
        slide(list, anim_set_y, lv_obj_get_y(list), screen_height(),
                     WATCH_LIST_CLOSE_MS, list_hidden_ready_cb);
    }
}

void watch_shell_launch(const AppDescription &app, watch_view_t return_view)
{
    if (watch_shell_input_guard_active()) return;
    /* A second rapid tap (before the first app finishes opening) would build a
     * second app UI into the same container, stacking them. Ignore launches
     * while an app is already open/opening; exiting resets `view`. */
    if (view == WATCH_VIEW_APP) return;
    const watch_view_t tapped_from = view;
    app_return_view = return_view;
    view = WATCH_VIEW_APP;
    /* Pushes the app's category accent (Vivid/Expressive). Not opened (its resources were
     * refused): stay on the view that was tapped, so the next tap works. */
    if (!ui_launch_app(app)) view = tapped_from;
}

/* What the open app was opened from, as the person will find it. */
static void show_return_view(void)
{
    quick_reset_hidden();  /* An app opened from the shade must not leave it behind */
    if (app_return_view == WATCH_VIEW_FACE) {
        list_reset_hidden();
        watch_face_update();
    } else {
        lv_obj_remove_flag(list, LV_OBJ_FLAG_HIDDEN);
        app_list_update();
    }
}

void watch_shell_show_under_app(void)
{
    if (view == WATCH_VIEW_APP) ui_with_theme_accent(show_return_view);
}

/* A dark display is lit by the shell's next look, once the launcher is there. */
void watch_shell_on_app_exit(void)
{
    if (view != WATCH_VIEW_APP) return;
    ui_app_accent_pop();   /* back to the theme accent for the launcher/face */
    show_return_view();
    view = app_return_view;
}

static void lock_show(void)
{
    list_reset_hidden();
    quick_reset_hidden();
    app_list_scroll_to_top();
    view = WATCH_VIEW_LOCK;
    lock_clock_show();
    /* The screen turns off after another full timeout. */
    lv_display_trigger_activity(NULL);
}

/* ── Always-on display (lock mode "Always on") ──
 * Keep the dim clock on when idle instead of turning the screen off. A true
 * always-on display would drop into light sleep and wake a timer each minute to
 * redraw (watch-ui-roadmap.md "Always-on display"); this first version holds the
 * clock on at a minimal backlight, so it costs more battery than that — enough
 * to prove the UX, to be optimised when checked on hardware. The clock page keeps
 * its own 1 s timer (lock_clock_show) and handles tap/swipe to wake. */
/* Returns the level from before. */
static uint8_t aod_end(void)
{
    aod_active = false;
#ifndef ARDUINO
    if (aod_dim_overlay) {
        lv_obj_delete(aod_dim_overlay);
        aod_dim_overlay = NULL;
    }
#endif
    return aod_saved_brightness;
}

static void aod_clear(void)
{
    if (aod_active) hw_inc_brightness(aod_end());
}

static void aod_show(void)
{
    lock_show();                    /* shows the clock page; view = WATCH_VIEW_LOCK */
    aod_active = true;
    aod_saved_brightness = hw_get_disp_backlight();
    hw_dec_brightness(DIM_CLOCK_LEVEL);
#ifndef ARDUINO
    aod_dim_overlay = sim_create_dim_layer();
#endif
}

static void lock_page_to_face(void)
{
    lock_clock_hide();
    view = WATCH_VIEW_FACE;
    watch_face_update();
}

void watch_shell_unlock(void)
{
    if (view != WATCH_VIEW_LOCK) return;
    aod_clear();
    lock_page_to_face();
    lv_display_trigger_activity(NULL);
}

static void screen_wake(uint8_t brightness)
{
    aod_clear();
    lock_clock_hide();
    list_reset_hidden();
    quick_reset_hidden();
    app_list_scroll_to_top();
    view = WATCH_VIEW_FACE;
    crash_step("reads for the face");
    watch_face_update();
    crash_step("draws the face");
    lv_refr_now(NULL);
    crash_step("backlight goes on");
    hw_inc_brightness(brightness);
    crash_step("backlight is on");
    hw_enable_feedback();
    /* The touch that woke the watch must not also press a face slot. */
    wake_tick = lv_tick_get();
    sleep_wish.display_was_lit(wake_tick);
    wake_guard = true;
    lv_indev_reset(NULL, NULL);
    lv_display_trigger_activity(NULL);
}

#ifndef ARDUINO
/* Desktop has no light sleep, so show the "off" screen until a click. */
static uint8_t screen_off_brightness;

static void screen_off_overlay_cb(lv_event_t *)
{
    lv_obj_delete_async(screen_off_overlay);
    screen_off_overlay = NULL;
    screen_wake(screen_off_brightness);
}
#endif

static void screen_off(void)
{
    uint8_t brightness = dark_display().is_dark() ? dark_display().leave_unlit() : hw_get_disp_backlight();
    hw_disable_feedback();
#ifdef ARDUINO
    hw_dec_brightness(0);
    /* A due alarm or timer wakes the watch so it can ring. */
    hw_low_power_loop(ring_next_wake_ms());
#ifdef NO_ENTER_LIGHT_SLEEP
    pinMode(0, INPUT_PULLUP);
    while (digitalRead(0) == HIGH) {
        delay(10);
    }
#endif
    screen_wake(brightness);
#else
    screen_off_brightness = brightness;
    sim_remove_black_screen_of_dark_display();
    screen_off_overlay = sim_create_black_screen("Screen off (simulator) - click to wake");
    lv_obj_add_event_cb(screen_off_overlay, screen_off_overlay_cb, LV_EVENT_CLICKED, NULL);
#endif
}

void watch_shell_wake(void)
{
    if (dark_display().is_dark()) {
        dark_display().light_now();
        return;
    }
#ifndef ARDUINO
    if (screen_off_overlay) {
        lv_obj_delete(screen_off_overlay);
        screen_off_overlay = NULL;
        screen_wake(screen_off_brightness);
        return;
    }
#endif
    if (aod_active) {
        /* Always-on: a wake source returns to the face and restores the backlight. */
        watch_shell_unlock();
        return;
    }
    /* On hardware the screen is already on: screen_off() returns only after waking. */
    lv_display_trigger_activity(NULL);
}

/* ── Dark display ──
 * After the display timeout an open app keeps running with the backlight off (no light sleep, so music, recording, scans and
 * timers carry on); the next touch or button turns it back on in the same app, and that touch presses nothing. What must stay
 * lit has a ScreenStaysOn (services/display/).
 * watch-ux-guidelines.md 9.1: screen time is the biggest cost. */

/* What to come back to: never the dim clock, which has a touch of its own. */
static uint8_t level_before_dark(void)
{
    const uint8_t level = aod_active ? aod_end() : hw_get_disp_backlight();
    if (view == WATCH_VIEW_LOCK) lock_page_to_face();
    return level;
}

void watch_shell_go_dark(void)
{
#ifndef ARDUINO
    if (screen_off_overlay) return;
#endif
    if (dark_display().is_dark()) return;
    const uint8_t level = level_before_dark();
    hw_set_disp_backlight(0);       /* at once: whoever asked waits for the answer */
    dark_display().go_dark(DarkScreen::signs(), level);
}

void watch_shell_set_brightness(uint8_t level)
{
    if (dark_display().is_dark()) {
        dark_display().light_at(level);
        return;
    }
    if (aod_active) {
        aod_saved_brightness = level;
        watch_shell_unlock();
    }
#ifndef ARDUINO
    if (screen_off_overlay) {
        screen_off_brightness = level;
        watch_shell_wake();
    }
#endif
    hw_set_disp_backlight(level);
}

/* Light sleep would stop the app, Wi-Fi under a connected desktop, or a mesh that goes on or has sent the rest in a moment. */
static bool must_stay_awake(void)
{
#if FACTORY_WEB
    if (web_server_keep_awake()) return true;
#endif
    return view == WATCH_VIEW_APP || must_mesh_stay_awake();
}

void watch_shell_button_clicked(void) { sleep_wish.button_was_clicked(lv_tick_get()); }

/* Nobody has touched the watch for the display timeout, and nothing wants to be seen. */
static bool is_idle_for_long(const DisplaySigns &signs)
{
    if (!display_may_go_dark()) {
        /* The timeout starts when nothing holds the display lit any more, or what ends by itself would be gone before it
         * is read. Not in the dark, where activity lights the display. */
        if (!dark_display().is_dark()) lv_display_trigger_activity(NULL);
        return false;
    }
    /* Display timeout setting: 0 keeps the screen on. */
    uint32_t timeout = hw_get_disp_timeout_ms();
    return timeout != 0 && signs.idle_ms >= timeout;
}

void watch_shell_poll(void)
{
#ifndef ARDUINO
    if (screen_off_overlay) return;
#endif
    const DisplaySigns signs = DarkScreen::signs();
    if (dark_display().light_when_wanted(signs)) {
        sleep_wish.display_was_lit(lv_tick_get());
        return;
    }

    const bool is_dark = dark_display().is_dark();
    const bool is_sleep_wished = sleep_wish.take() && !is_dark;
    if (is_sleep_wished && aod_active) {
        watch_shell_unlock();
        return;
    }
    if (!is_sleep_wished && !is_idle_for_long(signs)) return;
    if (must_stay_awake()) {
        if (!is_dark) dark_display().go_dark(signs, level_before_dark());
        return;
    }
    uint8_t lock_mode = hw_get_watch_lock_mode();
    if (!is_dark && view != WATCH_VIEW_LOCK && lock_mode == WATCH_LOCK_CLOCK && !is_sleep_wished) {
        lock_show();
        return;
    }
    if (!is_dark && view != WATCH_VIEW_LOCK && lock_mode == WATCH_LOCK_AOD) {
        aod_show();
        return;
    }
    if (aod_active) return;     /* Always-on: hold the dim clock, never turn the screen off. */
    screen_off();
}

static void update_timer_cb(lv_timer_t *)
{
    if (view == WATCH_VIEW_FACE) {
        watch_face_update();
    } else if (view == WATCH_VIEW_LIST) {
        app_list_update();
    } else if (view == WATCH_VIEW_QUICK) {
        quick_settings_update();
    }
}

static void list_back_cb(lv_event_t *)
{
    if (view == WATCH_VIEW_LIST && !app_list_back()) {
        watch_shell_show_face(true);
    }
}

static void quick_back_cb(lv_event_t *)
{
    if (view == WATCH_VIEW_QUICK) {
        watch_shell_show_face(true);
    }
}

void watch_shell_setup(lv_obj_t *tile)
{
    home_tile = tile;
    lv_obj_remove_flag(home_tile, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(home_tile, 0, 0);

    face = watch_face_create(home_tile);

    list = app_list_create(home_tile);
    lv_obj_add_flag(list, LV_OBJ_FLAG_HIDDEN);

    /* Swipe right on the list goes back to the face through this hidden target. */
    list_back_target = lv_obj_create(list);
    lv_obj_add_flag(list_back_target, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(list_back_target, list_back_cb, LV_EVENT_CLICKED, NULL);
    ui_enable_edge_swipe_back(list, list_back_target);

    quick = quick_settings_create(home_tile);
    quick_reset_hidden();

    /* Swipe right on the shade goes back to the face, like every other page. */
    quick_back_target = lv_obj_create(quick);
    lv_obj_add_flag(quick_back_target, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(quick_back_target, quick_back_cb, LV_EVENT_CLICKED, NULL);
    ui_enable_edge_swipe_back(quick, quick_back_target);

    dark_display();             /* takes its memory now */
    update_timer = lv_timer_create(update_timer_cb, WATCH_UPDATE_PERIOD_MS, NULL);
    view = WATCH_VIEW_FACE;
    watch_face_update();
    ring_page_start();
}

#endif /* FACTORY_WATCH_UI */
