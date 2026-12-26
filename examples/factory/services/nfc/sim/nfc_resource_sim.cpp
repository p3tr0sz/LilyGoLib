/**
 * @file  nfc_resource_sim.cpp
 * @brief The simulator's NFC front-end (nfc_resource.h). There is no chip: taking it is refused
 *        only when a test asks (POST /api/_dev/refuse), and giving it back records what the
 *        watch does then, in the lifecycle log (GET /api/logs).
 */
#ifndef ARDUINO

#include "../nfc_resource.h"

#include "core/lifecycle/lifecycle_log.h"
#include "core/lifecycle/refusal_switch.h"

static bool front_end_acquire(const app_resource_t *self, resource_error_t *error)
{
    if (refusal_switch_take(self->name)) {
        resource_error_set(error, "%s refused (simulator test).", self->name);
        return false;
    }
    return true;       /* ownership only, as on the watch */
}

static void front_end_release(const app_resource_t *self)
{
    (void)self;
    lifecycle_log("NFC stopped and powered off");   /* the watch's hw_stop_nfc() */
}

const app_resource_t nfc_front_end = { "NFC", front_end_acquire, front_end_release, NULL };

#endif /* !ARDUINO */
