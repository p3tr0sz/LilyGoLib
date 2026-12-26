/**
 * @file  device_text.h
 * @brief A device in words: short parts, and the texts of its row in the list of either screen.
 */
#pragma once

#include "found_device.h"

namespace ble_scanner {

typedef char AddressText[18];       /* "c8:2b:96:11:04:7e" */
typedef char KindText[17];          /* "Conn Scan Legacy", "Beacon Ext" */
typedef char SignalText[9];         /* "-52 dBm" */

void write_address(const DeviceId &id, AddressText &text);
void write_kind(const FoundDevice &device, KindText &text);
void write_signal(int8_t rssi, SignalText &text);

/* 0 also for a device that was heard after `now_ms` was read. */
uint32_t seconds_since_heard(const FoundDevice &device, uint32_t now_ms);

struct RowTexts {
    char title[FoundDevice::LONGEST_NAME + 1];
    char detail[56];
    SignalText signal;
};

RowTexts watch_row(const FoundDevice &device, uint32_t now_ms);     /* name or address; "Conn Legacy · 3s ago" */
RowTexts board_row(const FoundDevice &device, uint32_t now_ms);     /* name; "c8:2b:96:11:04:7e  Conn Legacy  3s" */

}   // namespace ble_scanner
