/**
 * @file      ui_watch_stopwatch.cpp
 * @license   MIT
 * @date      2026-12-26
 *
 * Stopwatch: the page. It runs on in services/clock/ while the app is closed.
 */
#include "ui_define.h"
#include "ui_watch_clock_parts.h"

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

LV_FONT_DECLARE(font_alibaba_100);
LV_IMAGE_DECLARE(img_watch_reset);
LV_IMAGE_DECLARE(img_watch_lap);

#define STOPWATCH_REFRESH_MS    50

using namespace watch_clock;

static LapStopwatch &stopwatch(void) { return clock_service().stopwatch; }

/* ── Pages: NULL while not open ── */

static struct {
    digits_t time;          /* "00:00" */
    lv_obj_t *hundredths[2];
    lv_obj_t *left_btn;     /* Lap or Reset */
    lv_obj_t *left_icon;    /* Lap flag or reset arrow */
    lv_obj_t *main_icon;    /* Play or pause */
    lv_obj_t *laps;         /* Card of lap rows */
    size_t laps_shown;
    lv_timer_t *refresh;
} sw_ui;

static void format_stopwatch(char *out, size_t size, uint64_t ms)
{
    char hms[16];
    format_hms(hms, sizeof(hms), (uint32_t)(ms / 1000));
    lv_snprintf(out, size, "%s.%02" LV_PRIu32, hms, (uint32_t)(ms / 10 % 100));
}

/* ── Stopwatch page ── */

static void sw_ui_update(void)
{
    if (!sw_ui.time.box) return;
    const uint64_t ms = stopwatch().elapsed_ms();
    const bool running = stopwatch().is_running();
    digits_set(&sw_ui.time, (uint32_t)(ms / 1000));
    uint32_t cs = (uint32_t)(ms / 10 % 100);
    char tens[2] = {(char)('0' + cs / 10), 0};
    char ones[2] = {(char)('0' + cs % 10), 0};
    lv_label_set_text(sw_ui.hundredths[0], tens);
    lv_label_set_text(sw_ui.hundredths[1], ones);
    lv_label_set_text(sw_ui.main_icon, running ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    lv_image_set_src(sw_ui.left_icon, running || ms == 0 ? &img_watch_lap : &img_watch_reset);
    /* Nothing to lap or reset at zero; the icon dims with its button. */
    lv_obj_set_state(sw_ui.left_btn, LV_STATE_DISABLED, !(running || ms));
    lv_obj_set_state(sw_ui.left_icon, LV_STATE_DISABLED, !(running || ms));

    const size_t lap_count = stopwatch().lap_count();
    if (sw_ui.laps_shown != lap_count) {
        sw_ui.laps_shown = lap_count;
        lv_obj_clean(sw_ui.laps);
        if (lap_count) lv_obj_remove_flag(sw_ui.laps, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(sw_ui.laps, LV_OBJ_FLAG_HIDDEN);
        for (size_t i = lap_count; i-- > 0;) {      /* Newest first */
            const uint64_t before = i ? stopwatch().elapsed_at_lap_ms(i - 1) : 0;
            const uint64_t split = stopwatch().elapsed_at_lap_ms(i) - before;
            char title[12], value[20];
            lv_snprintf(title, sizeof(title), "Lap %d", (int)i + 1);
            format_stopwatch(value, sizeof(value), split);
            ui_create_card_info(sw_ui.laps, NULL, title, value);
        }
    }
}

static void sw_refresh_cb(lv_timer_t *t)
{
    LV_UNUSED(t);
    sw_ui_update();
}

static void sw_main_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (stopwatch().is_running()) stopwatch().pause();
    else stopwatch().start();
    hw_haptic(stopwatch().is_running() ? HW_HAPTIC_START : HW_HAPTIC_STOP);
    sw_ui_update();
}

static void sw_left_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    switch (stopwatch().lap()) {
    case LapResult::Added:      break;
    case LapResult::Full:       ui_toast("Lap list is full"); break;
    case LapResult::NotRunning: stopwatch().reset(); break;
    }
    hw_feedback();
    sw_ui_update();
}

static void sw_page_delete_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (sw_ui.refresh) lv_timer_delete(sw_ui.refresh);
    memset(&sw_ui, 0, sizeof(sw_ui));
}

static void stopwatch_build(lv_obj_t *content)
{
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(content, 20, 0);
    lv_obj_add_event_cb(content, sw_page_delete_cb, LV_EVENT_DELETE, NULL);

    lv_obj_t *digits = plain_box(content, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(digits, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_top(digits, 12, 0);
    digits_create(&sw_ui.time, digits, &font_alibaba_100, UI_COLOR_TEXT_PRIMARY);
    lv_obj_t *small = lv_obj_create(digits);
    lv_obj_remove_style_all(small);
    lv_obj_set_size(small, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(small, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_bottom(small, 6, 0);
    lv_obj_remove_flag(small, LV_OBJ_FLAG_SCROLLABLE);
    const lv_font_t *small_font = &lv_font_montserrat_32;
    int32_t small_w = widest_digit(small_font);
    digit_cell(small, small_font, UI_COLOR_TEXT_SECONDARY, 0, ".");
    sw_ui.hundredths[0] = digit_cell(small, small_font, UI_COLOR_TEXT_SECONDARY, small_w, "0");
    sw_ui.hundredths[1] = digit_cell(small, small_font, UI_COLOR_TEXT_SECONDARY, small_w, "0");

    lv_obj_t *buttons = plain_box(content, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(buttons, 48, 0);
    sw_ui.left_btn = round_button(buttons, ROUND_BTN, "", &lv_font_montserrat_24, false, sw_left_cb);
    sw_ui.left_icon = icon_image(sw_ui.left_btn, &img_watch_lap, UI_COLOR_TEXT_PRIMARY);
    lv_obj_t *main_btn = round_button(buttons, ROUND_BTN, LV_SYMBOL_PLAY, &lv_font_montserrat_32,
                                      true, sw_main_cb);
    sw_ui.main_icon = lv_obj_get_child(main_btn, 0);

    sw_ui.laps = ui_create_card(content, NULL);
    sw_ui.laps_shown = SIZE_MAX;    /* Build on the first update */

    sw_ui_update();
    sw_ui.refresh = lv_timer_create(sw_refresh_cb, STOPWATCH_REFRESH_MS, NULL);
}

static void stopwatch_enter(lv_obj_t *parent) { clock_app_open(parent, stopwatch_build); }

app_t ui_stopwatch_main = {.setup_func_cb = stopwatch_enter, .exit_func_cb = clock_app_exit, .user_data = nullptr};

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
