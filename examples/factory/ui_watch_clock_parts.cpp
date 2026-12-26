/**
 * @file      ui_watch_clock_parts.cpp
 * @license   MIT
 * @date      2026-12-26
 *
 * What Stopwatch, Timer and Alarm share on the screen (ui_watch_clock_parts.h).
 */
#include "ui_define.h"
#include "ui_watch_clock_parts.h"
#include "ui_watch_shell.h"

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

namespace watch_clock {

/* ── Digits that don't jitter ──
 * The fonts have proportional digits, so a centred "00:01" and "00:11" differ in
 * width and the whole line shifts as it counts. Each digit gets its own cell as
 * wide as the widest digit. */

int32_t widest_digit(const lv_font_t *font)
{
    int32_t w = 0;
    for (uint32_t c = '0'; c <= '9'; ++c) {
        w = LV_MAX(w, (int32_t)lv_font_get_glyph_width(font, c, 0));
    }
    return w;
}

lv_obj_t *digit_cell(lv_obj_t *parent, const lv_font_t *font, lv_color_t color,
                            int32_t width, const char *text)
{
    lv_obj_t *cell = lv_label_create(parent);
    lv_label_set_text(cell, text);
    lv_obj_set_style_text_font(cell, font, 0);
    lv_obj_set_style_text_color(cell, color, 0);
    if (width) {
        lv_obj_set_width(cell, width);
        lv_obj_set_style_text_align(cell, LV_TEXT_ALIGN_CENTER, 0);
    }
    return cell;
}

void digits_create(digits_t *d, lv_obj_t *parent, const lv_font_t *font, lv_color_t color)
{
    d->box = lv_obj_create(parent);
    lv_obj_remove_style_all(d->box);
    lv_obj_set_size(d->box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(d->box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(d->box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_remove_flag(d->box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(d->box, LV_OBJ_FLAG_CLICKABLE);
    int32_t w = widest_digit(font);
    for (int i = 0; i < DIGIT_CELLS; ++i) {
        bool colon = i == 2 || i == 5;
        d->cell[i] = digit_cell(d->box, font, color, colon ? 0 : w, colon ? ":" : "0");
    }
}

/* "MM:SS", or "H:MM:SS" from an hour on. */
void digits_set(digits_t *d, uint32_t seconds)
{
    if (!d->box) return;
    uint32_t v[3] = {seconds / 3600, (seconds / 60) % 60, seconds % 60};
    for (int g = 0; g < 3; ++g) {
        char tens[2] = {(char)('0' + (v[g] / 10) % 10), 0};
        char ones[2] = {(char)('0' + v[g] % 10), 0};
        lv_label_set_text(d->cell[g * 3], tens);
        lv_label_set_text(d->cell[g * 3 + 1], ones);
    }
    bool hours = v[0] > 0;
    lv_obj_set_flag(d->cell[0], LV_OBJ_FLAG_HIDDEN, v[0] < 10);
    lv_obj_set_flag(d->cell[1], LV_OBJ_FLAG_HIDDEN, !hours);
    lv_obj_set_flag(d->cell[2], LV_OBJ_FLAG_HIDDEN, !hours);
}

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

/* A round button: accent for the main action, card grey for the other. */
lv_obj_t *round_button(lv_obj_t *parent, int32_t size, const char *text,
                              const lv_font_t *font, bool primary, lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_obj_create(parent);
    lv_obj_add_style(btn, primary ? &ui_styles.accent_btn : &ui_styles.card, 0);
    lv_obj_set_size(btn, size, size);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, primary ? UI_COLOR_ACCENT_DIM : UI_COLOR_CARD_FOCUS,
                              LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(btn, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_remove_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
    lv_group_remove_obj(btn);
    if (cb) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(label, primary ? lv_color_black() : UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_opa(label, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_center(label);
    return btn;
}

/* A tinted A8 icon from img_watch_icons.c, centred in its parent. */
lv_obj_t *icon_image(lv_obj_t *parent, const lv_image_dsc_t *src, lv_color_t color)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, src);
    lv_obj_set_style_image_recolor(img, color, 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    lv_obj_set_style_image_opa(img, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(img);
    return img;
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
    watch_clock_init();
    clock_app_page = ui_create_main_page(parent, clock_app_back_cb);
    build(clock_app_page);
}

void clock_app_exit(lv_obj_t *parent) { LV_UNUSED(parent); }

}   // namespace watch_clock

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
