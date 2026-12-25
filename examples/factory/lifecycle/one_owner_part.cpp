/**
 * @file  one_owner_part.cpp
 * @brief A part of the watch that one owner at a time uses (one_owner_part.h).
 */
#include "one_owner_part.h"

#include "refusal_switch.h"

bool one_owner_part_take(const app_resource_t *self, resource_error_t *error)
{
    if (!refusal_switch_take(self->name)) return true;
    resource_error_set(error, "%s refused (simulator test).", self->name);
    return false;
}

void one_owner_part_give_back(const app_resource_t *)
{
}
