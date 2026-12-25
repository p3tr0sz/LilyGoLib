/**
 * @file      ui_screen_wipe.cpp
 * @license   MIT
 *
 * A screen change drawn as a wipe: the new screen is revealed from one side
 * over what the display already shows.
 *
 * Measured on the T-Watch Ultra: anything that moves a whole screen redraws
 * every pixel every frame. Two live screens sliding manage a few frames per
 * second; a full-screen picture sliding manages three frames in 240 ms,
 * because reading it from PSRAM takes about 60 ms. A wipe draws each pixel of
 * the new screen once: a frame is only the band revealed since the last one,
 * so the whole change costs about one redraw, spread over the animation.
 *
 * ui_screen_wipe_start(from) is called right after the new screen became the
 * current one. Until the wipe ends, LVGL is told to draw only the next band;
 * the rest of the display keeps showing the old screen. Everything is redrawn
 * once at the end, for whatever asked to be redrawn in between.
 *
 * A display may widen what it is asked to draw. The T-Watch Ultra's panel only
 * takes areas that start at its first column, so there a band from the left is
 * everything revealed so far, and a band from the right is the whole screen.
 * Whenever a band comes out as the whole screen that frame draws everything:
 * the wipe ends with it, and nothing is left to redraw afterwards. On the
 * Ultra that makes an app open one frame, and saves a back wipe its repeat.
 */
#include "ui_define.h"

extern "C" lv_result_t lv_inv_area(lv_display_t *disp, const lv_area_t *area_p);

#define WIPE_MS     200

static struct {
    bool active;
    bool redraw_after;      /* the last band left part of the display out: redraw once it is shown */
    lv_dir_t from;
    uint32_t started;
    int32_t revealed;       /* columns already drawn, counted from the `from` side */
#ifdef LILYGO_DISP_PERF
    uint32_t frames;
#endif
} wipe;

/* Columns first..last, counted from the side the wipe comes in from. */
static lv_area_t wipe_band(lv_display_t *disp, int32_t first, int32_t last)
{
    int32_t width = lv_display_get_horizontal_resolution(disp);
    lv_area_t band;
    band.y1 = 0;
    band.y2 = lv_display_get_vertical_resolution(disp) - 1;
    if (wipe.from == LV_DIR_LEFT) {
        band.x1 = first;
        band.x2 = last;
    } else {
        band.x1 = width - 1 - last;
        band.x2 = width - 1 - first;
    }
    return band;
}

/* True if the band, rounded as the display rounds every area it is asked to
 * draw, is the whole screen. LVGL asks the display the same way. */
static bool band_fills_display(lv_display_t *disp, const lv_area_t *band)
{
    lv_area_t drawn = *band;
    lv_display_send_event(disp, LV_EVENT_INVALIDATE_AREA, &drawn);
    return drawn.x1 <= 0 && drawn.y1 <= 0 &&
           drawn.x2 >= lv_display_get_horizontal_resolution(disp) - 1 &&
           drawn.y2 >= lv_display_get_vertical_resolution(disp) - 1;
}

/* Before each frame: only the band revealed since the last frame is drawn. */
static void wipe_refr_start_cb(lv_event_t *e)
{
    if (!wipe.active) return;
    lv_display_t *disp = (lv_display_t *)lv_event_get_target(e);
    int32_t width = lv_display_get_horizontal_resolution(disp);
    uint32_t elapsed = lv_tick_elaps(wipe.started);
    int32_t target = elapsed >= WIPE_MS ? width : (int32_t)((uint32_t)width * elapsed / WIPE_MS);
    if (target <= wipe.revealed) target = wipe.revealed + 1;
    if (target > width) target = width;

    /* A band the display rounds up to the whole screen is the last one. */
    lv_area_t band = wipe_band(disp, wipe.revealed, target - 1);
    bool fills = band_fills_display(disp, &band);
    if (fills) target = width;

    /* Layout first, so what it invalidates is dropped with the rest. */
    lv_obj_update_layout(lv_display_get_screen_active(disp));
    lv_inv_area(disp, NULL);
    lv_inv_area(disp, &band);
    wipe.revealed = target;
#ifdef LILYGO_DISP_PERF
    wipe.frames++;
#endif
    if (target < width) return;

    wipe.active = false;
    wipe.redraw_after = !fills;
#ifdef LILYGO_DISP_PERF
    printf("[PERF] wipe: %u frames in %u ms%s\n", (unsigned)wipe.frames, (unsigned)lv_tick_elaps(wipe.started),
           fills ? "" : ", then a full redraw");
#endif
}

/* After the last band is on the display: one full redraw for anything dropped,
 * unless that band was the whole display and so left nothing out. */
static void wipe_refr_ready_cb(lv_event_t *e)
{
    if (!wipe.redraw_after) return;
    wipe.redraw_after = false;
    lv_display_t *disp = (lv_display_t *)lv_event_get_target(e);
    lv_obj_invalidate(lv_display_get_screen_active(disp));
    lv_obj_invalidate(lv_display_get_layer_top(disp));
}

void ui_screen_wipe_start(lv_dir_t from)
{
    lv_display_t *disp = lv_display_get_default();
    if (!disp) return;
    static bool hooked = false;
    if (!hooked) {
        lv_display_add_event_cb(disp, wipe_refr_start_cb, LV_EVENT_REFR_START, NULL);
        lv_display_add_event_cb(disp, wipe_refr_ready_cb, LV_EVENT_REFR_READY, NULL);
        hooked = true;
    }
    wipe.active = true;
    wipe.redraw_after = false;
    wipe.from = from;
    wipe.started = lv_tick_get();
    wipe.revealed = 0;
#ifdef LILYGO_DISP_PERF
    wipe.frames = 0;
#endif
    lv_obj_invalidate(lv_display_get_screen_active(disp));   /* wakes the refresh timer */
}
