/**
 * @file  wheel_page.h
 * @brief A page with up to a few wheels in a row and a pill below them that takes what they show: a time, a date, a length.
 */
#pragma once

#include "sub_page.h"
#include "wheel.h"

#include <initializer_list>

enum class BetweenWheels {
    Space,
    Colon,      /* a time */
};

/* A member of the screen that opens it, with the rules of a SubPage (sub_page.h). UI thread only.
 *
 * `taken` is called with a tap on the pill, while the page is open, and reads the wheels with value(). The page stays, so
 * that it may refuse them; it calls close() when all is well. It may destroy this object. Turning the wheels tells nobody,
 * and going back changes nothing.
 *
 *     WheelPage time_{ [this] { set_time(time_.value(0), time_.value(1)); time_.close(); } };
 *     time_.open(row, "Set time", LV_SYMBOL_OK, { Wheel::of_numbers(0, 24, hour, 130), Wheel::of_numbers(0, 60, minute, 130) },
 *                BetweenWheels::Colon); */
class WheelPage {
public:
    explicit WheelPage(std::function<void()> taken)
        : taken_(std::make_shared<const std::function<void()>>(std::move(taken))) {}
    ~WheelPage() { forget_row(); }
    WheelPage(const WheelPage &) = delete;
    WheelPage &operator=(const WheelPage &) = delete;

    /* As SubPage::open(). `symbol`: an LV_SYMBOL_... on the pill. */
    bool open(lv_obj_t *from, const char *title, const char *symbol, std::initializer_list<Wheel> wheels,
              BetweenWheels between = BetweenWheels::Space);
    void close() { page_.close(); }
    bool is_open() const { return row_ != nullptr; }

    /* Of the wheel with this number, counted from 0. 0 when the page is not open. */
    int32_t value(uint32_t number) const;

private:
    static void taken_cb(lv_event_t *event);
    static void row_gone_cb(lv_event_t *event);
    void build(lv_obj_t *content, const char *symbol, std::initializer_list<Wheel> wheels, BetweenWheels between);
    void forget_row();

    const std::shared_ptr<const std::function<void()>> taken_;
    lv_obj_t *row_ = nullptr;           /* of the wheels, until the page begins to go or is deleted */
    SubPage page_{ [this] { forget_row(); } };
};
