/**
 * @file  alarm_screen.h
 * @brief The list: the alarm that is snoozed, the four alarms in the order of their slots, and a button for a new one.
 */
#pragma once

#include "alarm_page.h"
#include "alarm_row.h"
#include "core/app/app_instance.h"
#include "snooze_row.h"
#include "ui_kit/owned.h"

#include <array>

namespace alarms {

class AlarmScreen final : public AppScreen, public PowerListener {
public:
    explicit AlarmScreen(const AlarmEditing &editing) : editing_(editing) {}

    void build(lv_obj_t *root) override;
    void screen_off() override { lv_timer_pause(refresh_.get()); }
    void screen_on() override;

private:
    static void row_cb(lv_event_t *event);

    void build_list(lv_obj_t *root);
    void open_new(lv_obj_t *from);
    void add();
    void cancel_snooze();
    void show();

    AlarmEditing editing_;
    SnoozeRow snooze_;
    std::array<AlarmRow, Alarms::SLOTS> rows_;
    lv_obj_t *none_ = nullptr, *plus_ = nullptr;
    AlarmPage page_{ editing_, [this] { show(); } };
    WheelPage new_{ [this] { add(); } };
    OwnedTimer refresh_;            /* the service tells nobody that an alarm rang or was snoozed */
};

}   // namespace alarms
