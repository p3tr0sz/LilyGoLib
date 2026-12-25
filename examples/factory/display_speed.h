/**
 * @file      display_speed.h
 * @brief     The "Display speed" setting: how much internal RAM the screen's
 *            draw buffer may take. Read once at boot; a change needs a restart.
 *
 * LVGL draws the screen in strips. Taller strips held in internal RAM draw and
 * send faster, but that RAM is the pool Wi-Fi and Bluetooth start from. The
 * setting lets the user pick the trade on the watch instead of at build time.
 */
#pragma once

#include <stdint.h>

typedef enum {
    DISPLAY_SPEED_FAST = 0,     /* 68-row strips in internal RAM (55.8 KB on the Ultra) */
    DISPLAY_SPEED_BALANCED,     /* 42-row strips in internal RAM (34.4 KB) */
    DISPLAY_SPEED_SAVE_MEMORY,  /* strips in PSRAM: no internal RAM, slowest */
    DISPLAY_SPEED_COUNT,
} display_speed_t;

/* The saved choice (Fast until the user picks another). */
display_speed_t display_speed_saved(void);
void display_speed_save(display_speed_t speed);

/* The choice this boot runs with: what display_speed_boot_rows() last returned for. */
display_speed_t display_speed_active(void);

/* Call once, before beginLvglHelper(): the internal draw-buffer rows to ask for. */
uint16_t display_speed_boot_rows(void);

/* Call once, after beginLvglHelper(), with the rows the draw buffer really got
 * (lvHelperGetInternalDrawRows()). Fewer than asked for means the block was not
 * free and the screen draws slower than the setting says: that goes in the log. */
void display_speed_boot_granted(uint16_t rows);

/* "Fast\nBalanced\nSave memory", for a picker. */
const char *display_speed_options(void);

#if defined(LILYGO_DISP_PERF)
/* Measuring builds only: boot with exactly this many rows until another speed is
 * saved (picking the one already saved leaves the file, and so the rows, alone). */
void display_speed_perf_save_rows(uint16_t rows);
#endif
