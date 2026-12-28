/**
 * @file  full_when_unfocused.h
 * @brief LVGL's memory is full just while what listens to a widget hears that the focus has left it.
 *
 * LVGL itself needs some to take the ring off, right before, and to put it on the next widget. It does not ask whether
 * there is any, so a focus that moves with none at all is the end of the test, as it is of the firmware.
 */
#pragma once

#include "lvgl_memory.h"
#include "scripted_screen.h"

#include <optional>

class FullWhenUnfocused {
public:
    /* The focus goes from `widget` to `next`. */
    FullWhenUnfocused(lv_obj_t *widget, lv_obj_t *next)
    {
        lv_obj_add_event_cb(widget, [](lv_event_t *event) { self(event).shortage_.emplace(); }, LV_EVENT_STATE_CHANGED, this);
        lv_obj_add_event_cb(widget, [](lv_event_t *event) { self(event).end(); }, LV_EVENT_DEFOCUSED, this);
        lv_group_focus_obj(next);
        while (lv_obj_remove_event_cb_with_user_data(widget, nullptr, this)) {}
    }
    int refused() const { return refused_; }

private:
    static FullWhenUnfocused &self(lv_event_t *event) { return *static_cast<FullWhenUnfocused *>(lv_event_get_user_data(event)); }
    void end()
    {
        refused_ = shortage_ ? shortage_->refused() : -1;
        shortage_.reset();
    }

    std::optional<LvglShortage> shortage_;
    int refused_ = -1;      /* never full */
};
