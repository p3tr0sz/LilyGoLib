/**
 * @file      display_speed.cpp
 * @brief     The "Display speed" setting, kept in config/display.json.
 */
#include "display_speed.h"
#include "hw_config.h"

#define DISPLAY_SPEED_FILE "display.json"

static const uint16_t SPEED_ROWS[DISPLAY_SPEED_COUNT] = { 41, 20, 0 };
static display_speed_t s_active = DISPLAY_SPEED_FAST;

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
    return SPEED_ROWS[s_active];
}

const char *display_speed_options(void)
{
    return "Fast\nBalanced\nSave memory";
}
