#include "device_table.h"

#include "apps/ble-scan/domain/device_text.h"
#include "look.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/screen_size.h"
#include "ui_kit/theme.h"

#include <algorithm>
#include <utility>

namespace ble_scan {

void DeviceTable::build(lv_obj_t *card)
{
    more_ = ui_made(ui_create_note(card, ""));
    lv_obj_add_flag(more_, LV_OBJ_FLAG_HIDDEN);
    box_ = ui_made(lv_obj_create(card));
    lv_obj_set_size(box_, LV_PCT(100), ui_is_small_screen() ? 162 : 218);
    lv_obj_set_style_bg_opa(box_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(box_, 0, 0);
    lv_obj_set_style_pad_all(box_, 0, 0);
    lv_obj_set_style_pad_row(box_, 5, 0);
    lv_obj_set_flex_flow(box_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(box_, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scroll_dir(box_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(box_, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_SCROLL_CHAIN);
}

void DeviceTable::draw(const Scanner &scanner)
{
    const ShownDevices &shown = scanner.shown();
    const uint32_t old_ones = lv_obj_get_child_count(box_);
    const size_t room = room_for_rows(std::min(shown.count, MOST_ROWS));
    if (!build_.try_on(box_, [&](lv_obj_t *) { add_rows(scanner); }, room)) return;
    std::swap(listed_, next_);
    show_more(shown);
    delete_old_rows(old_ones);
    let_rows_answer();
}

void DeviceTable::add_rows(const Scanner &scanner)
{
    const ShownDevices &shown = scanner.shown();
    *next_ = {};
    if (!shown.count) ui_made(ui_create_note(box_, scanner.empty_list_text()));
    const uint32_t now = scanner.now_ms();
    for (size_t i = 0; i < std::min(shown.count, MOST_ROWS); i++) {
        (*next_)[i] = { create_row(shown.devices[i], now), &picker_, shown.devices[i].id };
    }
}

void DeviceTable::show_more(const ShownDevices &shown)
{
    MoreText more;
    write_more(shown, MOST_ROWS, more);
    ui_label_set_text_if_changed(more_, more);
    lv_obj_set_flag(more_, LV_OBJ_FLAG_HIDDEN, !more[0]);
}

/* The first `count` in the box. The focused one goes last, after the new row of its device has the focus: LVGL gives the
 * focus of a widget it deletes to the next one, and the person would lose their place. */
void DeviceTable::delete_old_rows(uint32_t count)
{
    const Row *focused = nullptr;
    for (const Row &row : *next_) {
        if (row.widget && lv_obj_has_state(row.widget, LV_STATE_FOCUSED)) focused = &row;
    }
    for (int32_t i = static_cast<int32_t>(count) - 1; i >= 0; i--) {
        lv_obj_t *child = lv_obj_get_child(box_, i);
        if (!focused || child != focused->widget) lv_obj_delete(child);
    }
    if (!focused) return;
    focus(focused->id);
    lv_obj_delete(focused->widget);
}

void DeviceTable::focus(const DeviceId &id)
{
    for (const Row &row : *listed_) {
        if (row.widget && row.id == id) lv_group_focus_obj(row.widget);
    }
}

/* Only now: a row that got the focus while the box was half drawn would have scrolled to a wrong place. */
void DeviceTable::let_rows_answer()
{
    for (Row &row : *listed_) {
        if (!row.widget) continue;
        lv_obj_add_flag(row.widget, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
        lv_obj_add_event_cb(row.widget, tapped_cb, LV_EVENT_CLICKED, &row);
        lv_obj_add_event_cb(row.widget, focused_cb, LV_EVENT_FOCUSED, nullptr);
        if (lv_obj_has_state(row.widget, LV_STATE_FOCUSED)) {
            lv_obj_update_layout(row.widget);
            lv_obj_scroll_to_view(row.widget, LV_ANIM_OFF);
        }
    }
}

static lv_obj_t *create_column(lv_obj_t *row, int32_t width, int32_t gap)
{
    lv_obj_t *column = ui_made(lv_obj_create(row));
    lv_obj_set_size(column, width, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(column, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(column, 0, 0);
    lv_obj_set_style_pad_all(column, 0, 0);
    lv_obj_set_style_pad_row(column, gap, 0);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    return column;
}

static void add_line(lv_obj_t *column, const char *text, lv_color_t color)
{
    lv_obj_t *label = ui_made(ui_create_caption(column, text));
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_color(label, color, 0);
}

static void add_signal(lv_obj_t *row, const char *text, int8_t rssi)
{
    const lv_color_t color = color_of(strength_of(rssi));
    lv_obj_t *column = create_column(row, 58, 4);
    lv_obj_set_flex_align(column, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_made(ui_create_caption(column, text)), color, 0);

    lv_obj_t *bar = ui_made(lv_bar_create(column));
    lv_obj_set_size(bar, 52, 6);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, percent_of(rssi), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, UI_COLOR_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, color, LV_PART_INDICATOR);
    lv_obj_set_style_radius(bar, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, 0, LV_PART_INDICATOR);
}

static void show_mark(lv_obj_t *row, bool is_marked)
{
    lv_obj_set_style_bg_color(row, is_marked ? UI_COLOR_CARD_FOCUS : UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(row, is_marked ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, is_marked ? 1 : 0, 0);
}

static void style_row(lv_obj_t *row)
{
    lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_border_color(row, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_radius(row, 4, 0);
    lv_obj_set_style_pad_ver(row, 5, 0);
    lv_obj_set_style_pad_hor(row, 0, 0);
    lv_obj_set_style_pad_column(row, 7, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(row, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(row, 1, LV_STATE_FOCUSED);
}

lv_obj_t *DeviceTable::create_row(const FoundDevice &device, uint32_t now_ms)
{
    lv_obj_t *row = ui_made(lv_obj_create(box_));
    const RowTexts texts = board_row(device, now_ms);
    style_row(row);
    show_mark(row, false);
    if (lv_group_t *group = lv_group_get_default()) lv_group_add_obj(group, row);

    lv_obj_t *icon = ui_made(lv_label_create(row));
    lv_label_set_text(icon, LV_SYMBOL_BLUETOOTH);
    lv_obj_set_style_text_color(icon, color_of(strength_of(device.rssi)), 0);
    lv_obj_t *lines = create_column(row, 1, 2);
    lv_obj_set_flex_grow(lines, 1);
    add_line(lines, texts.title, UI_COLOR_TEXT_PRIMARY);
    add_line(lines, texts.detail, UI_COLOR_TEXT_SECONDARY);
    add_signal(row, texts.signal, device.rssi);
    return row;
}

void DeviceTable::mark(const DeviceId &id)
{
    for (const Row &row : *listed_) {
        if (row.widget) show_mark(row.widget, row.id == id);
    }
}

void DeviceTable::tapped_cb(lv_event_t *event)
{
    const Row &row = *static_cast<Row *>(lv_event_get_user_data(event));
    row.picker->device_picked(row.id, row.widget);
}

void DeviceTable::focused_cb(lv_event_t *event)
{
    lv_obj_t *row = lv_event_get_target_obj(event);
    if (lv_group_t *group = static_cast<lv_group_t *>(lv_obj_get_group(row))) lv_group_set_editing(group, false);
    lv_obj_scroll_to_view_recursive(row, LV_ANIM_ON);
}

}   // namespace ble_scan
