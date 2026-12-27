/**
 * @file  ticking_page.h
 * @brief An object with a SubPage as screens have it: a timer writes to a label of the page until `left` stops it. So
 *        the address checker of the host tests ends a test in which `left` does not come, or comes too late.
 */
#pragma once

#include "ui_kit/made.h"
#include "ui_kit/owned.h"
#include "ui_kit/sub_page.h"

#include <string>

struct TickingPage {
    typedef std::function<void()> Then;

    std::string name;
    std::string &heard;             /* the names of all that heard `left`, in this order */
    Then then;                      /* what `left` does after that: it may destroy this object */
    lv_obj_t *label = nullptr;
    OwnedTimer timer;
    SubPage page{ [this] { was_left(); } };

    TickingPage(const char *called, std::string &all_heard, Then and_then = nullptr)
        : name(called), heard(all_heard), then(std::move(and_then)) {}

    bool open(lv_obj_t *from)
    {
        return page.open(from, name.c_str(), [this](lv_obj_t *content) { build(content); });
    }

    void build(lv_obj_t *content)
    {
        label = ui_made(lv_label_create(content));
        timer = ui_start_timer([](lv_timer_t *timer) {
            lv_label_set_text(static_cast<TickingPage *>(lv_timer_get_user_data(timer))->label, "tick");
        }, 10, this);
    }

    void was_left()
    {
        lv_label_set_text(label, "left");       /* still there */
        timer.reset();
        heard += name;
        const Then next = then;
        if (next) next();
    }
};
