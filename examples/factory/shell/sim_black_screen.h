/**
 * @file  sim_black_screen.h
 * @brief The simulator has no backlight: a black screen over everything instead.
 */
#pragma once

#ifndef ARDUINO

#include <lvgl.h>

/* Until the caller deletes it. hint: what a click does, in dark grey at the bottom. */
lv_obj_t *sim_create_black_screen(const char *hint);

/* For the dim clock: a grey veil over everything. A tap goes through it, to the clock page, which wakes. */
lv_obj_t *sim_create_dim_layer();

#endif
