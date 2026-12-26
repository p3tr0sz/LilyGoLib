/**
 * @file      ui_watch_clock.cpp
 * @license   MIT
 * @date      2026-11-04
 *
 * The engine of Timer and Alarm (ui_watch_timer.cpp, ui_watch_alarm.cpp), which keeps running when
 * the apps are closed. A finished timer or a due
 * alarm opens a full-screen ring page over whatever is showing and vibrates
 * until Stop (or Snooze) is tapped. When the screen is off, light sleep wakes
 * at the next due time (watch_clock_next_wake_ms()). Alarms don't wake the
 * watch from deep sleep or power off.
 */
#include "ui_define.h"
#include "ui_watch_clock_parts.h"
#include "ui_watch_shell.h"

#if FACTORY_WATCH_UI

#if !defined(EXCLUDE_CLOCK_TOOLS)

LV_FONT_DECLARE(font_alibaba_24);
LV_FONT_DECLARE(font_alibaba_100);

using namespace watch_clock;

#define CLOCK_ENGINE_PERIOD_MS  250
#define RING_BUZZ_PERIOD_MS     1200
#define RING_TIMEOUT_MS         60000   /* Stops by itself after a minute */
#define SNOOZE_MINUTES          9
#define SNOOZE_TEXT             "Snooze 9 min"
#define WAKE_MARGIN_MS          500     /* Wake just after the due time, not before */

/* ── Engine state: kept while the apps are closed ── */

static struct {
    bool active;
    uint32_t due_tick;
    uint8_t hour, minute;   /* The alarm it came from, for the ring page */
} snooze;

typedef enum { RING_TIMER, RING_ALARM } ring_kind_t;

static struct {
    lv_obj_t *overlay;
    lv_timer_t *buzz;
    uint32_t start_tick;
    ring_kind_t kind;
    uint8_t hour, minute;
} ring;

static int32_t last_alarm_minute = -1;  /* Minute of the year last checked */
static lv_timer_t *engine_timer;

/* ── Alarm schedule ── */

/* Seconds from `now` until the alarm next rings, or -1 if it is off. The
 * current minute counts as passed: the engine only rings on a minute change. */
int32_t watch_clock::alarm_seconds_until(const watch_alarm_t &a, const struct tm &now)
{
    if (!a.used || !a.enabled) return -1;
    int32_t now_sec = now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec;
    int32_t at_sec = a.hour * 3600 + a.minute * 60;
    for (int d = 0; d <= 7; ++d) {
        if (d == 0 && at_sec <= now.tm_hour * 3600 + now.tm_min * 60) continue;
        int wday = (now.tm_wday + d) % 7;
        if (a.days == 0 || (a.days & (1 << wday))) {
            return d * 86400 + at_sec - now_sec;
        }
    }
    return -1;
}

static int32_t next_alarm_seconds(int *index)
{
    struct tm now;
    hw_get_date_time(now);
    int32_t best = -1;
    for (uint8_t i = 0; i < WATCH_ALARM_COUNT; ++i) {
        int32_t s = alarm_seconds_until(hw_get_watch_alarm(i), now);
        if (s >= 0 && (best < 0 || s < best)) {
            best = s;
            if (index) *index = i;
        }
    }
    return best;
}

void watch_clock::toast_rings_in(int32_t seconds)
{
    if (seconds < 0) return;
    int32_t minutes = (seconds + 59) / 60;
    char buf[40];
    if (minutes >= 60) {
        lv_snprintf(buf, sizeof(buf), "Rings in %" LV_PRId32 " h %" LV_PRId32 " min",
                    minutes / 60, minutes % 60);
    } else {
        lv_snprintf(buf, sizeof(buf), "Rings in %" LV_PRId32 " min", minutes);
    }
    ui_toast(buf);
}

uint32_t watch_clock_next_wake_ms(void)
{
    uint32_t best = 0;
    if (tmr.state == TIMER_RUNNING) {
        best = timer_left_ms() + 1;
    }
    if (snooze.active) {
        int32_t left = (int32_t)(snooze.due_tick - lv_tick_get());
        uint32_t ms = left > 0 ? (uint32_t)left + 1 : 1;
        if (!best || ms < best) best = ms;
    }
    int32_t alarm_s = next_alarm_seconds(NULL);
    if (alarm_s >= 0) {
        uint32_t ms = (uint32_t)alarm_s * 1000U + WAKE_MARGIN_MS;
        if (!best || ms < best) best = ms;
    }
    return best;
}

/* ── Ring page ── */

static void ring_close(void)
{
    if (ring.buzz) {
        lv_timer_delete(ring.buzz);
        ring.buzz = NULL;
    }
    if (ring.overlay) {
        lv_obj_delete(ring.overlay);
        ring.overlay = NULL;
    }
}

static void ring_stop_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ring_close();
}

static void ring_snooze_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    snooze.active = true;
    snooze.due_tick = lv_tick_get() + SNOOZE_MINUTES * 60000U;
    snooze.hour = ring.hour;
    snooze.minute = ring.minute;
    ring_close();
    ui_toast("Snoozed for 9 min");
}

static void ring_buzz_cb(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (lv_tick_elaps(ring.start_tick) > RING_TIMEOUT_MS) {
        ring_close();
        return;
    }
    hw_haptic(HW_HAPTIC_ALERT);
    lv_display_trigger_activity(NULL);  /* Keep the screen on while ringing */
}

static lv_obj_t *ring_pill(lv_obj_t *box, const char *text, lv_event_cb_t cb, bool primary)
{
    lv_obj_t *row = ui_create_card_action(box, NULL, text, cb);
    if (!primary) {
        lv_obj_t *btn = lv_obj_get_child(row, -1);
        lv_obj_set_style_bg_color(btn, UI_COLOR_CARD_BG, 0);
        lv_obj_set_style_bg_color(btn, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
        lv_obj_set_style_text_color(btn, UI_COLOR_TEXT_PRIMARY, 0);
        lv_obj_set_style_text_color(btn, UI_COLOR_TEXT_PRIMARY, LV_STATE_PRESSED);
    }
    return row;
}

static void ring_open(ring_kind_t kind, uint8_t hour, uint8_t minute)
{
    ring_close();
    ui_styles_init();
    watch_shell_wake();
    ring.kind = kind;
    ring.hour = hour;
    ring.minute = minute;
    ring.start_tick = lv_tick_get();

    lv_obj_t *o = lv_obj_create(lv_layer_top());
    ring.overlay = o;
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(o, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(o, UI_SCREEN_MARGIN, 0);
    lv_obj_set_style_pad_top(o, 28, 0);
    lv_obj_set_style_pad_bottom(o, 24, 0);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);     /* Taps don't reach the page below */
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *head = plain_box(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(head, 6, 0);
    lv_obj_t *icon = lv_label_create(head);
    lv_label_set_text(icon, LV_SYMBOL_BELL);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_32, 0);
    lv_obj_add_style(icon, &ui_styles.accent_text, 0);
    lv_obj_t *title = lv_label_create(head);
    lv_label_set_text(title, kind == RING_ALARM ? "Alarm" : "Timer done");
    lv_obj_set_style_text_font(title, &font_alibaba_24, 0);
    lv_obj_set_style_text_color(title, UI_COLOR_TEXT_SECONDARY, 0);

    lv_obj_t *big = lv_label_create(o);
    char buf[16];
    if (kind == RING_ALARM) {
        lv_snprintf(buf, sizeof(buf), "%02d:%02d", hour, minute);
    } else {
        format_hms(buf, sizeof(buf), tmr.duration_ms / 1000);
    }
    lv_label_set_text(big, buf);
    lv_obj_set_style_text_font(big, &font_alibaba_100, 0);
    lv_obj_set_style_text_color(big, UI_COLOR_TEXT_PRIMARY, 0);

    lv_obj_t *box = lv_obj_create(o);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(box, 4, 0);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    if (kind == RING_ALARM) {
        ring_pill(box, SNOOZE_TEXT, ring_snooze_cb, false);
    }
    ring_pill(box, "Stop", ring_stop_cb, true);

    ring.buzz = lv_timer_create(ring_buzz_cb, RING_BUZZ_PERIOD_MS, NULL);
    ring_buzz_cb(ring.buzz);
}

/* ── Engine tick ── */

static void engine_cb(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (tmr.state == TIMER_RUNNING && timer_left_ms() == 0) {
        tmr.state = TIMER_IDLE;
        tmr_ui_show();
        ring_open(RING_TIMER, 0, 0);
    }
    if (snooze.active && (int32_t)(snooze.due_tick - lv_tick_get()) <= 0) {
        snooze.active = false;
        ring_open(RING_ALARM, snooze.hour, snooze.minute);
    }

    struct tm now;
    hw_get_date_time(now);
    int32_t minute = now.tm_yday * 1440 + now.tm_hour * 60 + now.tm_min;
    if (minute == last_alarm_minute) return;
    /* Setting the clock back must not ring an alarm twice; forward still rings. */
    bool first = last_alarm_minute < 0;
    last_alarm_minute = minute;
    if (first) return;
    for (uint8_t i = 0; i < WATCH_ALARM_COUNT; ++i) {
        watch_alarm_t a = hw_get_watch_alarm(i);
        if (!a.used || !a.enabled || a.hour != now.tm_hour || a.minute != now.tm_min) continue;
        if (a.days && !(a.days & (1 << now.tm_wday))) continue;
        if (!a.days) {
            a.enabled = false;  /* "Once" turns itself off */
            hw_set_watch_alarm(i, a);
        }
        ring_open(RING_ALARM, a.hour, a.minute);
        break;
    }
}

void watch_clock_init(void)
{
    if (engine_timer) return;
    engine_timer = lv_timer_create(engine_cb, CLOCK_ENGINE_PERIOD_MS, NULL);
}

#else /* EXCLUDE_CLOCK_TOOLS */

void watch_clock_init(void) {}
uint32_t watch_clock_next_wake_ms(void) { return 0; }

#endif /* EXCLUDE_CLOCK_TOOLS */

#endif /* FACTORY_WATCH_UI */
