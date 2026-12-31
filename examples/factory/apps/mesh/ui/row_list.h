/**
 * @file  row_list.h
 * @brief A list of channels, messages or nodes in a card, drawn again whenever there is something new.
 */
#pragma once

#include "apps/mesh/application/shown_texts.h"
#include "ui_kit/repeated_build.h"

#include <lvgl.h>

#include <functional>

namespace mesh {

/* Of a message, of a node with 0 as `id`, or of a channel with its number as `id` and 0 as `node`. */
struct RowKey {
    NodeNumber node;
    uint32_t id;
};

struct ShownRow {
    RowKey key;
    const char *icon;
    lv_color_t color;
    RowTexts texts;
};

class RowList {
public:
    static constexpr size_t MOST_ROWS = 20;

    /* `tapped` gets what the row shows, also when the list has changed since. */
    explicit RowList(std::function<void(const RowKey &key, lv_obj_t *row)> tapped) : tapped_(std::move(tapped)) {}

    void build(lv_obj_t *card);         /* empty until the first draw() */

    /* The first MOST_ROWS of `count`. false: there is no memory for the new rows, and the old ones stay. */
    bool draw(size_t count, const char *when_empty, const std::function<ShownRow(size_t index)> &row);

private:
    struct Row {
        const RowList *list;
        RowKey key;
        lv_obj_t *widget;       /* nullptr: there is no such row */
    };
    typedef std::array<Row, MOST_ROWS> Rows;

    static void tapped_cb(lv_event_t *event);
    static void forget_widgets(Rows &rows);
    void add_row(const ShownRow &shown, Row &row);
    lv_obj_t *pass_focus_on() const;

    const std::function<void(const RowKey &key, lv_obj_t *row)> tapped_;
    RepeatedBuild build_;
    lv_obj_t *box_ = nullptr;
    Rows rows_[2] = {};
    Rows *listed_ = &rows_[0], *next_ = &rows_[1];      /* a drawing fills the other one: the old rows may stay */
};

}   // namespace mesh
