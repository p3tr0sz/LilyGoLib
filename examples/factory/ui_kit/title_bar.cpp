#include "title_bar.h"

#include "fonts.h"
#include "labels.h"
#include "screen_size.h"
#include "styles.h"
#include "theme.h"

#include <stdio.h>

static constexpr int32_t LINE = 1;
static constexpr int32_t BAR = 32;
/* Taller than the 44 px it needs, so that title and time sit low in it, under the deepest part of the curve of the
 * display's corners. */
static constexpr int32_t BAR_ON_WATCH = 56;
static constexpr int32_t PADDING = 8;
static constexpr int32_t BACK_BUTTON = 28;

/* The Ultra's top corners are a large curve (about 130 px radius): title and time stay this far from the edges, or it hides
 * them. 64 px still cut the first letter of the title and the last digit of the time. */
static constexpr int32_t CORNER_INSET = 80;
static constexpr int32_t ABOVE_LINE = -4;               /* the lower edge of the title, where the curve is shallowest */
static constexpr int32_t TIME_WIDTH = 58;               /* of "00:00" */
static constexpr int32_t TITLE_TO_TIME = 8;
static constexpr uint32_t LOOK_AT_TIME_EVERY_MS = 1000;

static TitleBarSource s_source = { [](struct tm &now) { now = {}; }, [] { return false; } };

void ui_set_title_bar_source(const TitleBarSource &source) { s_source = source; }
const TitleBarSource &ui_title_bar_source() { return s_source; }

static int32_t bar_height() { return ui_is_small_screen() ? BAR : BAR_ON_WATCH; }
int32_t ui_title_bar_height() { return bar_height() + LINE; }

static void show_time(lv_obj_t *label)
{
    struct tm now = {};
    s_source.read_time(now);
    char text[sizeof("-2147483648:-2147483648")];
    snprintf(text, sizeof(text), "%02d:%02d", now.tm_hour, now.tm_min);
    ui_label_set_text_if_changed(label, text);
}

static lv_obj_t *add_bar(lv_obj_t *page)
{
    lv_obj_t *const bar = lv_obj_create(page);
    lv_obj_set_size(bar, LV_PCT(100), bar_height());
    lv_obj_set_style_bg_color(bar, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_set_style_pad_hor(bar, PADDING, 0);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
    return bar;
}

static lv_obj_t *add_back_button(lv_obj_t *bar, lv_event_cb_t back_cb)
{
    lv_obj_t *const button = lv_button_create(bar);
    lv_obj_set_size(button, BACK_BUTTON, BACK_BUTTON);
    lv_obj_set_style_radius(button, BACK_BUTTON / 2, 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_set_style_min_width(button, BACK_BUTTON, 0);         /* whatever the theme gives a button */
    lv_obj_set_style_max_width(button, BACK_BUTTON, 0);
    lv_obj_set_style_min_height(button, BACK_BUTTON, 0);
    lv_obj_set_style_max_height(button, BACK_BUTTON, 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_border_color(button, UI_COLOR_DIVIDER, 0);
    lv_obj_align(button, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *const arrow = lv_label_create(button);
    lv_label_set_text(arrow, LV_SYMBOL_LEFT);
    lv_obj_add_style(arrow, &ui_styles.accent_text, 0);
    lv_obj_set_style_text_font(arrow, ui_back_arrow_font(), 0);
    lv_obj_center(arrow);

    if (back_cb) lv_obj_add_event_cb(button, back_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_flag(button, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    return button;
}

static lv_obj_t *add_title(lv_obj_t *bar, const char *title)
{
    lv_obj_t *const label = lv_label_create(bar);
    lv_label_set_text(label, title);
    lv_obj_set_style_text_font(label, ui_title_font(), 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_center(label);
    return label;
}

/* On the watch: to the left and low in the bar, on one line, as the fixed height makes LVGL end it with dots. */
static void make_room_for_time(lv_obj_t *title)
{
    lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
    lv_obj_set_height(title, lv_font_get_line_height(ui_title_font()));
    lv_obj_set_style_max_width(title, lv_display_get_horizontal_resolution(nullptr) - 2 * CORNER_INSET - TIME_WIDTH - TITLE_TO_TIME, 0);
    lv_obj_align(title, LV_ALIGN_BOTTOM_LEFT, CORNER_INSET - PADDING, ABOVE_LINE);
}

/* On one baseline with the title, which is larger. */
static void add_time(lv_obj_t *bar)
{
    lv_obj_t *const label = lv_label_create(bar);
    lv_obj_set_style_text_font(label, ui_title_time_font(), 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_RIGHT, PADDING - CORNER_INSET,
                 ABOVE_LINE - (ui_title_font()->base_line - ui_title_time_font()->base_line));
    show_time(label);
    lv_timer_t *const timer = lv_timer_create([](lv_timer_t *due) { show_time(static_cast<lv_obj_t *>(lv_timer_get_user_data(due))); },
                                              LOOK_AT_TIME_EVERY_MS, label);
    lv_obj_add_event_cb(label, [](lv_event_t *event) { lv_timer_delete(static_cast<lv_timer_t *>(lv_event_get_user_data(event))); },
                        LV_EVENT_DELETE, timer);
}

static lv_obj_t *add_divider(lv_obj_t *page, lv_obj_t *bar)
{
    lv_obj_t *const line = lv_obj_create(page);
    lv_obj_set_size(line, LV_PCT(100), LINE);
    lv_obj_set_style_bg_color(line, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_radius(line, 0, 0);
    lv_obj_align_to(line, bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
    return line;
}

TitleBar ui_create_title_bar(lv_obj_t *page, const char *title, lv_event_cb_t back_cb)
{
    TitleBar made;
    made.bar = add_bar(page);
    made.back = add_back_button(made.bar, back_cb);
    lv_obj_t *const label = add_title(made.bar, title);
    if (!ui_is_small_screen()) {
        make_room_for_time(label);
        add_time(made.bar);
    }
    made.divider = add_divider(page, made.bar);
    return made;
}
