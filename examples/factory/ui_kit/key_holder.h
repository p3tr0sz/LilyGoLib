/**
 * @file  key_holder.h
 * @brief Who the encoder and the keys are for: the app, or what lies over everything.
 */
#pragma once

#include <lvgl.h>

/* A group for the widgets of a message or the like, which has the encoder and the keys for as long as this lives. The one
 * made last has them. After it they go back to the one before, or to the default group, whichever that is by then. New
 * widgets still go into the default group, so an app below may go on opening and closing its pages. */
class KeyHolder {
public:
    KeyHolder();        /* std::bad_alloc */
    ~KeyHolder();
    KeyHolder(const KeyHolder &) = delete;
    KeyHolder &operator=(const KeyHolder &) = delete;

    lv_group_t *group() const { return group_; }

    /* The group that has the encoder and the keys now. */
    static lv_group_t *group_with_keys() { return s_top ? s_top->group_ : lv_group_get_default(); }

private:
    static KeyHolder *s_top;

    lv_group_t *group_;
    KeyHolder *below_;
};

/* Whether this board has an encoder or keys, whoever has them now. Where only fingers operate it, widgets need no focus. */
bool ui_are_there_keys();

/* For the shell, when it goes from its own screens to an app and back. The encoder and the keys follow, once nothing holds
 * them. */
void ui_set_default_group(lv_group_t *group);
