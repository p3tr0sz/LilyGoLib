/**
 * @file      ui_watch_clock_parts.h
 * @license   MIT
 * @date      2026-12-26
 *
 * What the pages of Stopwatch, Timer and Alarm share: boxes and wheels, opening and closing. Digits and round buttons
 * are in ui_kit/.
 * What counts and rings is services/clock/. Include after ui_define.h.
 */
#pragma once

#include "services/clock/clock.h"

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

namespace watch_clock {

constexpr int32_t ROUND_BTN = 96;

/* "MM:SS", or "H:MM:SS" from an hour on. */
void format_hms(char *out, size_t size, uint32_t seconds);

lv_obj_t *plain_box(lv_obj_t *parent, lv_flex_flow_t flow);

/* ── Wheels for hours and minutes ── */

constexpr size_t HOUR_OPTIONS = 24 * 3, MINUTE_OPTIONS = 60 * 3;
extern char hour_options[HOUR_OPTIONS];
extern char minute_options[MINUTE_OPTIONS];
void build_wheel_options(void);     /* first, before either is used */
lv_obj_t *wheel_colon(lv_obj_t *row);

/* ── Opening and closing the apps ── */

void clock_app_open(lv_obj_t *parent, void (*build)(lv_obj_t *));
void clock_app_exit(lv_obj_t *parent);

}   // namespace watch_clock

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
