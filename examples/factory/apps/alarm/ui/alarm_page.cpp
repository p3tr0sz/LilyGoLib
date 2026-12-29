#include "alarm_page.h"

#include "apps/alarm/domain/time_words.h"
#include "change_toast.h"
#include "time_wheels.h"
#include "ui_kit/cards.h"
#include "ui_kit/hold_hint.h"
#include "ui_kit/link_row.h"
#include "ui_kit/made.h"
#include "ui_kit/pills.h"
#include "ui_kit/theme.h"

namespace alarms {

void AlarmPage::open(lv_obj_t *from, size_t slot)
{
    if (!editing_.read(slot)) return;
    page_.open(from, "Alarm", [this, slot](lv_obj_t *content) {
        slot_ = slot;               /* not before: a page that stays, as there is no memory for this one, keeps its alarm */
        build(content);
    });
}

void AlarmPage::build(lv_obj_t *content)
{
    lv_obj_t *const card = ui_made(ui_create_card(content, nullptr));
    switch_ = ui_row_control(ui_made(ui_create_card_switch(card, LV_SYMBOL_BELL, "Alarm", false, nullptr)));
    lv_obj_add_event_cb(switch_, [](lv_event_t *event) {
        static_cast<AlarmPage *>(lv_event_get_user_data(event))->switch_over();
    }, LV_EVENT_VALUE_CHANGED, this);
    time_row_ = ui_create_link_row(card, LV_SYMBOL_EDIT, "Time", "", [](lv_event_t *event) {
        static_cast<AlarmPage *>(lv_event_get_user_data(event))->open_time(lv_event_get_current_target_obj(event));
    }, this);
    repeat_row_ = ui_create_link_row(card, LV_SYMBOL_LOOP, "Repeat", "", [](lv_event_t *event) {
        static_cast<AlarmPage *>(lv_event_get_user_data(event))->open_repeat(lv_event_get_current_target_obj(event));
    }, this);
    build_bin(content);
    show_what_holds();
}

void AlarmPage::build_bin(lv_obj_t *content)
{
    lv_obj_t *const bin = ui_made(ui_create_icon_pill(content, LV_SYMBOL_TRASH, [](lv_event_t *event) {
        static_cast<AlarmPage *>(lv_event_get_user_data(event))->remove();
    }, this));
    lv_obj_set_style_bg_color(bin, UI_COLOR_DANGER, 0);
    lv_obj_set_style_bg_color(bin, lv_color_darken(UI_COLOR_DANGER, LV_OPA_30), LV_STATE_PRESSED);
    ui_act_on_hold(bin);
}

void AlarmPage::show()
{
    if (!page_.content()) return;
    const std::optional<Alarm> alarm = editing_.read(slot_);
    if (alarm && !is_same(*alarm, shown_)) show_what_holds();
}

/* The switch too, whatever the finger made of it: it must not say "on" of an alarm that is off. */
void AlarmPage::show_what_holds()
{
    const std::optional<Alarm> alarm = editing_.read(slot_);
    if (!alarm) return;
    shown_ = *alarm;
    lv_obj_set_state(switch_, LV_STATE_CHECKED, alarm->is_on);
    TimeText time;
    write_time(alarm->hour, alarm->minute, time);
    ui_set_link_value(time_row_, time);
    RepeatText repeat;
    write_repeat(alarm->days, repeat);
    ui_set_link_value(repeat_row_, repeat);
}

void AlarmPage::take(const Change &change, const char *otherwise)
{
    say(change, otherwise);
    show_what_holds();
    changed_();
}

void AlarmPage::switch_over()
{
    if (page_.content()) take(editing_.switch_to(slot_, lv_obj_has_state(switch_, LV_STATE_CHECKED)));
}

void AlarmPage::open_time(lv_obj_t *from)
{
    if (const std::optional<Alarm> alarm = editing_.read(slot_)) open_time_wheels(time_, from, "Alarm time", *alarm);
}

void AlarmPage::set_time()
{
    take(editing_.set_time(slot_, static_cast<uint8_t>(time_.value(0)), static_cast<uint8_t>(time_.value(1))));
    time_.close();
}

void AlarmPage::open_repeat(lv_obj_t *from)
{
    if (const std::optional<Alarm> alarm = editing_.read(slot_)) repeat_.open(from, alarm->days);
}

void AlarmPage::set_days(uint8_t days)
{
    take(editing_.set_days(slot_, days));
    repeat_.show(shown_.days);
}

void AlarmPage::remove()
{
    if (!page_.content()) return;
    take(editing_.remove(slot_), "Alarm deleted");
    page_.close();
}

}   // namespace alarms
