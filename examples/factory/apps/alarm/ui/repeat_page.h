/**
 * @file  repeat_page.h
 * @brief The days of an alarm: one of the usual sets, or a switch for each day.
 */
#pragma once

#include "apps/alarm/domain/repeat_words.h"
#include "ui_kit/sub_page.h"

#include <array>
#include <iterator>

namespace alarms {

class RepeatPage {
public:
    /* `picked` gets every new set of days, bit 0 is Sunday, and calls show() with those that hold then. */
    explicit RepeatPage(std::function<void(uint8_t days)> picked) : picked_(std::move(picked)) {}

    void open(lv_obj_t *from, uint8_t days);
    void show(uint8_t days);

private:
    static void preset_cb(lv_event_t *event);
    static void day_cb(lv_event_t *event);

    void build(lv_obj_t *content);
    void build_presets(lv_obj_t *content);
    void build_days(lv_obj_t *content);

    const std::function<void(uint8_t days)> picked_;
    uint8_t days_ = 0;
    std::array<lv_obj_t *, std::size(REPEAT_PRESETS)> presets_{};       /* the rows, in the order of the list */
    std::array<lv_obj_t *, std::size(WEEK)> switches_{};                /* the same */
    SubPage page_;
};

}   // namespace alarms
