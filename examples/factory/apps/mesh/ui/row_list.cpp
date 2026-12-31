#include "row_list.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace mesh {

static constexpr size_t ROOM_FOR_ROW = 4 * 1024;        /* of LVGL's memory, with a margin */

/* The list does not scroll by itself: a box that scrolls inside the page fights the finger. */
void RowList::build(lv_obj_t *card)
{
    box_ = ui_made(lv_obj_create(card));
    lv_obj_remove_style_all(box_);
    lv_obj_set_size(box_, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box_, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(box_, LV_OBJ_FLAG_CLICKABLE);
}

bool RowList::draw(size_t count, const char *when_empty, const std::function<ShownRow(size_t index)> &row)
{
    const uint32_t old_ones = lv_obj_get_child_count(box_);
    const size_t shown = std::min(count, MOST_ROWS);
    const auto add_rows = [&](lv_obj_t *) {
        if (!count) ui_made(ui_create_note(box_, when_empty));
        for (size_t i = 0; i < shown; i++) add_row(row(i), (*next_)[i]);
        char more[48];
        snprintf(more, sizeof(more), "The latest %u of %u.", static_cast<unsigned>(shown), static_cast<unsigned>(count));
        if (shown < count) ui_made(ui_create_note(box_, more));
    };
    if (!build_.try_on(box_, add_rows, (shown + 2) * ROOM_FOR_ROW)) return false;
    for (uint32_t i = 0; i < old_ones; i++) lv_obj_delete(lv_obj_get_child(box_, 0));
    std::swap(listed_, next_);
    return true;
}

void RowList::add_row(const ShownRow &shown, Row &row)
{
    row = { this, shown.key };
    const char *const value = shown.texts.value[0] ? shown.texts.value : nullptr;
    ui_made(ui_create_card_signal_row(box_, shown.icon, shown.texts.title, shown.texts.detail, value, shown.color, tapped_cb, &row));
}

void RowList::tapped_cb(lv_event_t *event)
{
    const Row &row = *static_cast<Row *>(lv_event_get_user_data(event));
    row.list->tapped_(row.key, lv_event_get_current_target_obj(event));
}

}   // namespace mesh
