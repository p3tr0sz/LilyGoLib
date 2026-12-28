/**
 * @file  sim_black_screen.h
 * @brief The simulator has no backlight: a black screen over everything instead.
 */
#pragma once

#ifndef ARDUINO

#include <lvgl.h>

/* Until the caller deletes it. hint: what a click does, in dark grey at the bottom. */
lv_obj_t *sim_create_black_screen(const char *hint);

#endif
