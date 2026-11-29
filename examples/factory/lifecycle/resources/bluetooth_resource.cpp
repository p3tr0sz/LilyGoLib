/**
 * @file  bluetooth_resource.cpp
 * @brief Bluetooth composed from the shared blocks (bluetooth_resource.h).
 */
#include "bluetooth_resource.h"

#include "../resource_chain.h"
#include "../resource_counter.h"

static resource_counter_t s_stack_holders = { &bluetooth_stack_hardware, 0 };

const app_resource_t bluetooth_stack_resource = {
    "Bluetooth", resource_counter_acquire, resource_counter_release, &s_stack_holders,
};

/* What has to be in place for a Bluetooth watch app, in acquire order. */
static const app_resource_t *const s_bluetooth_app_parts[] = {
    &bluetooth_stack_resource,
    NULL,
};

const app_resource_t bluetooth_resource = {
    "Bluetooth", resource_chain_acquire, resource_chain_release, (void *)s_bluetooth_app_parts,
};

const app_resource_t *const bluetooth_app_resources[] = {
    &bluetooth_resource,
    NULL,
};
