/**
 * @file  leave_on_hold.h
 * @brief Makes a row or a button end the watch when it is held.
 */
#pragma once

#include "services/power/power.h"

#include <lvgl.h>

namespace power {

/* A tap shows `hint`, which has to outlive the control, as `leaver` has. */
void leave_on_hold(lv_obj_t *control, Leaving how, const char *hint, WatchLeaver &leaver);
/* A tap shows nothing, as the page itself says HOLD_LINE (power_words.h). */
void leave_on_hold_as_the_page_says(lv_obj_t *control, Leaving how, WatchLeaver &leaver);

}   // namespace power
