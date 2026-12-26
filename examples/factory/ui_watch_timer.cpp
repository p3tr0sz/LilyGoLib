/**
 * @file      ui_watch_timer.cpp
 * @license   MIT
 * @date      2026-12-26
 *
 * Timer: it counts down while the app is closed, and the engine (ui_watch_clock.cpp) rings at its end.
 */
#include "ui_define.h"
#include "ui_watch_clock_parts.h"

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

#define TIMER_REFRESH_MS        200
#define PRESET_BTN              112     /* Largest preset circle; smaller when 3 don't fit */
#define PRESET_GAP              28
#define TIMER_ARC_SIZE          220

using namespace watch_clock;

/* ── Engine state: kept while the app is closed ── */

namespace watch_clock { countdown_t tmr; }

/* ── Page: NULL while not open ── */

static struct {
    lv_obj_t *presets;      /* Idle view */
    lv_obj_t *running;      /* Countdown view */
    lv_obj_t *arc;
    digits_t left;
    lv_obj_t *main_icon;
    lv_obj_t *recents;      /* Last custom lengths, in the idle view */
    int32_t preset_size;    /* Preset circle size: three fit the content width */
    bool idle_shown;
    lv_timer_t *refresh;
} tmr_ui;

static lv_obj_t *custom_wheel[3];   /* Hours, minutes, seconds */

/* ── Timer engine ── */

uint32_t watch_clock::timer_left_ms(void)
{
    if (tmr.state == TIMER_PAUSED) return tmr.left_ms;
    if (tmr.state != TIMER_RUNNING) return 0;
    int32_t left = (int32_t)(tmr.end_tick - lv_tick_get());
    return left > 0 ? (uint32_t)left : 0;
}

static void timer_start(uint32_t duration_ms)
{
    tmr.duration_ms = duration_ms;
    tmr.end_tick = lv_tick_get() + duration_ms;
    tmr.state = TIMER_RUNNING;
}

static void timer_toggle_pause(void)
{
    if (tmr.state == TIMER_RUNNING) {
        tmr.left_ms = timer_left_ms();
        tmr.state = TIMER_PAUSED;
    } else if (tmr.state == TIMER_PAUSED) {
        tmr.end_tick = lv_tick_get() + tmr.left_ms;
        tmr.state = TIMER_RUNNING;
    }
}

/* ── Timer page ── */

static const uint16_t timer_presets_min[] = {1, 3, 5, 10, 15, 30};

static bool is_timer_preset(uint32_t seconds)
{
    for (uint16_t minutes : timer_presets_min) {
        if (seconds == minutes * 60U) return true;
    }
    return false;
}

static void tmr_custom_start(uint32_t seconds)
{
    if (!is_timer_preset(seconds)) hw_add_watch_timer_recent(seconds);
    timer_start(seconds * 1000U);
    hw_haptic(HW_HAPTIC_START);
}

static void tmr_recent_cb(lv_event_t *e)
{
    tmr_custom_start((uint32_t)(uintptr_t)lv_event_get_user_data(e));
    tmr_ui_show();
}

/* Grey pills for the last custom lengths, above the Custom pill. */
/* Text for a round button, like the presets' "5\nmin": "5 min\n2 s", "1 h\n30 min",
 * or "1:05:10" when all three units are there. */
static void format_duration_round(char *out, size_t size, uint32_t seconds)
{
    uint32_t v[3] = {seconds / 3600, (seconds / 60) % 60, seconds % 60};
    static const char *units[3] = {"h", "min", "s"};
    int parts = (v[0] != 0) + (v[1] != 0) + (v[2] != 0);
    if (parts == 3) {
        lv_snprintf(out, size, "%" LV_PRIu32 ":%02" LV_PRIu32 ":%02" LV_PRIu32, v[0], v[1], v[2]);
        return;
    }
    size_t len = 0;
    out[0] = 0;
    for (int i = 0; i < 3; ++i) {
        if (!v[i]) continue;
        /* One unit: number over unit, as on the presets. Two: one unit per line. */
        len += (size_t)lv_snprintf(out + len, size - len, parts == 1 ? "%s%" LV_PRIu32 "\n%s" : "%s%" LV_PRIu32 " %s",
                                   len ? "\n" : "", v[i], units[i]);
    }
}

/* Round buttons in three columns, the same for presets and recent lengths. */
/* Three round buttons to a row, inside the page's side margins. */
static lv_obj_t *round_grid(lv_obj_t *parent)
{
    lv_obj_t *grid = ui_create_grid(parent, PRESET_GAP);
    lv_obj_set_style_pad_row(grid, 16, 0);
    return grid;
}

/* The last custom lengths, under the presets and above the Custom pill. */
static void tmr_recents_build(void)
{
    lv_obj_clean(tmr_ui.recents);
    bool any = false;
    for (uint8_t i = 0; i < WATCH_TIMER_RECENT_COUNT; ++i) {
        uint32_t seconds = hw_get_watch_timer_recent(i);
        if (!seconds) continue;
        if (!any) {
            lv_obj_t *caption = lv_label_create(tmr_ui.recents);
            lv_label_set_text(caption, "Recent");
            lv_obj_set_width(caption, LV_PCT(100));
            lv_obj_set_style_text_font(caption, UI_FONT_CAPTION, 0);
            lv_obj_set_style_text_color(caption, UI_COLOR_TEXT_SECONDARY, 0);
            any = true;
        }
        char text[32];
        format_duration_round(text, sizeof(text), seconds);
        lv_obj_t *btn = round_button(tmr_ui.recents, tmr_ui.preset_size, text, &lv_font_montserrat_24, false, NULL);
        lv_obj_add_event_cb(btn, tmr_recent_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)seconds);
    }
    lv_obj_set_flag(tmr_ui.recents, LV_OBJ_FLAG_HIDDEN, !any);
}

void watch_clock::tmr_ui_show(void)
{
    if (!tmr_ui.presets) return;
    bool idle = tmr.state == TIMER_IDLE;
    if (idle) {
        if (!tmr_ui.idle_shown) {
            tmr_ui.idle_shown = true;
            tmr_recents_build();    /* A custom start may have changed the list */
            lv_obj_remove_flag(tmr_ui.presets, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(tmr_ui.running, LV_OBJ_FLAG_HIDDEN);
            lv_obj_scroll_to_y(lv_obj_get_parent(tmr_ui.presets), 0, LV_ANIM_OFF);
        }
        return;
    }
    tmr_ui.idle_shown = false;
    lv_obj_add_flag(tmr_ui.presets, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(tmr_ui.running, LV_OBJ_FLAG_HIDDEN);

    uint32_t left = timer_left_ms();
    digits_set(&tmr_ui.left, (left + 999) / 1000);
    int32_t permille = tmr.duration_ms ? (int32_t)((uint64_t)left * 1000 / tmr.duration_ms) : 0;
    lv_arc_set_value(tmr_ui.arc, permille);
    lv_label_set_text(tmr_ui.main_icon, tmr.state == TIMER_RUNNING ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
}

static void tmr_refresh_cb(lv_timer_t *t)
{
    LV_UNUSED(t);
    tmr_ui_show();
}

static void tmr_preset_cb(lv_event_t *e)
{
    uint32_t minutes = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    timer_start(minutes * 60000U);
    hw_haptic(HW_HAPTIC_START);
    tmr_ui_show();
}

static void tmr_pause_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    timer_toggle_pause();
    hw_haptic(tmr.state == TIMER_RUNNING ? HW_HAPTIC_START : HW_HAPTIC_STOP);
    tmr_ui_show();
}

static void tmr_cancel_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    tmr.state = TIMER_IDLE;
    hw_haptic(HW_HAPTIC_STOP);
    tmr_ui_show();
}

static void custom_delete_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    custom_wheel[0] = custom_wheel[1] = custom_wheel[2] = NULL;
}

static void custom_start_cb(lv_event_t *e)
{
    if (!custom_wheel[0]) return;
    uint32_t seconds = lv_roller_get_selected(custom_wheel[0]) * 3600U +
                       lv_roller_get_selected(custom_wheel[1]) * 60U +
                       lv_roller_get_selected(custom_wheel[2]);
    if (seconds == 0) {
        ui_toast("Pick a time first");
        return;
    }
    tmr_custom_start(seconds);
    tmr_ui_show();
    ui_pop_page(lv_obj_get_parent(lv_obj_get_parent(lv_event_get_current_target_obj(e))));
}

static void tmr_custom_cb(lv_event_t *e)
{
    build_wheel_options();
    lv_obj_t *row;
    lv_obj_t *content = ui_push_wheel_page(lv_event_get_current_target_obj(e), "Custom timer", &row);
    lv_obj_add_event_cb(content, custom_delete_cb, LV_EVENT_DELETE, NULL);
    uint32_t last = hw_get_watch_timer_recent(0);
    if (!last) last = 5 * 60;
    custom_wheel[0] = ui_create_wheel(row, hour_options, (last / 3600) % 24, 110, true);
    wheel_colon(row);
    custom_wheel[1] = ui_create_wheel(row, minute_options, (last / 60) % 60, 110, true);
    wheel_colon(row);
    custom_wheel[2] = ui_create_wheel(row, minute_options, last % 60, 110, true);
    ui_create_card_icon_action(content, LV_SYMBOL_PLAY, custom_start_cb);
}

static void tmr_page_delete_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (tmr_ui.refresh) lv_timer_delete(tmr_ui.refresh);
    memset(&tmr_ui, 0, sizeof(tmr_ui));
}

static void timer_build(lv_obj_t *content)
{
    lv_obj_add_event_cb(content, tmr_page_delete_cb, LV_EVENT_DELETE, NULL);

    /* Idle: round presets, three to a row, and a Custom pill. */
    tmr_ui.presets = plain_box(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_t *grid = round_grid(tmr_ui.presets);
    lv_obj_set_style_pad_top(grid, 8, 0);
    tmr_ui.preset_size = ui_grid_cell_size(grid, 3, PRESET_BTN);
    for (uint16_t minutes : timer_presets_min) {
        char text[16];
        lv_snprintf(text, sizeof(text), "%u\nmin", (unsigned)minutes);
        lv_obj_t *btn = round_button(grid, tmr_ui.preset_size, text, &lv_font_montserrat_24, false, NULL);
        lv_obj_add_event_cb(btn, tmr_preset_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)minutes);
    }
    tmr_ui.recents = round_grid(tmr_ui.presets);
    lv_obj_set_style_pad_top(tmr_ui.recents, 16, 0);
    lv_obj_set_style_pad_row(tmr_ui.recents, 8, 0);
    lv_obj_t *custom_pill = lv_obj_create(tmr_ui.presets);
    lv_obj_remove_style_all(custom_pill);
    lv_obj_set_size(custom_pill, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(custom_pill, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_top(custom_pill, 16, 0);
    lv_obj_remove_flag(custom_pill, LV_OBJ_FLAG_SCROLLABLE);
    ui_create_card_action(custom_pill, LV_SYMBOL_EDIT, "Custom", tmr_custom_cb);

    /* Running or paused: a ring that empties, the time left, pause and cancel. */
    tmr_ui.running = plain_box(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(tmr_ui.running, 12, 0);
    tmr_ui.arc = lv_arc_create(tmr_ui.running);
    lv_obj_set_size(tmr_ui.arc, TIMER_ARC_SIZE, TIMER_ARC_SIZE);
    lv_arc_set_rotation(tmr_ui.arc, 270);
    lv_arc_set_bg_angles(tmr_ui.arc, 0, 360);
    lv_arc_set_range(tmr_ui.arc, 0, 1000);
    lv_arc_set_mode(tmr_ui.arc, LV_ARC_MODE_REVERSE);
    lv_obj_remove_style(tmr_ui.arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(tmr_ui.arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(tmr_ui.arc, 12, 0);
    lv_obj_set_style_arc_width(tmr_ui.arc, 12, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(tmr_ui.arc, UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_arc_color(tmr_ui.arc, UI_COLOR_ACCENT, LV_PART_INDICATOR);
    digits_create(&tmr_ui.left, tmr_ui.arc, &lv_font_montserrat_48, UI_COLOR_TEXT_PRIMARY);
    lv_obj_center(tmr_ui.left.box);

    lv_obj_t *buttons = plain_box(tmr_ui.running, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(buttons, 48, 0);
    round_button(buttons, ROUND_BTN - 8, LV_SYMBOL_CLOSE, &lv_font_montserrat_32, false, tmr_cancel_cb);
    lv_obj_t *main_btn = round_button(buttons, ROUND_BTN - 8, LV_SYMBOL_PAUSE, &lv_font_montserrat_32,
                                      true, tmr_pause_cb);
    tmr_ui.main_icon = lv_obj_get_child(main_btn, 0);

    tmr_ui_show();
    tmr_ui.refresh = lv_timer_create(tmr_refresh_cb, TIMER_REFRESH_MS, NULL);
}

static void timer_enter(lv_obj_t *parent) { clock_app_open(parent, timer_build); }

app_t ui_timer_main = {.setup_func_cb = timer_enter, .exit_func_cb = clock_app_exit, .user_data = nullptr};

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
