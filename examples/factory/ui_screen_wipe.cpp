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
 */
#include "ui_define.h"

extern "C" lv_result_t lv_inv_area(lv_display_t *disp, const lv_area_t *area_p);

#define WIPE_MS     200

static struct {
    bool active;
    lv_dir_t from;
    uint32_t started;
    int32_t revealed;       /* columns already drawn, counted from the `from` side */
#ifdef LILYGO_DISP_PERF
    uint32_t frames;
#endif
} wipe;

static void wipe_band(lv_display_t *disp, int32_t first, int32_t last)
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
    lv_inv_area(disp, &band);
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

    /* Layout first, so what it invalidates is dropped with the rest. */
    lv_obj_update_layout(lv_display_get_screen_active(disp));
    lv_inv_area(disp, NULL);
    wipe_band(disp, wipe.revealed, target - 1);
    wipe.revealed = target;
#ifdef LILYGO_DISP_PERF
    wipe.frames++;
#endif
    if (target < width) return;

    wipe.active = false;
#ifdef LILYGO_DISP_PERF
    printf("[PERF] wipe: %u frames in %u ms\n", (unsigned)wipe.frames, (unsigned)lv_tick_elaps(wipe.started));
#endif
}

/* After the last band is on the display: one full redraw for anything dropped. */
static void wipe_refr_ready_cb(lv_event_t *e)
{
    static bool was_active = false;
    if (was_active && !wipe.active) {
        lv_display_t *disp = (lv_display_t *)lv_event_get_target(e);
        lv_obj_invalidate(lv_display_get_screen_active(disp));
        lv_obj_invalidate(lv_display_get_layer_top(disp));
    }
    was_active = wipe.active;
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
    wipe.from = from;
    wipe.started = lv_tick_get();
    wipe.revealed = 0;
#ifdef LILYGO_DISP_PERF
    wipe.frames = 0;
#endif
    lv_obj_invalidate(lv_display_get_screen_active(disp));   /* wakes the refresh timer */
}
