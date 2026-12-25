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

/* The values are what display.json holds, so they never change: a watch keeps
 * its saved choice across a firmware update. A new speed takes the next number,
 * wherever the picker lists it. */
typedef enum {
    DISPLAY_SPEED_FAST = 0,         /* 68-row strips in internal RAM (55.8 KB on the Ultra) */
    DISPLAY_SPEED_BALANCED = 1,     /* 42-row strips in internal RAM (34.4 KB) */
    DISPLAY_SPEED_SAVE_MEMORY = 2,  /* strips in PSRAM: no internal RAM, slowest */
    DISPLAY_SPEED_COUNT,
} display_speed_t;

/* 3 was "Extra fast" (84-row strips, 68.9 KB of internal RAM for about 5% over Fast). It is
 * withdrawn: the RAM is worth more to Wi-Fi and Bluetooth, and the app list is short now. A
 * watch that saved 3 runs Fast. The number stays taken: the next new speed is 4. */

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

/* The picker's lines, fastest first: "Fast\nBalanced\nSave memory".
 * A line's place in the list is not its saved value: the two below convert. */
const char *display_speed_options(void);
uint8_t display_speed_option_of(display_speed_t speed);
display_speed_t display_speed_at_option(uint32_t option);  /* Fast for a line that is not there */

#if defined(LILYGO_DISP_PERF)
/* Measuring builds only: boot with exactly this many rows until another speed is
 * saved (picking the one already saved leaves the file, and so the rows, alone). */
void display_speed_perf_save_rows(uint16_t rows);
#endif
