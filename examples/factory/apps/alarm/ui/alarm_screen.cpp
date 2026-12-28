#include "alarm_screen.h"

#include "change_toast.h"
#include "create_screen.h"
#include "list_pill.h"
#include "time_wheels.h"
#include "ui_kit/fonts.h"
#include "ui_kit/made.h"
#include "ui_kit/pills.h"
#include "ui_kit/theme.h"

namespace alarms {

static constexpr uint32_t REFRESH_MS = 500;
static constexpr int32_t BETWEEN_ROWS = 12;

AppInstance create_screen(const AlarmEditing &editing)
{
    auto screen = std::make_unique<AlarmScreen>(editing);
    AppInstance instance;
    instance.power = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

void AlarmScreen::build(lv_obj_t *root)
{
    build_list(root);
    lv_obj_t *const pill = ui_made(ui_create_icon_pill(root, LV_SYMBOL_PLUS, [](lv_event_t *event) {
        static_cast<AlarmScreen *>(lv_event_get_user_data(event))->open_new(lv_event_get_current_target_obj(event));
    }, this));
    plus_ = lv_obj_get_parent(pill);
    show();
    refresh_ = ui_start_timer([](lv_timer_t *timer) {
        static_cast<AlarmScreen *>(lv_timer_get_user_data(timer))->show();
    }, REFRESH_MS, this);
}

void AlarmScreen::build_list(lv_obj_t *root)
{
    lv_obj_t *const list = ui_made(lv_obj_create(root));
    lv_obj_remove_style_all(list);
    lv_obj_set_size(list, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(list, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(list, BETWEEN_ROWS, 0);
    lv_obj_remove_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    snooze_.build(list, [](lv_event_t *event) {
        static_cast<AlarmScreen *>(lv_event_get_user_data(event))->cancel_snooze();
    }, this);
    for (AlarmRow &row : rows_) row.build(list, row_cb, this);
    none_ = ui_made(lv_label_create(list));
    lv_label_set_text(none_, "No alarms");
    lv_obj_set_style_text_font(none_, ui_button_font(), 0);
    lv_obj_set_style_text_color(none_, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_pad_ver(none_, 48, 0);
}

void AlarmScreen::show()
{
    bool has_any = false;
    for (size_t slot = 0; slot < rows_.size(); slot++) {
        const std::optional<Alarm> alarm = editing_.read(slot);
        rows_[slot].show(alarm);
        has_any = has_any || alarm;
    }
    snooze_.show(editing_.snoozed());
    show_if(none_, !has_any);
    show_if(plus_, editing_.has_room());
    page_.show();
}

void AlarmScreen::screen_on()
{
    show();
    lv_timer_resume(refresh_.get());
}

void AlarmScreen::row_cb(lv_event_t *event)
{
    AlarmScreen *const self = static_cast<AlarmScreen *>(lv_event_get_user_data(event));
    lv_obj_t *const tapped = lv_event_get_current_target_obj(event);
    for (size_t slot = 0; slot < self->rows_.size(); slot++) {
        if (self->rows_[slot].widget() == tapped) return self->page_.open(tapped, slot);
    }
}

void AlarmScreen::open_new(lv_obj_t *from) { open_time_wheels(new_, from, "New alarm", editing_.suggested()); }

void AlarmScreen::add()
{
    say(editing_.add(static_cast<uint8_t>(new_.value(0)), static_cast<uint8_t>(new_.value(1))));
    show();
    new_.close();
}

/* Without a word when it is ringing by now. */
void AlarmScreen::cancel_snooze()
{
    say({ true, std::nullopt, editing_.cancel_snooze() });
    show();
}

}   // namespace alarms
