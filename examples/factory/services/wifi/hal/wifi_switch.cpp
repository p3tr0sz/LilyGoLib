/**
 * @file  wifi_switch.cpp
 * @brief The user's Wi-Fi switch (wifi_resource.h): a saved_want on the Wi-Fi gate, saved as
 *        <flash>/config/wifi_switch.json, {"on":false}, mirrored to the card (hw_config.h).
 *        No file reads as on, so a watch that never turned it off behaves as before the switch.
 */
#include "../wifi_resource.h"

#include "core/lifecycle/saved_want.h"
#include "hw_config.h"

#include <string>

#define WIFI_SWITCH_FILE "wifi_switch.json"

static bool load_switch(bool *on)
{
    std::string json;
    double value = 1;
    if (!hw_config_read(WIFI_SWITCH_FILE, json) || !cfg_json_num(json, "on", &value)) return false;
    *on = value != 0;
    return true;
}

static void save_switch(bool on)
{
    hw_config_write(WIFI_SWITCH_FILE, on ? "{\"on\":true}" : "{\"on\":false}");
}

static const app_resource_t wifi_wanted_by_switch = { "Wi-Fi", resource_gate_want_acquire,
                                                      resource_gate_want_release, &wifi_gate };
static const app_resource_t *const s_wants[] = { &wifi_wanted_by_switch, NULL };

static saved_want_t s_switch = SAVED_WANT_INIT("Wi-Fi switch", s_wants, load_switch, save_switch);

void wifi_switch_restore(void)
{
    saved_want_restore(&s_switch);
}

void wifi_switch_turn_on(void)
{
    saved_want_turn_on(&s_switch);
}

void wifi_switch_turn_off(void)
{
    saved_want_turn_off(&s_switch);
}

bool wifi_switch_is_on(void)
{
    return saved_want_is_on(&s_switch);
}
