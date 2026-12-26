/**
 * @file  bluetooth_resource.h
 * @brief Bluetooth as a resource: the NimBLE stack and the controller, brought up for the first
 *        holder and down after the last.
 *
 * - bluetooth_stack_resource: the shared stack, counted and locked (locked_resource.h), so any
 *   thread may take it: watch apps on the UI thread, the web BLE scan and Sentinel from their tasks.
 * - bluetooth_resource: what a Bluetooth watch app holds — the stack, composed (resource_chain)
 *   after what must happen first: wifi_yields_to_bluetooth (the split coexistence policy: Wi-Fi
 *   pauses while the app is open; refused while a web Wi-Fi tool holds the radio).
 * - bluetooth_app_resources: the list a Bluetooth watch app puts in AppDescription::resources.
 * - bluetooth_web_tool_resources: the list the web desktop's BLE tools hold while they scan —
 *   the stack alone, so Wi-Fi stays up (they need both radios), behind ble_guard's RAM check.
 */
#pragma once

#include "core/lifecycle/app_resource.h"

#include <stddef.h>

extern const app_resource_t bluetooth_stack_resource;
extern const app_resource_t bluetooth_resource;
extern const app_resource_t *const bluetooth_app_resources[];
extern const app_resource_t *const bluetooth_web_tool_resources[];

/* The counter inside bluetooth_stack_resource, for diagnostics (resource_counter_holders).
 * Never acquire or release it directly: that would skip the lock. */
extern const app_resource_t bluetooth_stack_counted;

/* The watch's one Bluetooth name, "T-Watch-Ultra-4F2A1C" (board + the MAC's last three bytes):
 * the stack starts with it, and BLE HID advertises it. */
void bluetooth_device_name(char *out, size_t len);

/* The stack's hardware half, without the counter: services/bluetooth/esp/bluetooth_stack_esp.cpp on
 * the watch (ble_guard), bluetooth_stack_sim.cpp in the simulator. Use bluetooth_stack_resource. */
extern const app_resource_t bluetooth_stack_hardware;
