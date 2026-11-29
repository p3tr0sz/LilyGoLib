/**
 * @file  resource_chain.cpp
 * @brief Resources taken together, all or nothing (resource_chain.h).
 */
#include "resource_chain.h"

static size_t list_length(const app_resource_t *const *list)
{
    size_t n = 0;
    while (list && list[n]) n++;
    return n;
}

static void release_first(const app_resource_t *const *list, size_t count)
{
    while (count-- > 0) list[count]->release(list[count]);
}

bool resource_chain_acquire_list(const app_resource_t *const *list, resource_error_t *error)
{
    resource_error_t ignored;
    resource_error_t *why = error ? error : &ignored;
    const size_t length = list_length(list);
    for (size_t i = 0; i < length; i++) {
        const app_resource_t *part = list[i];
        resource_error_clear(why);
        if (part->acquire(part, why)) continue;
        if (!why->message[0]) resource_error_set(why, "%s couldn't start.", part->name);
        release_first(list, i);
        return false;
    }
    resource_error_clear(why);
    return true;
}

void resource_chain_release_list(const app_resource_t *const *list)
{
    release_first(list, list_length(list));
}

bool resource_chain_acquire(const app_resource_t *self, resource_error_t *error)
{
    return resource_chain_acquire_list((const app_resource_t *const *)self->context, error);
}

void resource_chain_release(const app_resource_t *self)
{
    resource_chain_release_list((const app_resource_t *const *)self->context);
}
