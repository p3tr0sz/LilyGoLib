#include "slider_row.h"

#include "level_row.h"
#include "widget_life.h"

namespace {

/* Goes with its slider. */
struct SliderBehindRow {
    lv_obj_t *slider = nullptr;
    LevelRow row{ { [this](int32_t value) { set(value); }, nullptr } };

    void set(int32_t value)
    {
        lv_obj_t *const changed = slider;
        lv_slider_set_value(changed, value, LV_ANIM_OFF);
        lv_obj_send_event(changed, LV_EVENT_VALUE_CHANGED, nullptr);
        if (ui_exists(changed)) row.show(lv_slider_get_value(changed));     /* the app may keep another one */
    }
};

SliderBehindRow &behind(lv_event_t *event) { return *static_cast<SliderBehindRow *>(lv_event_get_user_data(event)); }

/* Before the row opens its page. */
void tapped_cb(lv_event_t *event)
{
    if (lv_obj_has_state(behind(event).slider, LV_STATE_DISABLED)) return lv_event_stop_processing(event);
    behind(event).row.show(lv_slider_get_value(behind(event).slider));
}

void slider_deleted_cb(lv_event_t *event) { delete &behind(event); }

lv_obj_t *add_hidden_slider(lv_obj_t *row)
{
    lv_obj_t *const slider = lv_slider_create(row);
    lv_group_remove_obj(slider);
    lv_obj_add_flag(slider, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(slider, LV_OBJ_FLAG_CLICKABLE);
    return slider;
}

}   // namespace

lv_obj_t *ui_create_card_level(lv_obj_t *card, const char *icon, const char *title, int32_t min, int32_t max, int32_t val,
                               lv_event_cb_t cb)
{
    SliderBehindRow *const made = new SliderBehindRow;
    lv_obj_t *const row = made->row.build(card, icon, title, { min, max }, val);
    lv_obj_add_event_cb(row, tapped_cb, static_cast<lv_event_code_t>(LV_EVENT_CLICKED | LV_EVENT_PREPROCESS), made);

    lv_obj_t *const slider = made->slider = add_hidden_slider(row);
    lv_slider_set_range(slider, min, max);
    lv_slider_set_value(slider, val, LV_ANIM_OFF);
    if (cb) lv_obj_add_event_cb(slider, cb, LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_add_event_cb(slider, slider_deleted_cb, LV_EVENT_DELETE, made);
    return row;
}
