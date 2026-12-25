/**
 * @file      ui_text_update.cpp
 * @license   MIT
 *
 * Setters for text that is refreshed on a timer: a clock, a battery level.
 *
 * LVGL's label and style setters do not compare. Setting the text or colour an
 * object already has frees and reallocates the text, runs the layout again and
 * redraws the object. On the T-Watch Ultra a redraw is also widened to start at
 * the first column, so the idle watch face redrew a third of the screen every
 * second for text that changes once a minute. These setters leave the object
 * alone when nothing changed.
 */
#include "ui_define.h"
#include <stdarg.h>
#include <string.h>

void ui_label_set_text_if_changed(lv_obj_t *label, const char *text)
{
    const char *shown = lv_label_get_text(label);
    if (shown && strcmp(shown, text) == 0) return;
    lv_label_set_text(label, text);
}

void ui_label_set_text_fmt_if_changed(lv_obj_t *label, const char *fmt, ...)
{
    char text[64];
    va_list args;
    va_start(args, fmt);
    va_list measure;
    va_copy(measure, args);
    int length = lv_vsnprintf(text, sizeof(text), fmt, measure);
    va_end(measure);
    if (length < 0 || (size_t)length >= sizeof(text)) {
        lv_label_set_text_vfmt(label, fmt, args);    /* too long to compare here: set it as LVGL would */
    } else {
        ui_label_set_text_if_changed(label, text);
    }
    va_end(args);
}

void ui_obj_set_text_color_if_changed(lv_obj_t *obj, lv_color_t color)
{
    if (lv_color_eq(lv_obj_get_style_text_color(obj, LV_PART_MAIN), color)) return;
    lv_obj_set_style_text_color(obj, color, 0);
}
