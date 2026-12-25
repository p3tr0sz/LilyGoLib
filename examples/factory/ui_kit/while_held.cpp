#include "while_held.h"

#include "press_end.h"

#include <new>

struct HeldControl {
    const WhileHeld *what;
    bool is_held;
};

static void end_hold(HeldControl *control)
{
    if (!control->is_held) return;
    control->is_held = false;
    control->what->ended();         /* last: it may delete the control */
}

static void while_held_event_cb(lv_event_t *e)
{
    HeldControl *control = static_cast<HeldControl *>(lv_event_get_user_data(e));
    const lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED && !control->is_held) {
        control->is_held = true;
        control->what->started();
    } else if (code == LV_EVENT_DELETE) {
        end_hold(control);
        lv_free(control);
    } else if (press_end(code) != PressEnd::None || code == LV_EVENT_CLICKED || code == LV_EVENT_DEFOCUSED) {
        end_hold(control);          /* without the focus an encoder reports no release */
    }
}

void while_held(lv_obj_t *obj, const WhileHeld &what)
{
    void *memory = lv_malloc(sizeof(HeldControl));
    if (!memory) return;
    lv_obj_add_event_cb(obj, while_held_event_cb, LV_EVENT_ALL, new (memory) HeldControl{ &what, false });
}
