/**
 * @file  held_control.h
 * @brief A control that the encoder or a key holds down, and what it hears when a message takes them.
 */
#pragma once

#include "message_over_app.h"
#include "ui_kit/hold_to_confirm.h"

#include <functional>

inline ScriptedInput ScriptedScreen::*const KEYS[] = { &ScriptedScreen::encoder, &ScriptedScreen::keyboard };

/* Each LV_EVENT_INDEV_RESET of a widget. `then` may delete it. */
struct Resets {
    explicit Resets(lv_obj_t *widget, std::function<void()> what = [] {}) : then(std::move(what))
    {
        lv_obj_add_event_cb(widget, [](lv_event_t *event) {
            Resets &self = *static_cast<Resets *>(lv_event_get_user_data(event));
            self.times++;
            self.input = static_cast<lv_indev_t *>(lv_event_get_param(event));
            self.then();
        }, LV_EVENT_INDEV_RESET, this);
    }
    Resets(const Resets &) = delete;

    const std::function<void()> then;
    int times = 0;
    lv_indev_t *input = nullptr;        /* of the last one */
};

/* Does something once, when the widget hears `code` for the first time. */
struct OnFirst {
    OnFirst(lv_obj_t *widget, lv_event_code_t code, std::function<void()> what) : action(std::move(what))
    {
        lv_obj_add_event_cb(widget, [](lv_event_t *event) {
            OnFirst &self = *static_cast<OnFirst *>(lv_event_get_user_data(event));
            if (!std::exchange(self.is_done, true)) self.action();
        }, code, this);
    }
    OnFirst(const OnFirst &) = delete;

    const std::function<void()> action;
    bool is_done = false;
};
