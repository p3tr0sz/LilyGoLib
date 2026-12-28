#include "value_row.h"

#include "cards.h"
#include "tappable_row.h"
#include "theme.h"

#include <cstring>

static constexpr size_t LONGEST_CHOICE = 64, LONGEST_TEXT = 24, MOST_DOTS = 12;

static RowPages s_pages = { nullptr, nullptr };

void ui_set_row_pages(const RowPages &pages) { s_pages = pages; }

static bool is_dropdown(lv_obj_t *control) { return lv_obj_check_type(control, &lv_dropdown_class); }

static OpenRowPage page_of(lv_obj_t *control)
{
    if (is_dropdown(control)) return s_pages.of_dropdown;
    return lv_obj_check_type(control, &lv_textarea_class) ? s_pages.of_text_field : nullptr;
}

bool ui_is_value_row(lv_obj_t *control) { return page_of(control) != nullptr; }

static void show_choice(lv_obj_t *value, lv_obj_t *dropdown)
{
    char text[LONGEST_CHOICE];
    lv_dropdown_get_selected_str(dropdown, text, sizeof(text));
    lv_label_set_text(value, text);
}

static void show_dots(lv_obj_t *value, size_t count)
{
    char text[MOST_DOTS * sizeof(LV_SYMBOL_BULLET)] = "";
    for (size_t i = 0; i < LV_MIN(count, MOST_DOTS); i++) strcat(text, LV_SYMBOL_BULLET);
    lv_label_set_text(value, text);
}

static void show_text(lv_obj_t *value, lv_obj_t *field)
{
    const char *const text = lv_textarea_get_text(field);
    const char *const when_empty = lv_textarea_get_placeholder_text(field);
    if (!text[0]) lv_label_set_text(value, when_empty && when_empty[0] ? when_empty : "Add");
    else if (lv_textarea_get_password_mode(field)) show_dots(value, strlen(text));
    else lv_label_set_text_fmt(value, "%.*s", static_cast<int>(LONGEST_TEXT - 1), text);
}

static void show(lv_obj_t *value, lv_obj_t *control)
{
    if (is_dropdown(control)) show_choice(value, control);
    else show_text(value, control);
}

static void changed_cb(lv_event_t *event)
{
    show(static_cast<lv_obj_t *>(lv_event_get_user_data(event)), lv_event_get_target_obj(event));
}

static void tapped_cb(lv_event_t *event)
{
    lv_obj_t *const row = lv_event_get_current_target_obj(event);
    lv_obj_t *const title = static_cast<lv_obj_t *>(lv_event_get_user_data(event));
    lv_obj_t *const control = ui_row_control(row);
    page_of(control)(row, title ? lv_label_get_text(title) : nullptr, control);
}

static void hide(lv_obj_t *control)
{
    lv_group_remove_obj(control);
    lv_obj_add_flag(control, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(control, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(control, LV_OBJ_FLAG_FLEX_IN_NEW_TRACK);
}

static lv_obj_t *add_label_before(lv_obj_t *control, const lv_font_t *font)
{
    lv_obj_t *const label = lv_label_create(lv_obj_get_parent(control));
    lv_obj_move_to_index(label, lv_obj_get_index(control));
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, 0);
    return label;
}

/* One line, which a long value ends in dots: LVGL only does that in a height that is set. */
static lv_obj_t *add_value(lv_obj_t *control, const lv_font_t *font)
{
    lv_obj_t *const value = add_label_before(control, font);
    lv_obj_set_flex_grow(value, 1);
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_height(value, lv_font_get_line_height(font));
    lv_label_set_long_mode(value, LV_LABEL_LONG_DOT);
    return value;
}

/* A label of its own, or the dots of a long value would take it away. */
static void add_arrow(lv_obj_t *control, const lv_font_t *font)
{
    lv_obj_t *const arrow = add_label_before(control, font);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_margin_left(arrow, 8, 0);
}

void ui_make_value_row(lv_obj_t *row, lv_obj_t *title, lv_obj_t *control)
{
    hide(control);
    const lv_font_t *const font = lv_obj_get_style_text_font(title ? title : row, LV_PART_MAIN);
    lv_obj_t *const value = add_value(control, font);
    show(value, control);
    lv_obj_add_event_cb(control, changed_cb, LV_EVENT_VALUE_CHANGED, value);    /* also for a text that the app sets */
    add_arrow(control, font);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    ui_make_row_tappable(row, tapped_cb, title);
}
