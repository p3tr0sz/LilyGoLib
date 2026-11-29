/**
 * @file  owner_claim.cpp
 * @brief A counted resource one owner at a time may hold (owner_claim.h).
 */
#include "owner_claim.h"

#include "resource_counter.h"

static const owner_claim_t *claim_of(const app_resource_t *self)
{
    return (const owner_claim_t *)self->context;
}

static bool held_by_another(const claimed_resource_t *resource, const owner_claim_t *claim)
{
    return resource_counter_holders(resource->counted) > 0 && resource->holder != claim;
}

bool owner_claim_acquire(const app_resource_t *self, resource_error_t *error)
{
    const owner_claim_t *claim = claim_of(self);
    claimed_resource_t *resource = claim->resource;
    const owner_claim_t *holder = resource->holder;
    if (held_by_another(resource, claim) && holder && holder->let_go) {
        holder->let_go();            /* it releases its claim, which can clear the holder */
    }
    if (held_by_another(resource, claim)) {
        const char *name = resource->counted->name;
        if (resource->holder) {
            resource_error_set(error, "%s is in use by %s.", name, resource->holder->owner);
        } else {
            resource_error_set(error, "%s is in use.", name);
        }
        return false;
    }
    if (!resource->counted->acquire(resource->counted, error)) return false;
    resource->holder = claim;
    return true;
}

void owner_claim_release(const app_resource_t *self)
{
    const owner_claim_t *claim = claim_of(self);
    claimed_resource_t *resource = claim->resource;
    if (resource->holder != claim) return;
    resource->counted->release(resource->counted);
    if (resource_counter_holders(resource->counted) == 0) resource->holder = NULL;
}
