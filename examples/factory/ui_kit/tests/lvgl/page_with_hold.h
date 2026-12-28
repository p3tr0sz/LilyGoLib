/**
 * @file  page_with_hold.h
 * @brief A page with one control that needs a hold, and what came of it, for the tests of hold_to_confirm().
 */
#pragma once

#include "ui_kit/tests/lvgl/scripted_screen.h"

#include <initializer_list>

inline constexpr int32_t CONTROL_X = 50, CONTROL_Y = 100, CONTROL_W = 300, CONTROL_H = 80;
inline constexpr int32_t MIDDLE_X = CONTROL_X + CONTROL_W / 2, MIDDLE_Y = CONTROL_Y + CONTROL_H / 2;

inline int actions, confirmations, hints;
inline bool page_moves;

inline const HoldSurroundings SURROUNDINGS = {
    []() { confirmations++; },
    [](const char *) { hints++; },
    [](lv_obj_t *) { return page_moves; },
};

/* A page with one control, deleted with everything on it at the end of the test. */
class PageWithHold {
public:
    enum Kind { WITH_HOLD, WITHOUT_HOLD };

    explicit PageWithHold(Kind kind = WITH_HOLD) : screen(ScriptedScreen::get())
    {
        actions = confirmations = hints = 0;
        page_moves = false;
        root = lv_obj_create(lv_screen_active());
        lv_obj_remove_style_all(root);
        lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
        lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
        control = lv_obj_create(root);
        lv_obj_remove_style_all(control);
        lv_obj_set_pos(control, CONTROL_X, CONTROL_Y);
        lv_obj_set_size(control, CONTROL_W, CONTROL_H);
        lv_obj_remove_flag(control, LV_OBJ_FLAG_SCROLLABLE);
        lv_group_add_obj(screen.group, control);
        on_action([](lv_event_t *) { actions++; });
        if (kind == WITH_HOLD) hold_to_confirm(control, "Hold", SURROUNDINGS);
        lv_obj_add_event_cb(root, [](lv_event_t *e) {
            *static_cast<lv_obj_t **>(lv_event_get_user_data(e)) = nullptr;
        }, LV_EVENT_DELETE, &root);
        screen.run(50);
    }

    ~PageWithHold()
    {
        if (root) lv_obj_delete(root);
        for (ScriptedInput *input : { &screen.finger, &screen.encoder, &screen.keyboard }) input->down = false;
        screen.run(100);
    }

    void on_action(lv_event_cb_t cb) { lv_obj_add_event_cb(control, cb, LV_EVENT_CLICKED, nullptr); }
    bool fill_is_shown() const { return lv_obj_get_child_count(control) > 0; }
    int32_t fill_width() const
    {
        lv_obj_update_layout(control);
        return fill_is_shown() ? lv_obj_get_width(lv_obj_get_child(control, 0)) : 0;
    }

    ScriptedScreen &screen;
    lv_obj_t *root, *control;
};
