/**
 * @file      display_speed.cpp
 * @brief     The "Display speed" setting, kept in config/display.json.
 */
#include "display_speed.h"
#include "hw_config.h"
#include "lifecycle/lifecycle_log.h"
#include <stdio.h>

#define DISPLAY_SPEED_FILE "display.json"

/* The speeds as the picker lists them, fastest first, each with the draw-buffer
 * rows it asks for. PICKER_NAMES holds their names in the same order.
 * Even row counts: the display's rounder only draws even-height strips, so an
 * odd row would never be used. Fast stops at 68 rows: 84 measured about 5%
 * faster per frame but takes 13 KB more of the RAM Wi-Fi and Bluetooth start
 * from (the table is in LV_Helper_v9.cpp), so 84 rows is Extra fast, for
 * whoever wants that trade. */
struct speed_choice_t {
    display_speed_t speed;
    uint16_t rows;
};
static const speed_choice_t PICKER[DISPLAY_SPEED_COUNT] = {
    { DISPLAY_SPEED_EXTRA_FAST,  84 },
    { DISPLAY_SPEED_FAST,        68 },
    { DISPLAY_SPEED_BALANCED,    42 },
    { DISPLAY_SPEED_SAVE_MEMORY,  0 },
};
static const char PICKER_NAMES[] = "Extra fast\nFast\nBalanced\nSave memory";

static display_speed_t s_active = DISPLAY_SPEED_FAST;
static uint16_t s_asked_rows = 0;

display_speed_t display_speed_saved(void)
{
    std::string json;
    double value = 0;
    if (!hw_config_read(DISPLAY_SPEED_FILE, json) || !cfg_json_num(json, "speed", &value)) {
        return DISPLAY_SPEED_FAST;
    }
    if (value < 0 || value >= DISPLAY_SPEED_COUNT) return DISPLAY_SPEED_FAST;
    return (display_speed_t)(int)value;
}

void display_speed_save(display_speed_t speed)
{
    if (speed >= DISPLAY_SPEED_COUNT) return;
    hw_config_write(DISPLAY_SPEED_FILE, "{\"speed\":" + std::to_string((int)speed) + "}");
}

display_speed_t display_speed_active(void)
{
    return s_active;
}

uint16_t display_speed_boot_rows(void)
{
    s_active = display_speed_saved();
    s_asked_rows = PICKER[display_speed_option_of(s_active)].rows;
#if defined(LILYGO_DISP_PERF)
    std::string json;
    double rows = 0;
    if (hw_config_read(DISPLAY_SPEED_FILE, json) && cfg_json_num(json, "rows", &rows) && rows > 0) {
        s_asked_rows = (uint16_t)rows;
    }
#endif
    return s_asked_rows;
}

void display_speed_boot_granted(uint16_t rows)
{
    if (rows >= s_asked_rows) return;
    char line[96];
    snprintf(line, sizeof(line), "display: asked for a %u-row draw buffer in internal RAM, got %u%s",
             (unsigned)s_asked_rows, (unsigned)rows, rows ? "" : " (it is in PSRAM)");
    lifecycle_log(line);
}

#if defined(LILYGO_DISP_PERF)
void display_speed_perf_save_rows(uint16_t rows)
{
    hw_config_write(DISPLAY_SPEED_FILE, "{\"speed\":0,\"rows\":" + std::to_string((int)rows) + "}");
}
#endif

const char *display_speed_options(void)
{
    return PICKER_NAMES;
}

uint8_t display_speed_option_of(display_speed_t speed)
{
    uint8_t fast = 0;
    for (uint8_t option = 0; option < DISPLAY_SPEED_COUNT; option++) {
        if (PICKER[option].speed == speed) return option;
        if (PICKER[option].speed == DISPLAY_SPEED_FAST) fast = option;
    }
    return fast;
}

display_speed_t display_speed_at_option(uint32_t option)
{
    return option < DISPLAY_SPEED_COUNT ? PICKER[option].speed : DISPLAY_SPEED_FAST;
}
