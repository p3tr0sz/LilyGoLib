#include "found_device.h"

#include <algorithm>

namespace ble_scanner {

static bool is_letter_or_digit(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

static bool is_printable(char c)
{
    return c >= 0x20 && c <= 0x7E;
}

void FoundDevice::set_name(std::string_view advertised)
{
    name[0] = 0;
    if (!std::all_of(advertised.begin(), advertised.end(), is_printable)) return;
    if (std::none_of(advertised.begin(), advertised.end(), is_letter_or_digit)) return;
    name[advertised.copy(name, LONGEST_NAME)] = 0;
}

void FoundDevice::set_maker_data(std::string_view advertised)
{
    maker_data_size = static_cast<uint8_t>(std::min<size_t>(advertised.size(), UINT8_MAX));
    std::copy_n(advertised.begin(), std::min(advertised.size(), MAKER_BYTES), maker_data.begin());
}

void FoundDevice::update(const FoundDevice &report)
{
    const FoundDevice before = *this;
    *this = report;
    times_heard += before.times_heard;
    is_connectable |= before.is_connectable;
    is_scannable |= before.is_scannable;
    if (!has_name()) std::copy(std::begin(before.name), std::end(before.name), name);
    if (!has_tx_power) {
        has_tx_power = before.has_tx_power;
        tx_power = before.tx_power;
    }
    if (!maker_data_size) {
        maker_data_size = before.maker_data_size;
        maker_data = before.maker_data;
    }
    if (!service_count) {
        service_count = before.service_count;
        std::copy(std::begin(before.first_service), std::end(before.first_service), first_service);
    }
    if (!has_appearance) {
        has_appearance = before.has_appearance;
        appearance = before.appearance;
    }
    if (!advertised_bytes) advertised_bytes = before.advertised_bytes;
}

}   // namespace ble_scanner
