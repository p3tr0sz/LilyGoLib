/**
 * @file  bluetooth_resource.cpp
 * @brief Bluetooth composed from the shared blocks (bluetooth_resource.h).
 */
#include "../bluetooth_resource.h"

#include "core/lifecycle/locked_resource.h"
#include "core/lifecycle/resource_chain.h"
#include "core/lifecycle/resource_counter.h"
#include "services/wifi/wifi_resource.h"

#include <mutex>

/* Counted: the stack is up while anyone holds it. */
static resource_counter_t s_stack_holders = { &bluetooth_stack_hardware, {0} };

const app_resource_t bluetooth_stack_counted = {
    "Bluetooth", resource_counter_acquire, resource_counter_release, &s_stack_holders,
};

/* Locked: watch apps take it on the UI thread, the web BLE scan and Sentinel from their own tasks. */
static std::mutex s_stack_mutex;
static void stack_lock(void) { s_stack_mutex.lock(); }
static void stack_unlock(void) { s_stack_mutex.unlock(); }
static const locked_resource_t s_stack_locked = { &bluetooth_stack_counted, stack_lock, stack_unlock };

const app_resource_t bluetooth_stack_resource = {
    "Bluetooth", locked_resource_acquire, locked_resource_release, (void *)&s_stack_locked,
};

/* What has to be in place for a Bluetooth watch app, in acquire order: Wi-Fi yields first (the
 * split coexistence policy), so the controller starts with Wi-Fi's RAM free; back after the stack. */
static const app_resource_t *const s_bluetooth_app_parts[] = {
    &wifi_yields_to_bluetooth,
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

const app_resource_t *const bluetooth_web_tool_resources[] = {
    &bluetooth_stack_resource,
    NULL,
};
