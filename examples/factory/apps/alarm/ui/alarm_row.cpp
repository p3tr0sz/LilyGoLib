#include "alarm_row.h"

#include "apps/alarm/domain/repeat_words.h"
#include "apps/alarm/domain/time_words.h"
#include "list_pill.h"
#include "ui_kit/fonts.h"
#include "ui_kit/made.h"
#include "ui_kit/styles.h"
#include "ui_kit/theme.h"

namespace alarms {

void AlarmRow::build(lv_obj_t *list, lv_event_cb_t tapped, void *user_data)
{
    pill_ = add_list_pill(list);
    lv_obj_set_style_bg_color(pill_, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_add_event_cb(pill_, tapped, LV_EVENT_CLICKED, user_data);
    lv_obj_add_flag(pill_, LV_OBJ_FLAG_HIDDEN);

    time_ = ui_made(lv_label_create(pill_));
    lv_obj_set_style_text_font(time_, ui_number_font(), 0);
    repeat_ = add_small_label(pill_);
    lv_label_set_long_mode(repeat_, LV_LABEL_LONG_DOT);
    lv_obj_set_flex_grow(repeat_, 1);
    state_ = add_small_label(pill_);
    lv_obj_add_style(state_, &ui_styles.accent_text, 0);
}

void AlarmRow::show(const std::optional<Alarm> &alarm)
{
    show_if(pill_, alarm.has_value());
    if (!alarm || (shown_ && is_same(*shown_, *alarm))) return;
    shown_ = alarm;
    TimeText time;
    write_time(alarm->hour, alarm->minute, time);
    lv_label_set_text(time_, time);
    RepeatText repeat;
    write_repeat(alarm->days, repeat);
    lv_label_set_text(repeat_, repeat);
    show_state(alarm->is_on);
}

/* "On" keeps no colour of its own, so that it follows the theme. */
void AlarmRow::show_state(bool is_on)
{
    lv_label_set_text(state_, is_on ? "On" : "Off");
    lv_obj_set_style_text_color(time_, is_on ? UI_COLOR_TEXT_PRIMARY : UI_COLOR_TEXT_SECONDARY, 0);
    if (is_on) lv_obj_remove_local_style_prop(state_, LV_STYLE_TEXT_COLOR, 0);
    else lv_obj_set_style_text_color(state_, UI_COLOR_TEXT_SECONDARY, 0);
}

}   // namespace alarms
