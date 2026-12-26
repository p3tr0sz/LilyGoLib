/**
 * @file      ui_watch_clock_parts.h
 * @license   MIT
 * @date      2026-12-26
 *
 * What Stopwatch, Timer and Alarm share: digits, buttons and wheels, opening and closing, and what the
 * engine (ui_watch_clock.cpp) and the pages know of each other. Include after ui_define.h.
 */
#pragma once

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

namespace watch_clock {

constexpr int32_t ROUND_BTN = 96;

/* ── Digits that don't jitter ── */

constexpr int DIGIT_CELLS = 8;      /* h h : m m : s s */

typedef struct {
    lv_obj_t *box;
    lv_obj_t *cell[DIGIT_CELLS];
} digits_t;

int32_t widest_digit(const lv_font_t *font);
lv_obj_t *digit_cell(lv_obj_t *parent, const lv_font_t *font, lv_color_t color,
                     int32_t width, const char *text);
void digits_create(digits_t *d, lv_obj_t *parent, const lv_font_t *font, lv_color_t color);
/* "MM:SS", or "H:MM:SS" from an hour on. */
void digits_set(digits_t *d, uint32_t seconds);
void format_hms(char *out, size_t size, uint32_t seconds);

/* ── Boxes, buttons and icons ── */

lv_obj_t *plain_box(lv_obj_t *parent, lv_flex_flow_t flow);
/* A round button: accent for the main action, card grey for the other. */
lv_obj_t *round_button(lv_obj_t *parent, int32_t size, const char *text,
                       const lv_font_t *font, bool primary, lv_event_cb_t cb);
/* A tinted A8 icon from img_watch_icons.c, centred in its parent. */
lv_obj_t *icon_image(lv_obj_t *parent, const lv_image_dsc_t *src, lv_color_t color);

/* ── Wheels for hours and minutes ── */

constexpr size_t HOUR_OPTIONS = 24 * 3, MINUTE_OPTIONS = 60 * 3;
extern char hour_options[HOUR_OPTIONS];
extern char minute_options[MINUTE_OPTIONS];
void build_wheel_options(void);     /* first, before either is used */
lv_obj_t *wheel_colon(lv_obj_t *row);

/* ── Opening and closing the apps ── */

void clock_app_open(lv_obj_t *parent, void (*build)(lv_obj_t *));
void clock_app_exit(lv_obj_t *parent);

/* ── Engine and pages ── */

typedef enum { TIMER_IDLE, TIMER_RUNNING, TIMER_PAUSED } timer_state_t;

struct countdown_t {
    timer_state_t state;
    uint32_t duration_ms;   /* Length it was started with */
    uint32_t end_tick;      /* TIMER_RUNNING: lv_tick when it ends */
    uint32_t left_ms;       /* TIMER_PAUSED: time left */
};
extern countdown_t tmr;
uint32_t timer_left_ms(void);
void tmr_ui_show(void);     /* the page follows tmr, if it is open */

/* Seconds from `now` until the alarm next rings, or -1 if it is off. */
int32_t alarm_seconds_until(const watch_alarm_t &a, const struct tm &now);
void toast_rings_in(int32_t seconds);

}   // namespace watch_clock

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
