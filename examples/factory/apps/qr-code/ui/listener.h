/**
 * @file  listener.h
 * @brief An event callback that ends with its owner.
 *
 * The shell deletes the page after the app, and LVGL still sends events then (DEFOCUSED, for one). A
 * callback that uses the app must be gone by that time.
 */
#pragma once

#include <lvgl.h>

class Listener {
public:
    Listener() = default;
    ~Listener() { stop(); }
    Listener(const Listener &) = delete;
    Listener &operator=(const Listener &) = delete;

    /* `object` is on the page of the app, so it is still there when the app goes. */
    void start(lv_obj_t *object, lv_event_code_t code, lv_event_cb_t callback, void *user_data);
    void stop();

private:
    lv_obj_t *object_ = nullptr;
    lv_event_cb_t callback_ = nullptr;
    void *user_data_ = nullptr;
};
