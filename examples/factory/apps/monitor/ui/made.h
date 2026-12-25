/**
 * @file  made.h
 * @brief Stops building the page when LVGL has no memory for a part of it: LVGL returns nullptr then, and most of its
 *        functions end the firmware when they are given one. Goes away once ui_kit/made.h is there.
 */
#pragma once

#include <new>

template <typename Object> Object *made(Object *object)
{
    if (!object) throw std::bad_alloc();
    return object;
}
