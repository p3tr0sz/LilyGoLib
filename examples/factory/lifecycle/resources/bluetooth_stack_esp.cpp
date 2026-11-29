/**
 * @file  bluetooth_stack_esp.cpp
 * @brief The Bluetooth stack's hardware half on the watch: ble_guard starts NimBLE only when
 *        internal RAM can hold the controller, and stops it again (bluetooth_resource.h).
 */
#ifdef ARDUINO

#include "bluetooth_resource.h"

#include "../../ble_guard.h"

static bool stack_start(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
    char name[32];
    bluetooth_device_name(name, sizeof(name));
    return ble_stack_begin(name, error ? error->message : NULL, error ? sizeof(error->message) : 0);
}

static void stack_stop(const app_resource_t *self)
{
    (void)self;
    ble_stack_end();
}

const app_resource_t bluetooth_stack_hardware = { "Bluetooth", stack_start, stack_stop, NULL };

#endif /* ARDUINO */
