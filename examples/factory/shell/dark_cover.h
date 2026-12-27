/**
 * @file  dark_cover.h
 * @brief What a touch or a key meets while the display is dark: something over everything that nobody sees.
 */
#pragma once

#include "ui_kit/key_holder.h"

#include <optional>

/* On LVGL's topmost layer, so that a message or a ringing alarm that opens while the display is dark lies below it, and
 * nobody answers it unseen. It is made once, hidden: going dark must not fail for want of memory. */
class DarkCover {
public:
    DarkCover();            /* std::bad_alloc */
    ~DarkCover();
    DarkCover(const DarkCover &) = delete;
    DarkCover &operator=(const DarkCover &) = delete;

    /* A finger or a key that is down at either of them does nothing more until it is lifted. */
    void show();
    void hide();

private:
    lv_obj_t *area_;
    std::optional<KeyHolder> keys_;
};
