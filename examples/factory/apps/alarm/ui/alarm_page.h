/**
 * @file  alarm_page.h
 * @brief One alarm: on or off, its time, its days, and the bin.
 */
#pragma once

#include "apps/alarm/application/alarm_editing.h"
#include "repeat_page.h"
#include "ui_kit/wheel_page.h"

namespace alarms {

class AlarmPage {
public:
    /* `changed` is called after each change that a person makes here. */
    AlarmPage(AlarmEditing &editing, std::function<void()> changed) : editing_(editing), changed_(std::move(changed)) {}

    void open(lv_obj_t *from, size_t slot);
    /* When something else may have changed the alarm: one that rings once is switched off by its ring. */
    void show();

private:
    void build(lv_obj_t *content);
    void build_bin(lv_obj_t *content);
    void show_what_holds();
    void take(const Change &change, const char *otherwise = "");

    void switch_over();
    void open_time(lv_obj_t *from);
    void set_time();
    void open_repeat(lv_obj_t *from);
    void set_days(uint8_t days);
    void remove();

    AlarmEditing &editing_;
    const std::function<void()> changed_;
    size_t slot_ = 0;
    Alarm shown_;
    lv_obj_t *switch_ = nullptr, *time_row_ = nullptr, *repeat_row_ = nullptr;
    SubPage page_;
    WheelPage time_{ [this] { set_time(); } };
    RepeatPage repeat_{ [this](uint8_t days) { set_days(days); } };
};

}   // namespace alarms
