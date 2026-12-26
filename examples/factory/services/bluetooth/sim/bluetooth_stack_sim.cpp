/**
 * @file  bluetooth_stack_sim.cpp
 * @brief The Bluetooth stack's hardware half in the simulator: no radio, so it only records that
 *        it is up; POST /api/_dev/refuse {resource:"Bluetooth"} makes the next start fail.
 */
#ifndef ARDUINO

#include "../bluetooth_resource.h"

#include "core/lifecycle/lifecycle_log.h"
#include "core/lifecycle/refusal_switch.h"

static bool stack_start(const app_resource_t *self, resource_error_t *error)
{
    if (refusal_switch_take(self->name)) {
        resource_error_set(error, "%s refused (simulator test).", self->name);
        return false;
    }
    lifecycle_log("ble: started (simulator)");
    return true;
}

static void stack_stop(const app_resource_t *self)
{
    (void)self;
    lifecycle_log("ble: stopped (simulator)");
}

const app_resource_t bluetooth_stack_hardware = { "Bluetooth", stack_start, stack_stop, NULL };

#endif /* !ARDUINO */
