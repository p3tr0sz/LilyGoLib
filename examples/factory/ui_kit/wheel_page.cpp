#include "wheel_page.h"

#include "key_holder.h"
#include "made.h"
#include "pills.h"
#include "spread_page.h"

bool WheelPage::open(lv_obj_t *from, const char *title, const char *symbol, std::initializer_list<Wheel> wheels,
                     BetweenWheels between)
{
    return page_.open(from, title, [&](lv_obj_t *content) { build(content, symbol, wheels, between); });
}

void WheelPage::build(lv_obj_t *content, const char *symbol, std::initializer_list<Wheel> wheels, BetweenWheels between)
{
    ui_spread_page(content);
    lv_obj_t *const row = ui_create_wheel_row(content);
    for (const Wheel &wheel : wheels) {
        if (between == BetweenWheels::Colon && lv_obj_get_child_count(row)) ui_create_wheel_colon(row);
        ui_create_wheel(row, wheel);
    }
    lv_obj_t *const pill = ui_made(ui_create_icon_pill(content, symbol, taken_cb, this));
    lv_group_t *const group = lv_group_get_default();
    if (group && ui_are_there_keys()) lv_group_add_obj(group, pill);        /* a pill leaves it by itself */
    lv_obj_add_event_cb(row, row_gone_cb, LV_EVENT_DELETE, this);
    forget_row();
    row_ = row;
}

void WheelPage::forget_row()
{
    if (row_) lv_obj_remove_event_cb_with_user_data(row_, row_gone_cb, this);
    row_ = nullptr;
}

void WheelPage::row_gone_cb(lv_event_t *event)
{
    WheelPage *const self = static_cast<WheelPage *>(lv_event_get_user_data(event));
    if (self->row_ == lv_event_get_target_obj(event)) self->row_ = nullptr;
}

int32_t WheelPage::value(uint32_t number) const
{
    lv_obj_t *const wheel = row_ ? lv_obj_get_child_by_type(row_, static_cast<int32_t>(number), &lv_roller_class) : nullptr;
    return wheel ? ui_wheel_value(wheel) : 0;
}

/* The pill of a page that slides away may still be clicked by a key. */
void WheelPage::taken_cb(lv_event_t *event)
{
    WheelPage *const self = static_cast<WheelPage *>(lv_event_get_user_data(event));
    const std::shared_ptr<const std::function<void()>> taken = self->taken_;
    if (!self->is_open() || !*taken) return;
    try {
        (*taken)();
    } catch (...) {
        ui_say_no_memory();
    }
}
