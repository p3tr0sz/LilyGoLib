/**
 * @file  closing_reserve.h
 * @brief Memory that is kept back while an app is open, so that the app can always be closed.
 *
 * Closing takes a little memory of LVGL: for the look of what loses the focus or the finger, and to delete the page. On
 * the watch LVGL takes it from PSRAM, and restarts the watch when it gets none. This block is freed as closing begins,
 * so that there is some. Another task can still take it first. It helps from close() on and not before: an app that uses
 * up all PSRAM while it is open restarts the watch at the next redraw.
 */
#pragma once

#include "app_heap.h"

class ClosingReserve {
public:
    /* PSRAM has plenty, and this is five times the most that closing took: 13 KB, for a list of 200 rows. */
    static constexpr size_t BYTES = 64 * 1024;

    explicit ClosingReserve(AppHeap &heap) : heap_(heap) {}
    ~ClosingReserve() { release(); }
    ClosingReserve(const ClosingReserve &) = delete;
    ClosingReserve &operator=(const ClosingReserve &) = delete;

    /* false: there is no room for it. Does nothing when it is already there. */
    bool take();

    /* Does nothing when it is not there. */
    void release();

private:
    AppHeap &heap_;
    void *block_ = nullptr;
};
