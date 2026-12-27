/**
 * @file  level_controls.h
 * @brief What is on the page of a level: minus, the number, plus and a bar. An app has a LevelRow (level_row.h) or a
 *        LevelPage (level_page.h).
 */
#pragma once

#include "level_scale.h"
#include "owned.h"
#include "press_end.h"

#include <lvgl.h>

#include <functional>
#include <memory>

/* Either may be empty, may destroy whoever has it, and may throw std::bad_alloc. */
struct LevelListener {
    /* At every step while the bar is dragged, a button is held or a knob is turned: to try the value. */
    std::function<void(int32_t value)> moves;
    /* Once after that, however it ends: to save the value. Lifting the finger is felt then; a tap on minus or plus is
     * always. */
    std::function<void(int32_t value)> let_go;
};

/* They go with the page, which still slides away when the app has left it. */
class LevelControls {
public:
    typedef std::shared_ptr<const LevelListener> Listener;

    /* On the empty content of a page. `place` points to them from then on, until they are deleted or one of leave() and
     * forget(). Throws std::bad_alloc. */
    static void build(lv_obj_t *content, const LevelScale &scale, int32_t value, const Listener &listener,
                      LevelControls *&place);

    /* Nobody hears of it. */
    void show(int32_t value);
    int32_t value() const { return value_; }

    /* Nobody hears of them any more after these two. The page is being left: a value still on the move is let go. The
     * listener may destroy this. */
    void leave();
    /* Its owner is gone. */
    void forget();

private:
    LevelControls(const LevelScale &scale, int32_t value, const Listener &listener)
        : scale_(scale), value_(scale.nearest(value)), listener_(listener) {}
    ~LevelControls();

    static void step_cb(lv_event_t *event);
    static void bar_cb(lv_event_t *event);

    void add_steps(lv_obj_t *content);
    lv_obj_t *add_step_button(lv_obj_t *parent, const char *symbol);
    void add_bar(lv_obj_t *content);

    /* These two return false when the listener destroyed this. */
    bool move_to(int64_t value);
    bool tell(std::function<void(int32_t)> LevelListener::*what);
    void let_go(PressEnd how);
    void let_go_soon();

    const LevelScale scale_;
    int32_t value_;
    Listener listener_;
    LevelControls **place_ = nullptr;
    lv_obj_t *app_page_ = nullptr;
    lv_obj_t *minus_ = nullptr, *plus_ = nullptr, *number_ = nullptr, *bar_ = nullptr;
    bool is_moving_ = false;        /* moved since it was let go */
    bool was_held_ = false;         /* the button repeated, so the click at its end is none */
    bool *is_gone_ = nullptr;       /* while the listener runs */
    OwnedTimer soon_;
};
