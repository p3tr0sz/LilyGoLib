/**
 * @file  found_device.h
 * @brief One Bluetooth device the scanner has heard, in a fixed size, so that the Bluetooth task never needs memory.
 */
#pragma once

#include "readable_name.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ble_scan {

/* The same address of another type is another device. */
struct DeviceId {
    std::array<uint8_t, 6> address = {};        /* in the order people write it */
    uint8_t address_type = 0;                   /* public, random, and both resolved: 0 to 3 */

    bool operator==(const DeviceId &other) const
    {
        return address == other.address && address_type == other.address_type;
    }
};

struct FoundDevice {
    static constexpr size_t MAKER_BYTES = 10;       /* what the app shows of the maker's data */
    static constexpr size_t SERVICE_SIZE = 37;      /* a long UUID as text, with the 0 at the end */

    bool has_name() const { return name[0] != 0; }

    void set_name(std::string_view advertised, Letters letters) { write_readable_name(advertised, letters, name); }
    void set_maker_data(std::string_view advertised);

    /* A newer report of the same device. What it does not say stays as it was. */
    void update(const FoundDevice &report);

    DeviceId id;
    int8_t rssi = 0;
    bool has_tx_power = false;
    int8_t tx_power = 0;
    bool is_connectable = false;
    bool is_scannable = false;
    bool is_legacy = true;                          /* false: Bluetooth 5 extended advertising */
    NameText name = {};                             /* "": none that a person could read */
    uint8_t maker_data_size = 0;                    /* as advertised, may be more than MAKER_BYTES; 0: none */
    std::array<uint8_t, MAKER_BYTES> maker_data = {};
    uint8_t service_count = 0;
    char first_service[SERVICE_SIZE] = {};
    bool has_appearance = false;
    uint16_t appearance = 0;
    uint16_t advertised_bytes = 0;
    uint32_t scans_heard_in = 0;                    /* since the device came into the list */
    uint32_t last_heard_ms = 0;
};

}   // namespace ble_scan
