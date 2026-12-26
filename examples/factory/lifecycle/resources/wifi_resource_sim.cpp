/**
 * @file  wifi_resource_sim.cpp
 * @brief The Wi-Fi runner's parts in the simulator (wifi_runner.h). It has no radio, never
 *        rejoined a network at boot, and its web server must keep serving the tests through a
 *        pause, so the parts only start and stop; POST /api/_dev/refuse can make one fail.
 *        The real network link drop is tested on its own (POST /api/_dev/network).
 */
#ifndef ARDUINO

#include "wifi_runner.h"
#include "wifi_resource.h"

#include "../refusal_switch.h"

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
const app_resource_t wifi_web_link = { "Web desktop link", part_start, part_stop, NULL };
const app_resource_t web_requests_ended = { "Web desktop requests", part_start, part_stop, NULL };

void wifi_station_keep(uint32_t now_ms)
{
    (void)now_ms;       /* no station to keep */
}

#endif /* !ARDUINO */
