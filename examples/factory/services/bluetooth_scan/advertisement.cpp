#include "advertisement.h"

#include <stdio.h>

namespace {

/* Bluetooth Assigned Numbers, "Common Data Types". */
constexpr uint8_t SOME_UUIDS_16 = 0x02;         /* up to 0x07, the full list of 128-bit ones */
constexpr uint8_t SHORT_NAME = 0x08;
constexpr uint8_t FULL_NAME = 0x09;
constexpr uint8_t TX_POWER = 0x0A;
constexpr uint8_t APPEARANCE = 0x19;
constexpr uint8_t MAKER_DATA = 0xFF;

struct UuidList {
    uint8_t type;
    size_t uuid_size;
};
constexpr UuidList UUID_LISTS[] = {
    { SOME_UUIDS_16, 2 }, { 0x03, 2 }, { 0x04, 4 }, { 0x05, 4 }, { 0x06, 16 }, { 0x07, 16 },
};

}   // namespace

struct Advertisement::Field {
    uint8_t type = 0;
    const uint8_t *bytes = nullptr;
    size_t size = 0;

    std::string_view text() const { return { reinterpret_cast<const char *>(bytes), size }; }
};

/* A field is its length, its type and its bytes; the type counts in the length. Zeros fill up an advertisement, and
 * the answer to a scan request may follow after them. visit() returns true to stop. */
template <typename Visit> void Advertisement::each_field(Visit visit) const
{
    for (size_t at = 0; at < length_;) {
        const size_t length = data_[at++];
        if (length == 0) continue;
        if (length > length_ - at) return;
        if (visit(Field{ data_[at], data_ + at + 1, length - 1 })) return;
        at += length;
    }
}

Advertisement::Field Advertisement::first(uint8_t type) const
{
    Field found;
    each_field([&](const Field &field) {
        if (field.type == type) found = field;
        return field.type == type;
    });
    return found;
}

std::string_view Advertisement::name() const
{
    const Field full = first(FULL_NAME);
    return full.size ? full.text() : first(SHORT_NAME).text();
}

std::string_view Advertisement::maker_data() const
{
    return first(MAKER_DATA).text();
}

bool Advertisement::find_tx_power(int8_t &dbm) const
{
    const Field field = first(TX_POWER);
    if (field.size != 1) return false;
    dbm = static_cast<int8_t>(field.bytes[0]);
    return true;
}

bool Advertisement::find_appearance(uint16_t &appearance) const
{
    const Field field = first(APPEARANCE);
    if (field.size != 2) return false;
    appearance = static_cast<uint16_t>(field.bytes[0] | field.bytes[1] << 8);
    return true;
}

size_t Advertisement::service_count() const
{
    size_t count = 0;
    each_field([&](const Field &field) {
        for (const UuidList &list : UUID_LISTS) {
            if (field.type == list.type) count += field.size / list.uuid_size;
        }
        return false;
    });
    return count;
}

BluetoothUuid Advertisement::service(size_t index) const
{
    BluetoothUuid found;
    for (const UuidList &list : UUID_LISTS) {
        each_field([&](const Field &field) {
            if (field.type != list.type) return false;
            const size_t count = field.size / list.uuid_size;
            if (index < count) found = { field.bytes + index * list.uuid_size, list.uuid_size };
            else index -= count;
            return found.bytes != nullptr;
        });
        if (found.bytes) break;
    }
    return found;
}

void BluetoothUuid::write_text(char (&text)[TEXT_SIZE]) const
{
    size_t length = size && size < 16 ? (size_t)snprintf(text, TEXT_SIZE, "0x") : 0;
    text[length] = 0;
    for (size_t left = size; left > 0; left--) {
        const bool is_after_dash = size == 16 && (left == 12 || left == 10 || left == 8 || left == 6);
        length += (size_t)snprintf(text + length, TEXT_SIZE - length, is_after_dash ? "-%02x" : "%02x", bytes[left - 1]);
    }
}
