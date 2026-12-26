/**
 * @file  wifi_resource_sim.cpp
 * @brief The Wi-Fi runner's parts in the simulator (wifi_runner.h). It has no radio, never
 *        rejoined a network at boot, and its web server must keep serving the tests through a
 *        pause, so the parts only start and stop; POST /api/_dev/refuse can make one fail.
 *        The network link really drops only when an app pauses the desktop itself, and for
 *        POST /api/_dev/network.
 */
#ifndef ARDUINO

#include "../wifi_runner.h"
#include "../wifi_resource.h"

#include "core/lifecycle/refusal_switch.h"

static bool part_start(const app_resource_t *self, resource_error_t *error)
{
    if (refusal_switch_take(self->name)) {
        resource_error_set(error, "%s refused (simulator test).", self->name);
        return false;
    }
    return true;
}

static void part_stop(const app_resource_t *self)
{
    (void)self;
}

const app_resource_t wifi_radio = { "Wi-Fi radio", part_start, part_stop, NULL };
const app_resource_t wifi_rejoin = { "Wi-Fi rejoin", part_start, part_stop, NULL };

bool web_link_goes_with_wifi(void)
{
    return false;
}

void wifi_station_keep(uint32_t now_ms)
{
    (void)now_ms;       /* no station to keep */
}

#endif /* !ARDUINO */
