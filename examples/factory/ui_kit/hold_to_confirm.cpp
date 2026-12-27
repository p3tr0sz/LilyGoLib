/* A fill sweeps across the control while it is held; it only shows the time. HoldPress decides, from
 * LVGL's reports that the control is still pressed. */
#include "hold_to_confirm.h"

#include "core/memory/memory_room.h"
#include "hold_press.h"
#include "press_end.h"

#include <new>

static const uint32_t HOLD_CONFIRM_MS = 800;
/* Twice the 10 px at which LVGL starts to scroll and a page starts to follow a back swipe: a resting finger
 * has to stay below those anyway. On the T-Watch Ultra (315 px per inch) it is 1.6 mm. */
static const int32_t HOLD_REACH_PX = 20;
/* More than the state with its event handlers takes, and more than the fill. LVGL ends the firmware when it finds no
 * memory, so both are asked for first. */
static const size_t HOLD_ROOM = 4 * 1024;

struct HoldState {
    lv_obj_t *obj;
    lv_obj_t *fill;
    const char *hint;
    const HoldSurroundings *surroundings;
    HoldPress press;
};

static void hold_fill_set_width(void *obj, int32_t w)
{
    lv_obj_set_width((lv_obj_t *)obj, w);
}

static void hold_fill_remove(HoldState *state)
{
    if (!state->fill) return;
    lv_obj_delete(state->fill);     /* Also deletes its animation */
    state->fill = NULL;
}

static void hold_fill_start(HoldState *state)
{
    lv_obj_t *obj = state->obj;
    hold_fill_remove(state);
    if (!memory_has_room_for(HeapToAsk::kPsram, HOLD_ROOM)) return;     /* the hold counts without it */
    lv_obj_update_layout(obj);
    int32_t border = lv_obj_get_style_border_width(obj, LV_PART_MAIN);
    state->fill = lv_obj_create(obj);
    lv_obj_remove_style_all(state->fill);
    lv_obj_add_flag(state->fill, LV_OBJ_FLAG_FLOATING);
    lv_obj_remove_flag(state->fill, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(state->fill, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(state->fill, LV_OPA_30, 0);
    /* Child positions start inside the padding; the fill covers the whole control. */
    lv_obj_set_pos(state->fill, -lv_obj_get_style_pad_left(obj, LV_PART_MAIN) - border,
                   -lv_obj_get_style_pad_top(obj, LV_PART_MAIN) - border);
    lv_obj_set_size(state->fill, 0, lv_obj_get_height(obj));
    lv_obj_set_style_clip_corner(obj, true, 0);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, state->fill);
    lv_anim_set_values(&a, 0, lv_obj_get_width(obj));
    lv_anim_set_duration(&a, HOLD_CONFIRM_MS);
    lv_anim_set_exec_cb(&a, hold_fill_set_width);
    lv_anim_start(&a);
}

static void hold_cancel(HoldState *state)
{
    state->press.cancel();
    hold_fill_remove(state);
}

/* The finger now scrolls or moves the page back. */
static bool hold_finger_moves_the_page(const HoldState *state)
{
    lv_indev_t *indev = lv_indev_active();
    if (!indev || lv_indev_get_type(indev) != LV_INDEV_TYPE_POINTER) return false;
    return lv_indev_get_scroll_obj(indev) || state->surroundings->page_is_moving(state->obj);
}

/* It may be off the control: a finger near the edge slips over it easily, and how far it moved is what counts.
 * Counted from the control's corner, so a control that moves away from under the finger ends the hold too. */
static TouchPoint hold_touch_point(const HoldState *state)
{
    lv_indev_t *indev = lv_indev_active();
    if (!indev || lv_indev_get_type(indev) != LV_INDEV_TYPE_POINTER) return {};
    lv_point_t point;
    lv_area_t area;
    lv_indev_get_point(indev, &point);
    lv_obj_get_coords(state->obj, &area);
    return { point.x - area.x1, point.y - area.y1 };
}

static void hold_still_down(HoldState *state)
{
    lv_obj_t *obj = state->obj;
    if (hold_finger_moves_the_page(state)) {
        hold_cancel(state);
        return;
    }
    if (!state->press.still_down(lv_tick_get(), hold_touch_point(state))) {
        if (!state->press.holding()) hold_fill_remove(state);
        return;
    }

    state->surroundings->confirmed();
    /* The action may delete the control, and its state with it. */
    if (lv_obj_send_event(obj, LV_EVENT_CLICKED, NULL) == LV_RESULT_INVALID) return;
    state->press.acted();
}

static void hold_event_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_current_target_obj(e);
    HoldState *state = (HoldState *)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    switch (press_end(code)) {
    case PressEnd::Lifted:
        /* A quick scroll may start after the last report that the finger is down. */
        if (hold_finger_moves_the_page(state)) state->press.cancel();
        hold_fill_remove(state);
        if (state->press.release()) state->surroundings->show_hint(state->hint);
        return;
    case PressEnd::Taken:
        hold_cancel(state);
        return;
    case PressEnd::None:
        break;
    }

    switch (code) {
    case LV_EVENT_CLICKED:
        /* Registered as a preprocess handler: block clicks that weren't a full hold. */
        if (!state->press.acting()) lv_event_stop_processing(e);
        break;
    case LV_EVENT_PRESSED:
        if (lv_obj_has_state(obj, LV_STATE_DISABLED)) break;
        hold_fill_start(state);
        state->press.press(lv_tick_get(), hold_touch_point(state));
        break;
    case LV_EVENT_PRESSING:
    case LV_EVENT_LONG_PRESSED_REPEAT:      /* All an encoder reports of a button held down */
        hold_still_down(state);
        break;
    case LV_EVENT_STATE_CHANGED:
        /* LVGL reports nothing more about a control that is disabled while pressed. */
        if (lv_obj_has_state(obj, LV_STATE_DISABLED)) hold_cancel(state);
        break;
    case LV_EVENT_DELETE:
        lv_free(state);
        break;
    default:
        break;
    }
}

/* Without the hold a plain tap would do what can't be undone, so nothing may reach the control, also not through a part
 * of it that passes its events on. A handler that stops the click would itself need memory. */
static void hold_refuse(lv_obj_t *obj)
{
    lv_obj_tree_walk(obj, [](lv_obj_t *part, void *) {
        lv_obj_remove_flag(part, LV_OBJ_FLAG_CLICKABLE);
        lv_group_remove_obj(part);
        return LV_OBJ_TREE_WALK_NEXT;
    }, nullptr);
}

void hold_to_confirm(lv_obj_t *obj, const char *hint, const HoldSurroundings &surroundings)
{
    if (!obj) return;
    void *memory = memory_has_room_for(HeapToAsk::kPsram, HOLD_ROOM) ? lv_malloc(sizeof(HoldState)) : nullptr;
    if (!memory) return hold_refuse(obj);
    HoldState *state = new (memory) HoldState{ obj, NULL, hint, &surroundings, HoldPress(HOLD_CONFIRM_MS, HOLD_REACH_PX) };
    lv_obj_add_event_cb(obj, hold_event_cb,
                        (lv_event_code_t)(LV_EVENT_CLICKED | LV_EVENT_PREPROCESS), state);
    static const lv_event_code_t CODES[] = {
        LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_LONG_PRESSED_REPEAT, LV_EVENT_RELEASED,
        LV_EVENT_PRESS_LOST, LV_EVENT_INDEV_RESET, LV_EVENT_STATE_CHANGED, LV_EVENT_DELETE,
    };
    for (lv_event_code_t code : CODES) lv_obj_add_event_cb(obj, hold_event_cb, code, state);
}
