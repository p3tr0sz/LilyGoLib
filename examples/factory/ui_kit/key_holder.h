/**
 * @file  key_holder.h
 * @brief Who the encoder and the keys are for: the app, or what lies over everything.
 */
#pragma once

#include <lvgl.h>

/* A group for the widgets of a message or the like, which has the encoder and the keys for as long as this lives. The one
 * made last has them. After it they go back to the one before, or to the default group, whichever that is by then. New
 * widgets still go into the default group, so an app below may go on opening and closing its pages.
 * Whoever makes one calls end_held_press() once its widgets are complete. */
class KeyHolder {
public:
    KeyHolder();        /* std::bad_alloc */
    ~KeyHolder();
    KeyHolder(const KeyHolder &) = delete;
    KeyHolder &operator=(const KeyHolder &) = delete;

    lv_group_t *group() const { return group_; }

    /* What the encoder or a key held down when a new holder took them gets LV_EVENT_INDEV_RESET, as after a back swipe:
     * LVGL tells it nothing more, and push-to-talk would go on. Last, because its callback may open the next message or
     * destroy whoever calls this. */
    static void end_held_press();

    /* The group that has the encoder and the keys now. */
    static lv_group_t *group_with_keys() { return s_top ? s_top->group_ : lv_group_get_default(); }

private:
    static KeyHolder *s_top;

    struct Press {
        lv_obj_t *widget = nullptr;     /* may be deleted since */
        lv_indev_t *input = nullptr;
    };
    static Press s_held;
    static void note_held_press();

    lv_group_t *group_;
    KeyHolder *below_;
};

/* Whether this board has an encoder or keys, whoever has them now. Where only fingers operate it, widgets need no focus. */
bool ui_are_there_keys();

/* For the shell, when it goes from its own screens to an app and back. The encoder and the keys follow, once nothing holds
 * them. */
void ui_set_default_group(lv_group_t *group);
