#include "repeat_page.h"

#include "ui_kit/cards.h"
#include "ui_kit/made.h"
#include "ui_kit/tappable_row.h"

namespace alarms {

void RepeatPage::open(lv_obj_t *from, uint8_t days)
{
    days_ = days;
    page_.open(from, "Repeat", [this](lv_obj_t *content) { build(content); });
}

void RepeatPage::build(lv_obj_t *content)
{
    build_presets(content);
    build_days(content);
    show(days_);
}

void RepeatPage::build_presets(lv_obj_t *content)
{
    lv_obj_t *const card = ui_made(ui_create_card(content, nullptr));
    for (size_t i = 0; i < presets_.size(); i++) {
        presets_[i] = ui_made(ui_create_card_info(card, nullptr, REPEAT_PRESETS[i].name, ""));
        ui_make_row_tappable(presets_[i], preset_cb, this);
    }
}

void RepeatPage::build_days(lv_obj_t *content)
{
    lv_obj_t *const card = ui_made(ui_create_card(content, "Days"));
    for (size_t i = 0; i < switches_.size(); i++) {
        switches_[i] = ui_row_control(ui_made(ui_create_card_switch(card, nullptr, WEEK[i].name, days_ & WEEK[i].bit, nullptr)));
        lv_obj_add_event_cb(switches_[i], day_cb, LV_EVENT_VALUE_CHANGED, this);
    }
}

void RepeatPage::show(uint8_t days)
{
    days_ = days;
    for (size_t i = 0; i < presets_.size(); i++) {
        lv_label_set_text(ui_row_control(presets_[i]), REPEAT_PRESETS[i].days == days ? LV_SYMBOL_OK : "");
    }
    for (size_t i = 0; i < switches_.size(); i++) lv_obj_set_state(switches_[i], LV_STATE_CHECKED, days & WEEK[i].bit);
}

/* A row of a page that slides away may still be clicked by a key. So in the next one. */
void RepeatPage::preset_cb(lv_event_t *event)
{
    RepeatPage *const self = static_cast<RepeatPage *>(lv_event_get_user_data(event));
    if (!self->page_.content()) return;
    for (size_t i = 0; i < self->presets_.size(); i++) {
        if (self->presets_[i] == lv_event_get_current_target_obj(event)) return self->picked_(REPEAT_PRESETS[i].days);
    }
}

void RepeatPage::day_cb(lv_event_t *event)
{
    RepeatPage *const self = static_cast<RepeatPage *>(lv_event_get_user_data(event));
    if (!self->page_.content()) return;
    uint8_t days = 0;
    for (size_t i = 0; i < self->switches_.size(); i++) {
        if (lv_obj_has_state(self->switches_[i], LV_STATE_CHECKED)) days |= WEEK[i].bit;
    }
    self->picked_(days);
}

}   // namespace alarms
