/**
 * @file  owned.h
 * @brief LVGL timers and widgets that go with the object that has them, so a screen needs no cleanup of its own.
 */
#pragma once

#include "made.h"

#include <lvgl.h>
#include <memory>

struct TimerDeleter {
    void operator()(lv_timer_t *timer) const { lv_timer_delete(timer); }
};
struct ObjectDeleter {
    void operator()(lv_obj_t *object) const { lv_obj_delete(object); }
};

/* The timer that calls a screen is its last member: it stops first, while everything it reads is still there. */
typedef std::unique_ptr<lv_timer_t, TimerDeleter> OwnedTimer;

/* For a widget outside the page, on the screen or a layer. What is on the page goes with the page, and an owner would
 * delete it a second time. */
typedef std::unique_ptr<lv_obj_t, ObjectDeleter> OwnedObject;

/* Calls `callback` every period_ms, from the next round of LVGL on. It may give up its own timer. Throws
 * std::bad_alloc, so not from a callback of LVGL. */
inline OwnedTimer ui_start_timer(lv_timer_cb_t callback, uint32_t period_ms, void *user_data)
{
    OwnedTimer timer(ui_made(lv_timer_create(callback, period_ms, user_data)));
    lv_timer_set_auto_delete(timer.get(), false);       /* also with a repeat count only the owner deletes it */
    return timer;
}
