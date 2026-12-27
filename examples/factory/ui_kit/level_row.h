/**
 * @file  level_row.h
 * @brief A row of a card with a level, "Effect  1 >", that opens a page to set it.
 */
#pragma once

#include "level_page.h"

#include <string>

/* A member of the screen, with the rules of a LevelPage (level_page.h) for the listener and for where to declare it. The
 * row itself belongs to its card. */
class LevelRow {
public:
    explicit LevelRow(LevelListener listener);
    ~LevelRow();
    LevelRow(const LevelRow &) = delete;
    LevelRow &operator=(const LevelRow &) = delete;

    /* Below the rows of `card`; returns the row. Built again, the last row does nothing any more, but a page that is
     * open stays as it was opened, with its old scale: who changes the scale calls close() first. icon: an LV_SYMBOL_...,
     * or nullptr. Throws std::bad_alloc. */
    lv_obj_t *build(lv_obj_t *card, const char *icon, const char *title, const LevelScale &scale, int32_t value);

    /* The page, not the row. As SubPage::close(). A value on the move is let go, which may destroy this. */
    void close() { page_.close(); }

    /* In the row and on the open page; see LevelPage::show(). */
    void show(int32_t value);
    int32_t value() const { return value_; }

private:
    static void open_cb(lv_event_t *event);
    static void row_gone_cb(lv_event_t *event);

    void write(int32_t value);
    void let_go_of_row();

    LevelScale scale_{ 0, 0 };
    int32_t value_ = 0;
    std::string title_;
    lv_obj_t *row_ = nullptr, *text_ = nullptr;
    LevelPage page_;
};
