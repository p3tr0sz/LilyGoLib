/**
 * @file  advertisement.h
 * @brief What a Bluetooth device says about itself, read from the raw bytes of its advertisement.
 *
 * Anybody nearby can send these bytes, so nothing in them is trusted: a field that is cut off ends the reading, a
 * field of the wrong size counts as missing. Nothing is allocated; what is found points into the bytes.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

struct BluetoothUuid {
    static constexpr size_t TEXT_SIZE = 37;     /* with the 0 at the end */

    const uint8_t *bytes = nullptr;             /* lowest first, as sent; nullptr: there is none */
    size_t size = 0;                            /* 2, 4 or 16 */

    /* "0xfee0", "0x0000fee0" or "6e400001-b5a3-f393-e0a9-e50e24dcca9e"; "" for none. */
    void write_text(char (&text)[TEXT_SIZE]) const;
};

class Advertisement {
public:
    /* `data` must stay there as long as the Advertisement and everything it returned. */
    Advertisement(const uint8_t *data, size_t length) : data_(data), length_(data ? length : 0) {}

    std::string_view name() const;                      /* the full one, or else the short one; any bytes at all */
    std::string_view maker_data() const;                /* the first two bytes are the company */
    bool find_tx_power(int8_t &dbm) const;
    bool find_appearance(uint16_t &appearance) const;
    size_t service_count() const;
    BluetoothUuid service(size_t index) const;

private:
    struct Field;

    template <typename Visit> void each_field(Visit visit) const;
    Field first(uint8_t type) const;

    const uint8_t *data_;
    size_t length_;
};
