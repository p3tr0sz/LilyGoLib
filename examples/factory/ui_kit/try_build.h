/**
 * @file  try_build.h
 * @brief Makes widgets while the app is open, when the memory may not be enough for them.
 */
#pragma once

#include <lvgl.h>

#include <cstddef>

/* A function or lambda (lv_obj_t *parent) that makes widgets on `parent`, each through ui_made(). Only refers to it, so
 * it is for a parameter and never kept; an std::function might need memory before anyone could catch that there is
 * none. */
class UiBuild {
public:
    UiBuild(void (*build)(lv_obj_t *parent)) : function_(build) {}
    template <typename Build>
    UiBuild(const Build &build)
        : build_(&build), run_([](const void *it, lv_obj_t *parent) { (*static_cast<const Build *>(it))(parent); }) {}

    void operator()(lv_obj_t *parent) const
    {
        if (function_) function_(parent);
        else run_(build_, parent);
    }

private:
    void (*function_)(lv_obj_t *parent) = nullptr;
    const void *build_ = nullptr;
    void (*run_)(const void *build, lv_obj_t *parent) = nullptr;
};

constexpr size_t UI_ROOM_FOR_PART = 32 * 1024;      /* a card with a few rows */

/* Runs build(parent), which only adds children to `parent`. false: there was no memory; what it had added is gone again
 * and the person was told. Never throws, so it is for callbacks of LVGL; a whole page has SubPage (sub_page.h).
 * `room`: all that the build takes of LVGL's memory. It is asked for first, because LVGL ends the firmware when it runs
 * out half way. */
bool ui_try_build(lv_obj_t *parent, const UiBuild &build, size_t room = UI_ROOM_FOR_PART);

/* The same, but the person is not told: for a caller who does that itself. */
bool ui_build_or_undo(lv_obj_t *parent, const UiBuild &build, size_t room = UI_ROOM_FOR_PART);

/* For whoever catches a refused allocation in a callback. Never throws, and needs next to no memory itself. */
void ui_say_no_memory();
