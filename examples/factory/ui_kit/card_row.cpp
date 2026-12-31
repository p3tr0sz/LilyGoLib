/* A row of a card: icon, title, then the control at the right edge or, when it needs the width, on a line of its own. */
#include "board_input.h"
#include "card_dividers.h"
#include "card_sizes.h"
#include "cards.h"
#include "control_guards.h"
#include "fit_beside_title.h"
#include "screen_size.h"
#include "styles.h"
#include "text_field.h"
#include "text_size.h"
#include "theme.h"
#include "value_row.h"

#include <cstring>
#include <initializer_list>

static constexpr int32_t ICON_COLUMN = 30;      /* on the watch: titles start at the same x whatever the icon's width */

static bool is_kind(lv_obj_t *control, const lv_obj_class_t &kind) { return control && lv_obj_check_type(control, &kind); }

enum class ControlPlace { BesideTitle, OnItsOwnLine };

static ControlPlace place_for(lv_obj_t *control)
{
    const bool needs_the_width = is_kind(control, lv_slider_class) || (ui_is_small_screen() && is_kind(control, lv_dropdown_class));
    return needs_the_width ? ControlPlace::OnItsOwnLine : ControlPlace::BesideTitle;
}

static bool takes_the_focus(lv_obj_t *control)
{
    return is_kind(control, lv_slider_class) || is_kind(control, lv_button_class) || is_kind(control, lv_switch_class)
           || is_kind(control, lv_dropdown_class) || is_kind(control, lv_textarea_class);
}

/* An encoder can go to it like to a button, but only a line around it says so. */
static lv_obj_t *make_row_for_keys(lv_obj_t *card)
{
    lv_obj_t *const row = lv_button_create(card);
    for (const lv_state_t state : { LV_STATE_DEFAULT, LV_STATE_PRESSED, LV_STATE_FOCUSED }) {
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, state);
        lv_obj_set_style_shadow_width(row, 0, state);
    }
    for (const lv_state_t state : { LV_STATE_DEFAULT, LV_STATE_PRESSED }) {
        lv_obj_set_style_transform_width(row, 0, state);
        lv_obj_set_style_transform_height(row, 0, state);
    }
    lv_obj_set_style_border_width(row, 1, LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(row, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(row, LV_OPA_60, LV_STATE_FOCUSED);
    lv_obj_set_style_radius(row, 8, LV_STATE_FOCUSED);
    return row;
}

static void set_padding(lv_obj_t *row)
{
    if (ui_is_small_screen()) {
        lv_obj_set_style_pad_ver(row, 6, 0);
        return;
    }
    lv_obj_set_style_pad_ver(row, 10, 0);
    /* In line with the title of the card. What lights up under a finger is wider, so that no word touches its edge. */
    lv_obj_set_style_pad_hor(row, 0, 0);
    lv_obj_set_style_transform_width(row, ui_card_sizes().side_padding - 4, LV_STATE_PRESSED);
}

static lv_obj_t *make_row(lv_obj_t *card, ControlPlace place)
{
    const bool wraps = place == ControlPlace::OnItsOwnLine;
    lv_obj_t *const row = ui_board_input().has_touch ? lv_obj_create(card) : make_row_for_keys(card);
    lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_add_flag(row, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_radius(row, 0, 0);
    lv_obj_set_style_shadow_width(row, 0, 0);
    set_padding(row);
    lv_obj_set_flex_flow(row, wraps ? LV_FLEX_FLOW_ROW_WRAP : LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, ui_card_sizes().column_gap, 0);
    lv_obj_set_style_pad_row(row, wraps ? ui_card_sizes().line_gap : 0, 0);
    lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    return row;
}

/* A gear or a list says nothing about MAC, Range or Channel (watch-ux-guidelines.md 3.7). The column stays, in line with the
 * rows that have a real icon. */
static bool says_nothing(const char *icon) { return strcmp(icon, LV_SYMBOL_SETTINGS) == 0 || strcmp(icon, LV_SYMBOL_LIST) == 0; }

static void add_icon(lv_obj_t *row, const char *icon)
{
    lv_obj_t *const label = lv_label_create(row);
    lv_obj_add_style(label, &ui_styles.accent_text, 0);
    if (ui_is_small_screen()) {
        lv_label_set_text(label, icon);
        return;
    }
    lv_label_set_text(label, says_nothing(icon) ? " " : icon);
    lv_obj_set_width(label, ICON_COLUMN);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
}

/* Fixed on a small screen, so that the controls are in line. On the watch a long one goes on in the next line; with an icon
 * before it, it just fits. */
static void set_title_width(lv_obj_t *title, ControlPlace place)
{
    if (ui_is_small_screen()) {
        lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
        lv_obj_set_width(title, !ui_is_text_small() ? 100 : place == ControlPlace::OnItsOwnLine ? 58 : 70);
        return;
    }
    lv_label_set_long_mode(title, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(title, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(title, LV_PCT(86), 0);
}

static lv_obj_t *add_title(lv_obj_t *row, const char *text, ControlPlace place)
{
    lv_obj_t *const title = lv_label_create(row);
    lv_label_set_text(title, text);
    lv_obj_set_style_text_color(title, UI_COLOR_TEXT_PRIMARY, 0);
    ui_use_chosen_text_size(title);
    set_title_width(title, place);
    return title;
}

/* Pushes the control to the right edge: on the watch the title itself, which breaks its lines before it. */
static void take_the_rest(lv_obj_t *title)
{
    lv_obj_set_style_min_width(title, LV_PCT(35), 0);
    lv_obj_set_flex_grow(title, 1);
}

static void add_spacer(lv_obj_t *row)
{
    lv_obj_t *const spacer = lv_obj_create(row);
    lv_obj_set_size(spacer, 1, 1);
    lv_obj_set_flex_grow(spacer, 1);
    lv_obj_set_style_bg_opa(spacer, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(spacer, 0, 0);
    lv_obj_set_style_pad_all(spacer, 0, 0);
    lv_obj_remove_flag(spacer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(spacer, LV_OBJ_FLAG_CLICKABLE);
}

/* Whoever made the control had to put it somewhere: a box made for that goes. */
static void move_control(lv_obj_t *control, lv_obj_t *row)
{
    lv_obj_t *const box = lv_obj_get_parent(control);
    lv_obj_set_parent(control, row);
    if (box && box != lv_obj_get_parent(row) && box != row) lv_obj_delete(box);
}

static void put_on_its_own_line(lv_obj_t *control)
{
    lv_obj_add_flag(control, LV_OBJ_FLAG_FLEX_IN_NEW_TRACK);
    lv_obj_set_width(control, LV_PCT(100));
    lv_obj_set_flex_grow(control, 0);
    lv_obj_set_style_margin_hor(control, 0, 0);
}

static void guard(lv_obj_t *control)
{
    if (is_kind(control, lv_slider_class)) ui_prepare_slider_for_encoder(control);
    else if (is_kind(control, lv_dropdown_class) && !ui_is_value_row(control)) ui_prepare_dropdown_for_encoder(control);
    else if (is_kind(control, lv_textarea_class)) ui_prepare_textarea_for_encoder(control);
}

/* An encoder goes to the control and not to the row as well. */
static void give_it_the_focus(lv_obj_t *control, lv_obj_t *row)
{
    lv_obj_add_flag(control, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    if (lv_obj_get_group(row)) lv_group_remove_obj(row);
    lv_group_t *const group = lv_group_get_default();
    if (group && lv_obj_get_group(control) != group) lv_group_add_obj(group, control);
}

static void put_control(lv_obj_t *row, lv_obj_t *title, lv_obj_t *control)
{
    const bool shows_value_only = ui_is_value_row(control);
    const bool is_text = !ui_is_small_screen() && title && is_kind(control, lv_label_class);
    if (is_text) ui_fit_beside_title(control);
    if (!shows_value_only && lv_obj_get_style_flex_grow(control, LV_PART_MAIN) == 0) {
        if (title && !ui_is_small_screen() && place_for(control) == ControlPlace::BesideTitle) take_the_rest(title);
        else add_spacer(row);
    }
    move_control(control, row);
    guard(control);
    if (place_for(control) == ControlPlace::OnItsOwnLine) put_on_its_own_line(control);
    if (takes_the_focus(control)) give_it_the_focus(control, row);
    if (shows_value_only) ui_make_value_row(row, title, control);
}

/* So that a row with one line is as high as a finger needs it. LVGL does not centre in a minimum height. */
static void grow_to_row_height(lv_obj_t *row, lv_obj_t *control)
{
    int32_t content = lv_font_get_line_height(lv_obj_get_style_text_font(row, LV_PART_MAIN));
    if (control) {
        for (const int32_t height : { lv_obj_get_style_height(control, LV_PART_MAIN), lv_obj_get_style_min_height(control, LV_PART_MAIN) }) {
            if (LV_COORD_IS_PX(height)) content = LV_MAX(content, height);
        }
    }
    const RowPadding padding = ui_row_padding(content);
    lv_obj_set_style_pad_top(row, padding.above, 0);
    lv_obj_set_style_pad_bottom(row, padding.below, 0);
}

lv_obj_t *ui_create_card_item(lv_obj_t *card, const char *icon, const char *title, lv_obj_t *widget)
{
    const ControlPlace place = place_for(widget);
    lv_obj_t *const row = make_row(card, place);
    if (icon) add_icon(row, icon);
    lv_obj_t *const title_label = title ? add_title(row, title, place) : nullptr;
    if (widget) put_control(row, title_label, widget);
    if (!ui_is_small_screen() && place == ControlPlace::BesideTitle) grow_to_row_height(row, widget);
    ui_add_card_divider(card);
    return row;
}

lv_obj_t *ui_row_control(lv_obj_t *row) { return lv_obj_get_child(row, -1); }
