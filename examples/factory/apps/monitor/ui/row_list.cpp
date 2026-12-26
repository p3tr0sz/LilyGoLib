/**
 * @file  row_list.cpp
 * @brief The rows of a card that show a list which changes (row_list.h).
 */
#include "row_list.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

void RowList::start(lv_obj_t *card)
{
    card_ = card;
    rows_.clear();
}

void RowList::show(size_t i, const RowText &text)
{
    if (i >= rows_.size()) {
        rows_.reserve(i + 1);               /* or a row that was made would be lost */
        lv_obj_t *row = ui_made(ui_create_card_signal_row(card_, nullptr, text.title.c_str(), text.detail.c_str(),
                                                       text.value.c_str(), UI_COLOR_TEXT_PRIMARY, nullptr, nullptr));
        lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);         /* nothing to open */
        rows_.push_back(row);
        return;
    }
    lv_obj_t *row = rows_[i];
    lv_obj_t *words = lv_obj_get_child(row, 0);
    ui_label_set_text_if_changed(lv_obj_get_child(words, 0), text.title.c_str());
    ui_label_set_text_if_changed(lv_obj_get_child(words, 1), text.detail.c_str());
    ui_label_set_text_if_changed(lv_obj_get_child(row, 1), text.value.c_str());
}
