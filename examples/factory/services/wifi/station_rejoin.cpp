/**
 * @file  station_rejoin.cpp
 * @brief Rejoin the saved network when Wi-Fi comes back, if it was on one (station_rejoin.h).
 */
#include "station_rejoin.h"

static station_rejoin_t *rejoin_of(const app_resource_t *self)
{
    return (station_rejoin_t *)self->context;
}

bool station_rejoin_acquire(const app_resource_t *self, resource_error_t *error)
{
    (void)error;
    station_rejoin_t *rejoin = rejoin_of(self);
    if (rejoin->rejoin) rejoin->join();
    return true;
}

void station_rejoin_release(const app_resource_t *self)
{
    station_rejoin_t *rejoin = rejoin_of(self);
    rejoin->rejoin = rejoin->on_network();
}
