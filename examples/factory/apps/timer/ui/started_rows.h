/**
 * @file  started_rows.h
 * @brief The timers that count or are paused, one row each: what is left, of which length, and a button to pause it.
 */
#pragma once

#include "apps/timer/application/timer_session.h"
#include "ui_kit/digit_cells.h"

namespace timer {

class StartedRows {
public:
    /* A tap on a row and one on its button give user_data; slot_of() says which timer it was. Throws std::bad_alloc. */
    void build(lv_obj_t *parent, lv_event_cb_t open, lv_event_cb_t pause_or_resume, void *user_data);
    void show(const TimerSession &session);

    static size_t slot_of(lv_event_t *event);

private:
    struct Row {
        lv_obj_t *row = nullptr;
        TimeCells time;
        lv_obj_t *length = nullptr;
        lv_obj_t *symbol = nullptr;             /* pause or play */
    };
    static void show(Row &row, const StartedTimer &timer);
    static void add_texts(Row &row);

    lv_obj_t *column_ = nullptr;
    std::array<Row, Countdowns::SLOTS> rows_;   /* all are there from the start: none needs memory when a timer begins */
};

}   // namespace timer
