#include "click_soon.h"

#include "core/memory/memory_room.h"

static constexpr size_t ROOM_FOR_A_TIMER = 1024;

static void forget_cb(lv_event_t *event);

static void click_cb(void *button)
{
    lv_obj_t *const pressed = static_cast<lv_obj_t *>(button);
    lv_obj_remove_event_cb(pressed, forget_cb);
    lv_obj_send_event(pressed, LV_EVENT_CLICKED, nullptr);
}

static void forget_cb(lv_event_t *event)
{
    lv_async_call_cancel(click_cb, lv_event_get_current_target_obj(event));
}

void ui_click_soon(lv_obj_t *button)
{
    const bool waits = lv_async_call_cancel(click_cb, button) == LV_RESULT_OK;
    if (!waits && !memory_has_room_for(HeapToAsk::kPsram, ROOM_FOR_A_TIMER)) return;
    if (!waits) lv_obj_add_event_cb(button, forget_cb, LV_EVENT_DELETE, nullptr);
    lv_async_call(click_cb, button);
}
