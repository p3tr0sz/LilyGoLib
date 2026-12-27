#include "steps_settings.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/toast.h"

static void switched_cb(lv_event_t *event)
{
    StepCounter &counter = *static_cast<StepCounter *>(lv_event_get_user_data(event));
    const bool is_on = lv_obj_has_state(lv_event_get_target_obj(event), LV_STATE_CHECKED);
    const bool is_saved = is_on ? counter.switch_on() : counter.switch_off();
    if (!is_saved) ui_toast("The switch was not saved");
}

void build_steps_settings(lv_obj_t *page, StepCounter &counter)
{
    lv_obj_t *card = ui_create_card(page, nullptr);
    lv_obj_t *row = ui_create_card_switch(card, LV_SYMBOL_GPS, "Count steps", counter.is_on(), nullptr);
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), switched_cb, LV_EVENT_VALUE_CHANGED, &counter);
    ui_create_note(page, "Counts all day, also while the watch sleeps, and starts again at midnight. Switched off, the number "
                         "of today is kept.");
}
