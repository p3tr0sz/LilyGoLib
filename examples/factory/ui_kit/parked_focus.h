/**
 * @file  parked_focus.h
 * @brief Keeps the encoder and the keys away from a page while another one lies over it, and gives them back after.
 */
#pragma once

#include <lvgl.h>

/* A new page empties the default group (ui_create_app_page()), so without this nothing on the page below could be
 * reached again with an encoder. The widgets wait in a group of their own, which forgets those that are deleted. The
 * default group itself stays the same: a message of the shell remembers it while it is open. */
class ParkedFocus {
public:
    ParkedFocus() = default;
    ~ParkedFocus() { forget(); }
    ParkedFocus(const ParkedFocus &) = delete;
    ParkedFocus &operator=(const ParkedFocus &) = delete;

    /* Before the page is made. Does nothing where only fingers operate the board. May throw std::bad_alloc. */
    void park();
    /* Takes the focus from the page above, which is leaving. Does nothing while an app is closing: there is no default
     * group then. */
    void give_back();
    /* Of what waits in the other one, for a page over this one that goes without coming back, all that is not on it. */
    void take_those_that_stay(const ParkedFocus &above) { take_those_that_stay(above.waiting_); }

private:
    void take_those_that_stay(lv_group_t *group);
    void forget();
    void focus_again();

    lv_group_t *taken_from_ = nullptr, *waiting_ = nullptr;
    lv_obj_t *focused_ = nullptr;       /* only compared: it may be gone */
    lv_state_t shown_ = LV_STATE_DEFAULT;
};
