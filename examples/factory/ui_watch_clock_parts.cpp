/**
 * @file      ui_watch_clock_parts.cpp
 * @license   MIT
 * @date      2026-12-26
 *
 * What Stopwatch, Timer and Alarm share on the screen (ui_watch_clock_parts.h).
 */
#include "ui_define.h"
#include "ui_watch_clock_parts.h"

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

namespace watch_clock {

/* ── Wheels for hours and minutes ── */

char hour_options[HOUR_OPTIONS];
char minute_options[MINUTE_OPTIONS];

void build_wheel_options(void)
{
    if (hour_options[0]) return;
    ui_wheel_number_options(hour_options, sizeof(hour_options), 24, 0);
    ui_wheel_number_options(minute_options, sizeof(minute_options), 60, 0);
}

lv_obj_t *wheel_colon(lv_obj_t *row)
{
    lv_obj_t *colon = lv_label_create(row);
    lv_label_set_text(colon, ":");
    lv_obj_set_style_text_font(colon, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(colon, UI_COLOR_TEXT_PRIMARY, 0);
    return colon;
}

void format_hms(char *out, size_t size, uint32_t seconds)
{
    uint32_t h = seconds / 3600, m = (seconds / 60) % 60, s = seconds % 60;
    if (h) lv_snprintf(out, size, "%" LV_PRIu32 ":%02" LV_PRIu32 ":%02" LV_PRIu32, h, m, s);
    else lv_snprintf(out, size, "%02" LV_PRIu32 ":%02" LV_PRIu32, m, s);
}

/* ── Shared page parts ── */

lv_obj_t *plain_box(lv_obj_t *parent, lv_flex_flow_t flow)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, flow);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    return box;
}

/* ── Opening and closing the apps ── */

static lv_obj_t *clock_app_page = NULL;

static void clock_app_back_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (clock_app_page) {
        lv_obj_t *page = clock_app_page;
        clock_app_page = NULL;
        ui_destroy_app_page(page);
    }
    menu_show();
}

void clock_app_open(lv_obj_t *parent, void (*build)(lv_obj_t *))
{
    clock_app_page = ui_create_main_page(parent, clock_app_back_cb);
    build(clock_app_page);
}

void clock_app_exit(lv_obj_t *parent) { LV_UNUSED(parent); }

}   // namespace watch_clock

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
