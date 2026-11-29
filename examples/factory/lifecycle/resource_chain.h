/**
 * @file  resource_chain.h
 * @brief Resources taken together, all or nothing: acquired in list order; when one fails, the
 *        ones already taken are released in reverse. Released in reverse order too.
 *
 * A list is NULL-terminated: `{ &a, &b, NULL }`. A NULL or empty list takes nothing and succeeds.
 * A chain is also a resource (its context is the list), so chains nest:
 *
 *   static const app_resource_t *const bluetooth_parts[] = { &wifi_yields, &bluetooth_stack, NULL };
 *   const app_resource_t bluetooth = { "Bluetooth", resource_chain_acquire,
 *                                      resource_chain_release, (void *)bluetooth_parts };
 */
#pragma once

#include "app_resource.h"

/* A part that fails without saying why is reported as "<name> couldn't start." */
bool resource_chain_acquire_list(const app_resource_t *const *list, resource_error_t *error);
void resource_chain_release_list(const app_resource_t *const *list);

/* The chain as a resource: `self->context` is the NULL-terminated list. */
bool resource_chain_acquire(const app_resource_t *self, resource_error_t *error);
void resource_chain_release(const app_resource_t *self);
