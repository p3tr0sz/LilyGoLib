/* A fill sweeps across the control while it is held; it only shows what HoldPress has counted. HoldPress decides, from
 * LVGL's reports that the control is still pressed. */
#include "hold_to_confirm.h"

#include "core/memory/memory_room.h"
#include "hold_press.h"
#include "on_top.h"
#include "press_end.h"

#include <new>

static const uint32_t HOLD_CONFIRM_MS = 800;
/* A slow frame of the watch is taken to be up to 150 ms (to be measured there), and then the touch is read again. Far less
 * than the hold, so a standstill of the UI never makes one out of a touch in passing. */
static const uint32_t HOLD_LATE_MS = 200;
/* LVGL's own times for a long press and its repeats (lv_indev.c, not public in every version). */
static const uint32_t LONG_PRESS_MS = 400, LONG_PRESS_REPEAT_MS = 100;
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

/* The animation only says that a frame passes. Its own time would go on through a standstill of the UI, which does not
 * count as holding. */
static void hold_fill_show_held(lv_anim_t *frames, int32_t)
{
    const HoldState *state = (const HoldState *)lv_anim_get_user_data(frames);
    const uint32_t held_ms = LV_MIN(state->press.held_ms(lv_tick_get()), HOLD_CONFIRM_MS);
    lv_obj_set_width(state->fill, lv_obj_get_width(state->obj) * (int32_t)held_ms / (int32_t)HOLD_CONFIRM_MS);
}

static void hold_fill_remove(HoldState *state)
{
    if (!state->fill) return;
    lv_obj_delete(state->fill);     /* Also deletes its animation */
    state->fill = NULL;
    lv_obj_remove_local_style_prop(state->obj, LV_STYLE_CLIP_CORNER, 0);    /* or drawing it goes on needing the memory */
}

/* LVGL cuts the fill to the round corners of the control in two pictures, one of its upper and one of its lower corners, with
 * four bytes for each pixel. It waits for ever for one that it has no memory for (LVGL 9.5.0), and the UI with it. */
static size_t hold_fill_room(const lv_obj_t *obj)
{
    const int32_t width = lv_obj_get_width(obj), height = lv_obj_get_height(obj);
    const int32_t corner = LV_MIN(lv_obj_get_style_radius(obj, LV_PART_MAIN), LV_MIN(width, height) / 2);
    return HOLD_ROOM + 2 * static_cast<size_t>(width) * corner * 4;
}

static void hold_fill_start(HoldState *state)
{
    lv_obj_t *obj = state->obj;
    hold_fill_remove(state);
    if (!memory_has_room_for(HeapToAsk::kPsram, hold_fill_room(obj))) return;       /* the hold counts without it */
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

    lv_anim_t frames;
    lv_anim_init(&frames);
    lv_anim_set_var(&frames, state->fill);
    lv_anim_set_user_data(&frames, state);
    lv_anim_set_values(&frames, 0, HOLD_CONFIRM_MS);        /* LVGL calls back only when the value has changed */
    lv_anim_set_duration(&frames, HOLD_CONFIRM_MS);
    lv_anim_set_repeat_count(&frames, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_custom_exec_cb(&frames, hold_fill_show_held);
    lv_anim_start(&frames);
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

/* Nobody confirms what is hidden, or lies under a message that came since: LVGL goes on reporting the finger to the control.
 * For a finger the place where it came down counts, as it may have slipped over the edge. A cover that takes the keys ends
 * their press itself (key_holder.h). */
static bool hold_control_is_in_sight(const HoldState *state)
{
    lv_obj_update_layout(state->obj);
    if (!lv_obj_is_visible(state->obj)) return false;
    lv_indev_t *indev = lv_indev_active();
    if (!indev || lv_indev_get_type(indev) != LV_INDEV_TYPE_POINTER) return true;
    lv_area_t area;
    lv_obj_get_coords(state->obj, &area);
    const TouchPoint down_at = state->press.down_at();
    return ui_is_on_top_at(state->obj, { area.x1 + down_at.x, area.y1 + down_at.y });
}

static bool hold_is_void(const HoldState *state)
{
    return hold_finger_moves_the_page(state) || !hold_control_is_in_sight(state);
}

/* An encoder says nothing of a button held down until LVGL takes it for a long press. Touch and keys report all the time. */
static uint32_t hold_next_report_ms(lv_event_code_t code)
{
    lv_indev_t *indev = lv_indev_active();
    if (!indev || lv_indev_get_type(indev) != LV_INDEV_TYPE_ENCODER) return 0;
    return code == LV_EVENT_PRESSED ? LONG_PRESS_MS : LONG_PRESS_REPEAT_MS;
}

static void hold_still_down(HoldState *state, lv_event_code_t code)
{
    lv_obj_t *obj = state->obj;
    if (hold_is_void(state)) {
        hold_cancel(state);
        return;
    }
    if (!state->press.still_down(lv_tick_get(), hold_touch_point(state), hold_next_report_ms(code))) {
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
        /* A quick scroll or a message may start after the last report that the finger is down. */
        if (hold_is_void(state)) state->press.cancel();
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
        lv_obj_update_layout(obj);          /* where the finger is on it, and how large the fill is */
        state->press.press(lv_tick_get(), hold_touch_point(state), hold_next_report_ms(code));
        hold_fill_start(state);
        break;
    case LV_EVENT_PRESSING:
    case LV_EVENT_LONG_PRESSED:             /* This and its repeats are all an encoder reports of a button held down */
    case LV_EVENT_LONG_PRESSED_REPEAT:
        hold_still_down(state, code);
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
    HoldState *state = new (memory) HoldState{ obj, NULL, hint, &surroundings, HoldPress({ HOLD_CONFIRM_MS, HOLD_LATE_MS, HOLD_REACH_PX }) };
    lv_obj_add_event_cb(obj, hold_event_cb,
                        (lv_event_code_t)(LV_EVENT_CLICKED | LV_EVENT_PREPROCESS), state);
    static const lv_event_code_t CODES[] = {
        LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_LONG_PRESSED, LV_EVENT_LONG_PRESSED_REPEAT, LV_EVENT_RELEASED,
        LV_EVENT_PRESS_LOST, LV_EVENT_INDEV_RESET, LV_EVENT_STATE_CHANGED, LV_EVENT_DELETE,
    };
    for (lv_event_code_t code : CODES) lv_obj_add_event_cb(obj, hold_event_cb, code, state);
}
