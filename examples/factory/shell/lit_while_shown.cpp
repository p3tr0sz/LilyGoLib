#include "lit_while_shown.h"

#include "services/display/display.h"

#include <new>

static void deleted_cb(lv_event_t *event)
{
    ScreenStaysOn *stays_on = static_cast<ScreenStaysOn *>(lv_event_get_user_data(event));
    stays_on->~ScreenStaysOn();
    lv_free(stays_on);
}

void keep_display_lit_while_shown(lv_obj_t *widget)
{
    void *memory = lv_malloc(sizeof(ScreenStaysOn));        /* LVGL's says when there is none, `new` throws */
    if (memory) lv_obj_add_event_cb(widget, deleted_cb, LV_EVENT_DELETE, new (memory) ScreenStaysOn());
}
