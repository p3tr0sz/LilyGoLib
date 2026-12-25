#include "while_held.h"

#include "press_end.h"

static void while_held_event_cb(lv_event_t *e)
{
    const WhileHeld *what = static_cast<const WhileHeld *>(lv_event_get_user_data(e));
    const lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        what->started();
    } else if (press_end(code) != PressEnd::None || code == LV_EVENT_CLICKED || code == LV_EVENT_DELETE) {
        what->ended();
    }
}

void while_held(lv_obj_t *obj, const WhileHeld &what)
{
    lv_obj_add_event_cb(obj, while_held_event_cb, LV_EVENT_ALL, const_cast<WhileHeld *>(&what));
}
