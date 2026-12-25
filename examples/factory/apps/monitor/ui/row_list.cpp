/**
 * @file  row_list.cpp
 * @brief The rows of a card that show a list which changes (row_list.h).
 */
#include "row_list.h"

#include "made.h"
#include "shared_widgets.h"

void RowList::show(size_t i, const RowText &text)
{
    if (i >= rows_.size()) {
        rows_.reserve(i + 1);               /* or a row that was made would be lost */
        lv_obj_t *row = made(ui_create_card_signal_row(card_, nullptr, text.title.c_str(), text.detail.c_str(),
                                                       text.value.c_str(), look::text(), nullptr, nullptr));
        lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);         /* nothing to open */
        rows_.push_back(row);
        return;
    }
    lv_obj_t *row = rows_[i];
    lv_obj_t *words = lv_obj_get_child(row, 0);
    ui_label_set_text_if_changed(lv_obj_get_child(words, 0), text.title.c_str());
    ui_label_set_text_if_changed(lv_obj_get_child(words, 1), text.detail.c_str());
    ui_label_set_text_if_changed(lv_obj_get_child(row, 1), text.value.c_str());
    if (lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) ui_card_row_set_hidden(row, false);
}

void RowList::end_at(size_t count)
{
    for (size_t i = count; i < rows_.size(); i++) {
        if (!lv_obj_has_flag(rows_[i], LV_OBJ_FLAG_HIDDEN)) ui_card_row_set_hidden(rows_[i], true);
    }
}
