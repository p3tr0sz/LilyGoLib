/**
 * @file  row_list.h
 * @brief The rows of a card that show a list which changes: rows are made once, used again and hidden when there are
 *        too many, so a page that stays open does not flicker or grow.
 */
#pragma once

#include <lvgl.h>

#include <cstddef>
#include <string>
#include <vector>

struct RowText {
    std::string title, detail, value;           /* value "": nothing on the right */
};

class RowList {
public:
    /* Rows are added at the end of `card`, which must be the last thing in it. */
    void start(lv_obj_t *card) { card_ = card; }
    /* The row at `i`, made now if there was none. */
    void show(size_t i, const RowText &text);
    /* Hides the rows from `count` on. */
    void end_at(size_t count);

private:
    lv_obj_t *card_ = nullptr;
    std::vector<lv_obj_t *> rows_;
};
