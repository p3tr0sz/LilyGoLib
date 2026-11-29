/**
 * @file      ble_hid_helper.h
 * @author    Lewis He (lewishe@outlook.com)
 * @license   MIT
 * @copyright Copyright (c) 2026  ShenZhen XinYuan Electronic Technology Co., Ltd
 * @date      2026-09-08
 * @brief     Board-independent BLE keyboard and mouse HID transport.
 */
#pragma once

#include <stdint.h>

namespace ble_hid_helper
{

enum class State : uint8_t {
    STOPPED,
    ADVERTISING,
    CONNECTED,
    FAILED,
    UNAVAILABLE,
};

/* Bluetooth is already up — the BLE HID app holds it through its lease
 * (bluetooth_app_resources) — so this only builds the HID server and starts
 * advertising as deviceName, on the UI thread. false: state() is FAILED. */
bool start(const char *deviceName);

/* Stop advertising and drop the connections. The GATT server stays with the
 * stack: the lease's release deletes both, and start() rebuilds after that. */
void stop();

State state();
const char *stateText();
bool isStarted();
bool isConnected();
bool disconnectAndForget();

void moveMouse(int8_t x, int8_t y, int8_t wheel = 0, int8_t horizontalWheel = 0);
void clickMouse(uint8_t buttonMask);
void typeChar(char character);

} // namespace ble_hid_helper
