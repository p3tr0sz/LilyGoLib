#include "row_list.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace mesh {

static constexpr size_t ROOM_FOR_ROW = 4 * 1024;        /* of LVGL's memory, with a margin */

/* What else a row knows stays: a finger may still lift from it, on a page that slides away. */
void RowList::forget_widgets(Rows &rows)
{
    for (Row &row : rows) row.widget = nullptr;
}

/* The list does not scroll by itself: a box that scrolls inside the page fights the finger. */
void RowList::build(lv_obj_t *card)
{
    forget_widgets(*listed_);
    box_ = ui_made(lv_obj_create(card));
    lv_obj_remove_style_all(box_);
    lv_obj_set_size(box_, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box_, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_CLICKABLE);
}

/* Only now, when the old rows have gone and it is in its place. Where a finger was last, the page must not scroll back to. */
static void show_focused(lv_obj_t *row)
{
    lv_obj_add_flag(row, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    if (!lv_obj_has_state(row, LV_STATE_FOCUS_KEY)) return;
    lv_obj_update_layout(row);
    lv_obj_scroll_to_view_recursive(row, LV_ANIM_OFF);
}

bool RowList::draw(size_t count, const char *when_empty, const std::function<ShownRow(size_t index)> &row)
{
    const uint32_t old_ones = lv_obj_get_child_count(box_);
    const size_t shown = std::min(count, MOST_ROWS);
    forget_widgets(*next_);
    const auto add_rows = [&](lv_obj_t *) {
        if (!count) ui_made(ui_create_note(box_, when_empty));
        for (size_t i = 0; i < shown; i++) add_row(row(i), (*next_)[i]);
        char more[48];
        snprintf(more, sizeof(more), "The latest %u of %u.", static_cast<unsigned>(shown), static_cast<unsigned>(count));
        if (shown < count) ui_made(ui_create_note(box_, more));
    };
    if (!build_.try_on(box_, add_rows, (shown + 2) * ROOM_FOR_ROW)) return false;
    lv_obj_t *const focused = pass_focus_on();
    for (uint32_t i = 0; i < old_ones; i++) lv_obj_delete(lv_obj_get_child(box_, 0));
    if (focused) show_focused(focused);
    std::swap(listed_, next_);
    return true;
}

void RowList::add_row(const ShownRow &shown, Row &row)
{
    row = { this, shown.key, nullptr };
    const char *const value = shown.texts.value[0] ? shown.texts.value : nullptr;
    row.widget = ui_made(ui_create_card_signal_row(box_, shown.icon, shown.texts.title, shown.texts.detail, value, shown.color, tapped_cb, &row));
}

static bool has_focus(lv_obj_t *widget)
{
    lv_group_t *const group = widget ? lv_obj_get_group(widget) : nullptr;
    return group && lv_group_get_focused(group) == widget;
}

/* An encoder stays on what it was on, although that has a new row. Returns that one, nullptr when none had the focus. */
lv_obj_t *RowList::pass_focus_on() const
{
    const auto old = std::find_if(listed_->begin(), listed_->end(), [](const Row &row) { return has_focus(row.widget); });
    if (old == listed_->end()) return nullptr;
    const auto same = std::find_if(next_->begin(), next_->end(), [&](const Row &row) {
        return row.widget && row.key.node == old->key.node && row.key.id == old->key.id;
    });
    if (same == next_->end()) return nullptr;
    const bool is_by_key = lv_obj_has_state(old->widget, LV_STATE_FOCUS_KEY);
    lv_obj_remove_flag(same->widget, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_group_focus_obj(same->widget);
    if (is_by_key) lv_obj_add_state(same->widget, LV_STATE_FOCUS_KEY);
    return same->widget;
}

void RowList::tapped_cb(lv_event_t *event)
{
    const Row &row = *static_cast<Row *>(lv_event_get_user_data(event));
    row.list->tapped_(row.key, lv_event_get_current_target_obj(event));
}

}   // namespace mesh
